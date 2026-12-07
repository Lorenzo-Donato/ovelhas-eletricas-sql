# 0008. Conteúdo bilíngue com dicionário de identificadores

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

O jogo é jogado em português e em inglês. Não basta traduzir a prosa: em inglês, as tabelas e colunas também devem estar em inglês (`sheep`, `sector_id`), senão o enunciado e o SQL não conversam.

## Decisão

- Textos curtos de interface usam `texto(pt, en)` no ponto de uso.
- O conteúdo das missões em inglês fica em `src/campanha/ingles/`, em estruturas `TextoIngles` paralelas às missões.
- Identificadores SQL são traduzidos por um dicionário (`src/i18n/identificadores.cpp`); sementes, gabaritos e verificações em inglês são gerados a partir do SQL português (`sqlEmIngles`), não reescritos à mão.

## Consequências

Uma tabela ou coluna nova precisa de entrada no dicionário, ou aparece em português no modo inglês. Campos que só existem num idioma (como o tema próprio de um extra) tendem a divergir; ver a seção 4 de `docs/progressao-dificuldade.md`.
