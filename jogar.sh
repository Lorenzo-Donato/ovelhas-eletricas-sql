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
            frase 'Num clone do repositório, o jogo é recompilado a partir do código; OVE_USAR_PACOTE=1 força o runtime/.' \
                  'In a repository clone the game is rebuilt from source; OVE_USAR_PACOTE=1 forces runtime/.'
            exit 0
            ;;
        --sem-animacao) ;;
        *)
            frase 'Opção desconhecida. Use ./jogar.sh --help.' 'Unknown option. Use ./jogar.sh --help.' >&2
            exit 2
            ;;
    esac
done

# Numa cópia do código (clone ou ZIP do GitHub), um runtime/ antigo (de um pacote extraído aqui) não pode
# esconder o código novo trazido por git pull: compila-se o código, a menos que não
# haja CMake ou que OVE_USAR_PACOTE=1 peça o pacote explicitamente.
pacote="$raiz/runtime/ovelhas"
usar_pacote=false
if [[ -x "$pacote" ]]; then
    if [[ "${OVE_USAR_PACOTE:-}" == 1 ]]; then
        usar_pacote=true
    elif [[ -f "$raiz/CMakeLists.txt" && -d "$raiz/src" ]]; then
        if command -v cmake >/dev/null; then
            frase 'runtime/ ignorado: o jogo será compilado a partir do código atual (OVE_USAR_PACOTE=1 usa o pacote).' \
                  'runtime/ ignored: the game will be built from the current source (OVE_USAR_PACOTE=1 uses the package).' >&2
        else
            usar_pacote=true
            frase 'Aviso: sem CMake, usando runtime/, que pode ser mais antigo que o código deste clone.' \
                  'Warning: CMake not found, using runtime/, which may be older than this clone.' >&2
        fi
    else
        usar_pacote=true
    fi
fi

if [[ "$usar_pacote" == true ]]; then
    executavel="$pacote"
    pgbin="$raiz/runtime/postgresql/bin"
    export LD_LIBRARY_PATH="$raiz/runtime/lib:$raiz/runtime/postgresql/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
else
    executavel=""
    pgbin="${OVE_PG_BIN:-}"
fi
if [[ -z "$pgbin" ]] && command -v pg_config >/dev/null; then
    pgbin="$(pg_config --bindir)"
fi
if [[ -z "$pgbin" && -x "$raiz/runtime/postgresql/bin/initdb" ]]; then
    pgbin="$raiz/runtime/postgresql/bin"
    export LD_LIBRARY_PATH="$raiz/runtime/postgresql/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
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

if [[ -z "$executavel" ]]; then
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
