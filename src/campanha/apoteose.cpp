#include "campanha/apoteose.hpp"
#include "i18n/idioma.hpp"

namespace {
constexpr std::string_view esquema = R"SQL(
CREATE TABLE stations(id integer PRIMARY KEY);
CREATE TABLE votes(station integer NOT NULL REFERENCES stations, version integer NOT NULL,
                   replica text NOT NULL, charge integer NOT NULL);
)SQL";
const std::string inicial = std::string(esquema) + R"SQL(
INSERT INTO stations VALUES (1),(2),(3),(4);
INSERT INTO votes VALUES (1,1,'A',20),(1,1,'B',20),(1,2,'A',45),(1,2,'A',45),(1,2,'B',40),
 (2,1,'B',32),(2,1,'C',32),(2,2,'A',37),(2,2,'C',37),(3,1,'A',16),(3,1,'A',16);
)SQL";
const std::string alternativo = std::string(esquema) + R"SQL(
INSERT INTO stations VALUES (5),(6),(7),(8),(9);
INSERT INTO votes VALUES (5,1,'A',14),(5,1,'B',14),(5,3,'A',60),(5,3,'A',60),(5,3,'C',60),
 (6,1,'B',20),(6,2,'A',26),(6,2,'C',27),(7,2,'A',80),(7,2,'B',80),(7,3,'A',90),
 (8,1,'A',2),(8,1,'B',2),(8,1,'C',2);
)SQL";

Missao conciliar() {
    return {
        .titulo = texto("Cidade dos Sonhos", "City of Dreams"),
        .tema = texto("Conciliação por quórum", "Quorum reconciliation"),
        .personagem = "Nuvem",
        .fala = texto("«As três torres mandaram votos atrasados. Reconstrua apenas o que elas chegaram a confirmar.»",
                      "“The three towers sent delayed votes. Rebuild the readings they managed to confirm.”"),
        .licao = texto("Uma confirmação pede dois votos de réplicas distintas para a mesma estação, versão e carga. Uma retransmissão da réplica A continua sendo um único voto. Agrupe os votos com HAVING COUNT(DISTINCT replica) >= 2 em uma CTE, numere as versões confirmadas com ROW_NUMBER() OVER (PARTITION BY station ORDER BY version DESC) e faça LEFT JOIN a partir de stations para manter estações sem confirmação com NULL.",
                       "Confirmation takes two distinct replicas voting for the same station, version and charge. A retransmission from replica A is still one vote. Group votes with HAVING COUNT(DISTINCT replica) >= 2 in a CTE, rank confirmed versions with ROW_NUMBER() OVER (PARTITION BY station ORDER BY version DESC), and LEFT JOIN onto stations so unconfirmed stations appear with NULL."),
        .objetivo = texto("Retorne id, versão confirmada mais recente e carga de cada estação. Deixe versão e carga NULL para estações sem uma confirmação. Ordene por id.",
                          "Return id, latest confirmed version and charge for each station. Use NULL for version and charge when there is no confirmation. Sort by id."),
        .dados = "  stations(id) · votes(station, version, replica, charge)",
        .dica = texto("Monte uma relação com HAVING COUNT(DISTINCT replica) >= 2. Num segundo passo, escolha a última versão e faça LEFT JOIN a partir de stations.",
                      "Use HAVING COUNT(DISTINCT replica) >= 2. Then choose the latest version and LEFT JOIN it onto stations."),
        .exemplo = R"SQL(WITH confirmed AS (
    SELECT station, version, charge FROM votes
    GROUP BY station, version, charge HAVING COUNT(DISTINCT replica) >= 2
), ranked AS (
    SELECT *, ROW_NUMBER() OVER (PARTITION BY station ORDER BY version DESC) AS position FROM confirmed
)
SELECT s.id, r.version, r.charge FROM stations s LEFT JOIN ranked r ON r.station = s.id AND r.position = 1
ORDER BY s.id;)SQL",
        .seed = inicial,
        .seedAlternativo = alternativo,
        .verificacao = {},
        .recompensa = texto("Nuvem só devolve à cidade leituras confirmadas. Os ausentes continuam visíveis no relatório.",
                             "Nuvem returns confirmed readings to the city. Missing readings stay visible in the report."),
        .consulta = true,
        .ordemImporta = true,
    };
}

Missao restaurar() {
    return {
        .titulo = texto("Deus dos Dados", "God of Data"),
        .tema = texto("Restauração idempotente", "Idempotent recovery"),
        .personagem = "Oito",
        .fala = texto("«O pacote de recuperação chegou duas vezes. O livro tem de terminar do mesmo jeito.»",
                      "“The recovery packet arrived twice. The ledger must end up in the same state.”"),
        .licao = texto("Idempotência significa que repetir uma operação deixa o mesmo estado lógico. Uma versão recebida só pode avançar o registro. No PostgreSQL, INSERT INTO tabela SELECT ... ON CONFLICT (chave) DO UPDATE SET col = EXCLUDED.col WHERE EXCLUDED.version > tabela.version permite referenciar a linha que tentou entrar via EXCLUDED e aplicar o UPDATE somente quando a condição do WHERE for verdadeira.",
                       "Idempotence means repeating an operation leaves the same logical state. An incoming version can only advance the record. In PostgreSQL, INSERT INTO target SELECT ... ON CONFLICT (key) DO UPDATE SET col = EXCLUDED.col WHERE EXCLUDED.version > target.version lets you reference the incoming row via EXCLUDED and update only when the WHERE predicate holds."),
        .objetivo = texto("Aplique os registros de recovered a ledger. Insira estações ausentes e só atualize uma estação existente se a versão recebida for maior. Preserve as demais linhas e mantenha station como chave primária. Rode /checar.",
                          "Apply recovered to ledger. Insert missing stations and update an existing station only when the incoming version is newer. Preserve the other rows and keep station as the primary key. Run /check."),
        .dados = "  ledger(station, version, charge) · recovered(station, version, charge)",
        .dica = texto("Use ON CONFLICT (station) DO UPDATE e compare EXCLUDED.version com ledger.version no WHERE do UPDATE.",
                      "Use ON CONFLICT (station) DO UPDATE and compare EXCLUDED.version with ledger.version in the UPDATE's WHERE."),
        .exemplo = R"SQL(INSERT INTO ledger SELECT * FROM recovered
ON CONFLICT (station) DO UPDATE SET version = EXCLUDED.version, charge = EXCLUDED.charge
WHERE EXCLUDED.version > ledger.version;)SQL",
        .seed = R"SQL(CREATE TABLE ledger(station int PRIMARY KEY, version int NOT NULL, charge int NOT NULL);
CREATE TABLE recovered(station int PRIMARY KEY, version int NOT NULL, charge int NOT NULL);
INSERT INTO ledger VALUES (1,1,20),(2,3,61),(3,4,42),(5,1,1);
INSERT INTO recovered VALUES (1,2,35),(2,2,50),(3,4,99),(4,1,9);)SQL",
        .seedAlternativo = {},
        .verificacao = R"SQL(WITH expected(station,version,charge) AS (VALUES (1,2,35),(2,3,61),(3,4,42),(4,1,9),(5,1,1))
SELECT EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
               WHERE c.conrelid = 'ledger'::regclass AND c.contype = 'p' AND a.attname = 'station')
       AS "Preserve a chave primária do livro",
       (SELECT COUNT(*) FROM ledger) = 5 AND NOT EXISTS (SELECT * FROM expected EXCEPT ALL SELECT station,version,charge FROM ledger)
       AS "Restaure as leituras sem sobrescrever versões confirmadas";)SQL",
        .recompensa = texto("Oito fecha o livro. A cidade sabe quais leituras pode usar e onde ainda existe silêncio.",
                             "Oito closes the ledger. The city knows which readings it can use and where silence remains."),
        .perfil = PerfilLaboratorio::manipulacao,
    };
}
}

Missao prepararEtapaApoteose(int etapa) {
    return etapa == 0 ? conciliar() : restaurar();
}
