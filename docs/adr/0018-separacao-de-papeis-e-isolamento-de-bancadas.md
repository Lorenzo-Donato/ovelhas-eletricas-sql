# 0018. Separação de identidades entre preparador, executor e validador

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

Na topologia descrita pela [ADR 0016](0016-modelo-de-confianca-do-laboratorio-local.md), uma única conexão autenticada como `pastor` criava os esquemas da bancada, executava o SQL do jogador e rodava as consultas de validação. Isso produzia três fragilidades estruturais:

1. Em missões de consulta ou de estado, o SQL do jogador operava sob o mesmo proprietário dos datasets de validação (`_eco` e `_sonho`) e de outras bancadas abertas no mesmo banco `sonhos_sql`.
2. O uso explícito de `SET search_path TO <esquema>, pg_catalog` posicionava o esquema do jogador antes de `pg_catalog`, permitindo sombrear funções, tipos ou operadores internos durante `/checar`, e reutilizar a mesma sessão expunha o validador a tabelas `TEMP` e configurações de sessão deixadas pelo aluno.
3. Caso o processo do jogo ou a sessão do PostgreSQL encerrasse abruptamente antes de `Laboratorio::limpar()`, esquemas `ov_<pid>_*` permaneciam órfãos no catálogo.

## Decisão

Separar a bancada em fronteiras distintas de autenticação, sessão e propriedade, provisionadas por `db/guard.sql`:

- **Preparador (`pastor`)**: autenticado em uma conexão própria de controle (`prep_conn_`). Cria e possui os esquemas descartáveis (`ov_<pid>_<ts>`, `_eco` e `_sonho`), revoga acesso cruzado, coordena locks consultivos de sessão (`pg_advisory_lock`) e nunca executa SQL não confiável do jogador.
- **Executor (`ovelhas_exec_1..16` e `ovelhas_sec_1..4`)**: autenticado em sua própria conexão (`exec_conn_`), sem privilégio `CREATE` no banco `sonhos_sql`, sem escrita em `public` e sem associação a `pastor`. Cada bancada reserva um slot exclusivo por lock consultivo:
  - Nos perfis de leitura (`consulta` e CTF de leitura), a sessão roda com `default_transaction_read_only = on`, `BEGIN READ ONLY` e apenas `USAGE` + `SELECT`/`EXECUTE` no esquema principal; os objetos pertencem a `pastor`.
  - Nos perfis de estado (`manipulacao`, `modelagem`, `transacoes`, `desempenho` e CTF de defesa), o esquema pertence a `pastor` (impedindo `DROP SCHEMA` ou `GRANT USAGE ON SCHEMA` pelo aluno) e os objetos internos pertencem ao papel executor do slot, preservando `CREATE`, `ALTER`, `DROP TABLE`, triggers e políticas RLS dentro da bancada, com teto de objetos (`limiteObjetosBancada`).
  - Apenas o perfil `seguranca` utiliza `ovelhas_sec_1..4` (com associação `INHERIT FALSE` a `vigia` e `guard`), concedendo `USAGE` no esquema a `vigia`/`guard` somente durante a janela protegida por lock consultivo.
- **Validador de datasets (`ovelhas_val_1..16`) e checagem de estado (`checar_conn_`)**:
  - Os conjuntos `_eco` e `_sonho` permanecem sem privilégios para o executor em repouso. Ao validar uma consulta, o preparador concede leitura apenas ao conjunto corrente para `ovelhas_val_k` em uma conexão separada sem `TEMPORARY` e a revoga imediatamente ao fim da leitura.
  - Em `/checar`, a consulta de verificação roda em uma conexão limpa autenticada com o papel executor do slot (nunca como `pastor`), impedindo tanto a elevação de privilégio ao invocar views/funções/triggers criados pelo aluno quanto a interferência de objetos `pg_temp` da sessão interativa.
- **Ordem segura de `search_path`**: omitir `pg_catalog` da lista explícita (`SET search_path TO <esquema>, pg_temp`), garantindo que o PostgreSQL pesquise `pg_catalog` implicitamente em primeiro lugar, mantenha `current_schema() = <esquema>` e posicione `pg_temp` por último.
- **Coleta determinística de órfãos e encerramento de backends**: `prep_conn_` mantém um lock consultivo indexado pelo próprio `pg_backend_pid()`. Na abertura de novas bancadas, o preparador remove apenas esquemas `ov_<pid>_*` cujo lock consultivo do `pid` não está ativo. Em interrupções ou estouro de prazo onde `exec_conn_` não drena a tempo, `prep_conn_` solicita `pg_terminate_backend` no PID do executor (autorizado pela associação unidirecional `GRANT ovelhas_exec_k TO pastor WITH INHERIT FALSE`) e remove os esquemas da bancada.

## Alternativas consideradas

- **Apenas `SET ROLE` na mesma conexão**: descartado porque `RESET ROLE` ou `DISCARD ALL` restauram a identidade autenticada original.
- **Um banco de dados por bancada**: descartado pelo custo elevado de `CREATE DATABASE` a cada sala, etapa de encontro e teste automatizado.
- **`CREATEROLE` dinâmico para `pastor`**: desnecessário para execução local e exigiria privilégio administrativo que a verificação inicial recusa.

## Consequências

Duas bancadas simultâneas e os datasets `_eco`/`_sonho` passam a ter negação de acesso imposta pelo próprio PostgreSQL. Bancos existentes configurados manualmente via `OVE_DB` precisam reaplicar `db/guard.sql` (o Docker Compose e os launchers de Linux e Windows já executam esse script automaticamente). A [ADR 0016](0016-modelo-de-confianca-do-laboratorio-local.md) permanece válida quanto aos limites de uma aplicação offline sob controle administrativo do usuário da máquina, sendo complementada por esta separação interna de fronteiras.
