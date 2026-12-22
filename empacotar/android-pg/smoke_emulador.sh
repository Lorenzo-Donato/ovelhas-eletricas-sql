#!/usr/bin/env bash
set -euo pipefail

apk="${1:-android/app/build/outputs/apk/debug/app-debug.apk}"
pkg="io.github.lorenzodonato.ovelhaseletricas"

aguardar_jogo() {
    local fase="$1"
    for i in $(seq 1 45); do
        sleep 2
        # Evita sobrecarregar o emulador com uiautomator enquanto o PostgreSQL ainda inicia;
        # checa a UI sempre que o socket já existe ou a cada 4 iterações para detectar erros cedo.
        if ! adb shell run-as "$pkg" ls no_backup/pgsock/.s.PGSQL.5432 >/dev/null 2>&1 && (( i % 4 != 0 )); then
            continue
        fi
        adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
        ui="$(adb shell cat /sdcard/ui.xml 2>/dev/null || true)"
        if echo "$ui" | grep -qiE "isn't responding|Process system"; then
            echo "==> Dispensando diálogo ANR do sistema Android na iteração $i ($fase)"
            adb shell input keyevent KEYCODE_BACK >/dev/null 2>&1 || true
            adb shell am start -n "$pkg/.MainActivity" >/dev/null 2>&1 || true
            continue
        fi
        if echo "$ui" | grep -qiE 'pronto|ready'; then
            if echo "$ui" | grep -qiE 'nova jornada|new journey|sonham com sql|dream in sql|pasto|pasture|vigília|vigil|primeiro sonho|first dream'; then
                echo "==> $fase OK na iteração $i!"
                return 0
            fi
        fi
        if echo "$ui" | grep -qiE '\[ERRO\]|Erro ao iniciar|Startup error'; then
            echo "==> ERRO detectado na tela do app ($fase):" >&2
            echo "$ui" | tr '>' '\n' | grep -iE 'text=' >&2 || true
            echo "==> Logcat crash buffer:" >&2
            adb logcat -d -b crash >&2 || true
            adb logcat -d -t 120 >&2
            return 1
        fi
    done

    echo "==> Timeout aguardando $fase no emulador." >&2
    adb shell cat /sdcard/ui.xml 2>/dev/null | tr '>' '\n' | grep -iE 'text=' >&2 || true
    adb logcat -d -t 200 >&2
    return 1
}

echo "==> Instalando $apk no emulador Android"
adb install -r "$apk"
adb logcat -c
adb shell am start -W -n "$pkg/.MainActivity"

aguardar_jogo "inicialização do PostgreSQL 17 e do jogo"

echo "==> Verificando socket Unix privado 0700 do PostgreSQL 17"
adb shell run-as "$pkg" ls -ld no_backup/pgsock
adb shell run-as "$pkg" ls -la no_backup/pgsock | grep -q '\.s\.PGSQL\.5432'

echo "==> Verificando que nenhuma porta TCP 5432 (0x1538) foi aberta"
if adb shell cat /proc/net/tcp /proc/net/tcp6 2>/dev/null | awk '{print $2}' | grep -qi ':1538$'; then
    echo "ERRO DE SEGURANÇA: porta TCP 5432 aberta!" >&2
    exit 1
fi

echo "==> Trecho da tela do terminal no emulador:"
adb shell cat /sdcard/ui.xml | tr '>' '\n' | grep -iE 'text=' | head -25 || true

echo "==> Testando encerramento forçado (force-stop) e retomada limpa do PostgreSQL 17"
adb shell am force-stop "$pkg"
sleep 2
adb logcat -c
adb shell am start -W -n "$pkg/.MainActivity"

aguardar_jogo "retomada após force-stop"

adb shell run-as "$pkg" ls -la no_backup/pgsock | grep -q '\.s\.PGSQL\.5432'
echo "==> Smoke test completo + force-stop recovery no emulador Android PASSOU!"
