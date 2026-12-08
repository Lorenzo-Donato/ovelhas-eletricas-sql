#include "nucleo/modelo.hpp"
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

constexpr std::array<LicaoGenesis, 10> pt{{
    {"O fecho da Cidade",
     "A → B diz que conhecer A determina B. A dependência composta {A, B} → C só vale quando os dois atributos já são conhecidos. Por exemplo, com A → B e {A, B} → C, o fecho de {A} cresce de {A} para {A, B} e depois para {A, B, C}. Em PostgreSQL, arrays ajudam a guardar esse conjunto em uma linha da recursão: ARRAY(SELECT col FROM ...) constrói um array a partir de uma subconsulta; a || b concatena dois arrays; ARRAY['A','B'] <@ attrs retorna true quando todos os elementos da esquerda estão contidos em attrs; unnest(attrs) abre o array de volta em linhas; e cardinality(attrs) conta quantos elementos o array possui.",
     "Liste em uma coluna o fecho dos atributos de start_attributes sob as regras em dependencies. Cada regra exige todos os atributos do array source e acrescenta target. Inclua os atributos iniciais, mostre cada atributo uma vez e ordene pelo nome.",
     "Na âncora, forme o array dos atributos iniciais. Em cada passo, use source <@ attrs, acrescente os alvos e ordene os atributos distintos. UNION encerra a recursão quando o array não cresce. Use UNNEST no maior conjunto para devolver uma linha por atributo.",
     "Cobre separa o que uma inscrição determina do que precisa ser registrado ao lado dela."},
    {"Dois nomes para o mesmo registro",
     "Uma chave candidata determina toda a linha e perde essa propriedade se você tirar qualquer uma de suas colunas. Uma delas pode virar PRIMARY KEY. As demais continuam sendo candidatas e podem ser impostas por UNIQUE em colunas obrigatórias. Nesta Cidade, o crachá se repete entre bairros. Dentro de cada bairro ele é único.",
     "Na tabela registry, preserve os registros e a chave primária id. Adicione duas restrições UNIQUE. Uma deve garantir a unicidade de notebook. A outra deve garantir a unicidade do par (district, badge). Rode /checar.",
     "Use ALTER TABLE registry ADD UNIQUE para cada conjunto de colunas. Faça o teste mental com um crachá igual em dois bairros diferentes.",
     "Cada registro tem três formas de identificação, e o mesmo número de crachá pode existir em outro bairro."},
    {"As frequências do Pântano",
     "Trate cada canal como um fato independente quando a aplicação precisa pesquisar ou atualizar canais individualmente. Uma linha por par rádio e canal deixa esse fato acessível por uma chave composta. Em PostgreSQL, unnest(array) transforma um array em linhas; combinado com CROSS JOIN LATERAL unnest(r.channels) AS c(channel), a função enxerga a coluna r.channels de cada linha de radios (e rádios com array vazio simplesmente não geram linhas na junção, sem perderem seu registro em radios).",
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
    {"A regra que a decomposição perdeu",
     "Na forma normal de Boyce–Codd (BCNF), todo determinante de uma dependência não trivial é uma superchave. Em (probe, channel, orbit), a órbita determina o canal, mas várias sondas usam a mesma órbita. Separar orbit_channels e probe_orbits elimina esse problema e preserva a junção dos dados originais. As duas tabelas, porém, podem admitir novos pares que violam (probe, channel) → orbit.",
     "Junte as duas tabelas e liste os pares (probe, channel) com mais de uma órbita distinta. Ordene por sonda e canal.",
     "Use JOIN pela coluna orbit, depois GROUP BY probe, channel e HAVING COUNT(DISTINCT orbit) > 1.",
     "Íris comprovou que a junção sem perda e a preservação de dependências são garantias diferentes."},
    {"O terceiro vínculo",
     "A 5FN considera dependências de junção que podem envolver três ou mais projeções. Considere entregas (route, courier, permit). A regra proposta diz que qualquer trio é válido quando seus três pares existem. Se a junção dos pares inventa uma entrega, este conjunto refuta a regra. Um conjunto sem linhas extras ainda precisa da regra de negócio para justificar a decomposição.",
     "Em deliveries, forme as projeções (route, courier), (route, permit) e (courier, permit). Liste os trios (route, courier, permit) que as três projeções permitem, mas que deliveries não registra. Ordene pelas três colunas.",
     "Junte os dois primeiros pares pela rota e o terceiro por entregador e autorização. Use EXCEPT para remover os trios existentes.",
     "Íris identifica quais entregas precisam manter o vínculo entre os três atributos."},
    {"Divisão na álgebra relacional",
     "Na álgebra relacional, seleção (σ) vira WHERE, projeção (π) vira SELECT DISTINCT e diferença (−) vira EXCEPT. A divisão relacional (R ÷ S) encontra cada entidade ligada a TODOS os elementos de S: uma estação só entra se não existir nenhum protocolo obrigatório em required_protocols que falte para ela. Apenas contar protocolos em station_protocols falha quando a estação tem protocolos extras fora de required_protocols.",
     "Liste cada station em station_protocols que possui todos os protocolos listados em required_protocols (protocolos extras são permitidos). Mostre cada estação uma vez e ordene por station.",
     "Use duplo NOT EXISTS (não existe protocolo obrigatório ausente para aquela estação) ou junte station_protocols com required_protocols e use GROUP BY station HAVING COUNT(DISTINCT protocol) = (SELECT COUNT(*) FROM required_protocols).",
     "A divisão relacional separa cobertura completa de simples volume de linhas."},
    {"Escolha da decomposição: 3FN vs BCNF",
     "No Arquivo de Íris, vimos que a decomposição BCNF de (probe, channel, orbit) perdeu a imposição de (probe, channel) → orbit. Quando a aplicação precisa garantir as duas dependências (orbit → channel e (probe, channel) → orbit) só com restrições do banco, uma decomposição 3FN com chave estrangeira composta preserva ambas sem perda de dados: orbit_channels(orbit PK, channel NOT NULL, UNIQUE (orbit, channel)) impõe orbit → channel, e probe_assignments(probe, channel, orbit) com PK (probe, channel) e FK (orbit, channel) → orbit_channels(orbit, channel) impõe as duas regras.",
     "Migre raw_assignments para orbit_channels(orbit text PRIMARY KEY, channel text NOT NULL, UNIQUE (orbit, channel)) e probe_assignments(probe text NOT NULL, channel text NOT NULL, orbit text NOT NULL, PRIMARY KEY (probe, channel), FOREIGN KEY (orbit, channel) REFERENCES orbit_channels(orbit, channel)). Migre todos os registros e rode /checar.",
     "Insira primeiro os pares distintos (orbit, channel) em orbit_channels e depois todos os registros em probe_assignments.",
     "Íris escolhe 3FN com chave estrangeira composta: ambas as dependências ficam garantidas no próprio SGBD."},
    {"Desnormalização controlada",
     "Desnormalizar é trocar custo de escrita por leitura mais rápida, nunca aceitar deriva entre tabelas. Mantenha ledger_entries como fonte de verdade normalizada e atualize sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL) automaticamente com uma função de gatilho e um trigger. Sintaxe em PostgreSQL: CREATE FUNCTION nome() RETURNS trigger LANGUAGE plpgsql AS $$ BEGIN DELETE FROM sector_totals; INSERT INTO sector_totals SELECT sector, SUM(charge) FROM ledger_entries GROUP BY sector; RETURN NULL; END; $$; seguida de CREATE TRIGGER trg_nome AFTER INSERT OR UPDATE OR DELETE ON ledger_entries FOR EACH STATEMENT EXECUTE FUNCTION nome();. Trade-off: reconstruir toda a tabela de resumo simplifica este laboratório didático, mas em produção com alto volume ou escritas concorrentes gera contenção e costuma ser trocado por atualizações incrementais (com bloqueio por setor) ou materialização assíncrona.",
     "Crie sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL), popule-a com os totais atuais de ledger_entries e instale um trigger em ledger_entries que mantenha sector_totals idêntica a SELECT sector, SUM(charge) FROM ledger_entries GROUP BY sector após qualquer INSERT, UPDATE ou DELETE. Rode /checar.",
     "Crie a tabela sector_totals, faça o INSERT inicial agrupado por sector, defina uma função RETURNS trigger que reconstrua sector_totals e associe-a com CREATE TRIGGER ... AFTER INSERT OR UPDATE OR DELETE ON ledger_entries FOR EACH STATEMENT EXECUTE FUNCTION ....",
     "O resumo acelerado acompanha cada inserção, troca de setor e remoção sem perder consistência com o livro-razão."},
}};

constexpr std::array<LicaoGenesis, pt.size()> en{{
    {"The city's closure",
     "A → B says knowing A determines B. The composite dependency {A, B} → C requires both attributes. Given A → B and {A, B} → C, the closure of {A} grows to {A, B} and then to {A, B, C}. In PostgreSQL, arrays let you carry that set in one recursive row: ARRAY(SELECT col FROM ...) builds an array from a subquery; a || b concatenates two arrays; ARRAY['A','B'] <@ attrs returns true when every element on the left is contained in attrs; unnest(attrs) expands an array back into rows; and cardinality(attrs) counts its elements.",
     "List the closure of start_attributes under the rules in dependencies. Each rule requires every attribute in the source array and adds target. Include the starting attributes, return each attribute once, and sort by name.",
     "Start with an array of initial attributes. In each step, use source <@ attrs, add the targets, then sort the distinct attributes. UNION stops the recursion when the array stops growing. Use UNNEST on the largest set to return one row per attribute.",
     "Cobre separates the facts an inscription determines from those that must be recorded separately."},
    {"Two names for the same record",
     "A candidate key determines the entire row, and every column in the key is necessary. One candidate can become the PRIMARY KEY. Use UNIQUE over required columns to enforce the other candidates. In this city a badge number can repeat across districts. Within a district it is unique.",
     "Keep the records and the primary key id in registry. Add two UNIQUE constraints, one on notebook and one on the pair (district, badge). Run /check.",
     "Use ALTER TABLE registry ADD UNIQUE for each set of columns. Check mentally that two districts can use the same badge number.",
     "Each record has three identifiers, and districts can reuse a badge number."},
    {"The swamp frequencies",
     "Store a channel as an independent fact when the application needs to search or change channels separately. One row per radio and channel gives that fact a composite key. In PostgreSQL, unnest(array) expands an array into rows; paired with CROSS JOIN LATERAL unnest(r.channels) AS c(channel), the function reads r.channels for each row of radios (and radios with an empty array simply emit zero rows without being removed from radios).",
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
    {"The rule the decomposition lost",
     "In Boyce–Codd normal form (BCNF), every determinant of a nontrivial dependency is a superkey. In (probe, channel, orbit), an orbit determines the channel, but several probes share an orbit. Splitting the data into orbit_channels and probe_orbits fixes that issue and preserves the join of the original data. The two tables can still accept new pairs that violate (probe, channel) → orbit.",
     "Join the two tables and list each (probe, channel) pair with more than one distinct orbit. Sort by probe and channel.",
     "JOIN on orbit, then use GROUP BY probe, channel and HAVING COUNT(DISTINCT orbit) > 1.",
     "Iris showed that a lossless join and dependency preservation are different guarantees."},
    {"The third link",
     "Fifth normal form considers join dependencies that can involve three or more projections. Consider deliveries (route, courier, permit). The proposed rule says a delivery is valid whenever its three pairs exist. If joining the pairs invents a delivery, this dataset disproves the rule. A dataset with no extra rows still needs the business rule to justify the decomposition.",
     "From deliveries, project (route, courier), (route, permit), and (courier, permit). List the (route, courier, permit) triples licensed by all three projections and missing from deliveries. Sort by all three columns.",
     "Join the first two pairs on route and the third on both courier and permit. Use EXCEPT to remove existing triples.",
     "Iris identifies which deliveries need to keep the link between all three attributes."},
    {"Division in relational algebra",
     "In relational algebra, selection (σ) maps to WHERE, projection (π) to SELECT DISTINCT, and difference (−) to EXCEPT. Relational division (R ÷ S) finds every entity paired with ALL elements of S: a station qualifies only when no protocol in required_protocols is missing for it. Simply counting rows in station_protocols fails when a station carries extra protocols outside required_protocols.",
     "List every station in station_protocols that implements all protocols in required_protocols (extra protocols are allowed). Return each station once and sort by station.",
     "Use double NOT EXISTS (no required protocol is missing for that station) or join station_protocols with required_protocols and use GROUP BY station HAVING COUNT(DISTINCT protocol) = (SELECT COUNT(*) FROM required_protocols).",
     "Relational division distinguishes complete coverage from raw row counts."},
    {"Choosing a decomposition: 3NF vs BCNF",
     "In Iris's archive, splitting (probe, channel, orbit) into BCNF lost local enforcement of (probe, channel) → orbit. When the system must enforce both orbit → channel and (probe, channel) → orbit with database constraints alone, a dependency-preserving 3NF design with a composite foreign key keeps both rules losslessly: orbit_channels(orbit PK, channel NOT NULL, UNIQUE (orbit, channel)) enforces orbit → channel, and probe_assignments(probe, channel, orbit) with PK (probe, channel) and FK (orbit, channel) → orbit_channels(orbit, channel) enforces both.",
     "Migrate raw_assignments into orbit_channels(orbit text PRIMARY KEY, channel text NOT NULL, UNIQUE (orbit, channel)) and probe_assignments(probe text NOT NULL, channel text NOT NULL, orbit text NOT NULL, PRIMARY KEY (probe, channel), FOREIGN KEY (orbit, channel) REFERENCES orbit_channels(orbit, channel)). Migrate all records and run /check.",
     "Insert distinct (orbit, channel) pairs into orbit_channels first, then insert every row into probe_assignments.",
     "Iris chooses 3NF with a composite foreign key so the DBMS enforces both dependencies directly."},
    {"Controlled denormalization",
     "Denormalization trades write maintenance for faster reads, never accepting silent drift. Keep ledger_entries as the normalized source of truth and maintain sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL) automatically with a trigger function and trigger. PostgreSQL syntax: CREATE FUNCTION fn_name() RETURNS trigger LANGUAGE plpgsql AS $$ BEGIN DELETE FROM sector_totals; INSERT INTO sector_totals SELECT sector, SUM(charge) FROM ledger_entries GROUP BY sector; RETURN NULL; END; $$; followed by CREATE TRIGGER trg_name AFTER INSERT OR UPDATE OR DELETE ON ledger_entries FOR EACH STATEMENT EXECUTE FUNCTION fn_name();. Trade-off: rebuilding the whole summary table keeps this didactic lab concise, but in production under high volume or concurrent writes full recalculation causes contention and is usually replaced by incremental updates (locked per sector) or asynchronous materialization.",
     "Create sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL), load it with the current totals from ledger_entries, and install a trigger on ledger_entries that keeps sector_totals identical to SELECT sector, SUM(charge) FROM ledger_entries GROUP BY sector after any INSERT, UPDATE, or DELETE. Run /check.",
     "Create sector_totals, run the initial grouped INSERT, define a RETURNS trigger function that refreshes sector_totals, and attach it with CREATE TRIGGER ... AFTER INSERT OR UPDATE OR DELETE ON ledger_entries FOR EACH STATEMENT EXECUTE FUNCTION ....",
     "The read summary stays synchronized across inserts, sector moves, and deletes without drifting from the ledger."},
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
CREATE TABLE dependencies(source text[], target text, PRIMARY KEY(source,target));
)SQL";
// O primeiro conjunto contém um ciclo e um ramo desconectado. O segundo começa em mais de um atributo.
const std::string fechoPrincipal = std::string(inicioFecho) + R"SQL(
INSERT INTO start_attributes VALUES ('A');
INSERT INTO dependencies VALUES ('{A}','B'),('{A,B}','C'),('{C}','A'),('{B,C}','D'),('{A,X}','Z'),('{X}','Y');
)SQL";
const std::string fechoAlternativo = std::string(inicioFecho) + R"SQL(
INSERT INTO start_attributes VALUES ('P'),('T'),('Q');
INSERT INTO dependencies VALUES ('{P,Q}','R'),('{R,T}','S'),('{S}','Q'),('{P,V}','W');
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

constexpr auto criarOrbitas = R"SQL(
CREATE TABLE orbit_channels(orbit text PRIMARY KEY, channel text NOT NULL);
CREATE TABLE probe_orbits(probe text, orbit text REFERENCES orbit_channels(orbit), PRIMARY KEY(probe,orbit));
)SQL";
const std::string orbitasPrincipal = std::string(criarOrbitas) + R"SQL(
INSERT INTO orbit_channels VALUES ('o1','red'),('o2','red'),('o3','blue');
INSERT INTO probe_orbits VALUES ('p1','o1'),('p1','o2'),('p1','o3'),('p2','o1'),('p2','o3');
)SQL";
const std::string orbitasAlternativo = std::string(criarOrbitas) + R"SQL(
INSERT INTO orbit_channels VALUES ('o4','green'),('o5','yellow'),('o6','yellow'),('o7','green');
INSERT INTO probe_orbits VALUES ('p3','o4'),('p3','o7'),('p4','o5'),('p4','o6'),('p5','o4'),('p5','o5');
)SQL";

constexpr auto criarEntregas = R"SQL(
CREATE TABLE deliveries(route text, courier text, permit text, PRIMARY KEY(route,courier,permit));
)SQL";
const std::string entregasPrincipal = std::string(criarEntregas) + R"SQL(
INSERT INTO deliveries VALUES ('A','X','red'),('A','Y','blue'),('B','X','blue'),('A','Y','green');
)SQL";
const std::string entregasAlternativo = std::string(criarEntregas) + R"SQL(
INSERT INTO deliveries VALUES ('Lake','M','silver'),('Lake','N','gold'),('Hill','M','gold'),
 ('Hill','N','gold'),('Town','P','bronze'),('Town','Q','bronze');
)SQL";

constexpr auto criarProtocolos = R"SQL(
CREATE TABLE required_protocols(protocol text PRIMARY KEY);
CREATE TABLE station_protocols(station text, protocol text, PRIMARY KEY(station, protocol));
)SQL";
const std::string protocolosPrincipal = std::string(criarProtocolos) + R"SQL(
INSERT INTO required_protocols VALUES ('pulse'),('beacon'),('clock');
INSERT INTO station_protocols VALUES
 ('Alpha','pulse'),('Alpha','beacon'),('Alpha','clock'),('Alpha','extra'),
 ('Beta','pulse'),('Beta','beacon'),
 ('Gamma','pulse'),('Gamma','beacon'),('Gamma','clock'),
 ('Delta','extra'),('Delta','pulse'),('Delta','beacon');
)SQL";
const std::string protocolosAlternativo = std::string(criarProtocolos) + R"SQL(
INSERT INTO required_protocols VALUES ('sync'),('quorum');
INSERT INTO station_protocols VALUES
 ('East','sync'),('East','quorum'),
 ('West','sync'),('West','archive'),
 ('North','sync'),('North','quorum'),('North','archive'),
 ('South','quorum');
)SQL";

constexpr auto criarAtribuicoes = R"SQL(
CREATE TABLE raw_assignments(probe text NOT NULL, channel text NOT NULL, orbit text NOT NULL, PRIMARY KEY(probe, channel));
INSERT INTO raw_assignments VALUES
 ('p1','red','o1'),('p1','blue','o3'),('p2','red','o2'),('p2','blue','o3');
)SQL";

constexpr auto criarRazao = R"SQL(
CREATE TABLE ledger_entries(id integer PRIMARY KEY, sector text NOT NULL, charge integer NOT NULL);
INSERT INTO ledger_entries VALUES (1,'North',10),(2,'North',15),(3,'South',20);
)SQL";

const std::array<ExerciciosGenesis, pt.size()> exercicios{{
    {"  start_attributes(attr) · dependencies(source text[], target text)",
     fechoPrincipal,
     R"SQL(WITH RECURSIVE closure(attrs) AS (
    SELECT ARRAY(SELECT attr FROM start_attributes ORDER BY attr)
    UNION
    SELECT ARRAY(
        SELECT DISTINCT attr
        FROM unnest(c.attrs || ARRAY(
            SELECT target FROM dependencies WHERE source <@ c.attrs
        )) AS new_attrs(attr)
        ORDER BY attr
    )
    FROM closure c
)
SELECT unnest(attrs) AS attr
FROM (SELECT attrs FROM closure ORDER BY cardinality(attrs) DESC LIMIT 1) AS complete
ORDER BY attr;)SQL", {}, fechoAlternativo},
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
       EXISTS (SELECT FROM keys WHERE contype = 'u' AND cols = ARRAY(SELECT x FROM unnest(ARRAY['badge','district']) AS x ORDER BY x COLLATE "C"))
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
              WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname) = ARRAY(SELECT x FROM unnest(ARRAY['channel','radio_id']) AS x ORDER BY x COLLATE "C"))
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
    {"  orbit_channels(orbit, channel) · probe_orbits(probe, orbit)", orbitasPrincipal,
     R"SQL(SELECT probe, channel
FROM probe_orbits JOIN orbit_channels USING (orbit)
GROUP BY probe, channel
HAVING COUNT(DISTINCT orbit) > 1
ORDER BY probe, channel;)SQL", {}, orbitasAlternativo},
    {"  deliveries(route, courier, permit)", entregasPrincipal,
     R"SQL(WITH route_courier AS (SELECT DISTINCT route, courier FROM deliveries),
     route_permit AS (SELECT DISTINCT route, permit FROM deliveries),
     courier_permit AS (SELECT DISTINCT courier, permit FROM deliveries)
SELECT route, courier, permit
FROM route_courier JOIN route_permit USING (route)
JOIN courier_permit USING (courier, permit)
EXCEPT
SELECT route, courier, permit FROM deliveries
ORDER BY route, courier, permit;)SQL", {}, entregasAlternativo},
    {"  required_protocols(protocol) · station_protocols(station, protocol)", protocolosPrincipal,
     R"SQL(SELECT s.station
FROM (SELECT DISTINCT station FROM station_protocols) AS s
WHERE NOT EXISTS (
    SELECT 1 FROM required_protocols r
    WHERE NOT EXISTS (
        SELECT 1 FROM station_protocols sp
        WHERE sp.station = s.station AND sp.protocol = r.protocol
    )
)
ORDER BY s.station;)SQL", {}, protocolosAlternativo},
    {"  raw_assignments(probe, channel, orbit)", criarAtribuicoes,
     R"SQL(CREATE TABLE orbit_channels(orbit text PRIMARY KEY, channel text NOT NULL, UNIQUE (orbit, channel));
CREATE TABLE probe_assignments(
    probe text NOT NULL,
    channel text NOT NULL,
    orbit text NOT NULL,
    PRIMARY KEY (probe, channel),
    FOREIGN KEY (orbit, channel) REFERENCES orbit_channels(orbit, channel)
);
INSERT INTO orbit_channels SELECT DISTINCT orbit, channel FROM raw_assignments;
INSERT INTO probe_assignments SELECT probe, channel, orbit FROM raw_assignments;)SQL",
     R"SQL(WITH expected(probe, channel, orbit) AS (
    VALUES ('p1','red','o1'),('p1','blue','o3'),('p2','red','o2'),('p2','blue','o3')
)
SELECT
  EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
          WHERE c.conrelid = to_regclass('orbit_channels') AND c.contype = 'p' AND a.attname = 'orbit')
  AND EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('orbit_channels')
              AND attname = 'channel' AND attnotnull AND atttypid = 'text'::regtype)
  AS "Defina orbit_channels com chave em orbit",
  EXISTS (SELECT FROM pg_constraint c WHERE c.conrelid = to_regclass('probe_assignments') AND c.contype = 'p'
          AND ARRAY(SELECT a.attname::text FROM pg_attribute a
                    WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname)
              = ARRAY(SELECT x FROM unnest(ARRAY['channel','probe']) AS x ORDER BY x COLLATE "C"))
  AS "Imponha (probe, channel) como chave de probe_assignments",
  EXISTS (SELECT FROM pg_constraint c
          WHERE c.conrelid = to_regclass('probe_assignments') AND c.confrelid = to_regclass('orbit_channels')
            AND c.contype = 'f' AND c.convalidated
            AND ARRAY(SELECT a.attname::text || '=' || b.attname::text
                      FROM unnest(c.conkey, c.confkey) AS k(src, dst)
                      JOIN pg_attribute a ON a.attrelid = c.conrelid AND a.attnum = k.src
                      JOIN pg_attribute b ON b.attrelid = c.confrelid AND b.attnum = k.dst ORDER BY a.attname)
                = ARRAY(SELECT x FROM unnest(ARRAY['channel=channel','orbit=orbit']) AS x ORDER BY x COLLATE "C"))
  AS "Garanta que (orbit, channel) exista em orbit_channels",
  (SELECT COUNT(*) FROM probe_assignments) = 4
  AND NOT EXISTS (SELECT * FROM expected EXCEPT ALL SELECT probe, channel, orbit FROM probe_assignments)
  AS "Migre todos os pares sem perdas";)SQL"},
    {"  ledger_entries(id, sector, charge)", criarRazao,
     R"SQL(CREATE TABLE sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL);
INSERT INTO sector_totals SELECT sector, SUM(charge)::integer FROM ledger_entries GROUP BY sector;
CREATE FUNCTION sync_sector_totals() RETURNS trigger LANGUAGE plpgsql AS $$
BEGIN
    DELETE FROM sector_totals;
    INSERT INTO sector_totals SELECT sector, SUM(charge)::integer FROM ledger_entries GROUP BY sector;
    RETURN NULL;
END;
$$;
CREATE TRIGGER trg_sync_sector_totals
AFTER INSERT OR UPDATE OR DELETE ON ledger_entries
FOR EACH STATEMENT EXECUTE FUNCTION sync_sector_totals();)SQL",
     R"SQL(CREATE FUNCTION pg_temp.resumo_confere() RETURNS boolean LANGUAGE sql AS $$
    SELECT NOT EXISTS (
        (SELECT sector, SUM(charge)::integer AS total_charge FROM ledger_entries GROUP BY sector
         EXCEPT ALL SELECT sector, total_charge FROM sector_totals)
        UNION ALL
        (SELECT sector, total_charge FROM sector_totals
         EXCEPT ALL SELECT sector, SUM(charge)::integer AS total_charge FROM ledger_entries GROUP BY sector)
    );
$$;
CREATE FUNCTION pg_temp.provar_resumo() RETURNS boolean LANGUAGE plpgsql AS $$
BEGIN
    IF NOT pg_temp.resumo_confere() THEN
        RETURN false;
    END IF;
    INSERT INTO ledger_entries VALUES (901, 'East', 30);
    IF NOT pg_temp.resumo_confere() THEN
        RETURN false;
    END IF;
    UPDATE ledger_entries SET charge = 45 WHERE id = 901;
    IF NOT pg_temp.resumo_confere() THEN
        RETURN false;
    END IF;
    UPDATE ledger_entries SET sector = 'North' WHERE id = 901;
    IF NOT pg_temp.resumo_confere() THEN
        RETURN false;
    END IF;
    DELETE FROM ledger_entries WHERE id = 3;
    RETURN pg_temp.resumo_confere();
END;
$$;
SELECT
  EXISTS (SELECT FROM pg_class WHERE oid = to_regclass('sector_totals') AND relkind = 'r')
  AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
              WHERE c.conrelid = to_regclass('sector_totals') AND c.contype = 'p' AND a.attname = 'sector')
  AND EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('sector_totals')
              AND attname = 'total_charge' AND attnotnull AND atttypid = 'integer'::regtype)
  AS "Crie a tabela sector_totals com chave em sector",
  (SELECT COUNT(*) FROM ledger_entries) = 3
  AND pg_temp.resumo_confere()
  AS "Mantenha ledger_entries e popule os totais iniciais",
  pg_temp.provar_resumo()
  AS "Sincronize sector_totals após INSERT, UPDATE e DELETE";)SQL"},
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
