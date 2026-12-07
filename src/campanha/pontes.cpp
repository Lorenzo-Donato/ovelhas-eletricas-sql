#include "campanha/pontes.hpp"
#include "i18n/idioma.hpp"

#include <array>

namespace {
constexpr std::string_view esquema = R"SQL(
CREATE TABLE bridges(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE crossings(id integer PRIMARY KEY, bridge_id integer NOT NULL REFERENCES bridges(id),
                       sheep_count integer NOT NULL);
CREATE TABLE inspections(id integer PRIMARY KEY, bridge_id integer REFERENCES bridges(id),
                         passed boolean NOT NULL);
)SQL";

constexpr std::string_view original = R"SQL(
INSERT INTO bridges VALUES (1,'North'), (2,'South'), (3,'Pier'), (4,'Hill');
INSERT INTO crossings VALUES (1,1,12), (2,1,12), (3,2,7), (4,2,9), (5,4,4);
INSERT INTO inspections VALUES (1,1,true), (2,1,true), (3,1,false), (4,2,false),
                               (5,3,true), (6,NULL,true);
)SQL";

constexpr std::string_view alternativo = R"SQL(
INSERT INTO bridges VALUES (10,'Harbor'), (20,'Spur'), (30,'East'), (40,'West'), (50,'Dike');
INSERT INTO crossings VALUES (1,10,6), (2,10,6), (3,10,14), (4,20,11), (5,30,8), (6,30,4);
INSERT INTO inspections VALUES (1,10,true), (2,10,true), (3,10,true), (4,20,true),
                               (5,30,false), (6,30,false), (7,NULL,true);
)SQL";

struct EtapaHidra {
    std::string_view titulo;
    std::string_view tema;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view recompensa;
};

constexpr std::array<EtapaHidra, etapasDaHidra> pt{{
    {"O laudo que falta",
     "Junção externa",
     "Comece pela lista completa de pontes. Uma ponte sem laudo aprovado também precisa aparecer no relatório.",
     "Mostre name e o número de inspeções aprovadas (passed) de cada ponte. Inclua pontes com zero aprovações e ordene por name.",
     "Preserve bridges com LEFT JOIN e filtre as aprovações em ON. Conte uma coluna que venha da inspeção.",
     "Oito prende a primeira cabeça. O relatório voltou a mostrar as pontes sem laudo aprovado."},
    {"Travessias sem aval",
     "Existência e ausência",
     "Cada linha do resultado representa uma ponte. A quantidade de travessias só importa para distinguir zero de pelo menos uma.",
     "Liste name das pontes que registraram pelo menos uma travessia e nenhuma inspeção aprovada. Mostre cada ponte uma vez e ordene por name.",
     "Use EXISTS para testar as travessias e NOT EXISTS para testar as aprovações. Correlacione os dois testes pelo ID da ponte.",
     "Cobre isola a segunda cabeça. Cada ponte que precisa de vistoria aparece uma vez no rádio."},
    {"O rebanho multiplicado",
     "Granularidade e fan-out",
     "Duas travessias e três laudos da mesma ponte podem produzir seis pares. Some as travessias na granularidade original para preservar cada registro.",
     "Mostre name, o total de ovelhas que cruzaram e o total de inspeções aprovadas de cada ponte, nessa ordem. Use zero quando faltar uma das contagens e ordene por name.",
     "Some as travessias por ponte e conte as aprovações por ponte em consultas separadas. Cruze os totais com bridges depois de agregar.",
     "Íris fecha os três caminhos falsos. O número de ovelhas no relatório coincide com o das travessias."},
}};

constexpr std::array<EtapaHidra, etapasDaHidra> en{{
    {"The missing clearance",
     "Outer join",
     "Start with the full list of bridges. A bridge without clearance still belongs in the report.",
     "Show name and the number of passed inspections for each bridge. Include bridges with zero passes and sort by name.",
     "Keep every bridge with a LEFT JOIN and filter for passes in ON. Count a column from the inspection.",
     "Oito pins the first head. The report shows bridges without clearance again."},
    {"Crossings without clearance",
     "Existence and absence",
     "One row in the result represents one bridge. The crossing count only matters to distinguish zero from at least one.",
     "List name for bridges with at least one crossing and zero passed inspections. Show each bridge once and sort by name.",
     "Use EXISTS to test for crossings and NOT EXISTS to test for passes. Correlate both tests by bridge ID.",
     "Cobre isolates the second head. Every bridge that needs an inspection appears once on the radio."},
    {"The multiplied flock",
     "Grain and fan-out",
     "Two crossings and three inspections for the same bridge can produce six pairs. Sum the crossings at their original grain to preserve each record.",
     "Show name, the total number of sheep that crossed, and the total number of passed inspections for every bridge, in that order. Use zero for missing totals and sort by name.",
     "Sum the crossings by bridge and count passed inspections by bridge in separate queries. Join their totals to bridges after aggregating.",
     "Iris closes all three false paths. The number of sheep in the report matches the crossing records."},
}};

constexpr std::array<std::string_view, etapasDaHidra> solucoes{
    R"SQL(SELECT b.name, COUNT(i.id) AS passes
FROM bridges AS b LEFT JOIN inspections AS i ON i.bridge_id = b.id AND i.passed
GROUP BY b.id, b.name ORDER BY b.name;)SQL",
    R"SQL(SELECT b.name FROM bridges AS b
WHERE EXISTS (SELECT 1 FROM crossings AS c WHERE c.bridge_id = b.id)
  AND NOT EXISTS (SELECT 1 FROM inspections AS i WHERE i.bridge_id = b.id AND i.passed)
ORDER BY b.name;)SQL",
    R"SQL(WITH crossing_totals AS (
    SELECT bridge_id, SUM(sheep_count) AS sheep FROM crossings GROUP BY bridge_id
), inspection_totals AS (
    SELECT bridge_id, COUNT(*) AS passes FROM inspections WHERE passed GROUP BY bridge_id
)
SELECT b.name, COALESCE(c.sheep, 0) AS sheep, COALESCE(i.passes, 0) AS passes
FROM bridges AS b
LEFT JOIN crossing_totals AS c ON c.bridge_id = b.id
LEFT JOIN inspection_totals AS i ON i.bridge_id = b.id
ORDER BY b.name;)SQL",
};
}

Missao prepararEtapaHidra(int etapa) {
    const auto& objetivo = (idiomaAtual() == Idioma::portugues ? pt : en).at(etapa);
    return {
        .titulo = objetivo.titulo,
        .tema = objetivo.tema,
        .personagem = "Cobre",
        .fala = texto("Cada cabeça da Hidra distorce uma parte do registro das pontes.",
                      "Each of the Hydra's heads distorts part of the bridge records."),
        .licao = objetivo.licao,
        .objetivo = objetivo.objetivo,
        .dados = "  bridges(id, name) · crossings(id, bridge_id, sheep_count) · inspections(id, bridge_id, passed)",
        .dica = objetivo.dica,
        .exemplo = solucoes.at(etapa),
        .seed = std::string(esquema) + std::string(original),
        .seedAlternativo = std::string(esquema) + std::string(alternativo),
        .verificacao = {},
        .recompensa = objetivo.recompensa,
        .consulta = true,
        .ordemImporta = true,
    };
}

std::string dadosProceduraisHidra(std::uint32_t semente) {
    const auto cargaRepetida = std::to_string(1 + semente % 97);
    const auto totalInspecoes = std::to_string(2 + semente % 4);
    return std::string(esquema)
        + "\nINSERT INTO bridges VALUES (101,'Causeway'), (102,'Viaduct'), (103,'Bank'), (104,'Isle');\n"
        + "INSERT INTO crossings VALUES (1,101," + cargaRepetida + "), (2,101," + cargaRepetida + "), (3,102,13);\n"
        + "INSERT INTO inspections SELECT n, 101, true FROM generate_series(1," + totalInspecoes + ") AS s(n);\n"
        + "INSERT INTO inspections VALUES (101,102,false), (102,NULL,true), (103,104,true);\n";
}
