# 0020. Manter o app Android na main

- **Status:** proposto
- **Data:** 2026-12-08

## Contexto

O app Android (`android/`, `empacotar/android*`, `src/terminal/entrada_android.cpp` e `.github/workflows/android.yml`) vivia só na branch `mobile`, que ficou 24 commits à frente da main e nunca voltava para ela. Qualquer mudança no motor compartilhado podia quebrar a `mobile` sem que o CI da main percebesse. O próprio painel de arquitetura achou um caso: a camada `src/nucleo` (ADR 0019) moveu `sql/interrupcao.hpp`, que só `entrada_android.cpp` ainda incluía. Na main, as mudanças no código compartilhado já eram pequenas e protegidas por `ANDROID` e `__ANDROID__`.

## Decisão

A branch `mobile` foi mesclada na main. O workflow `android.yml` roda em PRs que tocam o app ou o código compartilhado com ele, em push para `main` e `mobile` e nas tags `mobile-v*`, que continuam publicando o APK. A branch `mobile` fica como estava até ser aposentada.

## Alternativas consideradas

- **Branch separada com sincronização periódica:** mantém a deriva e põe o custo do merge em quem mexe no Android.
- **Repositório separado para o app:** o APK empacota o motor C++ inteiro e depende do mesmo `CMakeLists.txt`.

## Consequências

- Um PR que mexa em `CMakeLists.txt`, `src/terminal/editor_externo.cpp` ou `src/terminal/entrada_android.cpp` passa também pelo build do APK.
- Os fitness tests (ADR 0019) passam a medir o Kotlin. Os excessos atuais (por exemplo, `MainActivity.kt` com cerca de 2000 linhas e `TerminalContextParser.parse` com CCN 92) entraram na catraca e só podem diminuir.
- Aposentar a branch `mobile` é uma decisão à parte.
