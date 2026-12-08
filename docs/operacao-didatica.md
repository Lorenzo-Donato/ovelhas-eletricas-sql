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

## Segunda entrega · lições e dicas

A segunda revisão cobriu os Ecos e Auroras listados abaixo. As soluções e os requisitos dessas missões continuam os mesmos.

| Missão | Técnica | Preparação adicionada |
| --- | --- | --- |
| A · Aurora | `CASE` | Demonstração com resultado, papéis de `WHEN`, `THEN`, `ELSE` e `END`, e diferença entre calcular e filtrar |
| B · Eco | Booleans e `BETWEEN` | Mostra o tratamento de `TRUE`, `FALSE` e `NULL` em `WHERE`, com o limite inclusivo |
| B · Aurora | Subconsulta derivada e empate | Explica o alias no `FROM` e por que desempatar dentro da seleção altera as vagas |
| C · Aurora | `BTRIM`, `NULLIF` e `COALESCE` | Acompanha espaços, vazio e ausência na ordem de avaliação |
| D · Eco e Aurora | Junção encadeada e self join | Separa a etapa do setor da etapa do prazo e enumera os quatro pares de dois IDs |
| E · Eco | Anti-join | Compara setor vazio com setor que só tem ovelhas adormecidas |
| F · Eco | `ROUND` | Mostra arredondamento de resultado decimal |
| R · Vigília | CTE recursiva | Executa uma sequência curta antes de seguir cabos e lidar com ciclos |
| Q8 | `DISTINCT ON` e `LEFT JOIN LATERAL` | Exemplos separados mostram a primeira linha de um grupo e a preservação de uma entrada sem correspondência |
| Q9 | `regexp_matches` e arrays | Exibe as capturas, a numeração das posições, a conversão e o efeito de um padrão que falha |
| Q11 | `GENERATE_SERIES` | Começa por números e estende a ideia para marcas horárias, inclusive vazios |

Os esqueletos passaram a conservar os nomes de funções e construções usados nessas trilhas, incluindo `NOW`, `DATE_TRUNC`, `GENERATE_SERIES`, `REGEXP_MATCHES` e `GROUPING SETS`.

No Normal, a quinta dica traz o modelo com uma explicação. O Eco A possui também um exemplo próprio na segunda dica e uma explicação de `FROM`, `SELECT` e `AS`. Use `/explicacao` (`/explanation` em inglês) para revisar uma sala vencida. O modelo segue as permissões da dificuldade. As indicações do Caderno passaram a listar todas as fichas encontradas para os termos mapeados, uma vez por ficha.

## Terceira entrega · encontros e revisão

As lições bilíngues dos chefes e dos lobos apresentam a técnica antes do objetivo no Normal. A primeira dica mostra os títulos das fichas relacionadas. O Caderno aceita busca por título, conceito, exemplo ou objetivo. A revisão de uma sala vencida compara o esqueleto do último envio ao modelo. O resultado dessa comparação descreve a estrutura do SQL e a validação do exercício continua a cargo da bancada.

## Trabalho em aberto

- Auditar as 54 missões da campanha, as 15 de QUERIES e os chefes, lobos, Coliseu e CTFs.
- Mapear conceitos introduzidos, praticados e pressupostos para cada caminho permitido. Conferir os pré-requisitos com partidas de perfis diferentes.
- Revisar a descoberta dos demais comandos, os níveis de dicas, os esqueletos, o Caderno, os diagnósticos, as demonstrações e as explicações depois da vitória.
