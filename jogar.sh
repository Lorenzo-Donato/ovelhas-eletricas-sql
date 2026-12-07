#!/usr/bin/env bash
set -euo pipefail

raiz="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
frase() {
    case "${OVE_LANG:-}" in
        en|en-US|en-us|english) printf '%s\n' "$2" ;;
        *) printf '%s\n' "$1" ;;
    esac
}

for argumento in "$@"; do
    case "$argumento" in
        --help|-h)
            frase 'Uso: ./jogar.sh [--sem-animacao]' 'Usage: ./jogar.sh [--sem-animacao]'
            frase 'Use o pacote Linux ou instale CMake, C++20, libedit, libpq e PostgreSQL 17+.' \
                  'Use the Linux package or install CMake, C++20, libedit, libpq, and PostgreSQL 17+.'
            frase 'OVE_PG_BIN aponta para o servidor; OVE_SAVE escolhe o save e OVE_LANG escolhe pt ou en.' \
                  'OVE_PG_BIN points to the server tools, OVE_SAVE selects a save, and OVE_LANG selects pt or en.'
            exit 0
            ;;
        --sem-animacao) ;;
        *)
            frase 'Opção desconhecida. Use ./jogar.sh --help.' 'Unknown option. Use ./jogar.sh --help.' >&2
            exit 2
            ;;
    esac
done

# Numa cópia do código-fonte, o jogo é sempre recompilado (de forma incremental) a partir
# dele, mesmo que sobre um runtime/ de um pacote antigo extraído na mesma pasta. Só o
# pacote Linux, que não traz o código, usa o executável pronto.
executavel="$raiz/runtime/ovelhas"
if [[ -f "$raiz/CMakeLists.txt" ]] && command -v cmake >/dev/null; then
    executavel=""
fi
if [[ -n "$executavel" && -x "$executavel" ]]; then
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
        frase "PostgreSQL 17+ não encontrado ($ferramenta). Instale-o ou defina OVE_PG_BIN." \
              "PostgreSQL 17+ not found ($ferramenta). Install it or set OVE_PG_BIN." >&2
        exit 1
    fi
done
if [[ "$(id -u)" == "0" ]]; then
    frase 'Execute como usuário comum. O initdb não aceita root.' \
          'Run as a regular user. initdb cannot run as root.' >&2
    exit 1
fi

if [[ -z "$executavel" || ! -x "$executavel" ]]; then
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
