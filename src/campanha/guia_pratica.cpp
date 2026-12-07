#include "campanha/guia.hpp"
#include "i18n/idioma.hpp"

#include <array>

namespace {
constexpr DadosPraticaSql radios{
    R"SQL(
CREATE TABLE radio_a(code text NOT NULL, sector text);
CREATE TABLE radio_b(code text NOT NULL, sector text);
CREATE TABLE closed_signals(code text);
)SQL",
    R"SQL(
INSERT INTO radio_a VALUES ('A-12','N'), ('A-12','N'), ('A-12','S'), ('B-01',NULL), ('C-01','N'), ('D-01','S');
INSERT INTO radio_b VALUES ('A-12','S'), ('A-12','S'), ('B-01',NULL), ('rx-12','E'), ('rx-12','E'),
                           ('RX-AB','N'), ('RX-123','E'), ('P-RX-12','W');
INSERT INTO closed_signals VALUES ('A-12'), ('C-01'), (NULL);
)SQL",
    R"SQL(
INSERT INTO radio_a VALUES ('J-04','N'), ('J-04','N'), ('J-04',NULL), ('Z-07','S'), ('Q-10','E'), ('M-08','E');
INSERT INTO radio_b VALUES ('J-04',NULL), ('Q-10','N'), ('Q-10','N'), ('rX-9K','S'), ('RX-3','W'), ('RX-321','W');
INSERT INTO closed_signals VALUES ('Q-10'), ('M-08'), ('T-14'), (NULL);
)SQL"};

constexpr DadosPraticaSql estacoes{
    R"SQL(
CREATE TABLE stations(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE signals(station_id integer, label text NOT NULL, charge integer);
)SQL",
    R"SQL(
INSERT INTO stations VALUES (1,'North'), (2,'South'), (3,'West');
INSERT INTO signals VALUES (1,'alpha',90), (1,'beta',20), (2,'delta',40), (9,'echo',10), (NULL,'quiet',NULL);
)SQL",
    R"SQL(
INSERT INTO stations VALUES (10,'East'), (20,'Bridge'), (30,'Pier'), (40,'Hill');
INSERT INTO signals VALUES (20,'blue',70), (20,'red',80), (30,'green',10), (50,'grey',20), (NULL,'gold',60);
)SQL"};

constexpr DadosPraticaSql relogios{
    R"SQL(
CREATE TABLE time_logs(label text PRIMARY KEY, wall_time timestamp NOT NULL,
                       station_zone text NOT NULL, recorded_at timestamptz NOT NULL);
)SQL",
    R"SQL(
INSERT INTO time_logs VALUES
('R-1', TIMESTAMP '2142-05-18 21:15', 'America/Sao_Paulo', TIMESTAMPTZ '2142-05-19 00:15+00'),
('R-2', TIMESTAMP '2142-05-18 21:15', 'America/Sao_Paulo', TIMESTAMPTZ '2142-05-18 21:15+00'),
('R-3', TIMESTAMP '2142-05-19 09:15', 'Asia/Tokyo', TIMESTAMPTZ '2142-05-18 21:15-03');
)SQL",
    R"SQL(
INSERT INTO time_logs VALUES
('S-1', TIMESTAMP '2142-05-21 00:02', 'Pacific/Honolulu', TIMESTAMPTZ '2142-05-21 00:02+00'),
('S-2', TIMESTAMP '2142-05-21 00:02', 'Pacific/Honolulu', TIMESTAMPTZ '2142-05-21 10:02+00'),
('S-3', TIMESTAMP '2142-05-22 00:02', 'Asia/Tokyo', TIMESTAMPTZ '2142-05-21 15:02+00');
)SQL"};

constexpr PraticaSql uniao{
    radios,
    "SELECT sector FROM radio_a\nUNION\nSELECT sector FROM radio_b\nORDER BY sector NULLS LAST;",
    "SELECT code FROM radio_a\nUNION\nSELECT code FROM radio_b\nORDER BY code;",
    "UNION"};
constexpr PraticaSql uniaoComCopias{
    radios,
    "SELECT sector FROM radio_a\nUNION ALL\nSELECT sector FROM radio_b\nORDER BY sector NULLS LAST;",
    "SELECT code FROM radio_a\nUNION ALL\nSELECT code FROM radio_b\nORDER BY code;",
    "UNION ALL"};
constexpr PraticaSql intersecao{
    radios,
    "SELECT sector FROM radio_a\nINTERSECT\nSELECT sector FROM radio_b\nORDER BY sector NULLS LAST;",
    "SELECT code FROM radio_a\nINTERSECT\nSELECT code FROM radio_b\nORDER BY code;",
    "INTERSECT"};
constexpr PraticaSql diferenca{
    radios,
    "SELECT code FROM radio_b\nEXCEPT\nSELECT code FROM radio_a\nORDER BY code;",
    "SELECT code FROM radio_a\nEXCEPT\nSELECT code FROM closed_signals\nORDER BY code;",
    "EXCEPT"};
constexpr PraticaSql distintos{
    radios,
    "SELECT DISTINCT sector FROM radio_a ORDER BY sector NULLS LAST;",
    "SELECT DISTINCT code, sector FROM radio_a ORDER BY code, sector NULLS LAST;",
    "DISTINCT"};
constexpr PraticaSql padroes{
    radios,
    "SELECT code FROM radio_a WHERE code LIKE 'A-%' ORDER BY code;",
    "SELECT code FROM radio_b WHERE code ILIKE 'RX-__' ORDER BY code;",
    "ILIKE"};
constexpr PraticaSql escalar{
    estacoes,
    "SELECT label, charge FROM signals\nWHERE charge < (SELECT AVG(charge) FROM signals)\nORDER BY label;",
    "SELECT label, charge FROM signals\nWHERE charge > (SELECT AVG(charge) FROM signals)\nORDER BY label;",
    "( SELECT"};
constexpr PraticaSql existencia{
    estacoes,
    "SELECT st.name FROM stations AS st\n"
    "WHERE EXISTS (SELECT 1 FROM signals AS sg WHERE sg.station_id = st.id)\nORDER BY st.name;",
    "SELECT st.name FROM stations AS st\n"
    "WHERE NOT EXISTS (SELECT 1 FROM signals AS sg WHERE sg.station_id = st.id)\nORDER BY st.name;",
    "NOT EXISTS"};
constexpr PraticaSql juncaoCompleta{
    estacoes,
    "SELECT st.name, sg.label\nFROM stations AS st FULL OUTER JOIN signals AS sg ON st.id = sg.station_id\n"
    "ORDER BY st.name NULLS LAST, sg.label NULLS LAST;",
    "SELECT COALESCE(st.id, sg.station_id) AS id, st.name, sg.label\n"
    "FROM stations AS st FULL OUTER JOIN signals AS sg ON st.id = sg.station_id\n"
    "ORDER BY id NULLS LAST, sg.label NULLS LAST;",
    "FULL"};

constexpr PraticaSql instantes{
    relogios,
    "SELECT label, wall_time, recorded_at AT TIME ZONE 'UTC' AS utc_time,\n"
    "       (wall_time AT TIME ZONE station_zone) = recorded_at AS same_instant\n"
    "FROM time_logs ORDER BY label;",
    "SELECT label, wall_time::date FROM time_logs\n"
    "WHERE (wall_time AT TIME ZONE station_zone) = recorded_at\nORDER BY label;",
    "AT TIME ZONE"};

constexpr FichaSql ficha(const PraticaSql& pratica, std::string_view titulo, std::string_view ideia,
                        std::string_view objetivo, std::string_view dica) {
    return {titulo, ideia, pratica.exemplo, &pratica, objetivo, dica};
}
}

std::span<const FichaSql> fichasDePraticaSql() {
    static constexpr std::array pt{
        ficha(uniao, "UNION · um catálogo sem duplicatas",
              "Escreva um SELECT de cada lado do UNION. O PostgreSQL combina as linhas na vertical e mantém uma única cópia de cada linha completa. Os SELECTs precisam devolver o mesmo número de colunas, com tipos compatíveis na mesma posição. Use ORDER BY no fim para ordenar tudo.",
              "Liste em uma coluna todos os códigos que aparecem em radio_a ou em radio_b. Use UNION para mostrar cada código uma vez. Ordene por code.",
              "Selecione code nas duas tabelas. Escreva UNION entre os SELECTs e coloque um único ORDER BY code ao final."),
        ficha(uniaoComCopias, "UNION ALL · uma linha por leitura",
              "UNION ALL reúne as linhas preservando todas as cópias, inclusive quando a mesma linha aparece várias vezes numa única fonte. Use quando cada linha representa uma ocorrência que precisa ser contada.",
              "Mostre code de todas as leituras em radio_a e radio_b. Use UNION ALL para manter cada ocorrência e ordene por code.",
              "Use o mesmo formato da união simples, com UNION ALL no meio. O exemplo mantém setores repetidos de propósito."),
        ficha(intersecao, "INTERSECT · só o que aparece dos dois lados",
              "INTERSECT devolve as linhas completas que aparecem nas duas consultas. Por padrão, cada linha em comum aparece uma vez. INTERSECT ALL mantém tantas cópias quantas forem compartilhadas pelos dois lados.",
              "Mostre code dos códigos detectados pelos dois rádios, uma vez cada. Use INTERSECT e ordene por code.",
              "Selecione code separadamente de radio_a e radio_b. O operador entre os SELECTs faz a comparação."),
        ficha(diferenca, "EXCEPT · o que sobra à esquerda",
              "EXCEPT retira do resultado da esquerda as linhas que também aparecem à direita. A direção importa. Por padrão, a saída elimina duplicatas. EXCEPT ALL desconta uma cópia por ocorrência à direita.",
              "Liste os códigos de radio_a que não aparecem em closed_signals. Use EXCEPT e devolva cada code uma vez, em ordem crescente.",
              "Ponha SELECT code FROM radio_a à esquerda e SELECT code FROM closed_signals à direita. Ordene o resultado final."),
        ficha(distintos, "DISTINCT · o que torna uma linha única",
              "SELECT DISTINCT remove duplicatas das colunas selecionadas em conjunto. Um código pode aparecer duas vezes se foi registrado em setores diferentes. O exemplo seleciona apenas o setor, então cada setor aparece uma vez.",
              "Mostre code e sector de radio_a sem repetir o mesmo par. Preserve códigos com mais de um setor. Ordene por code e depois por sector, com NULL no fim.",
              "Use SELECT DISTINCT code, sector. A segunda coluna participa da deduplicação e do desempate."),
        ficha(padroes, "LIKE e ILIKE · padrões de texto",
              "LIKE compara texto com um padrão. % representa zero ou mais caracteres e _ representa um caractere. ILIKE, no PostgreSQL, faz a comparação sem distinguir maiúsculas de minúsculas.",
              "Em radio_b, mostre code de cada leitura que começa com RX- e tem exatamente dois caracteres depois do hífen. Use ILIKE, mantenha repetições e ordene por code.",
              "O padrão deve usar dois sublinhados depois do hífen. Use uma condição WHERE sobre code."),
        ficha(escalar, "Subconsulta escalar · comparar com a média",
              "Uma subconsulta escalar entra numa expressão entre parênteses. Devolve uma coluna e no máximo uma linha. Sem linhas, o valor é NULL. Aqui AVG produz uma linha e ignora cargas NULL.",
              "Mostre label e charge dos sinais com carga acima da média de todos os sinais em signals. Calcule a média em uma subconsulta e ordene por label.",
              "Compare charge com (SELECT AVG(charge) FROM signals). Inverter o operador do exemplo muda quais leituras passam."),
        ficha(existencia, "EXISTS e NOT EXISTS · testar se há uma linha",
              "IN (SELECT ...) procura um valor entre as linhas de uma coluna. EXISTS testa se a subconsulta devolve alguma linha. Uma subconsulta correlacionada pode usar valores da consulta externa. Com NOT EXISTS, cada estação passa se nenhum sinal combina com seu ID. NOT IN pode dar NULL quando a lista contém NULL e não há correspondência.",
              "Liste name das estações que não têm sinal correspondente. Use NOT EXISTS para comparar as tabelas pelo ID da estação e ordene por name.",
              "Dê aliases a stations e signals. Use a mesma comparação de station_id com id do exemplo, agora dentro de NOT EXISTS."),
        ficha(juncaoCompleta, "FULL OUTER JOIN · preservar os dois lados",
              "FULL OUTER JOIN preserva as correspondências e as linhas sem par dos dois lados. Onde falta um par, as colunas desse lado ficam NULL. Neste exemplo há estações sem sinais e sinais sem uma estação correspondente.",
              "Mostre id da estação, name e label usando FULL OUTER JOIN. Use COALESCE(st.id, sg.station_id) AS id para recuperar o ID disponível. Ordene por id e label, ambos com NULLS LAST.",
              "Use a ligação do exemplo e adicione o ID com COALESCE. O id de um sinal cujo station_id é NULL continua NULL."),
        ficha(instantes, "TIMESTAMP, TIMESTAMPTZ e Instant",
              "TIMESTAMP guarda a leitura de um relógio local. Com o fuso da estação, AT TIME ZONE transforma essa leitura em TIMESTAMPTZ e identifica um instante na linha do tempo, o mesmo conceito de java.time.Instant. O PostgreSQL exibe TIMESTAMPTZ no fuso da sessão. Para o dia local do registro, extraia o DATE da leitura local.",
              "Liste label e a data local das leituras em que wall_time, interpretado no fuso station_zone, representa o mesmo instante de recorded_at. Ordene por label.",
              "Compare (wall_time AT TIME ZONE station_zone) com recorded_at. Na saída, use wall_time::date para preservar o dia da estação.")
    };
    static constexpr std::array en{
        ficha(uniao, "UNION · one catalog without duplicates",
              "Write a SELECT on each side of UNION. PostgreSQL stacks the rows and keeps one copy of each complete row. Both SELECTs need the same number of columns, with compatible types at each position. Put ORDER BY at the end to sort the whole result.",
              "Show all codes found in radio_a or radio_b in one column. Use UNION to show each code once, then sort by code.",
              "Select code from both tables. Put UNION between the SELECTs and a single ORDER BY code at the end."),
        ficha(uniaoComCopias, "UNION ALL · one row per reading",
              "UNION ALL combines the rows and keeps every copy, including repeated rows within a single source. Use it when each row represents an occurrence that must count.",
              "Show code for every reading in radio_a and radio_b. Use UNION ALL to keep every occurrence and sort by code.",
              "Use the same shape as UNION, with UNION ALL in the middle. The example keeps repeated sectors on purpose."),
        ficha(intersecao, "INTERSECT · only what both sides share",
              "INTERSECT returns complete rows found in both queries. By default, each shared row appears once. INTERSECT ALL keeps as many copies as the two sides share.",
              "Show code for the codes detected by both radios, once each. Use INTERSECT and sort by code.",
              "Select code separately from radio_a and radio_b. The operator between the SELECTs does the matching."),
        ficha(diferenca, "EXCEPT · what remains on the left",
              "EXCEPT removes rows from the left result when they also appear on the right. The direction matters. By default, the result removes duplicates. EXCEPT ALL subtracts one copy for each occurrence on the right.",
              "List the codes in radio_a that are absent from closed_signals. Use EXCEPT to return each code once, sorted in ascending order.",
              "Put SELECT code FROM radio_a on the left and SELECT code FROM closed_signals on the right. Sort the final result."),
        ficha(distintos, "DISTINCT · what makes a row unique",
              "SELECT DISTINCT removes duplicates across all selected columns together. A code can appear twice when it was recorded in different sectors. The example selects only the sector, so each sector appears once.",
              "Show code and sector from radio_a without repeating the same pair. Keep codes recorded in multiple sectors. Sort by code, then by sector with NULLs last.",
              "Use SELECT DISTINCT code, sector. The second column participates in deduplication and breaks ties in the sort."),
        ficha(padroes, "LIKE and ILIKE · text patterns",
              "LIKE compares text with a pattern. % matches zero or more characters and _ matches one character. PostgreSQL's ILIKE matches without regard to letter case.",
              "From radio_b, show code for every reading that starts with RX- and has exactly two characters after the dash. Use ILIKE, keep duplicates and sort by code.",
              "The pattern needs two underscores after the dash. Put the condition on code in WHERE."),
        ficha(escalar, "Scalar subquery · compare against the average",
              "A scalar subquery is an expression in parentheses. It returns one column and at most one row. Zero rows give NULL. Here AVG produces one row and ignores NULL charges.",
              "Show label and charge for signals whose charge is greater than the average charge of all signals. Compute the average with a subquery and sort by label.",
              "Compare charge with (SELECT AVG(charge) FROM signals). Reversing the example's comparison changes which readings pass."),
        ficha(existencia, "EXISTS and NOT EXISTS · test for a row",
              "IN (SELECT ...) looks for a value among the rows of one column. EXISTS tests whether its subquery returns any row. A correlated subquery can use values from the outer query. With NOT EXISTS, a station passes if no signal matches its ID. NOT IN can yield NULL when its list contains NULL and there is no match.",
              "List name for stations with no matching signal. Use NOT EXISTS to compare the tables by station ID and sort by name.",
              "Alias stations and signals. Use the example's comparison of station_id with id, now inside NOT EXISTS."),
        ficha(juncaoCompleta, "FULL OUTER JOIN · keep both sides",
              "FULL OUTER JOIN keeps matching rows plus unmatched rows from both sides. Missing counterparts get NULL columns. The example has stations without signals and signals without a matching station.",
              "Show station id, name and label using FULL OUTER JOIN. Use COALESCE(st.id, sg.station_id) AS id to retrieve the available ID. Sort by id and label, both with NULLS LAST.",
              "Use the same join as the example and add the ID with COALESCE. A signal with a NULL station_id still has a NULL ID."),
        ficha(instantes, "TIMESTAMP, TIMESTAMPTZ and Instant",
              "TIMESTAMP stores a wall-clock reading. Given the station's time zone, AT TIME ZONE turns that reading into TIMESTAMPTZ and identifies a point on the timeline, the same concept as java.time.Instant. PostgreSQL displays TIMESTAMPTZ in the session's time zone. Extract DATE from the wall-clock reading to get the station's local day.",
              "List label and the local date of readings where wall_time, interpreted in station_zone, represents the same instant as recorded_at. Sort by label.",
              "Compare (wall_time AT TIME ZONE station_zone) with recorded_at. Return wall_time::date to preserve the station's local day.")
    };
    return idiomaAtual() == Idioma::portugues ? std::span<const FichaSql>(pt) : std::span<const FichaSql>(en);
}
