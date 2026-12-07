#!/usr/bin/env bash
# Monta o pacote Linux x86-64 numa imagem manylinux_2_28 (glibc 2.28), para que ele rode
# em distribuições de 2018 em diante e no WSL: o jogo, a libedit e um PostgreSQL 17
# compilado do código-fonte, com o mesmo jogar.sh do repositório.
# Uso: empacotar/linux.sh <pasta-de-saída>
set -euo pipefail

destino="$1"
raiz="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
trabalho="$(mktemp -d)"
pg="$destino/runtime/postgresql"

dnf install -y -q --enablerepo=powertools libedit-devel ncurses-devel perl bison flex >/dev/null

# A versão 17.x mais nova publicada; o .sha256 do mesmo servidor confere o download.
fonte="https://ftp.postgresql.org/pub/source"
versao="$(curl -fsSL "$fonte/" | grep -o 'v17\.[0-9]*' | sort -t. -k2 -n -u | tail -1 | tr -d v)"
arquivo="postgresql-$versao.tar.bz2"
curl -fsSL -o "$trabalho/$arquivo" "$fonte/v$versao/$arquivo"
curl -fsSL -o "$trabalho/$arquivo.sha256" "$fonte/v$versao/$arquivo.sha256"
(cd "$trabalho" && sha256sum -c "$arquivo.sha256")
tar -xjf "$trabalho/$arquivo" -C "$trabalho"

rm -rf "$destino"
mkdir -p "$destino/runtime/lib" "$destino/db" "$destino/licencas"
pg_abs="$(cd "$destino" && pwd)/runtime/postgresql"
(
    cd "$trabalho/postgresql-$versao"
    # Sem rpath: o jogar.sh aponta LD_LIBRARY_PATH para runtime/postgresql/lib.
    ./configure --quiet --prefix="$pg_abs" --disable-rpath --without-readline --without-icu --without-zlib
    make -s -j"$(nproc)"
    make -s install
)
cmake -S "$raiz" -B "$trabalho/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DPostgreSQL_ROOT="$pg_abs" -DCMAKE_EXE_LINKER_FLAGS='-static-libstdc++ -static-libgcc'
cmake --build "$trabalho/build" --parallel
cp "$trabalho/build/ovelhas" "$destino/runtime/"
rm -rf "$pg/include" "$pg/lib/pkgconfig" "$pg/lib/"*.a
find "$pg/bin" -type f ! -name postgres ! -name initdb ! -name pg_ctl ! -name psql -delete

strip "$destino/runtime/ovelhas" "$pg/bin/"* || true

# libedit e o que ela puxa (ncurses); a glibc e o resto do sistema ficam de fora.
ldd "$destino/runtime/ovelhas" | awk '$3 ~ /lib(edit|tinfo|ncurses|bsd|md)\./ {print $3}' | sort -u |
    while read -r biblioteca; do cp -L "$biblioteca" "$destino/runtime/lib/"; done

cp "$raiz/jogar.sh" "$raiz/bootstrap.sql" "$raiz/README.md" "$destino/"
cp "$raiz/db/guard.sql" "$destino/db/"
cp "$trabalho/postgresql-$versao/COPYRIGHT" "$destino/licencas/postgresql.txt"
for doc in libedit ncurses-libs; do
    licenca="$(ls /usr/share/licenses/$doc*/* 2>/dev/null | head -1 || true)"
    if [[ -n "$licenca" ]]; then
        cp "$licenca" "$destino/licencas/$doc.txt"
    fi
done
echo "$versao" > "$destino/runtime/postgresql/VERSAO"
