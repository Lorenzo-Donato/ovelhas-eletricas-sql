#!/usr/bin/env bash
set -euo pipefail

raiz="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
for argumento in "$@"; do
    case "$argumento" in
        --help|-h)
            printf '%s\n' 'Uso: ./jogar.sh [--sem-animacao]' \
                'Use o pacote Linux ou instale CMake, C++20, libedit, libpq e PostgreSQL 17+.' \
                'OVE_PG_BIN aponta para os binários do servidor e OVE_SAVE define o arquivo de progresso.'
            exit 0
            ;;
        --sem-animacao) ;;
        *)
            printf '%s\n' 'Opção desconhecida. Use ./jogar.sh --help.' >&2
            exit 2
            ;;
    esac
done

executavel="$raiz/runtime/ovelhas"
if [[ -x "$executavel" ]]; then
    pgbin="$raiz/runtime/postgresql/bin"
    export LD_LIBRARY_PATH="$raiz/runtime/lib:$raiz/runtime/postgresql/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
else
    pgbin="${OVE_PG_BIN:-}"
fi
if [[ -z "$pgbin" ]] && command -v pg_config >/dev/null; then
    pgbin="$(pg_config --bindir)"
fi
for ferramenta in initdb pg_ctl psql; do
    if [[ -z "$pgbin" || ! -x "$pgbin/$ferramenta" ]]; then
        printf '%s\n' "PostgreSQL 17+ não encontrado ($ferramenta). Instale-o ou defina OVE_PG_BIN." >&2
        exit 1
    fi
done
if [[ "$(id -u)" == "0" ]]; then
    printf '%s\n' 'Execute como usuário comum. O initdb não aceita root.' >&2
    exit 1
fi

if [[ ! -x "$executavel" ]]; then
    build="${OVE_BUILD_DIR:-$raiz/build}"
    cmake -S "$raiz" -B "$build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
    cmake --build "$build" --parallel
    executavel="$build/ovelhas"
fi

temporario="$(mktemp -d /tmp/ovelhas.XXXXXXXX)"
limpar() {
    if [[ -f "$temporario/dados/postmaster.pid" ]]; then
        "$pgbin/pg_ctl" -D "$temporario/dados" -m fast -w stop >/dev/null || return
    fi
    rm -rf -- "$temporario"
}
trap limpar EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
"$pgbin/initdb" -D "$temporario/dados" -U postgres --no-locale --encoding=UTF8 --auth=trust >"$temporario/init.log" 2>&1 || {
    cat "$temporario/init.log" >&2
    exit 1
}
cat >>"$temporario/dados/postgresql.conf" <<CONF
listen_addresses = ''
unix_socket_directories = '$temporario'
CONF
"$pgbin/pg_ctl" -D "$temporario/dados" -l "$temporario/servidor.log" -w start >/dev/null || {
    cat "$temporario/servidor.log" >&2
    exit 1
}
"$pgbin/psql" -X -h "$temporario" -U postgres -d postgres -f "$raiz/bootstrap.sql" >"$temporario/bootstrap.log" 2>&1 || {
    cat "$temporario/bootstrap.log" >&2
    exit 1
}
OVE_DB="host=$temporario dbname=sonhos_sql user=pastor" \
OVE_SAVE="${OVE_SAVE:-$raiz/.ovelhas-save}" \
    "$executavel" "$@"
