#!/usr/bin/env bash
# Monta o pacote para Windows 10 e 11 dentro do MSYS2 (ambiente UCRT64): o jogo, as DLLs
# de que ele depende e um PostgreSQL portátil, com o mesmo jogar.cmd do repositório.
# Uso: empacotar/windows.sh <pasta-do-build> <pasta-de-saída>
set -euo pipefail

build="$1"
destino="$2"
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

for programa in postgres initdb pg_ctl psql; do
    cp "/ucrt64/bin/$programa.exe" "$pg/bin/"
    copiar_dlls "/ucrt64/bin/$programa.exe" "$pg/bin"
done
# O PostgreSQL acha share/ e lib/ relativos ao bin/, como no /ucrt64.
cp -r /ucrt64/share/postgresql "$pg/share/"
cp -r /ucrt64/lib/postgresql "$pg/lib/"
for modulo in "$pg"/lib/postgresql/*.dll; do
    copiar_dlls "$modulo" "$pg/bin"
done

cp "$raiz/jogar.cmd" "$raiz/bootstrap.sql" "$raiz/README.md" "$destino/"
cp "$raiz/db/guard.sql" "$destino/db/"
for pacote in postgresql libpq openssl zlib icu libxml2 gcc-libs; do
    licenca="$(ls -d /ucrt64/share/licenses/$pacote 2>/dev/null || true)"
    if [[ -n "$licenca" ]]; then
        cp -r "$licenca" "$destino/licencas/$pacote"
    fi
done
