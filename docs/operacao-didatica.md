# Operação Didática · Nenhuma Ovelha Fica para Trás

Uma técnica obrigatória precisa aparecer em uma explicação ou demonstração antes de ser exigida. As fichas do Caderno ajudam a praticar e revisar. Uma missão da trilha obrigatória precisa ensinar o suficiente mesmo quando o jogador pula Eco, Aurora e o Caderno.

## Primeira entrega · descoberta de relações

| Missão | Conceitos | Gravidade e evidência | Correção |
| --- | --- | --- | --- |
| A · Eco · A próxima revisão | View, `SELECT`, `FROM`, soma no `SELECT`, `DATE`, `AS` e `NULL` | Crítico para a descoberta pelo comando. No PostgreSQL 17.12, `pg_tables` devolveu `ovelhas` e omitiu `agenda_revisoes`. A tentativa com `dia_revisao` em `ovelhas` retornou `42703` | A lição ensina como ler a view e mostra um cálculo independente. O objetivo nomeia a relação. `/dados agenda_revisoes` mostra suas colunas e uma amostra. O erro aponta para a relação visível quando a coluna tem uma única correspondência |
| D · Eco · prazos da patrulha | View e data com hora | A mesma consulta de catálogo omitia `prazos_patrulha` por ser uma view | A correção compartilhada passa a listar a view. A progressão pedagógica dessa missão ainda precisa de revisão |

`/relacoes` lista tabelas, views, views materializadas e tabelas particionadas da bancada. `/esquema nome` mostra colunas, tipos, nulabilidade, padrões, colunas geradas e chaves. `/dados nome` acrescenta uma amostra de até oito linhas. Os equivalentes em inglês são `/relations`, `/schema` e `/data`.

O catálogo de relações filtra pelo esquema principal e pela permissão de leitura do executor. As chaves estrangeiras exibidas apontam para relações consultáveis da mesma bancada. Durante uma transação aberta, a inspeção explícita acompanha a sessão do jogador. O autocompletar consulta o catálogo confirmado em outra sessão, sem iniciar uma consulta na transação em edição. As ajudas continuam sujeitas à dificuldade da jornada.

## Verificações

- Reproduzido o SQLSTATE `42703` e confirmada a diferença entre `pg_tables` e o catálogo de relações no PostgreSQL 17.12 descartável.
- Regressão de terminal do Eco A cobre o caminho desde o início da Vigília, o desbloqueio do Eco, a descoberta da view, a inspeção por nome, o erro orientado, a dica, o exemplo independente e a conclusão usando autocompletar de um alias da view.
- Regressão de banco cobre tipos, nulabilidade, padrões, colunas geradas, chaves e amostras. Ela também confere que uma relação presente somente no conjunto alternativo fica fora da inspeção.
- As seis suítes CTest passaram em Linux com PostgreSQL 17.12. A regressão de terminal também verificou os comandos em inglês e o bloqueio das ajudas de inspeção no modo Difícil.

## Trabalho em aberto

- Auditar as 54 missões da campanha, as 15 de QUERIES e os chefes, lobos, Coliseu e CTFs.
- Mapear conceitos introduzidos, praticados e pressupostos para cada caminho permitido. Conferir os pré-requisitos com partidas de perfis diferentes.
- Revisar a descoberta dos demais comandos, os níveis de dicas, os esqueletos, o Caderno, os diagnósticos, as demonstrações e as explicações depois da vitória.
