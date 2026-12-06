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
    // Exemplos autônomos, sem dependência do esquema ou do idioma da missão.
    static constexpr std::array<std::string_view, 9> exemplos{{
        R"SQL(SELECT sector, COUNT(*) AS awake_count
FROM (VALUES ('A', true), ('A', true), ('B', false), ('B', true)) AS v(sector, awake)
WHERE awake
GROUP BY sector
HAVING COUNT(*) >= 2;)SQL",
        R"SQL(SELECT COUNT(*) AS rows_seen, COUNT(charge) AS readings,
       COALESCE(SUM(charge), 0) AS total_charge
FROM (VALUES (NULL::integer), (7), (NULL)) AS v(charge);)SQL",
        R"SQL(SELECT p.id, r.charge
FROM (VALUES (1), (2)) AS p(id)
LEFT JOIN (VALUES (1, 42, true), (2, 3, false)) AS r(id, charge, accepted)
       ON r.id = p.id AND r.accepted
ORDER BY p.id;)SQL",
        R"SQL(SELECT (regexp_match(UPPER(BTRIM(' tx-007 ')), '^([A-Z]+)-([0-9]+)$'))[2]::integer AS number;)SQL",
        R"SQL(SELECT 7 / 2 AS integer_rate, ROUND(7::numeric / 2, 2) AS precise_rate,
       7::numeric / NULLIF(0, 0) AS missing_rate;)SQL",
        R"SQL(SELECT DATE_TRUNC('hour', instant) AS bucket
FROM (VALUES (TIMESTAMP '2142-05-18 05:59:59'), (TIMESTAMP '2142-05-18 06:00:00')) AS v(instant)
WHERE instant >= TIMESTAMP '2142-05-18 05:00:00'
  AND instant <  TIMESTAMP '2142-05-18 06:00:00';)SQL",
        R"SQL((VALUES ('RX'), ('RX'), ('TX')
 INTERSECT VALUES ('RX'), ('TX'), ('ZZ'))
EXCEPT VALUES ('TX');)SQL",
        R"SQL(SELECT origin, SUM(charge) AS total, GROUPING(origin) AS subtotal
FROM (VALUES ('RX', 4), (NULL::text, 9)) AS v(origin, charge)
GROUP BY GROUPING SETS ((origin), ())
ORDER BY GROUPING(origin), origin NULLS LAST;)SQL",
        R"SQL(SELECT id, charge - LAG(charge) OVER (ORDER BY id) AS delta,
       AVG(charge) OVER (ORDER BY id ROWS BETWEEN 1 PRECEDING AND CURRENT ROW) AS recent_average
FROM (VALUES (1,10), (2,16), (3,8)) AS v(id, charge)
ORDER BY id;)SQL"
    }};
    static constexpr std::array<FichaSql, exemplos.size()> pt{{
        {"WHERE e HAVING", "WHERE seleciona as linhas que chegam ao grupo. HAVING decide quais grupos aparecem. Neste exemplo, só entram ovelhas acordadas e só sai um setor com pelo menos duas.", exemplos[0]},
        {"NULL nas contagens", "COUNT(*) conta linhas, enquanto COUNT(coluna) conta valores presentes. Se o total for ausente, COALESCE pode escolher o valor que você quer mostrar.", exemplos[1]},
        {"LEFT JOIN: ON ou WHERE?", "Coloque o filtro da tabela da direita em ON quando você precisa manter a linha da esquerda. O dispositivo 2 aparece mesmo sem leitura aceita.", exemplos[2]},
        {"Limpar e validar texto", "Tire os espaços antes de procurar um padrão. As âncoras ^ e $ verificam a string inteira. Grupos entre parênteses permitem recuperar partes.", exemplos[3]},
        {"Tipos, divisão e zero", "Escolha o tipo antes de calcular. Divisão inteira perde a fração. NULLIF troca o divisor zero por NULL para sinalizar uma razão indefinida.", exemplos[4]},
        {"Faixas de tempo sem sobreposição", "Use >= para o início e < para o próximo limite. A leitura às 06h entra na hora das 06h. DATE_TRUNC produz a marca do início da hora.", exemplos[5]},
        {"Combinar resultados", "UNION, INTERSECT e EXCEPT combinam consultas com a mesma quantidade de colunas e tipos compatíveis em cada posição. INTERSECT tem precedência sobre UNION e EXCEPT. Use parênteses para definir a ordem, e ORDER BY no fim para ordenar o resultado.", exemplos[6]},
        {"Detalhe e subtotal", "GROUPING SETS reúne relatórios de granularidade diferente. GROUPING vale 1 quando a dimensão do argumento ficou fora da agregação. Isso distingue o subtotal do NULL original.", exemplos[7]},
        {"Janelas que mantêm as linhas", "LAG usa a linha anterior segundo a ordem da janela. ROWS permite escolher quantas linhas entram na média. Acrescente um desempate único se a ordem puder empatar.", exemplos[8]}
    }};
    static constexpr std::array<FichaSql, exemplos.size()> en{{
        {"WHERE and HAVING", "WHERE selects the rows that reach each group. HAVING picks the groups that reach the result. Only awake sheep enter this count; the query returns sectors with at least two.", exemplos[0]},
        {"NULL in counts", "COUNT(*) counts rows. COUNT(column) counts actual values. If a total is absent, COALESCE lets you choose what to display.", exemplos[1]},
        {"LEFT JOIN: ON or WHERE?", "Put the right-hand filter in ON when the left-hand row must survive. Device 2 still appears even though it has no accepted reading.", exemplos[2]},
        {"Cleaning and validating text", "Trim spaces before checking a pattern. The ^ and $ anchors match the whole string. Parentheses capture pieces of the match.", exemplos[3]},
        {"Data types, division and zero", "Choose a type before doing the math. Integer division drops the fraction. NULLIF turns a zero denominator into NULL to mark an undefined rate.", exemplos[4]},
        {"Time ranges without overlap", "Use >= for the start and < for the next boundary. A 06:00 reading belongs to the 06:00 hour. DATE_TRUNC gives you the start of the hour.", exemplos[5]},
        {"Combining query results", "UNION, INTERSECT and EXCEPT combine queries with the same number of columns and compatible types at each position. INTERSECT binds more tightly than UNION and EXCEPT. Use parentheses to control evaluation and put ORDER BY at the end to sort the result.", exemplos[6]},
        {"Detail and subtotals", "GROUPING SETS combines different levels of a report. GROUPING returns 1 when its argument was omitted from the grouping set. That separates a subtotal from a source NULL.", exemplos[7]},
        {"Windows that keep the rows", "LAG follows the previous row in the window order. A ROWS frame controls how many rows reach the average. Add a unique tie breaker when needed.", exemplos[8]}
    }};
    return idiomaAtual() == Idioma::portugues ? std::span<const FichaSql>(pt) : std::span<const FichaSql>(en);
}
