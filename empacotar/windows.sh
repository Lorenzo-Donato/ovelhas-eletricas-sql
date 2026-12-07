#!/usr/bin/env bash
# Monta o pacote para Windows 10 e 11 dentro do MSYS2 (ambiente UCRT64): o jogo, as DLLs
# de que ele depende e um PostgreSQL portátil, com o mesmo jogar.cmd do repositório.
# O servidor vem da distribuição oficial para Windows (a da EDB, compilada com MSVC), porque
# o postgres do MSYS2 cai em alguns erros de sintaxe. Do MSYS2 vem só a libpq do jogo.
# Uso: empacotar/windows.sh <pasta-do-build> <pasta-de-saída> <raiz-do-postgresql-oficial>
set -euo pipefail

build="$1"
destino="$2"
oficial="$3"
raiz="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
pg="$destino/runtime/postgresql"

# Copia para <pasta> as DLLs do MSYS2 de que <binário> depende (as do Windows ficam de fora).
copiar_dlls() {
    ldd "$1" | awk '$3 ~ /^\/ucrt64\// {print $3}' | sort -u | while read -r dll; do
        cp -n "$dll" "$2/"
    done
}

rm -rf "$destino"
mkdir -p "$destino/runtime" "$destino/db" "$destino/licencas" "$pg/bin" "$pg/share" "$pg/lib"

cp "$build/ovelhas.exe" "$destino/runtime/"
copiar_dlls "$build/ovelhas.exe" "$destino/runtime"

# A distribuição oficial já traz as DLLs junto dos executáveis, e o PostgreSQL acha share/
# e lib/ relativos ao bin/.
for programa in postgres initdb pg_ctl psql; do
    cp "$oficial/bin/$programa.exe" "$pg/bin/"
done
cp "$oficial"/bin/*.dll "$pg/bin/"
cp -r "$oficial/share/." "$pg/share/"
rm -rf "$pg/share/doc" "$pg/share/man"
cp "$oficial"/lib/*.dll "$pg/lib/"

cp "$raiz/jogar.cmd" "$raiz/bootstrap.sql" "$raiz/README.md" "$destino/"
cp "$raiz/db/guard.sql" "$destino/db/"
for pacote in libpq openssl zlib gcc-libs; do
    licenca="$(ls -d /ucrt64/share/licenses/$pacote 2>/dev/null || true)"
    if [[ -n "$licenca" ]]; then
        cp -r "$licenca" "$destino/licencas/$pacote"
    fi
done
cp "$raiz/empacotar/LICENCA-POSTGRESQL.txt" "$destino/licencas/postgresql.txt"
