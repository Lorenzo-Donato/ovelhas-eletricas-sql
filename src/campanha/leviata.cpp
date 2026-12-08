#include "campanha/leviata.hpp"
#include "i18n/idioma.hpp"

#include <array>

namespace {
constexpr std::string_view origem = R"SQL(
CREATE TABLE readings(id int PRIMARY KEY, station int NOT NULL, recorded_at timestamp NOT NULL, charge integer NOT NULL);
INSERT INTO readings SELECT n, (n % 24) + 1,
       TIMESTAMP '2142-01-01' + n * INTERVAL '1 minute', (n % 97) + 1
FROM generate_series(1, 3600) AS t(n);
ANALYZE readings;
)SQL";

constexpr std::string_view busca = "EXPLAIN SELECT charge FROM readings WHERE station = 17 "
    "AND recorded_at >= TIMESTAMP '2142-01-03' ORDER BY recorded_at LIMIT 10;\n";

const std::array<std::string, etapasFundamentaisLeviata> exemplos{
    std::string(busca) + "CREATE INDEX readings_station_time ON readings(station, recorded_at);",
    std::string(busca) + "CREATE INDEX readings_cover ON readings(station, recorded_at) INCLUDE (charge);",
};

constexpr std::string_view catalogo = R"SQL(
WITH usable AS (
    SELECT i.indnkeyatts, i.indnatts,
           ARRAY(SELECT a.attname::text FROM unnest(i.indkey) WITH ORDINALITY AS keys(attnum,n)
                 JOIN pg_attribute a ON a.attrelid = i.indrelid AND a.attnum = keys.attnum
                 ORDER BY keys.n) AS cols
    FROM pg_index i JOIN pg_class ix ON ix.oid = i.indexrelid JOIN pg_am m ON m.oid = ix.relam
    WHERE i.indrelid = 'readings'::regclass AND i.indisvalid AND i.indpred IS NULL AND m.amname = 'btree'
)
)SQL";

const std::array<std::string, etapasFundamentaisLeviata> verificar{
    std::string(catalogo) + R"SQL(
SELECT EXISTS (SELECT FROM usable WHERE indnkeyatts = 2 AND cols[1:2] = ARRAY['station','recorded_at'])
    AS "Use B-tree com station seguido de recorded_at";)SQL",
    std::string(catalogo) + R"SQL(
SELECT EXISTS (SELECT FROM usable WHERE indnkeyatts = 2 AND indnatts = 3 AND cols = ARRAY['station','recorded_at','charge'])
    AS "Inclua charge como coluna de cobertura";)SQL",
};

struct TextoLeviata {
    std::string_view titulo;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
};

constexpr std::array<TextoLeviata, etapasFundamentaisLeviata> pt{{
    {"A árvore do Esquecimento",
     "Um B-tree ordena chaves em páginas. O planejador pode localizar um intervalo diretamente nessas páginas, ou ler a tabela inteira se a consulta recuperar muitas linhas. Numa busca por estação e faixa de tempo, a igualdade na estação deixa as leituras do intervalo juntas no índice. Um índice com o tempo primeiro reúne leituras de várias estações no intervalo.",
     "Em readings, crie um índice B-tree de duas chaves, station como primeira e recorded_at como segunda. Use /plano para comparar a busca antes e depois. Rode /checar.",
     "Use CREATE INDEX ... ON readings(station, recorded_at). Observe se a busca mantém as linhas ordenadas e quais restrições entram no plano."},
    {"A página do Escriba",
     "Um índice com INCLUDE carrega uma coluna extra para a consulta. A coluna de cobertura pode evitar a leitura de valores da tabela em um index-only scan quando o PostgreSQL consegue confirmar a visibilidade da linha. No plano, Heap Fetches conta as visitas à tabela. O planejador ainda pode escolher outra forma de leitura conforme custos e estatísticas.",
     "Crie um B-tree em readings com station e recorded_at como chaves, e charge como única coluna incluída. Compare o plano com /plano e rode /checar.",
     "Coloque INCLUDE (charge) depois das duas chaves. O verificador inspeciona a estrutura do índice. O plano mostra a escolha do PostgreSQL para esta bancada."},
}};

constexpr std::array<TextoLeviata, etapasFundamentaisLeviata> en{{
    {"The tree of forgetting",
     "A B-tree stores sorted keys in pages. The planner can find a range in those pages or read the whole table if the query returns many rows. For a station and time range, putting the station first keeps that station's readings together for the interval. Putting time first groups readings from multiple stations within the interval.",
     "Create a two-key B-tree index on readings with station first and recorded_at second. Use /plan to compare the search before and after. Run /check.",
     "Use CREATE INDEX ... ON readings(station, recorded_at). Look at which restrictions enter the plan and whether the result needs a separate sort."},
    {"The scribe's page",
     "INCLUDE stores an extra column for the query. A covering column can avoid reading values from the table in an index-only scan when PostgreSQL can establish visibility. Heap Fetches counts visits to the table. The planner may still choose a different scan based on costs and statistics.",
     "Create a B-tree on readings with station and recorded_at as keys and charge as the sole included column. Compare the plan with /plan and run /check.",
     "Put INCLUDE (charge) after the two keys. The check inspects the index structure. The plan shows what PostgreSQL chooses for this workbench."},
}};
}

Missao prepararRecuperacaoLeviata(int etapa);

Missao prepararEtapaLeviata(int etapa) {
    if (etapa >= etapasFundamentaisLeviata) {
        return prepararRecuperacaoLeviata(etapa - etapasFundamentaisLeviata);
    }
    const auto& licao = (idiomaAtual() == Idioma::portugues ? pt : en).at(etapa);
    return {
        .titulo = licao.titulo,
        .tema = texto("Páginas e índices", "Pages and indexes"),
        .personagem = "Oito",
        .fala = {},
        .licao = licao.licao,
        .objetivo = licao.objetivo,
        .dados = "  readings(id, station, recorded_at, charge)",
        .dica = licao.dica,
        .exemplo = exemplos.at(etapa),
        .seed = std::string(origem),
        .seedAlternativo = {},
        .verificacao = verificar.at(etapa),
        .recompensa = texto("O arquivo mantém as leituras acessíveis e o plano pode ser conferido no PostgreSQL.",
                            "The archive keeps its readings accessible and PostgreSQL can show the plan."),
        .perfil = PerfilLaboratorio::desempenho,
    };
}
