# 0007. Save em texto, versionado e compatível com versões anteriores

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

O progresso precisa sobreviver a atualizações do jogo, ser inspecionável à mão em caso de problema e nunca se perder por queda no meio da gravação ou por duas instâncias abertas.

## Decisão

- O save é texto simples, com a versão na primeira linha (`ovelhas-1` … `ovelhas-10` hoje). O formato atual sempre grava a versão mais nova; a leitura aceita todas as anteriores, preenchendo os campos novos com padrões.
- A gravação escreve em `arquivo.tmp` e faz `rename` atômico.
- Um `flock` exclusivo em `arquivo.lock` impede duas partidas sobre o mesmo save.
- Um save ilegível é movido para o lado, nunca apagado.

## Alternativas consideradas

- **JSON ou SQLite:** dependência a mais; o estado é pequeno e linear.
- **Guardar o progresso no PostgreSQL:** acopla o save ao volume do banco; apagar o banco para reiniciar a bancada levaria o progresso junto.

## Consequências

Todo campo novo exige uma versão nova em `src/motor/formato.cpp`, um teste de leitura da versão anterior em `tests/jornada.cpp` e um valor padrão sensato para saves antigos.
