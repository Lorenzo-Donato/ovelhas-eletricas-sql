# 0006. Missões de estado verificadas por SQL booleano

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

Em DDL, DML, DCL e TCL não há "resultado" a comparar: o que importa é o estado em que o banco ficou (a tabela existe, a FK recusa órfãos, o papel não lê a coluna, a transação foi desfeita).

## Decisão

Cada missão de estado traz uma consulta de verificação que devolve **uma linha de colunas booleanas**, uma por critério. O comando `checar` roda essa consulta; cada coluna falsa vira uma frase para o jogador, traduzida por `traduzirCriterio` a partir do nome da coluna. A missão passa quando todas são verdadeiras.

## Alternativas consideradas

- **Comparar o texto do SQL:** frágil; há muitas formas certas de escrever um `CREATE TABLE`.
- **Inspecionar o catálogo em C++:** duplicaria o que `information_schema` e `pg_catalog` já respondem em SQL.

## Consequências

O critério é legível e testável no próprio `psql`. Cada nome de coluna de verificação precisa de entrada em `src/i18n/criterios.cpp`, ou o jogador vê o identificador cru.
