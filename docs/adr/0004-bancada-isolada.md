# 0004. Uma bancada isolada por missão, com papel de privilégio mínimo

- **Status:** substituído por [0016](0016-modelo-de-confianca-do-laboratorio-local.md)
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

O jogador escreve SQL arbitrário contra um PostgreSQL real. Esse SQL pode estar errado, ser destrutivo por acidente ou ser um teste deliberado dos limites do jogo. Uma missão não pode contaminar outra, nem o progresso salvo, nem o próprio banco.

## Decisão

- Cada bancada é um **esquema descartável** criado para a missão e apagado depois; o `search_path` aponta só para ele e para `pg_catalog`.
- O jogo conecta como `pastor`, mas executa o SQL do jogador sob papéis `NOLOGIN` concedidos com `INHERIT FALSE`: `vigia` para consultas e `guard` para as missões de estado. Antes de cada execução, `RESET ROLE` e `RESET SESSION AUTHORIZATION` desfazem qualquer `SET ROLE` deixado pelo jogador.
- Missões de consulta rodam em `BEGIN READ ONLY`.
- A sessão tem `statement_timeout = 4s`, `lock_timeout = 2s`, `work_mem = 4MB` e `temp_file_limit = 64MB`.

## Alternativas consideradas

- **Banco embutido (SQLite):** sem servidor, mas o curso é de PostgreSQL; `GRANT`, `ON CONFLICT`, `FILTER`, `LATERAL` e o planejador seriam outros.
- **Um banco por missão:** isolamento total, mas criar banco é lento e exige privilégio alto.
- **Só transação com `ROLLBACK`:** não protege contra DDL fora de transação nem contra `SET ROLE`.

## Consequências

Missões que pedem `GRANT`/`REVOKE` ou `SET ROLE` operam sobre papéis criados para isso, e a validação reseta papel e `search_path` antes de conferir (`validacao.cpp`). Qualquer comando novo que o jogo execute fora da bancada deve respeitar o mesmo princípio: nunca como o papel do jogador, nunca fora do esquema descartável.
