#include "campanha/modelo.hpp"
#include "i18n/idioma.hpp"

#include <array>

namespace {
struct LicaoGenesis {
    std::string_view titulo;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view recompensa;
};

constexpr std::array<LicaoGenesis, 5> pt{{
    {"O fecho da Cidade",
     "A dependência A → B diz que conhecer A determina B. O fecho de um conjunto contém seus atributos iniciais e tudo que eles determinam. Se A determina B e B determina C, o fecho de A contém A, B e C. Se B também determina A, o conjunto de atributos continua o mesmo. Numa CTE recursiva, UNION descarta atributos já encontrados, encerrando a busca mesmo com ciclos.",
     "Liste em uma coluna os atributos do fecho de start_attributes pelas dependências de uma coluna em dependencies. Inclua os atributos iniciais, mostre cada atributo uma vez e ordene pelo nome.",
     "Na âncora, leia start_attributes. No passo recursivo, encontre dependências cujo source já está no fecho e acrescente target. Use UNION entre as duas etapas.",
     "Cobre separa o que uma inscrição determina do que precisa ser registrado ao lado dela."},
    {"Dois nomes para o mesmo registro",
     "Uma chave candidata determina toda a linha e perde essa propriedade se você tirar qualquer uma de suas colunas. Uma delas pode virar PRIMARY KEY. As demais continuam sendo candidatas e podem ser impostas por UNIQUE em colunas obrigatórias. Nesta Cidade, o crachá se repete entre bairros. Dentro de cada bairro ele é único.",
     "Na tabela registry, preserve os registros e a chave primária id. Adicione duas restrições UNIQUE. Uma deve garantir a unicidade de notebook. A outra deve garantir a unicidade do par (district, badge). Rode /checar.",
     "Use ALTER TABLE registry ADD UNIQUE para cada conjunto de colunas. Faça o teste mental com um crachá igual em dois bairros diferentes.",
     "Cada registro tem três formas de identificação, e o mesmo número de crachá pode existir em outro bairro."},
    {"As frequências do Pântano",
     "Trate cada canal como um fato independente quando a aplicação precisa pesquisar ou atualizar canais individualmente. Uma linha por par rádio e canal deixa esse fato acessível por uma chave composta. UNNEST lê um array como linhas. O passo também evita repetir descrição do rádio em cada canal, pois a descrição depende apenas do ID do rádio.",
     "Crie radio_channels(radio_id integer, channel text). Use o par como chave primária e faça radio_id referenciar radios(id). Transfira cada canal distinto de radios para a tabela nova, preservando os rádios sem canal na tabela original. Rode /checar.",
     "Use INSERT INTO radio_channels SELECT DISTINCT r.id, c.channel FROM radios r CROSS JOIN LATERAL unnest(r.channels) AS c(channel).",
     "Os rádios sem frequência continuam no inventário, e uma frequência repetida aparece uma vez por rádio."},
    {"A escala da Catedral",
     "Cada turno determina o posto, e o posto determina o bairro. A dependência do bairro em relação ao turno é transitiva. Para remover a repetição mantendo essa informação, guarde o bairro junto do posto e ligue o turno ao posto. A junção pelas chaves deve remontar a escala original sem perda nem multiplicação.",
     "Migre legacy_shifts para posts(code text PRIMARY KEY, district text NOT NULL) e post_shifts(id integer PRIMARY KEY, inspector text NOT NULL, post_code text NOT NULL). Faça post_code referenciar posts(code). Preserve todos os turnos e bairros. Rode /checar.",
     "Insira primeiro os postos distintos, depois os turnos. Para conferir antes de /checar, junte as duas tabelas pelo código do posto e compare com legacy_shifts.",
     "A Catedral pode corrigir o bairro de um posto em uma linha e reconstruir todas as escalas."},
    {"O Deus da Redundância",
     "O Deus afirma que os sinais e as vigílias de cada rebanho são independentes. Se isso for verdade, as projeções (flock, beacon) e (flock, watch) podem ser reunidas sem inventar fatos. Essa ideia sustenta a decomposição por dependências multivaloradas na 4FN. Quando as combinações dependem umas das outras, você precisa preservar o vínculo original.",
     "Em dispatches, liste os rebanhos para os quais juntar as duas projeções por flock criaria pelo menos um trio (flock, beacon, watch) ausente de dispatches. Mostre cada flock uma vez e ordene pelo código.",
     "Monte as duas projeções com DISTINCT e junte por flock. Compare os trios produzidos aos originais com EXCEPT ou NOT EXISTS.",
     "O Deus só pode apagar vínculos quando consegue reconstruir os fatos. Os rebanhos marcados recuperam seus registros."},
}};

constexpr std::array<LicaoGenesis, 5> en{{
    {"The city's closure",
     "The dependency A → B says knowing A determines B. A set's closure includes its starting attributes and everything they determine. If A determines B and B determines C, the closure of A contains A, B and C. A cycle back to A adds no new attribute. In a recursive CTE, UNION removes duplicates and stops the search when there is nothing new to add.",
     "List the closure of start_attributes under the single-column dependencies in dependencies. Include the starting attributes, return each attribute once, and sort by name.",
     "Read start_attributes in the anchor. In the recursive step, find dependencies whose source is already in the closure and add target. Use UNION between the steps.",
     "Cobre separates the facts an inscription determines from those that must be recorded separately."},
    {"Two names for the same record",
     "A candidate key determines the entire row, and every column in the key is necessary. One candidate can become the PRIMARY KEY. Use UNIQUE over required columns to enforce the other candidates. In this city a badge number can repeat across districts. Within a district it is unique.",
     "Keep the records and the primary key id in registry. Add two UNIQUE constraints, one on notebook and one on the pair (district, badge). Run /check.",
     "Use ALTER TABLE registry ADD UNIQUE for each set of columns. Check mentally that two districts can use the same badge number.",
     "Each record has three identifiers, and districts can reuse a badge number."},
    {"The swamp frequencies",
     "Store a channel as an independent fact when the application needs to search or change channels separately. One row per radio and channel gives that fact a composite key. UNNEST reads an array as rows. The radio description belongs with the radio ID and can stay in the radio table.",
     "Create radio_channels(radio_id integer, channel text) with the pair as its primary key and radio_id referencing radios(id). Copy each distinct channel from radios into the new table and keep radios with no channels in the original table. Run /check.",
     "Use INSERT INTO radio_channels SELECT DISTINCT r.id, c.channel FROM radios r CROSS JOIN LATERAL unnest(r.channels) AS c(channel).",
     "Radios with no channels stay in the inventory, and a repeated frequency appears once per radio."},
    {"The cathedral roster",
     "Each shift determines the post, and the post determines its district. The shift determines the district transitively. Store each district with its post and link the shift to that post. Joining by the keys must rebuild the original roster and keep exactly the original rows.",
     "Migrate legacy_shifts to posts(code text PRIMARY KEY, district text NOT NULL) and post_shifts(id integer PRIMARY KEY, inspector text NOT NULL, post_code text NOT NULL). Make post_code reference posts(code). Preserve every shift and district. Run /check.",
     "Insert distinct posts first, then insert the shifts. To check your work, join the two tables by post code and compare with legacy_shifts.",
     "The cathedral can fix a post's district in one row and reconstruct every roster."},
    {"The God of Redundancy",
     "The God claims that beacons and watches are independent for every flock. If they are, joining the (flock, beacon) and (flock, watch) projections recreates the original facts. This is the idea behind decomposing multivalued dependencies in 4NF. When the combinations depend on one another, the original link carries information.",
     "From dispatches, list the flocks where joining those projections by flock would produce at least one (flock, beacon, watch) triple absent from dispatches. Return each flock once and sort by code.",
     "Build both projections with DISTINCT and join them by flock. Compare the generated triples with the original triples using EXCEPT or NOT EXISTS.",
     "The God may erase a link only when it can rebuild the facts. The flagged flocks get their records back."},
}};

struct ExerciciosGenesis {
    std::string_view dados;
    std::string_view seed;
    std::string_view exemplo;
    std::string_view verificacao;
    std::string_view alternativo = {};
};

constexpr auto inicioFecho = R"SQL(
CREATE TABLE start_attributes(attr text PRIMARY KEY);
CREATE TABLE dependencies(source text, target text, PRIMARY KEY(source,target));
)SQL";
// O primeiro conjunto contém um ciclo e um ramo desconectado. O segundo começa em mais de um atributo.
const std::string fechoPrincipal = std::string(inicioFecho) + R"SQL(
INSERT INTO start_attributes VALUES ('A');
INSERT INTO dependencies VALUES ('A','B'),('B','C'),('C','A'),('C','D'),('X','Z');
)SQL";
const std::string fechoAlternativo = std::string(inicioFecho) + R"SQL(
INSERT INTO start_attributes VALUES ('P'),('T'),('Q');
INSERT INTO dependencies VALUES ('P','R'),('R','Q'),('Q','S'),('V','W');
)SQL";

constexpr auto criarDespachos = R"SQL(CREATE TABLE dispatches(flock text, beacon text, watch text, PRIMARY KEY(flock,beacon,watch));
)SQL";
const std::string despachosPrincipal = std::string(criarDespachos) + R"SQL(
INSERT INTO dispatches VALUES ('N','red','first'),('N','blue','second'),('S','red','first'),('S','red','second'),
 ('S','blue','first'),('S','blue','second'),('T','red','first');
)SQL";
const std::string despachosAlternativo = std::string(criarDespachos) + R"SQL(
INSERT INTO dispatches VALUES ('V','sun','dawn'),('V','sun','noon'),('V','moon','dawn'),
 ('X','sun','dawn'),('X','sun','noon'),('Y','sun','dawn'),('Y','moon','noon'),('Y','sun','dusk');
)SQL";

const std::array<ExerciciosGenesis, pt.size()> exercicios{{
    {"  start_attributes(attr) · dependencies(source, target)",
     fechoPrincipal,
     R"SQL(WITH RECURSIVE closure(attr) AS (
    SELECT attr FROM start_attributes
    UNION
    SELECT d.target FROM dependencies d JOIN closure c ON c.attr = d.source
)
SELECT attr FROM closure ORDER BY attr;)SQL", {}, fechoAlternativo},
    {"  registry(id, district, badge, notebook)",
     R"SQL(CREATE TABLE registry(id integer PRIMARY KEY, district text NOT NULL, badge integer NOT NULL, notebook text NOT NULL);
INSERT INTO registry VALUES (1,'N',11,'a'),(2,'S',11,'b'),(3,'S',20,'c');)SQL",
     R"SQL(ALTER TABLE registry ADD UNIQUE (notebook), ADD UNIQUE (district, badge);)SQL",
     R"SQL(WITH keys AS (
    SELECT c.contype, ARRAY(SELECT a.attname::text FROM pg_attribute a
       WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname) AS cols
    FROM pg_constraint c WHERE c.conrelid = 'registry'::regclass
), expected(id, district, badge, notebook) AS (VALUES (1,'N',11,'a'),(2,'S',11,'b'),(3,'S',20,'c'))
SELECT EXISTS (SELECT FROM keys WHERE contype = 'p' AND cols = ARRAY['id'])
       AS "Preserve a chave primária do cadastro",
       EXISTS (SELECT FROM keys WHERE contype = 'u' AND cols = ARRAY['notebook'])
       AS "Imponha unicidade em notebook",
       EXISTS (SELECT FROM keys WHERE contype = 'u' AND cols = ARRAY['badge','district'])
       AS "Imponha unicidade no par bairro e crachá",
       (SELECT COUNT(*) FROM registry) = 3 AND NOT EXISTS (
           SELECT * FROM expected EXCEPT ALL SELECT id, district, badge, notebook FROM registry)
       AS "Preserve os registros";)SQL"},
    {"  radios(id, description, channels)",
     R"SQL(CREATE TABLE radios(id integer PRIMARY KEY, description text NOT NULL, channels text[] NOT NULL);
INSERT INTO radios VALUES (1,'Fog',ARRAY['AM','AM','FM']), (2,'Pier',ARRAY['FM','SW']), (3,'Reed',ARRAY[]::text[]);)SQL",
     R"SQL(CREATE TABLE radio_channels(radio_id integer REFERENCES radios(id), channel text, PRIMARY KEY (radio_id, channel));
INSERT INTO radio_channels SELECT DISTINCT r.id, c.channel FROM radios r CROSS JOIN LATERAL unnest(r.channels) AS c(channel);)SQL",
     R"SQL(WITH expected(radio_id, channel) AS (VALUES (1,'AM'),(1,'FM'),(2,'FM'),(2,'SW'))
SELECT EXISTS (SELECT FROM pg_constraint c WHERE c.conrelid = 'radio_channels'::regclass AND c.contype = 'p'
    AND ARRAY(SELECT a.attname::text FROM pg_attribute a
              WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname) = ARRAY['channel','radio_id'])
    AS "Identifique cada par rádio e canal",
    EXISTS (SELECT FROM pg_constraint c
            JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
            JOIN pg_attribute b ON b.attrelid = c.confrelid AND c.confkey = ARRAY[b.attnum]
            WHERE c.contype = 'f' AND c.convalidated AND c.conrelid = 'radio_channels'::regclass
              AND c.confrelid = 'radios'::regclass AND a.attname = 'radio_id' AND b.attname = 'id')
    AS "Ligue cada canal ao seu rádio",
    (SELECT COUNT(*) FROM radio_channels) = 4 AND NOT EXISTS (SELECT * FROM expected EXCEPT ALL SELECT radio_id, channel FROM radio_channels)
    AS "Retenha cada canal uma vez por rádio",
    (SELECT COUNT(*) FROM radios) = 3 AND EXISTS (SELECT FROM radios WHERE id = 3 AND cardinality(channels) = 0)
    AS "Preserve o rádio sem canal";)SQL"},
    {"  legacy_shifts(id, inspector, post_code, district)",
     R"SQL(CREATE TABLE legacy_shifts(id integer PRIMARY KEY, inspector text NOT NULL, post_code text NOT NULL, district text NOT NULL);
INSERT INTO legacy_shifts VALUES (1,'Duna','A','North'),(2,'Lume','A','North'),(3,'Lume','B','East'),(4,'Iris','C','East');)SQL",
     R"SQL(CREATE TABLE posts(code text PRIMARY KEY, district text NOT NULL);
CREATE TABLE post_shifts(id integer PRIMARY KEY, inspector text NOT NULL, post_code text NOT NULL REFERENCES posts(code));
INSERT INTO posts SELECT DISTINCT post_code, district FROM legacy_shifts;
INSERT INTO post_shifts SELECT id, inspector, post_code FROM legacy_shifts;)SQL",
     R"SQL(WITH expected(id, inspector, post_code, district) AS (
    VALUES (1,'Duna','A','North'),(2,'Lume','A','North'),(3,'Lume','B','East'),(4,'Iris','C','East')
), rebuilt AS (SELECT sh.id, sh.inspector, sh.post_code, p.district FROM post_shifts sh JOIN posts p ON p.code = sh.post_code)
SELECT EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
               WHERE c.conrelid = 'posts'::regclass AND c.contype = 'p' AND a.attname = 'code')
    AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
               WHERE c.conrelid = 'post_shifts'::regclass AND c.contype = 'p' AND a.attname = 'id')
    AS "Defina as chaves dos postos e turnos",
    EXISTS (SELECT FROM pg_constraint c
            JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
            JOIN pg_attribute b ON b.attrelid = c.confrelid AND c.confkey = ARRAY[b.attnum]
            WHERE c.contype = 'f' AND c.convalidated AND c.conrelid = 'post_shifts'::regclass
              AND c.confrelid = 'posts'::regclass AND a.attname = 'post_code' AND b.attname = 'code')
    AS "Ligue cada turno ao seu posto",
    (SELECT COUNT(*) FROM posts) = 3 AND (SELECT COUNT(*) FROM post_shifts) = 4
    AND (SELECT COUNT(*) FROM rebuilt) = 4 AND NOT EXISTS (SELECT * FROM expected EXCEPT ALL SELECT * FROM rebuilt)
    AS "Reconstrua todos os registros originais sem perdas";)SQL"},
    {"  dispatches(flock, beacon, watch)", despachosPrincipal,
     R"SQL(WITH beacons AS (SELECT DISTINCT flock, beacon FROM dispatches),
        watches AS (SELECT DISTINCT flock, watch FROM dispatches),
        spurious AS (
            SELECT b.flock, b.beacon, w.watch FROM beacons b JOIN watches w USING (flock)
            EXCEPT SELECT flock, beacon, watch FROM dispatches
        )
SELECT DISTINCT flock FROM spurious ORDER BY flock;)SQL", {}, despachosAlternativo},
}};
}

Missao prepararCapituloGenesis(int etapa) {
    const auto& licao = (idiomaAtual() == Idioma::portugues ? pt : en).at(etapa);
    const auto& exercicio = exercicios.at(etapa);
    const bool consulta = exercicio.verificacao.empty();
    return {
        .titulo = licao.titulo,
        .tema = texto("Modelagem relacional", "Relational design"),
        .personagem = texto("Íris", "Iris"),
        .fala = {},
        .licao = licao.licao,
        .objetivo = licao.objetivo,
        .dados = exercicio.dados,
        .dica = licao.dica,
        .exemplo = exercicio.exemplo,
        .seed = std::string(exercicio.seed),
        .seedAlternativo = std::string(exercicio.alternativo),
        .verificacao = exercicio.verificacao,
        .recompensa = licao.recompensa,
        .consulta = consulta,
        .ordemImporta = consulta,
        .perfil = consulta ? PerfilLaboratorio::consulta : PerfilLaboratorio::modelagem,
    };
}
