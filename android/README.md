# Ovelhas Elétricas Sonham com SQL? — Android (APK)

Aplicativo Android autocontido com **PostgreSQL 17 embutido** e o motor completo em C++20 do jogo, rodando 100% offline no celular.

## Segurança

- **Zero permissões no `AndroidManifest.xml`**: o app não pede `INTERNET`, armazenamento externo, contatos, câmera nem qualquer permissão perigosa.
- **Socket Unix privado (`0700`)**: o PostgreSQL 17 sobe com `listen_addresses = ''` e `unix_socket_permissions = 0700` dentro do diretório privado do app (`noBackupFilesDir/pgsock`). Nenhuma porta TCP é aberta.
- **Memória compartilhada isolada por UID**: a `libandroid-shmem` compilada no pacote valida `SO_PEERCRED` (`cred.uid == geteuid()`) e grava chaves apenas no `TMPDIR` privado (`0700`).
- **Isolamento de papéis do laboratório**: os mesmos papéis e limites de `bootstrap.sql` e `db/guard.sql` (`pastor`, `ovelhas_exec_1..16`, `ovelhas_sec_1..4`, `ovelhas_val_1..16`, `vigia`, `guard`, limite de 64 MiB e `statement_timeout`) são aplicados e validados na conexão.
- **Sem backup externo nem tráfego em texto claro**: `allowBackup="false"`, `usesCleartextTraffic="false"` e somente `MainActivity` exportada como ponto de entrada.
- **Save persistente e privado**: o arquivo `.ovelhas-save` fica salvo em `filesDir/save/`, preservado entre reinícios da sessão.

## Jogar só com toques

- **Bancada SQL:** a fileira do próximo passo sugere a peça seguinte da consulta (tabelas, apelidos, colunas, funções, literais da cena, `⇥ )`). Parênteses e aspas se fecham sozinhos e o envio completa o que ficou aberto.
- **Painel da consulta:** embaixo da cena, a SQL em montagem aparece formatada e colorida, com o cursor, o par de parênteses atual e o que falta fechar.
- **Telas de escolha:** opções `[1] [2] [3]`, `s/N`, confirmações e Enter viram botões; campos de texto livre têm ⌨ Escrever.
- **Ajustes (⚙):** tamanho dos alvos de toque (até 56 dp), teclado numérico automático, nível de assistência (completa, só palavras, desligada) e fechamento automático.
- **Eventos do motor:** com `OVE_EVENTOS=1` o motor avisa o app do prompt, da cena e do chefe em luta por sequências OSC 7770 invisíveis ([ADR 0021](../docs/adr/0021-eventos-do-motor-para-o-app.md)).

## Como compilar localmente (Linux + Android SDK/NDK)

```bash
export ANDROID_NDK_HOME=/caminho/para/ndk
./empacotar/android.sh arm64-v8a
cd android
gradle assembleRelease
```

O APK assinado sai em `android/app/build/outputs/apk/release/`. No GitHub Actions, o workflow `.github/workflows/android.yml` compila, assina e verifica o APK automaticamente na `main` (a antiga branch `mobile` foi integrada a ela) e em todo PR que toque o app ou o motor compartilhado.
