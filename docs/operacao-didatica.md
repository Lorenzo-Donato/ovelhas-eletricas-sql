# Operação Didática · Nenhuma Ovelha Fica para Trás

Uma técnica obrigatória precisa aparecer em uma explicação ou demonstração antes de ser exigida. As fichas do Caderno ajudam a praticar e revisar. Uma missão da trilha obrigatória precisa ensinar o suficiente mesmo quando o jogador pula Eco, Aurora e o Caderno.

## Primeira entrega · descoberta de relações

| Missão | Conceitos | Gravidade e evidência | Correção |
| --- | --- | --- | --- |
| A · Eco · A próxima revisão | View, `SELECT`, `FROM`, soma no `SELECT`, `DATE`, `AS` e `NULL` | Crítico para a descoberta pelo comando. No PostgreSQL 17.12, `pg_tables` devolveu `ovelhas` e omitiu `agenda_revisoes`. A tentativa com `dia_revisao` em `ovelhas` retornou `42703` | A lição ensina como ler a view e mostra um cálculo independente. O objetivo nomeia a relação. `/dados agenda_revisoes` mostra suas colunas e uma amostra. O erro aponta para a relação visível quando a coluna tem uma única correspondência |
| D · Eco · prazos da patrulha | View e data com hora | A mesma consulta de catálogo omitia `prazos_patrulha` por ser uma view | A correção compartilhada lista a view; a progressão pedagógica foi concluída na segunda entrega |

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

## Inventário pedagógico da campanha

O catálogo compilado apresentou objetivo, lição, dados e dica em português e inglês nas 54 missões da campanha, nas 15 de QUERIES, nas nove de CTF e nos encontros de chefes e lobos consultados. A inspeção incluiu as duas rotas do Farol. O Coliseu reutiliza as etapas dos chefes e acrescenta regras de dificuldade e vidas. As tabelas registram a técnica central de cada missão e os pontos que precisam de atenção ao validar a preparação do jogador.

| Sala | Vigília | Eco | Aurora | Pré-requisito ou risco |
| --- | --- | --- | --- | --- |
| A | `SELECT` e projeção | View e aritmética de datas | `CASE` | Ler a relação certa e separar filtro de expressão |
| B | Filtro, ordenação e limite | Booleano e `BETWEEN` | `WITH TIES` e tabela derivada | Ordenação interna define quem empata |
| C | `IS NULL` e `COALESCE` | Booleano calculado | `BTRIM`, `NULLIF` e valor substituto | Distinguir ausência, vazio e espaços |
| D | `JOIN` por chave | Junções encadeadas e prazo | Autojunção | Identificar o papel de cada alias |
| E | `LEFT JOIN` | Anti-join com filtro no `ON` | Ausência em intervalos de tempo | Conservar linhas do lado preservado |
| F | `GROUP BY`, `COUNT` e `HAVING` | Soma, média e arredondamento | Contagem de testemunhas distintas | Conferir a granularidade depois do join |
| G | DDL, chave primária e `CHECK` | Identidade e `DEFAULT` | Coluna gerada `STORED` | O exemplo de Aurora distingue geração, valor padrão e atualização |
| H | Chave estrangeira e `UNIQUE` | Unicidade composta e cascata | `NOT VALID` e `VALIDATE CONSTRAINT` | O exemplo de Aurora distingue registros novos e antigos |
| I | Inserir, alterar e remover | `UPDATE ... FROM` | `INSERT ... SELECT` e `NOT EXISTS` | Garantir que cada alvo receba o valor da origem correta |
| J | Inserção com conflito | `EXCLUDED` e soma | Atualização condicional | Distinguir a linha existente da proposta |
| K | `GRANT` e `REVOKE` | Privilégio por coluna | View com privilégio mínimo | Um privilégio no nível da tabela pode sobrepor o efeito esperado |
| L | `BEGIN`, `COMMIT` e `ROLLBACK` | Rollback de várias alterações | Isolamento `SERIALIZABLE` | Executar `SET TRANSACTION` antes da primeira operação de dados |
| M | `SAVEPOINT` e `ROLLBACK TO` | Vários pontos de retorno | `RELEASE SAVEPOINT` | Liberar um ponto e confirmar a transação são operações diferentes |
| N | CTE `WITH` | Agregação em etapas | Camadas de evidência | Uma linha por grupo em cada etapa evita multiplicar o resultado final |
| O | `ROW_NUMBER`, janela e partição | `DENSE_RANK` | Data com fuso e desempate | Distinguir a ordem da janela da ordem exibida |
| P | Índice composto e `EXPLAIN` | Ordenação em direções mistas | Índice de cobertura | Distinguir a estrutura criada do plano escolhido |
| Q | Índices parciais e de expressão | `upper` no índice parcial | Índice composto com expressão | Conferir se a consulta pode usar o predicado e a ordem das chaves |
| R | CTE recursiva e ciclos | Menor caminho e array de visitados | `CYCLE` e contagem de caminhos | Ao guardar distância, `UNION` sozinho já não elimina ciclos |

## Inventário de QUERIES

| Missão | Técnica central | Pré-requisito ou risco |
| --- | --- | --- |
| Q1 | Visibilidade e `LEFT JOIN` | Manter recados sem verificador e aplicar a regra de visibilidade antes de exibir |
| Q2 | `UNION ALL` e cursor com comparação de tuplas | O exemplo compara todas as chaves na ordem da página, incluindo empates |
| Q3 | Pré-agregação e `FILTER` | O exemplo mostra agregados que recebem conjuntos diferentes da mesma tabela |
| Q4 | `EXISTS` correlacionado | Contar temas elegíveis por candidata uma vez |
| Q5 | Caminhos em grafo e anti-join | Normalizar a direção e deduplicar intermediários |
| Q6 | Revisão mais recente por cartão | Desempatar antes de filtrar vencimento e reter cartões sem revisão |
| Q7 | Cota diária e `COUNT(DISTINCT)` | Agrupar por coleção e incluir zero uso |
| Q8 | `DISTINCT ON` e `LEFT JOIN LATERAL` | Os exemplos da lição separam contagem, seleção por grupo e consulta correlata |
| Q9 | Regex, `LATERAL` e arrays | A lição demonstra capturas numeradas e o caso sem correspondência |
| Q10 | `numeric`, `ROUND` e `NULLIF` | Converter antes de dividir e conservar linhas com denominador zero |
| Q11 | `DATE_TRUNC` e `GENERATE_SERIES` | Gerar horários primeiro e usar intervalo fechado no início e aberto no fim |
| Q12 | `INTERSECT` e `EXCEPT` | Os operadores comparam linhas completas e combinam resultados compatíveis |
| Q13 | `GROUPING SETS` e `GROUPING` | O exemplo distingue `NULL` original do marcador de total |
| Q14 | `LAG` e média móvel por `ROWS` | O exemplo separa a ordem da janela e o tamanho do quadro de linhas |
| Q15 | Normalização textual e duplicados | Voltar às linhas originais com a chave normalizada e o canal |

## Verificação pelo terminal

A suíte [terminal_rotas](../tests/terminal_rotas.py) cruza português e inglês, as três dificuldades e as duas escolhas de abrigo em doze Vigílias. A rota da crista passa pelo Eco e pela Aurora de A antes de seguir a campanha. A rota do túnel segue só a Vigília. O teste confirma os seis chefes, os seis lobos, a escolha no epílogo e a reabertura do save.

Nas seis combinações de idioma e dificuldade pela crista, o percurso conclui os 54 sinais, as duas trilhas de QUERIES e a Hidra. O Coliseu percorre os seis chefes nos graus I a III nos dois idiomas. Uma derrota por perda das três vidas verifica que a nova luta começa pela primeira etapa. O CTF tem verificação de navegação no quadro e de conclusão das três missões defensivas nos dois idiomas.

O SQL de A, dos seus graus extras e da escolha do túnel é enviado pelo próprio roteiro. Nos demais objetivos, o comando de QA executa o modelo pela mesma bancada PostgreSQL e passa pelo mesmo validador usados no jogo. Esse percurso confirma que os objetivos são jogáveis e que as ajudas aparecem conforme a dificuldade. Para medir se cada lição prepara um jogador novo para escrever a consulta por conta própria, ainda são necessárias partidas de observação.

A bancada exibe os avisos do SQL do jogador e mantém silenciosas as sessões internas de preparação e validação. As lições de K Eco, M Aurora e R Eco e Aurora passaram a explicar, respectivamente, privilégios efetivos, a diferença entre soltar uma marca e confirmar, arrays de visitados e descarte de ciclos.

As sete suítes CTest passaram em Linux com PostgreSQL 17.12 descartável. A suíte de rotas levou 64 segundos nessa execução.

## Quarta entrega · aderência de enunciados e memórias pós-chefe

A revisão dos enunciados da Vigília e dos graus extras removeu técnicas que não podiam ser aplicadas na própria sala e confirmou que cada técnica retirada permanece ensinada na primeira sala, chefe, lobo ou ficha em que ela efetivamente resolve o objetivo:

- **B · Vigília**: removidos `LIKE` e `ILIKE` (mantidos na ficha 15 do Caderno e em C4 do CTF).
- **C · Vigília**: removido `NULLIF` (ensinado em C · Aurora, onde existem strings vazias e espaços).
- **D · Vigília**: removido `SELECT DISTINCT s.nome` (ensinado na ficha 14 e no primeiro objetivo do chefe da Estação).
- **E · Vigília**: removidos `IS NULL` anti-join, `NOT EXISTS`, `IN (SELECT ...)` e `NOT IN` (ensinados em E · Eco, chefe da Estação e no primeiro lobo).
- **F · Vigília**: removida a subconsulta escalar com `AVG` (ensinada na ficha 16 e no quinto lobo; `COUNT(DISTINCT o.id)` permanece por resolver o mesmo objetivo).
- **G · Vigília e Eco**: foco restrito a `CREATE TABLE`, restrições e `GENERATED ALWAYS AS IDENTITY` sem digressões sobre `ALTER TABLE`, `DROP TABLE`, `serial`, `LONG` ou `SERIALIZABLE`.
- **I · Vigília**: removidos `INSERT INTO ... SELECT` e `UPDATE ... FROM` por haver apenas uma tabela na sala (ensinados em I · Eco, I · Aurora, chefe da Oficina e lobos 4 e 6).
- **K · Eco**: foco restrito a `GRANT SELECT (coluna)` e `REVOKE`.

As seis memórias de distrito (`memorias` / `memories`) agora despertam e são exibidas somente após a derrota do chefe do respectivo distrito. Cada um dos seis chefes recebeu uma introdução narrativa própria ligando a terceira sala do distrito ao confronto, e os textos `Entre distritos` passaram a abrir caminho para o próximo distrito sem repetir o que a Memória acabou de narrar.

As 25 fichas do Caderno SQL (`guia` / `guide`) foram reescritas nos dois idiomas com CTEs e tabelas nomeadas de forma explícita (substituindo apelidos opacos de uma letra), explicações passo a passo de cada cláusula e distinção clara entre os curingas `%` e `_` de `LIKE`/`ILIKE` e o quantificador opcional `?` em expressões regulares (`regexp_match` / `regexp_matches`).

## Verificação em aberto

- Observar jogadores novos usando apenas as informações disponíveis no jogo e registrar em quais objetivos eles precisam recorrer ao modelo.
