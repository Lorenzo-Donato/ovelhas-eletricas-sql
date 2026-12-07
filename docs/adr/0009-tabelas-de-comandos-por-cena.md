# 0009. Uma tabela de comandos por cena

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

Mapa, sala, chefe, revisão e Caderno aceitam comandos diferentes, com apelidos nos dois idiomas (`proxima|next`, `chefe|boss`). Um `if`/`else` gigante por cena cresce mal e esconde comandos.

## Decisão

Cada cena declara uma tabela `constexpr` de comandos (`src/jogo/comandos.hpp`), e os comandos válidos em qualquer cena (`estatisticas`, `revisao`, `guia`, `modo vi`) ficam numa tabela comum (`src/jogo/comandos.cpp`): o padrão de nomes separados por `|` e uma função que recebe a `Partida` e devolve, opcionalmente, a próxima `Cena`. O laço principal só despacha. A ajuda de cada cena é escrita junto da tabela.

## Consequências

Adicionar um comando é adicionar uma linha. Um comando que existe em uma cena e falta em outra é visível lendo as tabelas lado a lado. Nomes repetidos entre tabelas devem ser evitados, porque a busca é linear e o primeiro que atende vence.
