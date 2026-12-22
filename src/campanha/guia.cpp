#include "campanha/guia.hpp"
#include "i18n/idioma.hpp"

#include <array>

Missao FichaSql::prepararMissao(bool exercicio) const {
    Missao missao;
    missao.exemplo = exemplo;
    missao.consulta = true;
    if (pratica) {
        missao.seed = std::string(pratica->dados.esquema) + std::string(pratica->dados.original);
        missao.seedAlternativo = std::string(pratica->dados.esquema) + std::string(pratica->dados.alternativo);
        if (exercicio) {
            missao.exemplo = pratica->solucao;
            missao.termos = {pratica->tecnica, "ORDER BY"};
            missao.ordemImporta = true;
        }
    }
    return missao;
}

std::span<const FichaSql> fichasSql() {
    // Exemplos autônomos montados com CTEs nomeadas para deixar claro o papel de cada tabela e coluna.
    static constexpr std::array<std::string_view, 9> exemplosPt{{
        R"SQL(WITH ovelhas(nome, setor, acordada) AS (
    VALUES ('Oito', 'Norte', true),
           ('Pixel', 'Norte', true),
           ('Nuvem', 'Sul', false),
           ('Duna', 'Sul', true)
)
SELECT setor, COUNT(*) AS awake_count
FROM ovelhas
WHERE acordada
GROUP BY setor
HAVING COUNT(*) >= 2;)SQL",
        R"SQL(WITH leituras(sensor, carga) AS (
    VALUES ('S1', NULL::integer),
           ('S2', 7),
           ('S3', NULL)
)
SELECT COUNT(*) AS linhas_totais,
       COUNT(carga) AS cargas_lidas,
       SUM(carga) AS soma_bruta,
       COALESCE(SUM(carga), 0) AS soma_segura
FROM leituras;)SQL",
        R"SQL(WITH sensores(sensor_id, nome) AS (
    VALUES (1, 'Portão Norte'),
           (2, 'Portão Sul')
), leituras(sensor_id, carga, aceita) AS (
    VALUES (1, 42, true),
           (2, 3, false)
)
SELECT sensores.sensor_id, sensores.nome, leituras.carga
FROM sensores
LEFT JOIN leituras
       ON leituras.sensor_id = sensores.sensor_id
      AND leituras.aceita
ORDER BY sensores.sensor_id;)SQL",
        R"SQL(WITH etiquetas(texto_bruto) AS (
    VALUES (' tx-007 '), ('rx012'), ('invalido')
), limpas AS (
    SELECT texto_bruto, UPPER(BTRIM(texto_bruto)) AS texto_limpo
    FROM etiquetas
), capturadas AS (
    SELECT texto_limpo,
           regexp_match(texto_limpo, '^([A-Z]+)-?([0-9]+)$') AS partes
    FROM limpas
)
SELECT texto_limpo, partes[1] AS prefixo, partes[2]::integer AS numero
FROM capturadas;)SQL",
        R"SQL(WITH circuitos(nome, pulsos, tentativas) AS (
    VALUES ('Sino', 7, 2),
           ('Portão', 5, 0)
)
SELECT nome,
       pulsos / NULLIF(tentativas, 0) AS divisao_inteira,
       ROUND(pulsos::numeric / NULLIF(tentativas, 0), 2) AS taxa_precisa
FROM circuitos;)SQL",
        R"SQL(WITH eventos(rotulo, instante) AS (
    VALUES ('E1', TIMESTAMP '2142-05-18 05:59:59'),
           ('E2', TIMESTAMP '2142-05-18 06:00:00')
)
SELECT rotulo, instante, DATE_TRUNC('hour', instante) AS inicio_da_hora
FROM eventos
WHERE instante >= TIMESTAMP '2142-05-18 05:00:00'
  AND instante <  TIMESTAMP '2142-05-18 06:00:00';)SQL",
        R"SQL(WITH radio_norte(codigo) AS (VALUES ('RX'), ('RX'), ('TX')),
     radio_sul(codigo)   AS (VALUES ('RX'), ('TX'), ('ZZ')),
     encerrados(codigo)  AS (VALUES ('TX'))
(SELECT codigo FROM radio_norte
 INTERSECT
 SELECT codigo FROM radio_sul)
EXCEPT
SELECT codigo FROM encerrados
ORDER BY codigo;)SQL",
        R"SQL(WITH envios(origem, carga) AS (
    VALUES ('RX', 4), ('RX', 6), (NULL::text, 9)
)
SELECT CASE WHEN GROUPING(origem) = 1 THEN '(TOTAL GERAL)'
            ELSE COALESCE(origem, '(sem origem)') END AS faixa,
       SUM(carga) AS total,
       GROUPING(origem) AS eh_subtotal
FROM envios
GROUP BY GROUPING SETS ((origem), ())
ORDER BY GROUPING(origem), origem NULLS LAST;)SQL",
        R"SQL(WITH historico(leitura_id, carga) AS (
    VALUES (1, 10), (2, 16), (3, 8)
)
SELECT leitura_id,
       carga,
       LAG(carga) OVER (ORDER BY leitura_id) AS carga_anterior,
       carga - LAG(carga) OVER (ORDER BY leitura_id) AS variacao,
       ROUND(AVG(carga) OVER (
           ORDER BY leitura_id
           ROWS BETWEEN 1 PRECEDING AND CURRENT ROW
       ), 1) AS media_recente
FROM historico
ORDER BY leitura_id;)SQL"
    }};

    static constexpr std::array<std::string_view, 9> exemplosEn{{
        R"SQL(WITH sheep(name, sector, awake) AS (
    VALUES ('Oito', 'North', true),
           ('Pixel', 'North', true),
           ('Nuvem', 'South', false),
           ('Duna', 'South', true)
)
SELECT sector, COUNT(*) AS awake_count
FROM sheep
WHERE awake
GROUP BY sector
HAVING COUNT(*) >= 2;)SQL",
        R"SQL(WITH readings(sensor, charge) AS (
    VALUES ('S1', NULL::integer),
           ('S2', 7),
           ('S3', NULL)
)
SELECT COUNT(*) AS rows_seen,
       COUNT(charge) AS non_null_charges,
       SUM(charge) AS raw_sum,
       COALESCE(SUM(charge), 0) AS safe_sum
FROM readings;)SQL",
        R"SQL(WITH sensors(sensor_id, name) AS (
    VALUES (1, 'North Gate'),
           (2, 'South Gate')
), readings(sensor_id, charge, accepted) AS (
    VALUES (1, 42, true),
           (2, 3, false)
)
SELECT sensors.sensor_id, sensors.name, readings.charge
FROM sensors
LEFT JOIN readings
       ON readings.sensor_id = sensors.sensor_id
      AND readings.accepted
ORDER BY sensors.sensor_id;)SQL",
        R"SQL(WITH tags(raw_text) AS (
    VALUES (' tx-007 '), ('rx012'), ('invalid')
), cleaned AS (
    SELECT raw_text, UPPER(BTRIM(raw_text)) AS clean_text
    FROM tags
), matched AS (
    SELECT clean_text,
           regexp_match(clean_text, '^([A-Z]+)-?([0-9]+)$') AS parts
    FROM cleaned
)
SELECT clean_text, parts[1] AS prefix, parts[2]::integer AS number
FROM matched;)SQL",
        R"SQL(WITH circuits(name, pulses, attempts) AS (
    VALUES ('Bell', 7, 2),
           ('Gate', 5, 0)
)
SELECT name,
       pulses / NULLIF(attempts, 0) AS integer_rate,
       ROUND(pulses::numeric / NULLIF(attempts, 0), 2) AS precise_rate
FROM circuits;)SQL",
        R"SQL(WITH events(label, recorded_at) AS (
    VALUES ('E1', TIMESTAMP '2142-05-18 05:59:59'),
           ('E2', TIMESTAMP '2142-05-18 06:00:00')
)
SELECT label, recorded_at, DATE_TRUNC('hour', recorded_at) AS hour_bucket
FROM events
WHERE recorded_at >= TIMESTAMP '2142-05-18 05:00:00'
  AND recorded_at <  TIMESTAMP '2142-05-18 06:00:00';)SQL",
        R"SQL(WITH north_radio(code) AS (VALUES ('RX'), ('RX'), ('TX')),
     south_radio(code) AS (VALUES ('RX'), ('TX'), ('ZZ')),
     closed_codes(code) AS (VALUES ('TX'))
(SELECT code FROM north_radio
 INTERSECT
 SELECT code FROM south_radio)
EXCEPT
SELECT code FROM closed_codes
ORDER BY code;)SQL",
        R"SQL(WITH dispatches(origin, charge) AS (
    VALUES ('RX', 4), ('RX', 6), (NULL::text, 9)
)
SELECT CASE WHEN GROUPING(origin) = 1 THEN '(GRAND TOTAL)'
            ELSE COALESCE(origin, '(no origin)') END AS bucket,
       SUM(charge) AS total,
       GROUPING(origin) AS is_subtotal
FROM dispatches
GROUP BY GROUPING SETS ((origin), ())
ORDER BY GROUPING(origin), origin NULLS LAST;)SQL",
        R"SQL(WITH history(reading_id, charge) AS (
    VALUES (1, 10), (2, 16), (3, 8)
)
SELECT reading_id,
       charge,
       LAG(charge) OVER (ORDER BY reading_id) AS previous_charge,
       charge - LAG(charge) OVER (ORDER BY reading_id) AS delta,
       ROUND(AVG(charge) OVER (
           ORDER BY reading_id
           ROWS BETWEEN 1 PRECEDING AND CURRENT ROW
       ), 1) AS recent_average
FROM history
ORDER BY reading_id;)SQL"
    }};

    static constexpr std::array<FichaSql, exemplosPt.size()> pt{{
        {"WHERE e HAVING · filtrar linhas antes e grupos depois",
         "A relação nomeada ovelhas(nome, setor, acordada), criada pelo WITH só durante esta instrução, lista quatro animais: dois acordados no Norte (Oito e Pixel) e dois no Sul (Nuvem dormindo e Duna acordada). "
         "Antes de escrever GROUP BY, faça a pergunta de granularidade: cada linha do seu resultado deve representar o quê? Uma ovelha, um setor ou uma combinação dos dois? Colocar uma coluna específica demais (como o id da ovelha) no GROUP BY separa um mesmo setor em vários grupos individuais. "
         "O PostgreSQL executa nesta ordem: FROM lê a relação, WHERE filtra linha por linha ANTES de agrupar (aqui descarta Nuvem), GROUP BY reúne as linhas restantes por setor e HAVING filtra grupos prontos usando agregações como COUNT(*). "
         "Por isso WHERE COUNT(*) >= 2 é um uso inválido de função de agregação nessa cláusula: a contagem só existe depois do GROUP BY. Ao rodar com r, apenas o setor Norte (2 acordadas) sobrevive.",
         exemplosPt[0]},
        {"NULL nas contagens e somas · COUNT(*), COUNT(col) e COALESCE",
         "A tabela leituras(sensor, carga) tem três linhas: S1 e S3 estão com carga NULL (ausente) e S2 registrou 7. "
         "COUNT(*) conta todas as linhas da tabela (devolve 3). COUNT(carga) ignora NULL e conta só medições presentes (devolve 1). "
         "SUM(carga) também ignora NULL; se TODAS as linhas fossem NULL, SUM devolveria NULL em vez de 0. "
         "COALESCE(expressao, 0) devolve o primeiro argumento que não for NULL, garantindo um zero explícito quando nada foi lido.",
         exemplosPt[1]},
        {"LEFT JOIN: filtro em ON ou em WHERE?",
         "Aqui temos duas tabelas explícitas: sensores(sensor_id, nome), com o Portão Norte (1) e o Portão Sul (2), e leituras(sensor_id, carga, aceita), onde o sensor 1 tem carga 42 aceita (true) e o sensor 2 tem carga 3 rejeitada (false). "
         "No LEFT JOIN, todas as linhas da tabela da esquerda (sensores) são preservadas. Colocar AND leituras.aceita dentro do ON decide quais leituras podem se parear; como a leitura do Portão Sul é false, ela não casa, mas o Portão Sul continua na saída com carga = NULL. "
         "Armadilha clássica: se você mover leituras.aceita para o WHERE, o filtro roda DEPOIS da junção, vê NULL no Portão Sul e apaga a linha inteira — transformando o LEFT JOIN num INNER JOIN disfarçado.",
         exemplosPt[2]},
        {"Texto e regex · BTRIM, UPPER, capturas e ? opcional",
         "A tabela etiquetas(texto_bruto) traz três entradas: ' tx-007 ' (com espaços e minúsculas), 'rx012' (sem hífen) e 'invalido'. "
         "Primeiro BTRIM remove espaços das pontas e UPPER padroniza para maiúsculas. Depois regexp_match testa o padrão '^([A-Z]+)-?([0-9]+)$': ^ e $ ancoram início e fim da string inteira; [A-Z]+ exige uma ou mais letras; -? usa o quantificador ? (zero ou uma ocorrência, tornando o hífen opcional para casar TX-007 e RX012); [0-9]+ exige um ou mais dígitos. "
         "Os parênteses criam grupos de captura devolvidos em array 1-based (partes[1] = prefixo, partes[2] = número). Quando não casa ('INVALIDO'), regexp_match devolve NULL. "
         "Atenção: em regex, ? significa opcional (0 ou 1); já no LIKE/ILIKE, o curinga de um caractere é _ (veja a ficha 15).",
         exemplosPt[3]},
        {"Tipos, divisão inteira e divisão por zero (NULLIF)",
         "A tabela circuitos(nome, pulsos, tentativas) traz Sino (7 pulsos em 2 tentativas) e Portão (5 pulsos em 0 tentativas). "
         "No PostgreSQL, inteiro dividido por inteiro descarta a parte decimal (7 / 2 vira 3). Para preservar casas decimais, converta um dos lados antes da divisão com ::numeric e arredonde com ROUND(..., 2), obtendo 3.50. "
         "Já dividir por 0 interrompe a consulta com erro 22012. NULLIF(tentativas, 0) devolve NULL quando tentativas vale 0; como qualquer divisão por NULL resulta em NULL, o Portão sai com NULL limpo em vez de derrubar a consulta.",
         exemplosPt[4]},
        {"Faixas de tempo sem sobreposição · >=, < e DATE_TRUNC",
         "A tabela eventos(rotulo, instante) guarda E1 às 05:59:59 e E2 às 06:00:00 em ponto. "
         "Usar BETWEEN '05:00:00' AND '06:00:00' incluiria o limite superior 06:00:00 tanto na faixa das 05h quanto na das 06h, contando E2 duas vezes. "
         "O padrão seguro é o intervalo semiaberto [início, próximo limite): >= '05:00:00' AND < '06:00:00'. Assim apenas E1 entra na hora das 05h, e DATE_TRUNC('hour', instante) trunca o horário para o marco exato 05:00:00.",
         exemplosPt[5]},
        {"Combinar conjuntos · UNION, INTERSECT e EXCEPT",
         "Temos três listas de códigos: radio_norte ('RX', 'RX', 'TX'), radio_sul ('RX', 'TX', 'ZZ') e encerrados ('TX'). "
         "Operadores de conjunto empilham consultas com o mesmo número de colunas e tipos compatíveis: UNION junta tudo, INTERSECT mantém só o que aparece nos dois lados ('RX' e 'TX', já sem duplicatas) e EXCEPT remove da esquerda o que aparece na direita (tira 'TX', deixando apenas 'RX'). "
         "INTERSECT tem precedência maior que UNION e EXCEPT; parênteses deixam a ordem explícita e ORDER BY vai uma única vez no fim.",
         exemplosPt[6]},
        {"Detalhe e subtotal · GROUPING SETS e GROUPING()",
         "A tabela envios(origem, carga) soma cargas por origem e contém de propósito uma linha com origem NULL (carga 9). "
         "GROUP BY GROUPING SETS ((origem), ()) calcula numa única consulta dois níveis: o subtotal por origem ('RX' = 10, sem origem = 9) e o total geral () = 19. "
         "Como a linha do total geral também mostra NULL na coluna origem, usamos GROUPING(origem): ela vale 0 para linhas reais (mesmo quando origem é NULL!) e 1 apenas para a linha sintética do total geral.",
         exemplosPt[7]},
        {"Janelas analíticas · LAG e média móvel com ROWS",
         "A tabela historico(leitura_id, carga) registra a sequência 10, 16 e 8. Diferente de GROUP BY, funções de janela com OVER (...) calculam métricas sem colapsar as linhas. "
         "LAG(carga) OVER (ORDER BY leitura_id) lê a carga da linha imediatamente anterior (NULL na linha 1, 10 na linha 2 -> variação +6, 16 na linha 3 -> variação -8). "
         "Já ROWS BETWEEN 1 PRECEDING AND CURRENT ROW define uma janela deslizante de duas linhas (a anterior e a atual) para a média móvel: 10.0, 13.0 e 12.0. Sempre inclua um critério único no ORDER BY para evitar empates arbitrários.",
         exemplosPt[8]}
    }};

    static constexpr std::array<FichaSql, exemplosEn.size()> en{{
        {"WHERE and HAVING · filter rows first, groups after",
         "The named relation sheep(name, sector, awake), created by WITH only for this statement, lists four animals: two awake in North (Oito and Pixel) and two in South (Nuvem asleep, Duna awake). "
         "Before writing GROUP BY, ask the granularity question: what should each output row represent—one sheep, one sector, or a pair of both? Putting an overly specific column (like a sheep id) in GROUP BY splits one sector into individual rows again. "
         "PostgreSQL runs clauses in this order: FROM reads the relation, WHERE filters individual rows BEFORE grouping (dropping Nuvem), GROUP BY buckets remaining rows by sector, and HAVING filters finished groups using aggregates like COUNT(*). "
         "That is why WHERE COUNT(*) >= 2 is an invalid use of an aggregate function inside WHERE: the count only exists after GROUP BY. Running r returns only North (2 awake).",
         exemplosEn[0]},
        {"NULL in counts and sums · COUNT(*), COUNT(col), and COALESCE",
         "The table readings(sensor, charge) has three rows: S1 and S3 have NULL (missing) charge and S2 recorded 7. "
         "COUNT(*) counts every row in the table (returns 3). COUNT(charge) skips NULL and counts only present measurements (returns 1). "
         "SUM(charge) also skips NULL; if every row were NULL, SUM would return NULL rather than 0. "
         "COALESCE(expr, 0) returns its first non-NULL argument, giving an explicit zero whenever nothing was measured.",
         exemplosEn[1]},
        {"LEFT JOIN: filter in ON or in WHERE?",
         "Here we have two explicit tables: sensors(sensor_id, name) with North Gate (1) and South Gate (2), and readings(sensor_id, charge, accepted), where sensor 1 has an accepted charge of 42 (true) while sensor 2 has a rejected charge of 3 (false). "
         "A LEFT JOIN guarantees every row from the left table (sensors) stays in the result. Putting AND readings.accepted inside ON decides which readings are eligible to match; sensor 2's reading is false so it does not match, yet South Gate still appears with charge = NULL. "
         "Classic trap: moving readings.accepted to WHERE filters AFTER the join, sees NULL for South Gate, and drops its row—quietly turning the LEFT JOIN into an INNER JOIN.",
         exemplosEn[2]},
        {"Text and regex · BTRIM, UPPER, captures, and optional ?",
         "The table tags(raw_text) holds three inputs: ' tx-007 ' (extra spaces and lowercase), 'rx012' (no hyphen), and 'invalid'. "
         "BTRIM strips outer spaces and UPPER normalizes letter case. Then regexp_match checks '^([A-Z]+)-?([0-9]+)$': ^ and $ anchor the full string; [A-Z]+ requires one or more letters; -? uses the ? quantifier (0 or 1 occurrence, making the hyphen optional so both TX-007 and RX012 match); [0-9]+ requires one or more digits. "
         "Parentheses create 1-based capture groups (parts[1] = prefix, parts[2] = number); non-matching rows ('INVALID') return NULL. "
         "Note: in regex, ? means optional (0 or 1), whereas in LIKE/ILIKE the single-character wildcard is _ (see card 15).",
         exemplosEn[3]},
        {"Types, integer division, and zero protection (NULLIF)",
         "The table circuits(name, pulses, attempts) lists Bell (7 pulses in 2 attempts) and Gate (5 pulses in 0 attempts). "
         "In PostgreSQL, integer divided by integer drops the remainder (7 / 2 becomes 3). Cast one operand with ::numeric before dividing and wrap with ROUND(..., 2) to get 3.50. "
         "Dividing by 0 aborts the query with SQLSTATE 22012. NULLIF(attempts, 0) turns 0 into NULL so Gate cleanly evaluates to NULL instead of crashing.",
         exemplosEn[4]},
        {"Non-overlapping time ranges · >=, <, and DATE_TRUNC",
         "The table events(label, recorded_at) stores E1 at 05:59:59 and E2 at exactly 06:00:00. "
         "Using BETWEEN '05:00:00' AND '06:00:00' includes the upper boundary 06:00:00 in both the 05:00 and 06:00 buckets, double-counting E2. "
         "Use a half-open interval [start, next boundary): >= '05:00:00' AND < '06:00:00'. Only E1 enters the 05:00 hour, and DATE_TRUNC('hour', recorded_at) snaps it to 05:00:00.",
         exemplosEn[5]},
        {"Combining result sets · UNION, INTERSECT, and EXCEPT",
         "We have three code lists: north_radio ('RX', 'RX', 'TX'), south_radio ('RX', 'TX', 'ZZ'), and closed_codes ('TX'). "
         "Set operators stack queries with matching column counts and compatible types: UNION keeps all rows, INTERSECT keeps only rows present in both sides ('RX' and 'TX', deduplicated), and EXCEPT subtracts right-hand rows from the left (removing 'TX' to leave only 'RX'). "
         "INTERSECT binds tighter than UNION and EXCEPT; parentheses make evaluation order explicit and a single ORDER BY sorts the final output.",
         exemplosEn[6]},
        {"Detail and subtotals · GROUPING SETS and GROUPING()",
         "The table dispatches(origin, charge) sums charges by origin and deliberately includes a real row whose origin is NULL (charge 9). "
         "GROUP BY GROUPING SETS ((origin), ()) computes both per-origin totals ('RX' = 10, missing origin = 9) and the grand total () = 19 in one query. "
         "Because the grand-total row also displays NULL in origin, GROUPING(origin) distinguishes them: it returns 0 for genuine data rows (even when origin IS NULL) and 1 only for the synthesized subtotal row.",
         exemplosEn[7]},
        {"Window functions · LAG and sliding averages with ROWS",
         "The table history(reading_id, charge) records the sequence 10, 16, 8. Unlike GROUP BY, window functions with OVER (...) compute cross-row metrics while keeping every row intact. "
         "LAG(charge) OVER (ORDER BY reading_id) reads the prior row's charge (NULL on row 1, 10 on row 2 -> delta +6, 16 on row 3 -> delta -8). "
         "ROWS BETWEEN 1 PRECEDING AND CURRENT ROW builds a 2-row sliding frame (previous + current row) for the moving average: 10.0, 13.0, and 12.0. Always include a unique tie-breaker in ORDER BY.",
         exemplosEn[8]}
    }};
    return idiomaAtual() == Idioma::portugues ? std::span<const FichaSql>(pt) : std::span<const FichaSql>(en);
}
