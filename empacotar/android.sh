#!/usr/bin/env bash
# Compila PostgreSQL 17, libandroid-shmem e o motor C++20 `ovelhas` com o Android NDK
# e prepara jniLibs/<abi>/ e assets/pgshare.zip dentro de android/app/src/main/.
#
# Uso: empacotar/android.sh [abi ...]
# Exemplo: empacotar/android.sh arm64-v8a
#          empacotar/android.sh arm64-v8a x86_64
set -euo pipefail

raiz="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ndk="${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}"
if [[ -z "$ndk" || ! -d "$ndk/toolchains/llvm/prebuilt" ]]; then
    echo "ANDROID_NDK_HOME (ou ANDROID_NDK_ROOT) não encontrado." >&2
    exit 1
fi

api="${OVE_ANDROID_API:-26}"
if [[ $# -gt 0 ]]; then
    abis=("$@")
else
    abis=("arm64-v8a")
fi

host_tag="$(ls "$ndk/toolchains/llvm/prebuilt" | head -1)"
toolchain="$ndk/toolchains/llvm/prebuilt/$host_tag"
patcher="$raiz/empacotar/android-pg/aplicar_patches.py"
app_main="$raiz/android/app/src/main"
trabalho="$(mktemp -d)"
trap 'rm -rf -- "$trabalho"' EXIT

shmem_commit="7f0bd7e25dbdd146265aff7c6a890029e374622d"
jb_versao="2.304"
cache_raiz="${OVE_ANDROID_PG_CACHE:-}"
ndk_nome="$(basename "$ndk")"
patcher_hash="$(sha256sum "$patcher" | awk '{print $1}')"
cmake_ccache=()
if command -v ccache >/dev/null 2>&1; then
    cmake_ccache=(-DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_C_COMPILER_LAUNCHER=ccache)
fi

abi_em_cache() {
    local abi="$1"
    [[ -n "$cache_raiz" ]] || return 1
    local dir="$cache_raiz/$abi"
    [[ -f "$dir/stamp.txt" && -f "$dir/VERSAO" ]] || return 1
    [[ -x "$dir/pg-install/bin/postgres" && -f "$dir/shmem/lib/libandroid-shmem.so" ]] || return 1
    [[ -f "$cache_raiz/fonts/JetBrainsMonoNL-Regular.ttf" && -f "$cache_raiz/licencas/postgresql.txt" ]] || return 1
    local esperado="api=$api shmem=$shmem_commit jb=$jb_versao ndk=$ndk_nome patcher=$patcher_hash"
    if [[ -n "${OVE_PG_VERSION:-}" ]]; then
        esperado="$esperado pg=${OVE_PG_VERSION}"
    fi
    [[ "$(cat "$dir/stamp.txt")" == "$esperado" ]]
}

precisa_compilar_pg=false
for abi in "${abis[@]}"; do
    if ! abi_em_cache "$abi"; then
        precisa_compilar_pg=true
        break
    fi
done

mkdir -p "$app_main/assets/licencas" "$app_main/assets/fonts"

if [[ "$precisa_compilar_pg" == true ]]; then
    # 1. Baixa e verifica o PostgreSQL 17.x mais recente (mesma origem oficial do pacote Linux).
    fonte_pg="https://ftp.postgresql.org/pub/source"
    versao_pg="${OVE_PG_VERSION:-$(curl -fsSL "$fonte_pg/" | grep -o 'v17\.[0-9]*' | sort -t. -k2 -n -u | tail -1 | tr -d v)}"
    tar_pg="postgresql-$versao_pg.tar.bz2"
    echo "==> Baixando PostgreSQL $versao_pg"
    curl -fsSL -o "$trabalho/$tar_pg" "$fonte_pg/v$versao_pg/$tar_pg"
    curl -fsSL -o "$trabalho/$tar_pg.sha256" "$fonte_pg/v$versao_pg/$tar_pg.sha256"
    (cd "$trabalho" && sha256sum -c "$tar_pg.sha256")
    tar -xjf "$trabalho/$tar_pg" -C "$trabalho"
    pg_src_base="$trabalho/postgresql-$versao_pg"

    # 2. Baixa libandroid-shmem (BSD-3-Clause, commit fixado) e aplica isolamento por TMPDIR + SO_PEERCRED.
    echo "==> Baixando libandroid-shmem ($shmem_commit)"
    curl -fsSL -o "$trabalho/libandroid-shmem.tar.gz" \
        "https://github.com/termux/libandroid-shmem/archive/$shmem_commit.tar.gz"
    tar -xzf "$trabalho/libandroid-shmem.tar.gz" -C "$trabalho"
    shmem_src="$trabalho/libandroid-shmem-$shmem_commit"
    python3 "$patcher" shmem "$shmem_src"

    # 3. Compila zic nativo do host com symlinks (Android não aceita hard links em timezone/).
    echo "==> Compilando zic nativo do host"
    cp -a "$pg_src_base" "$trabalho/pg-host"
    python3 "$patcher" zic "$trabalho/pg-host"
    (
        cd "$trabalho/pg-host"
        ./configure --quiet --without-readline --without-zlib --without-icu
        make -s -C src/timezone zic
    )
    host_zic="$trabalho/pg-host/src/timezone/zic"
    if [[ ! -x "$host_zic" ]]; then
        echo "Falha ao gerar zic nativo." >&2
        exit 1
    fi

    # Aplica os patches Android na árvore-base do PostgreSQL.
    python3 "$patcher" postgres "$pg_src_base"

    cp "$pg_src_base/COPYRIGHT" "$app_main/assets/licencas/postgresql.txt"
    cp "$shmem_src/LICENSE" "$app_main/assets/licencas/libandroid-shmem.txt"

    # 4. Baixa fonte monoespaçada real (JetBrains Mono NL — sem ligaduras) para alinhar arte ASCII, mapas e tabelas.
    echo "==> Baixando JetBrains Mono NL $jb_versao (SIL OFL 1.1)"
    curl -fsSL -o "$trabalho/jetbrains-mono.zip" \
        "https://github.com/JetBrains/JetBrainsMono/releases/download/v$jb_versao/JetBrainsMono-$jb_versao.zip"
    unzip -q -j "$trabalho/jetbrains-mono.zip" \
        "fonts/ttf/JetBrainsMonoNL-Regular.ttf" \
        "fonts/ttf/JetBrainsMonoNL-Bold.ttf" \
        -d "$app_main/assets/fonts"
    unzip -q -j "$trabalho/jetbrains-mono.zip" "OFL.txt" -d "$trabalho/jb-lic"
    cp "$trabalho/jb-lic/OFL.txt" "$app_main/assets/licencas/jetbrains-mono-OFL.txt"

    if [[ -n "$cache_raiz" ]]; then
        mkdir -p "$cache_raiz/fonts" "$cache_raiz/licencas"
        cp -a "$app_main/assets/fonts/." "$cache_raiz/fonts/"
        cp -a "$app_main/assets/licencas/." "$cache_raiz/licencas/"
    fi
else
    echo "==> Reutilizando PostgreSQL 17, libandroid-shmem e fontes do cache ($cache_raiz)"
    cp -a "$cache_raiz/fonts/." "$app_main/assets/fonts/"
    cp -a "$cache_raiz/licencas/." "$app_main/assets/licencas/"
fi

pgshare_pronto=false

for abi in "${abis[@]}"; do
    case "$abi" in
        arm64-v8a)
            triple="aarch64-linux-android"
            pg_host="aarch64-linux-android"
            ;;
        x86_64)
            triple="x86_64-linux-android"
            pg_host="x86_64-linux-android"
            ;;
        armeabi-v7a)
            triple="armv7a-linux-androideabi"
            pg_host="arm-linux-androideabi"
            ;;
        *)
            echo "ABI não suportada: $abi" >&2
            exit 1
            ;;
    esac

    echo "==> Compilando para Android $abi (API $api)"
    cc="$toolchain/bin/${triple}${api}-clang"
    cxx="$toolchain/bin/${triple}${api}-clang++"
    ar="$toolchain/bin/llvm-ar"
    ranlib="$toolchain/bin/llvm-ranlib"
    strip_bin="$toolchain/bin/llvm-strip"
    readelf_bin="$toolchain/bin/llvm-readelf"

    abi_dir="$trabalho/$abi"
    mkdir -p "$abi_dir"
    if abi_em_cache "$abi"; then
        echo "==> Cache hit para PostgreSQL 17 + libandroid-shmem ($abi)"
        shmem_prefix="$cache_raiz/$abi/shmem"
        pg_prefix="$cache_raiz/$abi/pg-install"
        versao_pg="$(cat "$cache_raiz/$abi/VERSAO")"
    else
        shmem_prefix="$abi_dir/shmem"
        pg_prefix="$abi_dir/pg-install"
        pg_build="$abi_dir/pg-src"
        mkdir -p "$shmem_prefix/include/sys" "$shmem_prefix/lib"
        cp "$shmem_src/shm.h" "$shmem_prefix/include/sys/shm.h"

        # Compila libandroid-shmem.so (alinhamento 16 KB para Android 15/16).
        "$cc" -O2 -fPIC -shared \
            -I"$shmem_src" \
            -Wl,-soname,libandroid-shmem.so \
            -Wl,-z,max-page-size=16384 \
            "$shmem_src/shmem.c" \
            -o "$shmem_prefix/lib/libandroid-shmem.so" \
            -landroid -llog

        # Compila PostgreSQL 17 para a ABI alvo (Makefile.shlib já gera libpq.so sem versão em linux-android).
        cp -a "$pg_src_base" "$pg_build"
        (
            cd "$pg_build"
            export CC="$cc"
            export CXX="$cxx"
            export AR="$ar"
            export RANLIB="$ranlib"
            export STRIP="$strip_bin"
            export CPPFLAGS="-I$shmem_prefix/include"
            export CFLAGS="-O2 -fPIC"
            export LDFLAGS="-L$shmem_prefix/lib -Wl,-z,max-page-size=16384"
            export USE_UNNAMED_POSIX_SEMAPHORES=1
            export pgac_cv_prog_cc_LDFLAGS_EX_BE__Wl___export_dynamic=yes
            export pgac_cv_prog_cc_LDFLAGS__Wl___as_needed=yes
            export ac_cv_func_strchrnul=no

            ./configure --quiet \
                --host="$pg_host" \
                --prefix="$pg_prefix" \
                --disable-rpath \
                --without-readline \
                --without-zlib \
                --without-icu \
                --without-openssl \
                --without-gssapi \
                --without-ldap \
                --without-pam \
                --without-perl \
                --without-python \
                --without-tcl \
                --without-libxml \
                --without-libxslt \
                --without-lz4 \
                --without-zstd \
                ZIC="$host_zic"

            make -s -j"$(nproc)"
            make -s install
        )

        if [[ -n "$cache_raiz" ]]; then
            echo "==> Salvando PostgreSQL $versao_pg ($abi) no cache"
            rm -rf "$cache_raiz/$abi"
            mkdir -p "$cache_raiz/$abi"
            cp -a "$pg_prefix" "$cache_raiz/$abi/pg-install"
            cp -a "$shmem_prefix" "$cache_raiz/$abi/shmem"
            echo "$versao_pg" > "$cache_raiz/$abi/VERSAO"
            stamp_val="api=$api shmem=$shmem_commit jb=$jb_versao ndk=$ndk_nome patcher=$patcher_hash"
            if [[ -n "${OVE_PG_VERSION:-}" ]]; then
                stamp_val="$stamp_val pg=${OVE_PG_VERSION}"
            fi
            echo "$stamp_val" > "$cache_raiz/$abi/stamp.txt"
        fi
    fi

    # Copia binários e bibliotecas gerados direto pelo LLD (sem patchelf, que corrompe ELF Android 16 KB).
    jni_dir="$app_main/jniLibs/$abi"
    rm -rf "$jni_dir"
    mkdir -p "$jni_dir"

    cp "$shmem_prefix/lib/libandroid-shmem.so" "$jni_dir/libandroid-shmem.so"
    cp -L "$pg_prefix/lib/libpq.so" "$jni_dir/libpq.so"

    cp "$pg_prefix/bin/postgres" "$jni_dir/libpostgres.so"
    cp "$pg_prefix/bin/initdb" "$jni_dir/libinitdb.so"
    cp "$pg_prefix/bin/pg_ctl" "$jni_dir/libpg_ctl.so"
    cp "$pg_prefix/bin/psql" "$jni_dir/libpsql.so"

    # Módulos carregáveis do PostgreSQL (plpgsql, dict_snowball, conversões utf8_* etc.).
    for mod in "$pg_prefix/lib/postgresql/"*.so; do
        base="$(basename "$mod")"
        if [[ "$base" == lib* ]]; then
            alvo="$jni_dir/$base"
        else
            alvo="$jni_dir/lib$base"
        fi
        cp "$mod" "$alvo"
    done

    # Compila o jogo C++20 `ovelhas` com o toolchain CMake oficial do NDK.
    cmake -S "$raiz" -B "$abi_dir/ovelhas-build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTING=OFF \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" \
        -DANDROID_PLATFORM="android-$api" \
        -DANDROID_STL=c++_static \
        -DCMAKE_EXE_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
        -DOVE_PG_INCLUDE_DIR="$pg_prefix/include" \
        -DOVE_PG_LIBRARY="$jni_dir/libpq.so" \
        "${cmake_ccache[@]}"
    cmake --build "$abi_dir/ovelhas-build" --parallel

    cp "$abi_dir/ovelhas-build/ovelhas" "$jni_dir/libovelhas.so"

    # Remove símbolos de debug (preservando .dynsym de libpostgres.so para módulos carregáveis).
    "$strip_bin" --strip-debug "$jni_dir/"*.so || true

    # Verifica que nenhum binário exige bibliotecas ausentes (ex.: libpq.so.5 ou libc++_shared.so).
    echo "==> Verificando dependências ELF de $abi"
    permitidas='^(libc\.so|libm\.so|libdl\.so|liblog\.so|libandroid\.so)$'
    for elf in "$jni_dir/"*.so; do
        while read -r dep; do
            [[ -z "$dep" ]] && continue
            if [[ ! "$dep" =~ $permitidas && ! -f "$jni_dir/$dep" ]]; then
                echo "ERRO: $(basename "$elf") depende de '$dep', que não existe no APK ($abi)!" >&2
                exit 1
            fi
        done < <("$readelf_bin" -d "$elf" | awk -F'[][]' '/NEEDED/ {print $2}')
    done

    # Empacota share/postgresql + bootstrap.sql + db/guard.sql uma única vez.
    if [[ "$pgshare_pronto" == false ]]; then
        echo "==> Empacotando assets/pgshare.zip"
        share_stage="$trabalho/pgshare"
        mkdir -p "$share_stage/db"
        cp -rL "$pg_prefix/share/postgresql/." "$share_stage/"
        cp "$raiz/bootstrap.sql" "$share_stage/bootstrap.sql"
        cp "$raiz/db/guard.sql" "$share_stage/db/guard.sql"
        echo "$versao_pg" > "$share_stage/VERSAO"
        rm -f "$app_main/assets/pgshare.zip"
        (cd "$share_stage" && zip -q -r "$app_main/assets/pgshare.zip" .)
        pgshare_pronto=true
    fi
done

echo "==> Artefatos Android prontos em $app_main (PostgreSQL $versao_pg)."
