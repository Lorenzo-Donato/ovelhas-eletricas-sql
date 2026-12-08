#!/usr/bin/env bash
# Execute como usuário comum, com initdb, pg_ctl e psql da mesma versão no PATH.
set -euo pipefail

bancada=$(mktemp -d)
dados="$bancada/pg"
log="$bancada/postgres.log"
pendente_pid=

limpar() {
    local codigo=$?
    if [[ -n "$pendente_pid" ]]; then
        kill "$pendente_pid" 2>/dev/null || true
    fi
    if [[ -f "$dados/postmaster.pid" ]]; then
        pg_ctl -D "$dados" -m fast -w stop || return "$codigo"
    fi
    if [[ "$codigo" != 0 && -f "$log" ]]; then
        tail -n 40 "$log" >&2
    fi
    rm -rf -- "$bancada"
}
trap limpar EXIT

subir() {
    pg_ctl -D "$dados" -l "$log" \
        -o "-k $bancada -c listen_addresses='' -c fsync=on -c synchronous_commit=on -c lc_messages=C" -w start
}

sql() {
    psql -X -h "$bancada" -U postgres -d postgres -v ON_ERROR_STOP=1 "$@"
}

initdb -D "$dados" -U postgres --no-locale --encoding=UTF8 --auth=trust > "$bancada/initdb.log"
subir
sql -q -c 'CREATE TABLE readings(id int PRIMARY KEY, charge int); INSERT INTO readings VALUES (1,10),(2,20);'
sql -q -c 'CHECKPOINT;'
checkpoint=$(sql -At -c 'SELECT checkpoint_lsn FROM pg_control_checkpoint();')

sql -q -c 'BEGIN; UPDATE readings SET charge=35 WHERE id=1; COMMIT;'
[[ $(sql -At -c "SELECT pg_current_wal_insert_lsn() > '$checkpoint'::pg_lsn;") == t ]]
PGAPPNAME=leviata_pendente sql -q -c 'BEGIN; UPDATE readings SET charge=99 WHERE id=2; SELECT pg_sleep(20); COMMIT;' \
    > "$bancada/pendente.log" 2>&1 &
pendente_pid=$!
for ((tentativa=0; tentativa<30; tentativa++)); do
    ativa=$(sql -At -c "SELECT count(*) FROM pg_stat_activity WHERE application_name='leviata_pendente' AND wait_event='PgSleep';")
    if [[ "$ativa" == 1 ]]; then
        break
    fi
    sleep 0.2
done
[[ "$ativa" == 1 ]]

pg_ctl -D "$dados" -m immediate -w stop
wait "$pendente_pid" || true
pendente_pid=
subir
[[ $(sql -At -c "SELECT string_agg(charge::text,',' ORDER BY id) FROM readings;") == 35,20 ]]
grep -F 'redo starts at' "$log"
printf 'WAL recuperou a escrita confirmada (35) e descartou a escrita pendente (99).\n'
