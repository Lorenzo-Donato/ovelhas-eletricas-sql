# 0010. Dificuldade gravada por jornada e Pesadelo com semente

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

Normal, Difícil e Pesadelo mudam quanta ajuda o jogador recebe e, no Pesadelo, os próprios dados. Trocar de modo no meio da campanha tornaria o progresso incomparável.

## Decisão

- O modo é escolhido ao criar a jornada e gravado no save; não muda depois.
- No Pesadelo, os dados das bancadas dependem de uma semente da jornada, lida no SQL por `current_setting('ovelhas.semente')` (`src/campanha/procedural.cpp`). A mesma jornada vê sempre os mesmos dados; jornadas diferentes veem dados diferentes.
- Os pontos de retomada dos chefes são reconstruídos a partir dos efeitos já aplicados, não guardados como estado separado.

## Consequências

Testes do Pesadelo (`teste_pesadelo`) fixam sementes e conferem que os gabaritos continuam certos para várias delas. Uma missão nova no Pesadelo precisa de dados que continuem discriminando com qualquer semente.
