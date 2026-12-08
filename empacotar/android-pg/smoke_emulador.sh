#!/usr/bin/env bash
set -euo pipefail

apk="${1:-android/app/build/outputs/apk/debug/app-debug.apk}"
pkg="io.github.lorenzodonato.ovelhaseletricas"

echo "==> Instalando $apk no emulador Android"
adb install -r "$apk"
adb logcat -c
adb shell am start -W -n "$pkg/.MainActivity"

pronto=false
for i in $(seq 1 45); do
    sleep 2
    adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
    ui="$(adb shell cat /sdcard/ui.xml 2>/dev/null || true)"
    if echo "$ui" | grep -qiE 'pronto|ready'; then
        if echo "$ui" | grep -qiE 'nova jornada|new journey|sonham com sql|dream in sql|pasto|pasture|vigília|vigil'; then
            echo "==> App iniciou PostgreSQL 17 e abriu o jogo com sucesso na iteração $i!"
            pronto=true
            break
        fi
    fi
    if echo "$ui" | grep -qiE '\[ERRO\]|Erro ao iniciar|Startup error'; then
        echo "==> ERRO detectado na tela do app:" >&2
        echo "$ui" | tr '>' '\n' | grep -iE 'text=' >&2 || true
        echo "==> Logcat crash buffer:" >&2
        adb logcat -d -b crash >&2 || true
        adb logcat -d -t 120 >&2
        exit 1
    fi
done

if [[ "$pronto" != true ]]; then
    echo "==> Timeout aguardando o jogo iniciar no emulador." >&2
    adb shell cat /sdcard/ui.xml 2>/dev/null | tr '>' '\n' | grep -iE 'text=' >&2 || true
    adb logcat -d -t 200 >&2
    exit 1
fi

echo "==> Verificando socket Unix privado 0700 do PostgreSQL 17"
adb shell run-as "$pkg" ls -ld cache/pgsock
adb shell run-as "$pkg" ls -la cache/pgsock | grep -q '\.s\.PGSQL\.5432'

echo "==> Verificando que nenhuma porta TCP 5432 (0x1538) foi aberta"
if adb shell cat /proc/net/tcp /proc/net/tcp6 2>/dev/null | awk '{print $2}' | grep -qi ':1538$'; then
    echo "ERRO DE SEGURANÇA: porta TCP 5432 aberta!" >&2
    exit 1
fi

echo "==> Trecho da tela do terminal no emulador:"
adb shell cat /sdcard/ui.xml | tr '>' '\n' | grep -iE 'text=' | head -25 || true
echo "==> Smoke test completo no emulador Android PASSOU!"
