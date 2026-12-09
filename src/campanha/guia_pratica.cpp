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

constexpr DadosPraticaSql usinas{
    R"SQL(
CREATE TABLE stations(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE turbines(id integer PRIMARY KEY, station_id integer NOT NULL REFERENCES stations(id), mw integer NOT NULL);
CREATE TABLE alerts(id integer PRIMARY KEY, station_id integer NOT NULL REFERENCES stations(id), kind text NOT NULL);
)SQL",
    R"SQL(
INSERT INTO stations VALUES (1,'North'), (2,'South'), (3,'West');
INSERT INTO turbines VALUES (10,1,30), (11,1,40), (12,2,50);
INSERT INTO alerts VALUES (100,1,'wind'), (101,1,'ice'), (102,1,'grid'), (103,3,'fog');
)SQL",
    R"SQL(
INSERT INTO stations VALUES (10,'Bridge'), (20,'Lighthouse'), (30,'Harbor');
INSERT INTO turbines VALUES (1,10,25), (2,20,60), (3,20,80), (4,20,10);
INSERT INTO alerts VALUES (1,10,'surge'), (2,10,'rain'), (3,20,'wind'), (4,20,'static');
)SQL"};

constexpr DadosPraticaSql escalas{
    R"SQL(
CREATE TABLE racks(
    sector_code text NOT NULL,
    slot_no integer NOT NULL,
    capacity integer NOT NULL,
    PRIMARY KEY (sector_code, slot_no)
);
CREATE TABLE assignments(
    sector_code text NOT NULL,
    slot_no integer NOT NULL,
    operator_name text NOT NULL,
    PRIMARY KEY (sector_code, slot_no, operator_name),
    FOREIGN KEY (sector_code, slot_no) REFERENCES racks(sector_code, slot_no)
);
)SQL",
    R"SQL(
INSERT INTO racks VALUES ('N',1,40), ('N',2,25), ('S',1,90), ('W',1,30);
INSERT INTO assignments VALUES ('N',1,'Iris'), ('N',1,'Cobre'), ('S',1,'Duna'), ('N',2,'Iris');
)SQL",
    R"SQL(
INSERT INTO racks VALUES ('E',1,50), ('E',2,70), ('S',1,15), ('S',2,85);
INSERT INTO assignments VALUES ('E',1,'Nuvem'), ('S',2,'Nuvem'), ('S',2,'Oito');
)SQL"};

constexpr DadosPraticaSql equipes{
    R"SQL(
CREATE TABLE bridges(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE crews(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE bridge_crews(
    bridge_id integer REFERENCES bridges(id),
    crew_id integer REFERENCES crews(id),
    PRIMARY KEY (bridge_id, crew_id)
);
)SQL",
    R"SQL(
INSERT INTO bridges VALUES (1,'North'), (2,'South'), (3,'Pier');
INSERT INTO crews VALUES (10,'Copper'), (20,'Iris'), (30,'Dune');
INSERT INTO bridge_crews VALUES (1,10), (1,20), (2,10);
)SQL",
    R"SQL(
INSERT INTO bridges VALUES (10,'West'), (20,'Harbor'), (30,'Spur'), (40,'Hill');
INSERT INTO crews VALUES (1,'Cloud'), (2,'Eight'), (3,'Cloud'), (4,'Echo');
INSERT INTO bridge_crews VALUES (10,1), (10,2), (10,3), (20,1), (30,2);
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
constexpr PraticaSql diferente{
    radios,
    "SELECT code, sector FROM radio_b WHERE sector != 'E' ORDER BY code, sector;",
    "SELECT code, sector FROM radio_a WHERE sector <> 'N' OR sector IS NULL\nORDER BY code, sector NULLS LAST;",
    "<>"};
constexpr PraticaSql escalar{
    estacoes,
    "SELECT label, charge FROM signals\nWHERE charge < (SELECT AVG(charge) FROM signals)\nORDER BY label;",
    "SELECT label, charge FROM signals\nWHERE charge > (SELECT AVG(charge) FROM signals)\nORDER BY label;",
    "( SELECT"};
constexpr PraticaSql existencia{
    estacoes,
    "SELECT stations.name FROM stations\n"
    "WHERE EXISTS (\n"
    "    SELECT 1 FROM signals WHERE signals.station_id = stations.id\n"
    ")\nORDER BY stations.name;",
    "SELECT stations.name FROM stations\n"
    "WHERE NOT EXISTS (\n"
    "    SELECT 1 FROM signals WHERE signals.station_id = stations.id\n"
    ")\nORDER BY stations.name;",
    "NOT EXISTS"};
constexpr PraticaSql juncaoCompleta{
    estacoes,
    "SELECT stations.name, signals.label\n"
    "FROM stations\n"
    "FULL OUTER JOIN signals ON stations.id = signals.station_id\n"
    "ORDER BY stations.name NULLS LAST, signals.label NULLS LAST;",
    "SELECT COALESCE(stations.id, signals.station_id) AS id, stations.name, signals.label\n"
    "FROM stations\n"
    "FULL OUTER JOIN signals ON stations.id = signals.station_id\n"
    "ORDER BY id NULLS LAST, signals.label NULLS LAST;",
    "FULL"};

constexpr PraticaSql instantes{
    relogios,
    "SELECT label, wall_time, recorded_at AT TIME ZONE 'UTC' AS utc_time,\n"
    "       (wall_time AT TIME ZONE station_zone) = recorded_at AS same_instant\n"
    "FROM time_logs ORDER BY label;",
    "SELECT label, wall_time::date FROM time_logs\n"
    "WHERE (wall_time AT TIME ZONE station_zone) = recorded_at\nORDER BY label;",
    "AT TIME ZONE"};

constexpr PraticaSql cte{
    estacoes,
    "WITH strong AS (\n"
    "    SELECT station_id, label FROM signals WHERE charge >= 60\n"
    ")\nSELECT label FROM strong ORDER BY label;",
    "WITH measured AS (\n"
    "    SELECT station_id FROM signals WHERE charge IS NOT NULL\n"
    "), totals AS (\n"
    "    SELECT station_id, COUNT(*) AS readings FROM measured GROUP BY station_id\n"
    ")\nSELECT stations.name, COALESCE(totals.readings, 0) AS readings\n"
    "FROM stations LEFT JOIN totals ON totals.station_id = stations.id\n"
    "ORDER BY stations.name;",
    "WITH"};

constexpr PraticaSql granularidade{
    usinas,
    "SELECT stations.name,\n"
    "       COALESCE(SUM(turbines.mw), 0) AS inflated_mw,\n"
    "       COUNT(alerts.id) AS inflated_alerts\n"
    "FROM stations\n"
    "LEFT JOIN turbines ON turbines.station_id = stations.id\n"
    "LEFT JOIN alerts   ON alerts.station_id = stations.id\n"
    "GROUP BY stations.id, stations.name\n"
    "ORDER BY stations.name;",
    "WITH power_by_station AS (\n"
    "    SELECT station_id, SUM(mw) AS total_mw FROM turbines GROUP BY station_id\n"
    "), alerts_by_station AS (\n"
    "    SELECT station_id, COUNT(*) AS alert_count FROM alerts GROUP BY station_id\n"
    ")\nSELECT stations.name,\n"
    "       COALESCE(power_by_station.total_mw, 0) AS total_mw,\n"
    "       COALESCE(alerts_by_station.alert_count, 0) AS alert_count\n"
    "FROM stations\n"
    "LEFT JOIN power_by_station  ON power_by_station.station_id = stations.id\n"
    "LEFT JOIN alerts_by_station ON alerts_by_station.station_id = stations.id\n"
    "ORDER BY stations.name;",
    "WITH"};

constexpr PraticaSql chavesCompostas{
    escalas,
    "SELECT sector_code, slot_no, racks.capacity, assignments.operator_name\n"
    "FROM racks\n"
    "JOIN assignments USING (sector_code, slot_no)\n"
    "ORDER BY sector_code, slot_no, assignments.operator_name;",
    "SELECT sector_code, slot_no, racks.capacity, COUNT(assignments.operator_name) AS operators\n"
    "FROM racks\n"
    "LEFT JOIN assignments USING (sector_code, slot_no)\n"
    "GROUP BY sector_code, slot_no, racks.capacity\n"
    "ORDER BY sector_code, slot_no;",
    "USING"};

constexpr PraticaSql filtroNaJuncao{
    estacoes,
    "SELECT stations.name, signals.label\n"
    "FROM stations\n"
    "LEFT JOIN signals ON signals.station_id = stations.id AND signals.charge >= 60\n"
    "ORDER BY stations.name, signals.label;",
    "SELECT stations.name, COUNT(signals.label) AS readings\n"
    "FROM stations\n"
    "LEFT JOIN signals ON signals.station_id = stations.id AND signals.charge >= 40\n"
    "GROUP BY stations.id, stations.name\n"
    "ORDER BY stations.name;",
    "LEFT"};

constexpr PraticaSql semijuncao{
    estacoes,
    "SELECT stations.name FROM stations\n"
    "WHERE EXISTS (\n"
    "    SELECT 1 FROM signals\n"
    "    WHERE signals.station_id = stations.id AND signals.charge >= 90\n"
    ")\nORDER BY stations.name;",
    "SELECT stations.name FROM stations\n"
    "WHERE EXISTS (\n"
    "    SELECT 1 FROM signals\n"
    "    WHERE signals.station_id = stations.id AND signals.charge >= 40\n"
    ")\nORDER BY stations.name;",
    "EXISTS"};

constexpr PraticaSql muitosParaMuitos{
    equipes,
    "SELECT bridges.name AS bridge, crews.name AS crew\n"
    "FROM bridge_crews\n"
    "JOIN bridges ON bridges.id = bridge_crews.bridge_id\n"
    "JOIN crews   ON crews.id   = bridge_crews.crew_id\n"
    "ORDER BY bridges.name, bridge_crews.crew_id;",
    "SELECT bridges.name AS bridge, COUNT(crews.id) AS crew_count\n"
    "FROM bridges\n"
    "LEFT JOIN bridge_crews ON bridge_crews.bridge_id = bridges.id\n"
    "LEFT JOIN crews        ON crews.id = bridge_crews.crew_id\n"
    "GROUP BY bridges.id, bridges.name\n"
    "ORDER BY bridges.name;",
    "JOIN"};

constexpr FichaSql ficha(const PraticaSql& pratica, std::string_view titulo, std::string_view ideia,
                        std::string_view objetivo, std::string_view dica) {
    return {titulo, ideia, pratica.exemplo, &pratica, objetivo, dica};
}
}

std::span<const ConjuntoSql> conjuntosSql() {
    static constexpr std::array conjuntos{
        ConjuntoSql{"radios", "radio_a, radio_b, closed_signals · conjuntos, LIKE, <>", radios},
        ConjuntoSql{"estacoes", "stations, signals · JOINs, subconsultas, EXISTS", estacoes},
        ConjuntoSql{"relogios", "time_logs · datas, fusos e intervalos", relogios},
        ConjuntoSql{"usinas", "stations, turbines, alerts · CTEs e fan-out", usinas},
        ConjuntoSql{"escalas", "racks, assignments · chaves compostas", escalas},
        ConjuntoSql{"equipes", "bridges, crews, bridge_crews · muitos para muitos", equipes},
    };
    return conjuntos;
}

std::span<const FichaSql> fichasDePraticaSql() {
    static constexpr std::array pt{
        ficha(uniao, "UNION · um catálogo sem duplicatas",
              "As tabelas radio_a(code, sector) e radio_b(code, sector) guardam transmissões captadas por dois rádios distintos. "
              "UNION empilha verticalmente o resultado de dois SELECTs e remove automaticamente linhas inteiras repetidas (mesmo se a repetição já existia dentro de radio_a ou entre radio_a e radio_b). "
              "Os dois SELECTs precisam devolver a mesma quantidade de colunas com tipos compatíveis na mesma posição; os nomes das colunas vêm do primeiro SELECT e o ORDER BY final ordena o conjunto combinado. "
              "No exemplo (r), os setores das duas tabelas aparecem sem repetições, com NULL no fim.",
              "Liste em uma coluna todos os códigos que aparecem em radio_a ou em radio_b. Use UNION para mostrar cada código uma vez. Ordene por code.",
              "Selecione code nas duas tabelas. Escreva UNION entre os SELECTs e coloque um único ORDER BY code ao final."),
        ficha(uniaoComCopias, "UNION ALL · uma linha por leitura",
              "Usando as mesmas tabelas radio_a(code, sector) e radio_b(code, sector), UNION ALL empilha todas as linhas dos dois SELECTs sem gastar tempo deduplicando e preservando cada ocorrência. "
              "Use UNION ALL sempre que cada linha representar um evento real que precisa ser contado (ou quando você já sabe que os conjuntos não se sobrepõem). "
              "Compare o resultado de r aqui com a ficha 10: setores repetidos aparecem tantas vezes quantas foram captados nos dois rádios.",
              "Mostre code de todas as leituras em radio_a e radio_b. Use UNION ALL para manter cada ocorrência e ordene por code.",
              "Use o mesmo formato da união simples, com UNION ALL no meio. O exemplo mantém setores repetidos de propósito."),
        ficha(intersecao, "INTERSECT · só o que aparece dos dois lados",
              "Sobre radio_a(code, sector) e radio_b(code, sector), INTERSECT devolve apenas as linhas completas que existem simultaneamente nos dois resultados. "
              "Por padrão cada linha compartilhada sai uma única vez (INTERSECT ALL preserva o mínimo de cópias presentes nos dois lados). Valores NULL são tratados como iguais entre si pelo INTERSECT. "
              "No exemplo (r), saem somente os setores registrados tanto em radio_a quanto em radio_b.",
              "Mostre code dos códigos detectados pelos dois rádios, uma vez cada. Use INTERSECT e ordene por code.",
              "Selecione code separadamente de radio_a e radio_b. O operador entre os SELECTs faz a comparação."),
        ficha(diferenca, "EXCEPT · o que sobra à esquerda",
              "Aqui existem três tabelas: radio_a(code, sector), radio_b(code, sector) e closed_signals(code) (códigos já encerrados). "
              "A EXCEPT B devolve as linhas de A que NÃO aparecem em B, eliminando duplicatas (EXCEPT ALL desconta uma cópia por ocorrência em B). "
              "A ordem importa: radio_b EXCEPT radio_a devolve o que só o rádio B ouviu, enquanto radio_a EXCEPT closed_signals devolve o que o rádio A ouviu e ainda não foi encerrado.",
              "Liste os códigos de radio_a que não aparecem em closed_signals. Use EXCEPT e devolva cada code uma vez, em ordem crescente.",
              "Ponha SELECT code FROM radio_a à esquerda e SELECT code FROM closed_signals à direita. Ordene o resultado final."),
        ficha(distintos, "DISTINCT · o que torna uma linha única",
              "Em radio_a(code, sector), o mesmo código pode aparecer várias vezes — às vezes no mesmo setor (duplicata exata, como 'A-12' em 'N') e às vezes em setores diferentes ('A-12' em 'N' e em 'S'). "
              "SELECT DISTINCT olha a combinação COMPLETA de todas as colunas listadas no SELECT: DISTINCT sector devolve um setor por linha, enquanto DISTINCT code, sector mantém um código duas vezes se ele apareceu em dois setores diferentes. "
              "Duas linhas com NULL na mesma coluna são consideradas iguais para DISTINCT.",
              "Mostre code e sector de radio_a sem repetir o mesmo par. Preserve códigos com mais de um setor. Ordene por code e depois por sector, com NULL no fim.",
              "Use SELECT DISTINCT code, sector. A segunda coluna participa da deduplicação e do desempate."),
        ficha(padroes, "LIKE, ILIKE e curingas do SQL (% e _ vs ?)",
              "As tabelas radio_a(code, sector) e radio_b(code, sector) guardam códigos de rádio como 'A-12', 'rx-12', 'RX-AB' e 'RX-123'. "
              "LIKE compara texto contra um padrão usando dois curingas: '%' casa ZERO ou mais caracteres quaisquer (como '*' no terminal) e '_' (sublinhado) casa EXATAMENTE UM caractere qualquer. "
              "Atenção importante: no SQL padrão e no PostgreSQL, o curinga de um caractere é '_', e NÃO '?' (usado em glob de shell ou Access; no PostgreSQL, '?' aparece em expressões regulares como opcional '0 ou 1' — veja a ficha 4 — e em operadores JSONB). "
              "LIKE diferencia maiúsculas de minúsculas ('rx-12' não casa com 'RX-%'); ILIKE é a versão do PostgreSQL que ignora maiúsculas/minúsculas. Para buscar '%' ou '_' literais, escape com barra invertida (ou ESCAPE '\\').",
              "Em radio_b, mostre code de cada leitura que começa com RX- e tem exatamente dois caracteres depois do hífen. Use ILIKE, mantenha repetições e ordene por code.",
              "O padrão 'RX-__' usa dois sublinhados (_) depois do hífen para exigir exatamente dois caracteres. Aplique WHERE code ILIKE 'RX-__'."),
        ficha(escalar, "Subconsulta escalar · comparar com a média",
              "A tabela signals(station_id, label, charge) registra sinais com rótulo e carga numérica (algumas cargas podem ser NULL). "
              "Uma subconsulta escalar fica entre parênteses e deve devolver exatamente 1 coluna e no máximo 1 linha (se devolver 0 linhas, vale NULL; se devolver 2+, ocorre erro 21000). "
              "No exemplo (r), (SELECT AVG(charge) FROM signals) calcula primeiro a média global (ignorando NULL) e depois o WHERE compara cada linha de signals contra esse número único.",
              "Mostre label e charge dos sinais com carga acima da média de todos os sinais em signals. Calcule a média em uma subconsulta e ordene por label.",
              "Compare charge com (SELECT AVG(charge) FROM signals). Inverter o operador do exemplo muda quais leituras passam."),
        ficha(existencia, "EXISTS e NOT EXISTS · testar se há correspondência",
              "Temos stations(id, name) (todas as estações) e signals(station_id, label, charge) (sinais recebidos, alguns sem estação ou com station_id NULL). "
              "EXISTS (SELECT 1 FROM ...) retorna true assim que encontra pelo menos UMA linha correspondente na subconsulta correlacionada (onde signals.station_id = stations.id referencia a tabela externa stations), sem multiplicar linhas da consulta externa. "
              "NOT EXISTS retorna true quando NENHUMA linha casa — e funciona corretamente mesmo quando signals.station_id contém NULL! Já NOT IN (SELECT station_id FROM signals) falha silenciosamente devolvendo 0 linhas se houver um único NULL na subconsulta.",
              "Liste name das estações que não têm sinal correspondente. Use NOT EXISTS para comparar as tabelas pelo ID da estação e ordene por name.",
              "Dê aliases a stations e signals. Use a mesma comparação de station_id com id do exemplo, agora dentro de NOT EXISTS."),
        ficha(juncaoCompleta, "FULL OUTER JOIN · preservar os dois lados",
              "Em stations(id, name) há estações sem sinal (como West = 3) e em signals(station_id, label, charge) há sinais órfãos (station_id = 9 não existe em stations, e 'quiet' tem station_id NULL). "
              "INNER JOIN só mostra quem casa; LEFT JOIN preserva stations; FULL OUTER JOIN preserva TODOS os registros dos dois lados, preenchendo com NULL as colunas do lado que ficou sem par. "
              "Quando precisa exibir o ID vindo de qualquer lado disponível, use COALESCE(stations.id, signals.station_id).",
              "Mostre id da estação, name e label usando FULL OUTER JOIN. Use COALESCE(stations.id, signals.station_id) AS id para recuperar o ID disponível. Ordene por id e label, ambos com NULLS LAST.",
              "Use a ligação do exemplo e adicione o ID com COALESCE. O id de um sinal cujo station_id é NULL continua NULL."),
        ficha(instantes, "TIMESTAMP, TIMESTAMPTZ e AT TIME ZONE",
              "A tabela time_logs(label, wall_time, station_zone, recorded_at) compara o relógio local da estação (wall_time, tipo TIMESTAMP sem fuso) com o instante absoluto gravado no servidor (recorded_at, tipo TIMESTAMPTZ, equivalente a java.time.Instant). "
              "AT TIME ZONE funciona nos dois sentidos: aplicado a um TIMESTAMP sem fuso — (wall_time AT TIME ZONE station_zone) — ele interpreta aquele horário local no fuso indicado e produz um TIMESTAMPTZ comparável diretamente com recorded_at. "
              "Aplicado a um TIMESTAMPTZ (recorded_at AT TIME ZONE 'UTC'), converte o instante para o relógio local daquele fuso. Para obter o dia local da estação, use wall_time::date.",
              "Liste label e a data local das leituras em que wall_time, interpretado no fuso station_zone, representa o mesmo instante de recorded_at. Ordene por label.",
              "Compare (wall_time AT TIME ZONE station_zone) com recorded_at. Na saída, use wall_time::date para preservar o dia da estação."),
        ficha(cte, "CTE com WITH · nomear as etapas da consulta",
              "Uma CTE (Common Table Expression) define uma relação nomeada com WITH nome AS (SELECT ...) válida apenas durante aquela instrução SQL (diferente de CREATE TEMP TABLE) e que pode ser lida no FROM da consulta principal ou de outra CTE seguinte. "
              "Sobre stations(id, name) e signals(station_id, label, charge), o exemplo (r) cria a CTE strong contendo apenas sinais com carga >= 60 e depois lista seus rótulos. "
              "No exercício, encadeie CTEs para primeiro filtrar/contar sinais por station_id (1 linha por estação) e só depois fazer LEFT JOIN em stations com COALESCE(..., 0), mantendo estações sem leitura.",
              "Mostre name e o número de leituras com carga conhecida para cada estação, inclusive estações com zero. Use WITH e ordene por name. Ignore leituras sem uma estação cadastrada.",
              "Separe as leituras com carga em uma CTE e conte por station_id. Na consulta final, preserve stations com LEFT JOIN e use COALESCE para exibir zero."),
        ficha(granularidade, "Granularidade e fan-out · cruzar duas relações 1:N",
              "Cada tabela tem uma granularidade (o que 1 linha representa): stations(id, name) tem 1 linha por estação, enquanto turbines(id, station_id, mw) e alerts(id, station_id, kind) são duas tabelas 1:N independentes ligadas à mesma estação. "
              "Rode o exemplo com r para ver o erro de fan-out acontecendo: North tem 2 turbinas (30 + 40 = 70 MW) e 3 alertas, mas fazer LEFT JOIN nas duas tabelas juntas multiplica 2 × 3 = 6 linhas e infla a soma para 210 MW! "
              "A solução correta é pré-agregar cada ramo em uma CTE separada (GROUP BY station_id) para reduzir ambos à granularidade de 1 linha por estação ANTES de juntar com stations.",
              "Mostre name, a soma real de mw das turbinas e a contagem real de alertas para cada estação em stations (exibindo 0 quando não houver turbinas ou alertas). Use WITH para pré-agregar na granularidade da estação e ordene por name.",
              "Crie uma CTE que some mw por station_id em turbines e outra que conte linhas por station_id em alerts. Depois faça LEFT JOIN das duas CTEs a partir de stations e aplique COALESCE(..., 0)."),
        ficha(chavesCompostas, "Chaves compostas e USING · identidade em várias colunas",
              "Em racks(sector_code, slot_no, capacity), a chave primária é o par (sector_code, slot_no), porque o slot 1 existe no setor 'N', no setor 'S' e no setor 'W'. "
              "A tabela assignments(sector_code, slot_no, operator_name) referencia as duas colunas juntas. Se você fizer JOIN usando só slot_no, operadores do setor N vão se misturar com o rack do setor S! "
              "Escrever USING (sector_code, slot_no) exige igualdade no par completo e devolve cada coluna da chave uma única vez (sem precisar escrever racks.sector_code).",
              "Para cada bancada em racks, mostre sector_code, slot_no, capacity e quantos operadores estão alocados nela em assignments (0 quando não houver nenhum). Use LEFT JOIN ... USING (sector_code, slot_no) e ordene por sector_code e slot_no.",
              "Faça LEFT JOIN assignments USING (sector_code, slot_no) a partir de racks, agrupe por sector_code, slot_no e racks.capacity, e conte assignments.operator_name (que vale 0 nas bancadas sem operador)."),
        ficha(filtroNaJuncao, "LEFT JOIN · filtrar as correspondências em ON",
              "Sobre stations(id, name) e signals(station_id, label, charge), queremos preservar TODAS as estações (North, South e West) mesmo quando nenhuma leitura atinge o corte de carga. "
              "No exemplo (r), colocar AND signals.charge >= 60 dentro do ON faz apenas sinais fortes casarem; estações sem sinal forte (South e West) continuam no resultado com signals.label = NULL. "
              "Ao agrupar por estação no exercício, COUNT(signals.label) ignora NULL e produz 0 para essas estações (ao passo que COUNT(*) contaria 1 linha!). Se o filtro fosse posto no WHERE, South e West sumiriam.",
              "Mostre name e a quantidade de sinais com charge de pelo menos 40 para cada estação, inclusive com zero. Use LEFT JOIN e ordene por name.",
              "Inclua signals.charge >= 40 na condição ON, agrupe por estação e conte signals.label."),
        ficha(semijuncao, "Semijunção com EXISTS · basta uma correspondência",
              "Sobre stations(id, name) e signals(station_id, label, charge), um JOIN direto repetiria o nome da estação se ela tivesse dois ou dez sinais fortes, obrigando a usar DISTINCT. "
              "A semijunção com WHERE EXISTS (SELECT 1 FROM signals WHERE signals.station_id = stations.id AND signals.charge >= ...) apenas responde sim/não para cada linha de stations: basta existir um sinal compatível para a estação aparecer exatamente uma vez. "
              "Veja a ficha 17 para o caso inverso (ausência de correspondência com NOT EXISTS).",
              "Liste name de cada estação que tenha pelo menos um sinal com charge de pelo menos 40. Use EXISTS, devolva cada estação uma vez e ordene por name.",
              "Use a mesma correlação por station_id do exemplo e aplique o novo limite de carga dentro da subconsulta."),
        ficha(muitosParaMuitos, "Muitos para muitos · ler a tabela de vínculos",
              "Numa relação muitos-para-muitos (N:N), uma ponte em bridges(id, name) pode ter várias equipes e uma equipe em crews(id, name) pode atender várias pontes. "
              "A tabela associativa bridge_crews(bridge_id, crew_id) liga os dois lados guardando uma linha por vínculo. "
              "O exemplo (r) atravessa bridge_crews com dois JOINs para exibir os pares ponte e equipe. "
              "No exercício, comece por bridges com LEFT JOIN para manter pontes sem equipe (como Pier = 0) e conte pelo ID (não pelo nome, pois duas equipes distintas podem ter o mesmo nome!).",
              "Mostre o nome de cada ponte e a quantidade de equipes alocadas a ela, inclusive com zero. Use JOIN para percorrer os vínculos em bridge_crews e ordene pelo nome da ponte.",
              "Comece em bridges, preserve suas linhas com LEFT JOIN e use COUNT numa coluna do vínculo que fica NULL quando a ponte não tem equipe."),
        ficha(diferente, "<> e != · diferente, e o NULL que some",
              "As tabelas radio_a(code, sector) e radio_b(code, sector) têm leituras sem setor (sector NULL). "
              "No SQL, <> é o operador padrão de 'diferente de'; != é um apelido aceito pelo PostgreSQL e pela maioria dos bancos, com o mesmo resultado. "
              "A pegadinha é o NULL: NULL <> 'N' não é verdadeiro nem falso, é desconhecido, e o WHERE só deixa passar o que é verdadeiro. "
              "Por isso o exemplo (r) com sector != 'E' esconde a leitura de B-01, que não tem setor. "
              "Para incluir quem não tem valor, junte OR sector IS NULL, ou use sector IS DISTINCT FROM 'N', que trata NULL como um valor comum.",
              "Mostre code e sector das leituras de radio_a cujo setor não é 'N', incluindo as leituras sem setor. Use <> e ordene por code e depois por sector, com NULL no fim.",
              "sector <> 'N' sozinho descarta os NULL. Acrescente OR sector IS NULL (ou troque por IS DISTINCT FROM) e termine com ORDER BY code, sector NULLS LAST.")
    };
    static constexpr std::array en{
        ficha(uniao, "UNION · one catalog without duplicates",
              "The tables radio_a(code, sector) and radio_b(code, sector) store transmissions captured by two receivers. "
              "UNION stacks the output of both SELECTs vertically and automatically removes duplicate complete rows (whether repeated inside one table or shared across both). "
              "Both SELECTs must return the same number of columns with compatible types in each position; column names come from the first SELECT, and a single ORDER BY at the end sorts the combined set. "
              "Running r shows every distinct sector across both radios with NULLs last.",
              "Show all codes found in radio_a or radio_b in one column. Use UNION to show each code once, then sort by code.",
              "Select code from both tables. Put UNION between the SELECTs and a single ORDER BY code at the end."),
        ficha(uniaoComCopias, "UNION ALL · one row per reading",
              "Using the same radio_a(code, sector) and radio_b(code, sector) tables, UNION ALL stacks every row from both SELECTs without deduplicating. "
              "Use UNION ALL whenever each row represents an event that must be counted (or when you already know both sides are disjoint). "
              "Compare r here with card 10: repeated sectors stay visible once per reading across both radios.",
              "Show code for every reading in radio_a and radio_b. Use UNION ALL to keep every occurrence and sort by code.",
              "Use the same shape as UNION, with UNION ALL in the middle. The example keeps repeated sectors on purpose."),
        ficha(intersecao, "INTERSECT · only what both sides share",
              "Over radio_a(code, sector) and radio_b(code, sector), INTERSECT returns only complete rows present in BOTH query results. "
              "By default each shared row appears once (INTERSECT ALL keeps the smaller copy count shared by both sides). NULL values match NULL under INTERSECT. "
              "Running r returns only the sectors recorded by both radios.",
              "Show code for the codes detected by both radios, once each. Use INTERSECT and sort by code.",
              "Select code separately from radio_a and radio_b. The operator between the SELECTs does the matching."),
        ficha(diferenca, "EXCEPT · what remains on the left",
              "Three tables are loaded here: radio_a(code, sector), radio_b(code, sector), and closed_signals(code) (retired codes). "
              "A EXCEPT B returns rows from A that do NOT appear in B, removing duplicates (EXCEPT ALL subtracts one copy per match in B). "
              "Direction matters: radio_b EXCEPT radio_a shows codes heard only by radio B, whereas radio_a EXCEPT closed_signals shows radio A codes that are still open.",
              "List the codes in radio_a that are absent from closed_signals. Use EXCEPT to return each code once, sorted in ascending order.",
              "Put SELECT code FROM radio_a on the left and SELECT code FROM closed_signals on the right. Sort the final result."),
        ficha(distintos, "DISTINCT · what makes a row unique",
              "In radio_a(code, sector), the same code can appear multiple times—sometimes in the same sector (an exact duplicate such as 'A-12' in 'N') and sometimes in different sectors ('A-12' in 'N' and 'S'). "
              "SELECT DISTINCT evaluates the FULL tuple of selected columns together: DISTINCT sector returns one row per sector, whereas DISTINCT code, sector keeps a code twice when it belongs to two different sectors. "
              "NULLs in the same column are grouped together as equal by DISTINCT.",
              "Show code and sector from radio_a without repeating the same pair. Keep codes recorded in multiple sectors. Sort by code, then by sector with NULLs last.",
              "Use SELECT DISTINCT code, sector. The second column participates in deduplication and breaks ties in the sort."),
        ficha(padroes, "LIKE, ILIKE, and SQL wildcards (% and _ vs ?)",
              "The tables radio_a(code, sector) and radio_b(code, sector) store codes such as 'A-12', 'rx-12', 'RX-AB', and 'RX-123'. "
              "LIKE matches text against a pattern with two wildcards: '%' matches ZERO or more characters (like '*' in a shell) and '_' (underscore) matches EXACTLY ONE character. "
              "Important note: in standard SQL and PostgreSQL, the single-character wildcard is '_', NOT '?' (used in shell globs or Access; in PostgreSQL, '?' appears in regular expressions as the optional '0 or 1' quantifier—see card 4—and in JSONB operators). "
              "LIKE is case-sensitive ('rx-12' fails 'RX-%'); PostgreSQL's ILIKE ignores letter case. To match a literal '%' or '_', escape it with a backslash (or ESCAPE '\\').",
              "From radio_b, show code for every reading that starts with RX- and has exactly two characters after the dash. Use ILIKE, keep duplicates and sort by code.",
              "The pattern 'RX-__' uses two underscores (_) after the dash to require exactly two characters. Filter with WHERE code ILIKE 'RX-__'."),
        ficha(escalar, "Scalar subquery · compare against the average",
              "The table signals(station_id, label, charge) records signals with a label and numeric charge (some charges are NULL). "
              "A scalar subquery sits in parentheses and must return 1 column and at most 1 row (0 rows yield NULL; 2+ rows raise error 21000). "
              "In the example (r), (SELECT AVG(charge) FROM signals) computes the overall average first (skipping NULL) and the outer WHERE compares each row against that single number.",
              "Show label and charge for signals whose charge is greater than the average charge of all signals. Compute the average with a subquery and sort by label.",
              "Compare charge with (SELECT AVG(charge) FROM signals). Reversing the example's comparison changes which readings pass."),
        ficha(existencia, "EXISTS and NOT EXISTS · test for a row",
              "We have stations(id, name) (all stations) and signals(station_id, label, charge) (readings, some with an unknown or NULL station_id). "
              "EXISTS (SELECT 1 FROM ...) returns true as soon as at least ONE matching row exists in the correlated subquery (where signals.station_id = stations.id references the outer table stations), without duplicating outer rows. "
              "NOT EXISTS returns true when NO row matches—and stays safe even when signals.station_id contains NULL! By contrast, NOT IN (SELECT station_id FROM signals) silently returns 0 rows if the subquery contains a single NULL.",
              "List name for stations with no matching signal. Use NOT EXISTS to compare the tables by station ID and sort by name.",
              "Alias stations and signals. Use the example's comparison of station_id with id, now inside NOT EXISTS."),
        ficha(juncaoCompleta, "FULL OUTER JOIN · keep both sides",
              "In stations(id, name) some stations have no signals (West = 3), and in signals(station_id, label, charge) some signals have no registered station (station_id = 9 does not exist, and 'quiet' has station_id NULL). "
              "INNER JOIN keeps only matches; LEFT JOIN keeps all stations; FULL OUTER JOIN preserves ALL rows from both tables, filling the unmatched side with NULL. "
              "Use COALESCE(stations.id, signals.station_id) to display whichever side provides an ID.",
              "Show station id, name and label using FULL OUTER JOIN. Use COALESCE(stations.id, signals.station_id) AS id to retrieve the available ID. Sort by id and label, both with NULLS LAST.",
              "Use the same join as the example and add the ID with COALESCE. A signal with a NULL station_id still has a NULL ID."),
        ficha(instantes, "TIMESTAMP, TIMESTAMPTZ, and AT TIME ZONE",
              "The table time_logs(label, wall_time, station_zone, recorded_at) compares a station's wall-clock reading (wall_time, TIMESTAMP without time zone) against the server's absolute instant (recorded_at, TIMESTAMPTZ, the same concept as java.time.Instant). "
              "AT TIME ZONE works in both directions: on a TIMESTAMP without time zone—(wall_time AT TIME ZONE station_zone)—it interprets that local reading in the given zone and produces a TIMESTAMPTZ directly comparable to recorded_at. "
              "On a TIMESTAMPTZ (recorded_at AT TIME ZONE 'UTC'), it converts that instant to local clock time in that zone. Use wall_time::date to extract the station's local calendar day.",
              "List label and the local date of readings where wall_time, interpreted in station_zone, represents the same instant as recorded_at. Sort by label.",
              "Compare (wall_time AT TIME ZONE station_zone) with recorded_at. Return wall_time::date to preserve the station's local day."),
        ficha(cte, "CTEs with WITH · name the steps of a query",
              "A CTE (Common Table Expression) defines a named relation via WITH name AS (SELECT ...) valid only for that statement (distinct from CREATE TEMP TABLE) and readable in the main FROM or by later CTEs. "
              "Over stations(id, name) and signals(station_id, label, charge), the example (r) builds a CTE named strong with signals having charge >= 60 and lists their labels. "
              "In the exercise, chain CTEs to filter and count known charges per station_id (1 row per station) before LEFT JOINing onto stations with COALESCE(..., 0) so stations with zero readings still appear.",
              "Show name and the number of readings with a known charge for every station, including stations with zero. Use WITH and sort by name. Skip readings without a registered station.",
              "Filter readings with known charges in a CTE and count by station_id. In the final query, preserve stations with LEFT JOIN and use COALESCE to display zero."),
        ficha(granularidade, "Granularity and fan-out · joining two 1:N branches",
              "Every table has a grain (what 1 row represents): stations(id, name) has 1 row per station, while turbines(id, station_id, mw) and alerts(id, station_id, kind) are two independent 1:N tables referencing the same station. "
              "Run the example with r to watch fan-out happen: North has 2 turbines (30 + 40 = 70 MW) and 3 alerts, yet LEFT JOINing both tables at once multiplies 2 × 3 = 6 rows and inflates the sum to 210 MW! "
              "Fix it by pre-aggregating each branch in its own CTE (GROUP BY station_id) down to 1 row per station BEFORE joining onto stations.",
              "Show name, the true sum of turbine mw, and the true alert count for every station in stations (displaying 0 when a station has no turbines or no alerts). Use WITH to pre-aggregate at the station grain and sort by name.",
              "Write one CTE summing mw by station_id from turbines and another counting rows by station_id from alerts. LEFT JOIN both CTEs onto stations and wrap the totals in COALESCE(..., 0)."),
        ficha(chavesCompostas, "Composite keys and USING · multi-column identity",
              "In racks(sector_code, slot_no, capacity), the primary key is the pair (sector_code, slot_no) because slot 1 exists in sectors 'N', 'S', and 'W'. "
              "The table assignments(sector_code, slot_no, operator_name) references both columns together. Joining on slot_no alone cross-matches operators from sector N onto sector S! "
              "USING (sector_code, slot_no) matches the complete composite key and emits each key column once (no racks.sector_code qualifier needed).",
              "For every rack in racks, show sector_code, slot_no, capacity, and how many operators are assigned to it in assignments (0 when there are none). Use LEFT JOIN ... USING (sector_code, slot_no) and sort by sector_code and slot_no.",
              "LEFT JOIN assignments USING (sector_code, slot_no) onto racks, group by sector_code, slot_no, and racks.capacity, and count assignments.operator_name (which yields 0 for unassigned racks)."),
        ficha(filtroNaJuncao, "LEFT JOIN · filter matching rows in ON",
              "Over stations(id, name) and signals(station_id, label, charge), we want to keep EVERY station (North, South, and West) even when none of its readings meet the charge threshold. "
              "In the example (r), placing AND signals.charge >= 60 inside ON lets only strong signals match; stations without strong signals (South and West) survive with signals.label = NULL. "
              "When grouping in the exercise, COUNT(signals.label) ignores NULL and returns 0 for those stations (whereas COUNT(*) would return 1!). Putting the filter in WHERE would erase South and West.",
              "Show name and the number of signals with charge of at least 40 for every station, including stations with zero. Use LEFT JOIN and sort by name.",
              "Put signals.charge >= 40 in the ON condition, group by station, and count signals.label."),
        ficha(semijuncao, "Semijoin with EXISTS · one match is enough",
              "Over stations(id, name) and signals(station_id, label, charge), a plain JOIN would repeat a station's name if it had two or ten strong signals, forcing a DISTINCT. "
              "A semijoin with WHERE EXISTS (SELECT 1 FROM signals WHERE signals.station_id = stations.id AND signals.charge >= ...) simply tests yes/no per station: one matching signal is enough for the station to appear once. "
              "See card 17 for the opposite check (testing absence with NOT EXISTS).",
              "List name for each station with at least one signal whose charge is at least 40. Use EXISTS, return each station once, and sort by name.",
              "Keep the example's correlation on station_id and apply the new charge threshold inside the subquery."),
        ficha(muitosParaMuitos, "Many to many · read the junction table",
              "In a many-to-many (N:N) relationship, one bridge in bridges(id, name) can have several crews and one crew in crews(id, name) can serve several bridges. "
              "The junction table bridge_crews(bridge_id, crew_id) links both sides with one row per assignment. "
              "The example (r) traverses bridge_crews with two JOINs to list bridge and crew names. "
              "In the exercise, start from bridges with LEFT JOIN to keep unassigned bridges (Pier = 0) and count by ID rather than name, because two distinct crews can share the same name!",
              "Show each bridge's name and number of assigned crews, including bridges with zero. Use JOIN to follow the links in bridge_crews and sort by bridge name.",
              "Start from bridges, keep its rows with LEFT JOIN, and use COUNT on a link column that is NULL for a bridge with no crews."),
        ficha(diferente, "<> and != · not equal, and the vanishing NULL",
              "The tables radio_a(code, sector) and radio_b(code, sector) contain readings without a sector (sector NULL). "
              "In SQL, <> is the standard 'not equal' operator; != is an alias accepted by PostgreSQL and most databases, with the same result. "
              "The trap is NULL: NULL <> 'N' is neither true nor false but unknown, and WHERE only keeps rows that are true. "
              "That is why the example (r) with sector != 'E' hides the B-01 reading, which has no sector. "
              "To include rows without a value, add OR sector IS NULL, or use sector IS DISTINCT FROM 'N', which treats NULL as an ordinary value.",
              "Show code and sector for the radio_a readings whose sector is not 'N', including readings without a sector. Use <> and sort by code, then by sector with NULLs last.",
              "sector <> 'N' alone drops the NULLs. Add OR sector IS NULL (or switch to IS DISTINCT FROM) and finish with ORDER BY code, sector NULLS LAST.")
    };
    return idiomaAtual() == Idioma::portugues ? std::span<const FichaSql>(pt) : std::span<const FichaSql>(en);
}
