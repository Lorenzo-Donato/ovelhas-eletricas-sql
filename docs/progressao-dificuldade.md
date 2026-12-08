# Progressão de dificuldade e coerência temática

> Registro histórico da revisão da curva pedagógica até a Operação Aurora 2.4. O acompanhamento atual da versão 3.0 e das entregas didáticas posteriores está em [operacao-didatica.md](operacao-didatica.md) e [roadmap-3.0.md](roadmap-3.0.md).

As seções 1–8 registram a revisão iniciada na `main` em `175f421`. A seção 9 acompanha as mudanças da Operação Aurora 2.4 sobre `49303f7`.

## 1. A curva da Vigília

| Distrito | Sala 1 | Sala 2 | Sala 3 | Chefe (objetivos) | Tema |
|---|---|---|---|---|---|
| Pasto | `SELECT` | `WHERE` / `ORDER BY` / `LIMIT` | `NULL` / `COALESCE` | 2 | rebanho que acorda |
| Estação | `INNER JOIN` | `LEFT JOIN` | `GROUP BY` / `HAVING` | 3 | placas, linhas, embarque |
| Oficina | `CREATE TABLE` | `ALTER` / FK / `UNIQUE` | `INSERT` / `UPDATE` / `DELETE` | 3 | construir e consertar |
| Arquivo | `ON CONFLICT` | `GRANT` / `REVOKE` | transações | 3 | registro, permissão, guarda |
| Subsolo | `SAVEPOINT` | CTE | `ROW_NUMBER` | 4 | tempo, camadas, memória |
| Farol | índice composto / `EXPLAIN` | índice parcial / de expressão | `WITH RECURSIVE` | 5 | luz, alcance, rede |

**Veredito: a espinha dorsal é coerente.** A ordem segue o caminho que um curso de SQL bem montado seguiria: ler, combinar e agregar (DQL); depois definir e alterar (DDL/DML); depois controlar acesso e atomicidade (DCL/TCL); por fim, consultas analíticas e desempenho. Cada distrito apoia-se no anterior: a Estação já supõe `WHERE`, a Oficina supõe `JOIN` para conferir FKs, o Arquivo supõe DML para fazer sentido de `ON CONFLICT` e transação.

Os chefes escalam de forma limpa (2 → 3 → 3 → 3 → 4 → 5 objetivos) e cobram combinação, não técnica nova, que é o papel certo de um chefe.

Os temas casam com a técnica na maior parte dos casos: a Estação, com placas e linhas, é a metáfora natural de `JOIN`; a Oficina, de DDL; o Arquivo, de permissões e registro; o Farol, de alcance e índice. A exceção é o Subsolo (seção 4).

## 2. Eco e Aurora: onde a escada falha

Cada sala tem a missão da Vigília, um Eco e uma Aurora. A promessa implícita é **Vigília < Eco < Aurora**, com o Eco revisitando a ideia de outro ângulo e a Aurora combinando-a com algo já visto. Pontos que quebram essa promessa:

| # | Sala | Problema | Gravidade |
|---|---|---|---|
| E1 | Estação E (Eco) | Repete a técnica da Vigília (`LEFT JOIN` + `COALESCE`); só troca o lado da tabela. Ensina pouco além da própria sala. | média |
| E2 | Estação F | O Eco usa `FILTER (WHERE …)`, sintaxe mais rara que a da Aurora (`SUM`/`AVG`/`HAVING`). A escada fica invertida. | média |
| E3 | Pasto C (Eco) | ~~`COALESCE` / `IS NULL` quase igual à Vigília.~~ Agora soma dias a uma `DATE` e encontra a ausência com `IS NULL`. | resolvida |

Sugestões:

- **E1:** trocar o Eco por *anti-join* com `NOT EXISTS`, ou por `LEFT JOIN` com condição em `ON` vs. em `WHERE` (a diferença que mais engana iniciantes). O segundo Eco da sala já toca nisso; o primeiro poderia sumir ou virar `FULL JOIN`.
- **E2:** trocar a ordem: `SUM`/`AVG`/`HAVING` no Eco, `FILTER` (ou `CASE` dentro de agregação) na Aurora.
- **E3:** usar o Eco para `NULLIF` ou para a armadilha `= NULL` vs. `IS NULL`, que é conceito novo e curto.

## 3. Técnicas cobradas sem lição

Algumas técnicas aparecem pela primeira vez **dentro de um chefe ou de uma Aurora**, sem sala que as apresente. Só o Caderno (fichas 14 e 16–18) as explica, e o jogador não é levado até lá.

| Técnica | Primeira aparição | Lição na campanha? |
|---|---|---|
| `DISTINCT` | chefe da Estação | não |
| `EXISTS` / `NOT EXISTS` | Aurora da Oficina I e chefes | não |
| `IN (SELECT …)` | chefes | não |
| `CASE` | Eco do Pasto e chefes | só no Eco |
| `FILTER` | Eco da Estação F | só no Eco |
| `UNION` | dentro de `WITH RECURSIVE` (Farol) | não isolado |
| `LATERAL` | QUERIES Q8 | não |
| `LIKE` / `ILIKE` | — | **ausente** |

Sugestões, da mais barata à mais cara:

1. **Dica que aponta a ficha:** quando um chefe exige técnica fora da campanha, o texto da dica cita a ficha do Caderno (por exemplo, "veja a ficha 16, subconsultas"). Custo baixo, resolve a surpresa.
2. **`DISTINCT` e `LIKE` no Pasto:** cabem como Ecos das salas A e B. São técnicas de primeira semana e não deviam esperar o chefe.
3. **`EXISTS` / `IN (SELECT …)` na Estação:** um Eco de semijunção na sala D ou E prepara a Oficina e os chefes.
4. **`UNION` isolado** num Eco do Subsolo, antes de `WITH RECURSIVE`, para que a recursão não ensine duas coisas de uma vez.

## 4. Coerência temática

**Subsolo.** O tema é tempo e memória. `SAVEPOINT` (voltar a um ponto) e `ROW_NUMBER` (ordem, posição na fila) casam bem. CTE casa menos: é organização de consulta, não tempo. Há também uma mistura de categorias: um `SAVEPOINT` (TCL) ao lado de duas técnicas analíticas. Duas saídas possíveis:

- reescrever a narrativa da sala de CTE como "camadas de memória", com cada `WITH` sendo um andar escavado do subsolo (só texto, nenhuma mudança de mecânica); ou
- mover `SAVEPOINT` para o Arquivo, ao lado de transações, e trazer `LAG` / `LEAD` para o Subsolo, que é tempo de verdade.

A primeira é barata e já melhora; a segunda deixa os distritos mais limpos, mas mexe em saves e no Caderno.

**Rótulos de tema dos extras.** Este é o ponto mais concreto. Dos extras (Ecos e Auroras) em português, **34 exibem o tema da sala da Vigília**, porque só a Oficina G usa `comTema` para definir o seu. Em inglês, só parte dos extras preenche `TextoIngles.tema` (nenhum no Pasto). Resultado: o jogador vê "LEFT JOIN / COALESCE" no cabeçalho de um exercício que pede `FILTER`. Proposta: cada extra declara seu próprio tema nas duas línguas, numa única fonte (o próprio `consultaExtra` recebendo o tema como campo obrigatório), e um teste falha se algum extra herdar o tema da Vigília sem declarar.

## 5. QUERIES

A sequência Q1–Q8 sobe bem até o clímax (Q8, com `LATERAL`). O **Bolso (Q9–Q15)** vem depois e é mais fácil, então a curva cai depois do ponto mais alto. Sugestões:

- apresentar o Bolso como "aquecimento" opcional, disponível desde o início do modo QUERIES; ou
- reordenar para que Q8 seja a última, com o Bolso intercalado entre Q3 e Q7.

## 6. Lobos e CTF

Os lobos aparecem depois de 8, 10, 12, 14, 16 e 18 salas da Vigília. Cada um cobra só o que as salas anteriores já ensinaram, combinado de outro jeito, como um chefe pequeno:

| Lobo | Depois de | Descobrir (consulta) | Prender (alteração) |
|---|---|---|---|
| Sem cadastro | Oficina H | `NOT EXISTS` ou `LEFT JOIN … IS NULL` (Estação E) | `UPDATE … WHERE id IN (SELECT …)` |
| Crachá roubado | Arquivo J | `GROUP BY … HAVING` (F), `ORDER BY … LIMIT` (B) | `DELETE` e `ADD UNIQUE` (G–I) |
| Invisível | Arquivo L | a armadilha do `NULL` (C) com `IS DISTINCT FROM` | `UPDATE` e `SET NOT NULL` (H) |
| Da madrugada | Subsolo N | filtro por hora e `HAVING` | `INSERT … SELECT` (I) |
| Faminto | Farol P | CTE (N) com média | `UPDATE` de duas colunas |
| Falsificador | Farol R | `ROW_NUMBER` (O) na auditoria | `UPDATE … FROM` |

O tema é o mesmo do fim da campanha: o rebanho que acordou agora precisa se defender. O CTF continua essa história depois da Vigília, com o lobo do lado de fora tentando entrar de novo.

Pontos de atenção: `IS DISTINCT FROM` e `UPDATE … FROM` não têm sala própria. As dicas dos dois lobos explicam a técnica: a do Invisível oferece a alternativa já ensinada (`OR species IS NULL`), e a do Falsificador compara o `FROM` do `UPDATE` a um `JOIN`.

## 7. Revisão sobre a `main` em `adf8dbb`

A `main` ganhou as investigações do blecaute (Auroras de E, F, N e O) e exercícios de tempo nos Ecos de A e D. A revisão conferiu se cada exercício usa só o que já foi ensinado e se cada chefe cobra as três salas do distrito.

**Ordem do conhecimento.** O Eco da sala A filtrava por `DATE` com `WHERE`, que só é ensinado na sala B. Ele passou a calcular a data no `SELECT` (`dia_revisao + 7`), sem filtro. As investigações estavam fora da sala da técnica: a de E só usava `INNER JOIN` numa sala de `LEFT JOIN`, a de N usava `LEFT JOIN` numa sala de CTE e a de O usava `DISTINCT ON` numa sala de funções de janela. Agora:

| Aurora | Caso | Técnica exigida |
|---|---|---|
| Estação E | Passagem sem autorização | `LEFT JOIN` com a vigência no `ON` e `IS NULL` |
| Estação F | Vozes independentes | `COUNT(DISTINCT …)` e `HAVING` |
| Subsolo N | Quem estava no setor | CTE com as entradas válidas |
| Subsolo O | O último relato | `ROW_NUMBER() OVER (PARTITION BY …)` com `AT TIME ZONE` |

As quatro Auroras antigas dessas salas ficavam escondidas atrás das investigações. Duas foram aproveitadas como Eco, o que resolve E1 e E2: o Eco de E passou a ser o `LEFT JOIN` com condição no `ON`, e o de F o `SUM`/`AVG`/`HAVING`. As de N e O saíram do código.

**Chefes cumulativos.** Cada chefe agora cobra as três salas do seu distrito, além do que veio antes:

| Chefe | Objetivos e salas cobradas |
|---|---|
| Pasto | `IS NULL` com `DATE` (C), `LIKE` / `BETWEEN` (B), `DISTINCT` (A) |
| Estação | `JOIN` com `DISTINCT` (D), anti-join com `LEFT JOIN` (E), `GROUP BY … HAVING` (F) |
| Oficina | `CREATE TABLE` com chave e `CHECK` (G), chave estrangeira com `ALTER TABLE` (H), `INSERT … SELECT` e `UPDATE … FROM` (I) |
| Arquivo | `GRANT`/`REVOKE` (K), ensaio com `ROLLBACK` (L), envio com `COMMIT` e diário com `ON CONFLICT` (J) |
| Subsolo | `ROW_NUMBER` (O), CTE (N), `SAVEPOINT` (M) |
| Farol | índice parcial (Q) no abrigo, `LEFT JOIN` e `CASE` em `HAVING`, `WITH RECURSIVE` (R) |

Antes, a Oficina não pedia DDL, o Arquivo não pedia `ON CONFLICT` e o Farol não pedia índice. O número de objetivos de cada chefe não mudou, então saves no meio de um confronto continuam válidos.

**Leitura.** Ao concluir a sala que solta um lobo diante do chefe, o jogo mostrava dois avisos seguidos com a mesma instrução; ficou só o da infiltração. Depois da caçada, o cursor volta à sala do chefe e o texto diz para digitar `e`, em vez de mandar usar `proxima`.

## 8. Prioridades

1. ~~Temas próprios para cada extra (PT e EN), com teste.~~ Feito: `src/campanha/temas.cpp` guarda o tema de cada Eco e Aurora nas duas línguas, e `temasProprios` em `tests/jornada.cpp` falha se algum repetir o tema da Vigília.
2. ~~Dicas de chefe que apontam a ficha do Caderno.~~ Feito: as dicas da Estação, do Arquivo e do Farol, e a do primeiro lobo, citam a ficha pelo título (DISTINCT, Subconsulta escalar, UNION, EXISTS e NOT EXISTS).
3. ~~Inverter Eco e Aurora da Estação F (E2).~~ Feito na seção 7.
4. ~~`DISTINCT` e `LIKE` como Ecos do Pasto.~~ Feito: o Eco A pede `SELECT DISTINCT setor_id` e o Eco B filtra bilhetes com `LIKE 'T1-%'` e `BETWEEN`. O `/dados` passou a listar views.
5. ~~Reescrever o Eco da Estação E (E1) e o Eco do Pasto C (E3).~~ E1 na seção 7. E3: o Eco C soma dias a uma `DATE`, mostra que a conta com `NULL` fica `NULL` e explica por que `= NULL` nunca é verdadeiro.
6. ~~Narrativa do CTE no Subsolo.~~ A investigação de N trata cada CTE como uma camada de evidência.
7. ~~Reposicionar o Bolso de QUERIES.~~ Feito: Q9–Q15 abrem junto com o Arquivo, em qualquer ordem, como aquecimento livre. Q8 continua sendo o clímax da fita.

## 9. Operação Aurora 2.4

A matriz distingue a primeira introdução no percurso de um requisito de solução. A coluna de exercício indica onde a técnica é pedida explicitamente ou onde começa a prática opcional quando a campanha aceita caminhos alternativos. As fichas podem ser abertas desde o menu no Normal.

| Técnica | Primeira apresentação | Primeiro exercício | Primeiro chefe | Prática posterior | Caderno |
|---|---|---|---|---|---|
| `DISTINCT` | Pasto, Eco A (setores sem repetição) | Pasto Eco A. Ficha 14. A Estação exige uma linha por setor | Pastor, rotas autorizadas | E/F Aurora, Q15 | 14 |
| `LIKE` / `ILIKE` | B, prefixos de nomes | Pasto Eco B, bilhetes `LIKE 'T1-%'`. Ficha 15 | — | Q9 trabalha padrões com regex | 15 |
| `IN` / `NOT IN` | E, presença em uma lista e `NULL` | Primeiro lobo, quarentena, na solução de referência | — | Oficina I Aurora, conjuntos da Ficha 17 | 17 |
| Subconsultas | B Aurora usa uma tabela derivada. F introduz a escalar | B Aurora, limite antes do desempate. Ficha 16, escalar | Farol, alternativas para encontrar fraquezas | Q8, subconsulta lateral | 16 |
| `EXISTS` / `NOT EXISTS` | E, existência e anti-join | Oficina I Aurora pede `NOT EXISTS` | Pastor, alternativa no objetivo de setores expostos | Primeiro lobo e Q5 | 17 |
| `CASE` | A Aurora, rótulo de prioridade | A Aurora, opcional | Farol, contagem condicional, com alternativas | Agregações condicionais | — |
| `FILTER` | Q3, contagens separadas | Q3 | Farol, alternativa ao `CASE` | Métricas por condição | 1 e 2 dão a base de agregação |
| `UNION` / `UNION ALL` | Fichas 10–11. R usa `UNION` contra revisitas | R pede recursão. Q2 pede `UNION ALL` | Farol, eco da viseira | R Eco/Aurora e QUERIES Q5 | 7, 10–11 |
| `CROSS JOIN` | Farol, porta de transmissão | Farol, referência para combinar dois conjuntos; outras formas são aceitas | Farol | Q1–Q2 e Q9 | — |
| `LATERAL` | Q8, uma busca por coleção | Q8 pede `LEFT JOIN LATERAL`. Q9 apresenta uma aplicação independente | — | Q9, grupos de uma expressão regular | — |
| `INSERT … SELECT` | I, copiar linhas de uma consulta | Tesoura, cadastro das baias com um filtro | Tesoura | I Aurora, inventário | — |
| `UPDATE … FROM` | I, atualizar pela chave da origem | I Eco. A Tesoura pede aplicar os bilhetes | Tesoura | Falsificador | — |
| `IS DISTINCT FROM` | Lobo Invisível, comparação que trata `NULL` | Lobo Invisível, aceita alternativa explícita com `IS NULL` | — | — | 2 dá a base sobre `NULL` |
| `NULLIF` | C, vazio convertido em `NULL` | C Aurora, opcional | — | Q10, divisor zero | 5 |
| `EXCLUDED` | J, a linha proposta pelo `INSERT` | J trabalha `ON CONFLICT DO UPDATE` | Arquivo, diário | J Eco/Aurora | — |
| `AT TIME ZONE` | Ficha 19. O Aurora ensina a comparar instantes no contexto do dossiê | O Aurora, relato elegível | — | Ficha 19, data e fuso locais | 19 |

Em **Setores expostos**, o objetivo devolve `sector_id` e `head_id` dos setores sem rota. Se a consulta começa em `open_routes`, os setores que ficaram de fora já foram excluídos da entrada. Começar em `sectors` conserva o conjunto de candidatos. Testar a chave da rota com `IS NULL` identifica as linhas sem par. No resultado, o `head_id` vem do setor preservado. A definição de `LEFT JOIN` e a diferença entre `ON` e `WHERE` estão na [documentação do PostgreSQL](https://www.postgresql.org/docs/17/queries-table-expressions.html).

Em **Dois testes para um sino** e **Marca na escada**, o painel apresenta os valores reais, separando alterações pendentes de estado confirmado. Nenhuma leitura automática ocupa o intervalo entre `BEGIN` e `SET TRANSACTION`. Para ver por que a ordem importa, consulte [SET TRANSACTION no PostgreSQL](https://www.postgresql.org/docs/17/sql-set-transaction.html).

Os exercícios próprios de `DISTINCT` e de padrões no Pasto e o novo Eco de C já entraram (seção 8). As próximas revisões pedagógicas incluem prática obrigatória de semijunção na Estação, explicações adicionais em outros chefes, e a auditoria manual de dificuldade e narrativa das 54 missões.

## 10. Da patrulha à recursão

A sala N apresenta `WITH` como uma forma de nomear o resultado intermediário que o próximo `SELECT` vai ler. O jogador pode inspecionar a lista da patrulha antes de somar por setor. A ficha 20 abre desde a estação e exercita outro uso da mesma ideia. Primeiro contar leituras por estação em uma CTE e depois ligar o total à lista completa com `LEFT JOIN`, mantendo as estações sem leitura. O Q8 aplica a pré-agregação a vários relacionamentos independentes.

Na sala R, `WITH RECURSIVE` introduz a âncora e o passo que lê a etapa atual. A expressão recursiva tem uma função diferente da divisão de uma consulta em etapas nomeadas. Os dois usos estão na [documentação do PostgreSQL](https://www.postgresql.org/docs/17/queries-with.html).
