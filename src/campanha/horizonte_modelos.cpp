#include "campanha/modelo.hpp"
#include "i18n/idioma.hpp"

namespace {
constexpr auto criarDocumentos = R"SQL(
CREATE TABLE station_docs(station text PRIMARY KEY, doc jsonb NOT NULL);
)SQL";
const std::string documentos = std::string(criarDocumentos) + R"SQL(
INSERT INTO station_docs VALUES
 ('A','{"location":{"district":"North"},"recovery":{"enabled":true}}'),
 ('B','{"location":{"district":"South"},"recovery":{"enabled":false}}'),
 ('C','{"location":{"district":"North"},"enabled":true}'),
 ('D','{"recovery":{"enabled":true}}');
)SQL";
const std::string documentosAlternativos = std::string(criarDocumentos) + R"SQL(
INSERT INTO station_docs VALUES
 ('L','{"location":{"district":"Lake"},"recovery":{"enabled":"true"}}'),
 ('M','{"location":{"district":"Dunes"},"recovery":{"enabled":true,"copies":3}}'),
 ('N','{"location":{"district":"Lake"},"recovery":{"enabled":true}}'),
 ('P','{"location":{"district":"Pier"},"recovery":{"enabled":null}}');
)SQL";
constexpr auto criarChaves = R"SQL(
CREATE TABLE station_values(key text PRIMARY KEY, value text NOT NULL);
CREATE TABLE district_keys(district text, key text REFERENCES station_values(key), PRIMARY KEY(district,key));
CREATE TABLE dispatch_request(district text PRIMARY KEY);
)SQL";
const std::string chaves = std::string(criarChaves) + R"SQL(
INSERT INTO station_values VALUES ('Z2','online'),('E1','maintenance'),('E9','online'),('S4','offline');
INSERT INTO district_keys VALUES ('east','Z2'),('east','E1'),('south','E9'),('south','S4');
INSERT INTO dispatch_request VALUES ('east');
)SQL";
const std::string chavesAlternativas = std::string(criarChaves) + R"SQL(
INSERT INTO station_values VALUES ('N4','offline'),('P3','maintenance'),('N9','online'),('S8','online');
INSERT INTO district_keys VALUES ('hill','N9'),('hill','S8'),('pier','P3'),('pier','N4');
INSERT INTO dispatch_request VALUES ('pier');
)SQL";
}

Missao prepararModeloHorizonte(int etapa) {
    if (etapa == 0) {
        return {
            .titulo = texto("Registro de estação em um documento", "A station record in one document"),
            .tema = texto("Modelo de documentos com JSONB", "Document model with JSONB"),
            .personagem = "Íris",
            .fala = {},
            .licao = texto("Quando a estação é lida como uma unidade, um documento guarda medições e metadados juntos em JSONB. Sintaxe em PostgreSQL: doc #>> '{location,district}' extrai um caminho aninhado como texto (retornando NULL se faltar uma chave); e doc @> '{\"recovery\":{\"enabled\":true}}'::jsonb testa se o documento contém exatamente aquele fragmento JSON, respeitando níveis e tipos (true booleano difere da string \"true\").",
                           "When a station is read as a unit, one JSONB document stores readings and metadata together. PostgreSQL syntax: doc #>> '{location,district}' extracts a nested path as text (returning NULL if a key is missing); and doc @> '{\"recovery\":{\"enabled\":true}}'::jsonb tests whether the document contains that exact JSON fragment, preserving nesting and value types (Boolean true differs from string \"true\")."),
            .objetivo = texto("Liste station e o distrito em location.district das estações cujo campo recovery.enabled tem o valor booleano true. Inclua estações elegíveis sem distrito. Ordene por station.",
                              "List station and its location.district for stations where recovery.enabled is the Boolean true. Include eligible stations with no district. Sort by station."),
            .dados = "  station_docs(station, doc)",
            .dica = texto("Use doc #>> '{location,district}' no SELECT e doc @> com o fragmento de recovery no WHERE.",
                          "Use doc #>> '{location,district}' in SELECT and doc @> with the recovery fragment in WHERE."),
            .exemplo = R"SQL(SELECT station, doc #>> '{location,district}' AS district
FROM station_docs WHERE doc @> '{"recovery":{"enabled":true}}'::jsonb ORDER BY station;)SQL",
            .seed = documentos,
            .seedAlternativo = documentosAlternativos,
            .verificacao = {},
            .recompensa = texto("Íris recupera o estado das estações em documentos com estruturas diferentes.",
                                "Iris retrieves the station records from documents with different shapes."),
            .consulta = true,
            .ordemImporta = true,
        };
    }
    return {
        .titulo = texto("A segunda forma de encontrar uma estação", "A second way to find a station"),
        .tema = texto("Chave-valor e acesso por distrito", "Key-value and lookup by district"),
        .personagem = "Íris",
        .fala = {},
        .licao = texto("Num armazenamento chave-valor, a chave é o endereço do valor. Se o valor é opaco e o serviço só busca pela chave, uma busca por distrito exige outro caminho. Esta bancada representa um índice secundário mantido pela aplicação. A partir do distrito, ele devolve as chaves para consultar no armazenamento principal.",
                       "In a key-value store, the key is the value's address. When the value is opaque and the store only looks up keys, a district search needs another access path. This workbench represents an application-maintained secondary index. Given a district, it returns keys to look up in the primary store."),
        .objetivo = texto("Comece pelo distrito em dispatch_request, busque suas chaves em district_keys e devolva key e value de station_values. Ordene pela chave.",
                          "Start from the district in dispatch_request, find its keys in district_keys, and return key and value from station_values. Sort by key."),
        .dados = "  dispatch_request(district) · district_keys(district, key) · station_values(key, value)",
        .dica = texto("A primeira junção usa district e a segunda usa key.",
                      "Join on district first, then on key."),
        .exemplo = R"SQL(SELECT v.key, v.value FROM dispatch_request
JOIN district_keys USING (district) JOIN station_values AS v USING (key) ORDER BY v.key;)SQL",
        .seed = chaves,
        .seedAlternativo = chavesAlternativas,
        .verificacao = {},
        .recompensa = texto("A busca por distrito reaproveita a mesma fonte de valores.",
                            "The district search reuses the same source of values."),
        .consulta = true,
        .ordemImporta = true,
    };
}
