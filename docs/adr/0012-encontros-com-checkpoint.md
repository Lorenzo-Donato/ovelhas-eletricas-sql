# 0012. Chefes e lobos compartilham um motor de encontros com checkpoint

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

Os chefes de distrito já eram sequências de objetivos sobre um banco montado por etapas, com checkpoint no save. A mecânica do lobo disfarçado de ovelha (depois da sexta sala, um lobo a cada duas salas da Vigília) tem a mesma forma: primeiro consultas que descobrem o lobo, depois uma correção no banco que o prende. Escrever um segundo laço de cena e um segundo formato de conteúdo duplicaria o código mais delicado do jogo: montagem do banco, conjunto alternativo, Pesadelo procedural e localização dos identificadores.

## Decisão

- O conteúdo de um encontro é um `Chefe` (nome, entrada, vitória, dados e etapas). Os auxiliares `Roteiro`, `consulta` e `alteracao` ficam em `src/campanha/roteiro.hpp` e servem aos dois catálogos (`chefes.cpp` e `lobos.cpp`).
- `montarEncontro` reconstrói o banco de qualquer etapa aplicando os efeitos das etapas anteriores; `localizarEncontro` traduz os identificadores com o dicionário de cada catálogo.
- A cena usa um único laço, `percorrerEncontro` (`src/jogo/encontro.cpp`). Chefe e lobo só informam como preparar a etapa, os dados do Pesadelo e o que fazer ao validar.
- O lobo muda de id em cada conjunto de dados (`idNoConjunto`), para que nenhuma resposta dependa de um número fixo. O tabuleiro final revela o id do conjunto principal.
- Um lobo solto bloqueia só a próxima sala da Vigília ainda não concluída. Saves anteriores ao v9 dispensam os lobos que já estariam soltos (`lobosLegados`), do mesmo modo que `distritosLegados` dispensa chefes.

## Alternativas consideradas

- **Lobo como sala comum da campanha:** mudaria o número de salas e a contagem de sinais, e quebraria todos os saves.
- **Lobo opcional, sem bloqueio:** é mais simples, mas o pedido era que o jogador *tivesse* de identificar o lobo.
- **Laço próprio para o lobo:** foi o primeiro rascunho; duplicava cerca de 60 linhas de controle de fluxo e de tratamento de erro.

## Consequências

- Um encontro novo exige só conteúdo: um `Chefe`, o tamanho em `etapasPorLobo` (ou `etapasPorChefe`) e uma entrada em `tests/chefes_postgres.cpp`, que valida cada etapa nos três conjuntos.
- Mudar o número de etapas de um lobo muda o formato do save e exige uma versão nova (ADR 0007).
