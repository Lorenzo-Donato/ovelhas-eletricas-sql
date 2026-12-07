# 0005. Validar consultas contra mais de um conjunto de dados

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

Comparar só o resultado com o gabarito num único conjunto de dados aceita respostas "decoradas": `WHERE id IN (2, 5)` em vez de `WHERE acordada`, ou um `LIMIT` que por acaso acerta.

## Decisão

Cada missão de consulta declara uma semente principal e uma alternativa (`seed`, `seedAlternativo`; às vezes um terceiro conjunto). A resposta do jogador e o gabarito rodam em todos; a missão só passa se os resultados coincidirem em cada um. A nota parcial é uma média ponderada apenas dos critérios que a missão realmente tem, para que uma bancada vazia não renda pontos.

## Consequências

Quem escreve uma missão nova precisa de dois conjuntos que discriminem: o segundo deve mudar ids, contagens ou a ordem de forma que uma resposta fixa falhe. Os testes de campanha (`tests/campanha_postgres.cpp`) rodam os gabaritos contra os conjuntos alternativos.
