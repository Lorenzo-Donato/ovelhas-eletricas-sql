# 0011. Docker Compose com limites de recursos e capacidades mínimas

- **Status:** aceito
- **Data:** 2026-12-06 (registro retroativo)

## Contexto

O jogo deve subir com um comando, sem instalar PostgreSQL na máquina, e o SQL do jogador não deve conseguir derrubar a máquina hospedeira.

## Decisão

`compose.yaml` define três serviços:

- `db`: `postgres:17`, 1 CPU, 512 MB, inicializado por `bootstrap.sql` e `db/guard.sql`.
- `atualizar-roles`: roda `db/guard.sql` em bancos já inicializados, para que papéis e limites novos cheguem a quem atualiza o jogo sem apagar o volume.
- `jogo`: 1 CPU, 256 MB, `cap_drop: ALL`, `no-new-privileges`, save num volume próprio.

Além dos limites do contêiner, cada execução tem orçamento de linhas (`limiteLinhasResultado = 25000`) e os tempos de [0004](0004-bancada-isolada.md).

## Consequências

Mudanças em papéis ou limites do banco entram em `db/guard.sql` de forma idempotente. As senhas do Compose são locais e não protegem nada fora da máquina; o banco não publica porta.
