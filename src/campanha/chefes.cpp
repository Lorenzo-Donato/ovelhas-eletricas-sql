#include "campanha/chefes.hpp"
#include "campanha/roteiro.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <cctype>
#include <deque>
#include <stdexcept>
#include <utility>

namespace {
using namespace encontro;
Chefe pasto(Idioma idioma) {
    const Roteiro r{idioma, {"A Ovelha Anômala", "The Anomalous Sheep"},
        {"Mal o último crachá do pasto acende, a cerca range e uma silhueta de lã aparece dos dois lados do portão ao mesmo tempo. Cada passo dela dispara duas leituras diferentes no contador. Oito segura a tranca com o ombro: «Se essa ovelha atravessar sem conferência, o portão vai trancar o rebanho aqui dentro. Separe os crachás sem sinal e escolha quem guia a fila.»",
         "Barely has the pasture's last badge lit up when the fence groans and a wool silhouette appears on both sides of the gate at once. Every step triggers two conflicting readings on the counter. Oito braces the latch with her shoulder: “If that sheep crosses unchecked, the gate will lock the flock inside. Separate the unread badges and pick who leads the line.”"}};
    auto identificar = consulta(r.objetivo(
        {"Crachás sem sinal", "Badges with no signal"},
        {"«Se passar um crachá sem leitura, o contador vai abrir o portão duas vezes.»",
         "“If an unread badge goes through, the counter will open the gate twice.”"},
        {"Retorne apenas o id de cada crachá com tag NULL.", "Return only the id of every badge with a NULL tag."},
        "badges(id, tag, charge)",
        {"Use IS NULL para identificar uma leitura ausente.", "Use IS NULL to identify a missing reading."},
        "SELECT id FROM badges WHERE tag IS NULL;",
        {"Oito recolhe os crachás sem sinal. Eles saem da lista de candidatas a guia. "
         "Nuvem pergunta: «Você vem atrás de mim?» Oito responde: «Atrás de quem levar o sinal.»",
         "Oito collects the unread badges. Their owners drop out of the list of possible guides. "
         "Nuvem asks, “Will you follow me?” Oito says, “I'll follow whoever carries the signal.”"},
        {"WHERE / IS NULL", "WHERE / IS NULL"},
        {"Para isolar registros com um campo ausente, teste a coluna com IS NULL no WHERE e projete apenas a coluna pedida no SELECT.",
         "To isolate rows with a missing value, test the column with IS NULL in WHERE and project only the requested column in SELECT."},
        {"SELECT id FROM (VALUES (1, 'a'), (2, NULL)) AS v(id, rotulo) WHERE rotulo IS NULL;",
         "SELECT id FROM (VALUES (1, 'a'), (2, NULL)) AS v(id, label) WHERE label IS NULL;"},
        {"SELECT id escolhe apenas o identificador e WHERE tag IS NULL retém somente os crachás sem leitura.",
         "SELECT id projects only the identifier and WHERE tag IS NULL keeps only unread badges."}),
         "quarantine");
    identificar.efeito += " DELETE FROM badges WHERE id IN (SELECT id FROM quarantine);";

    return r.confronto({"A guia atravessa com o rebanho. Dessa vez, o contador toca uma vez só.",
                        "The guide leads the flock through. This time, the counter rings once."}, R"SQL(
CREATE TABLE badges (id integer PRIMARY KEY, tag text, charge integer NOT NULL);
INSERT INTO badges VALUES
 (100*@+1,'copper',6), (100*@+2,NULL,40), (100*@+3,'cloud',8),
 (100*@+4,'dune',8+(@%2)*3), (100*@+5,CASE WHEN @=0 THEN 'spark' END,5);
)SQL", {
        std::move(identificar),
        consulta(r.objetivo(
            {"Escolha da guia", "Choosing a guide"},
            {"«A primeira a passar tem de carregar o sinal até a Estação.»",
             "“Whoever goes first has to carry the signal all the way to the Station.”"},
            {"Retorne apenas o id do crachá com maior charge na lista restante. Em caso de empate, escolha o menor id.",
             "Return only the id of the remaining badge with the highest charge. Break ties using the lowest id."},
            "badges(id, tag, charge)",
            {"Ordene por charge DESC e depois por id ASC. Pegue a primeira linha.",
             "Sort by charge DESC and then by id ASC. Take the first row."},
            "SELECT id FROM badges ORDER BY charge DESC, id LIMIT 1;",
            {"A guia dá o primeiro passo e o rebanho passa em fila.", "The guide takes the first step and the flock follows in single file."},
            {"ORDER BY / desempate / LIMIT 1", "ORDER BY / tie-breaking / LIMIT 1"},
            {"Quando dois registros empatam no primeiro critério (charge DESC), o segundo critério de ORDER BY (id ASC) desempata de modo determinístico antes que LIMIT 1 escolha a primeira linha.",
             "When two rows tie on the primary sort key (charge DESC), the second ORDER BY key (id ASC) breaks the tie deterministically before LIMIT 1 picks the top row."},
            {"SELECT id FROM (VALUES (10, 8), (4, 8), (7, 5)) AS v(id, valor) ORDER BY valor DESC, id ASC LIMIT 1;\n-- devolve 4.",
             "SELECT id FROM (VALUES (10, 8), (4, 8), (7, 5)) AS v(id, val) ORDER BY val DESC, id ASC LIMIT 1;\n-- returns 4."},
            {"ORDER BY charge DESC, id coloca a maior carga e o menor id no topo; LIMIT 1 devolve apenas a guia escolhida.",
             "ORDER BY charge DESC, id places the highest charge and lowest id first; LIMIT 1 returns only the chosen guide."}))
    });
}

Chefe estacao(Idioma idioma) {
    const Roteiro r{idioma, {"O Pastor de Três Cabeças", "The Three-Headed Shepherd"},
        {"Quando os quadros da Estação voltam a bater, os alto-falantes da plataforma estalam e uma figura de três cabeças toma a cabine de controle. Cada boca dita uma rota oposta para os mesmos setores, prendendo os trens sobre a água. Duna ergue os cartões de embarque acima do ruído: «Vamos confirmar quem realmente tem saída antes de cortar a cabeça que sequestrou o canal.»",
         "As the Station boards finally settle, the platform speakers crackle and a three-headed figure takes the control booth. Each mouth shouts a conflicting route for the same sectors, stranding the trains above the water. Duna holds the boarding cards above the din: “Let's confirm who actually has a way out before we cut off the head that hijacked the channel.”"}};
    auto pastor = r.confronto({"A cabeça que dominava a estação perde o canal. As outras duas finalmente deixam Duna falar.",
                        "The head controlling the Station loses its channel. The other two finally let Duna speak."}, R"SQL(
CREATE TABLE sectors (id integer PRIMARY KEY, head_id integer NOT NULL);
CREATE TABLE route_cards (sector_id integer REFERENCES sectors, status text NOT NULL);
INSERT INTO sectors
SELECT 100*@+n, 10*@+(n+1)/2 FROM generate_series(1,6) AS n;
INSERT INTO route_cards VALUES
 (100*@+1,'ready'), (100*@+2,'ready'), (100*@+3,'ready'), (100*@+3,'ready'),
 (100*@+4,CASE WHEN @%2=0 THEN 'blocked' ELSE 'ready' END),
 (100*@+2*(@%2)+2,'blocked');
)SQL", {
        consulta(r.objetivo(
            {"Rotas autorizadas", "Authorized routes"},
            {"«Confirme quem tem rota de saída antes de mexer no rádio.»", "“Confirm who has a way out before you touch the radio.”"},
            {"Junte sectors a route_cards e retorne, uma vez por setor, sector_id e head_id dos setores com pelo menos um cartão 'ready'.",
             "Join sectors to route_cards and return sector_id and head_id once per sector with at least one 'ready' card."},
            "sectors(id, head_id)\nroute_cards(sector_id, status)",
            {"Filtre os cartões por status. Um setor com dois cartões aparece duas vezes: agrupe por setor com GROUP BY, ou use SELECT DISTINCT, como no Eco da sala A. A ficha «DISTINCT · o que torna uma linha única» do Caderno (guia) compara os dois.",
             "Filter cards by status. A sector with two cards shows up twice: group by sector with GROUP BY, or use SELECT DISTINCT, as in room A's Echo. The «DISTINCT · what makes a row unique» card in the Notebook (guide) compares both."},
            "SELECT DISTINCT sec.id AS sector_id, sec.head_id FROM sectors sec JOIN route_cards rc ON rc.sector_id=sec.id WHERE rc.status='ready';",
            {"As rotas confirmadas aparecem em open_routes. Duna tira o fone. «Tem gente chamando de um setor que nem aparece na lista.»",
             "The confirmed routes appear in open_routes. Duna takes off her headset. “Someone's calling from a sector that isn't even on the list.”"},
            {"JOIN / SELECT DISTINCT ou GROUP BY", "JOIN / SELECT DISTINCT or GROUP BY"},
            {"Numa relação 1:N, um setor com dois cartões 'ready' aparece duas vezes no JOIN. Para devolver uma única linha por setor, você pode agrupar com GROUP BY sec.id, sec.head_id ou escrever SELECT DISTINCT sec.id, sec.head_id, que elimina linhas duplicadas na saída.",
             "In a 1:N join, a sector with two 'ready' cards produces two joined rows. To return one row per sector, either group with GROUP BY sec.id, sec.head_id or write SELECT DISTINCT sec.id, sec.head_id, which eliminates duplicate output rows."},
            {"SELECT DISTINCT par FROM (VALUES (1), (1), (2)) AS v(par);\n-- devolve 1 e 2, uma vez cada.",
             "SELECT DISTINCT k FROM (VALUES (1), (1), (2)) AS v(k);\n-- returns 1 and 2, once each."},
            {"JOIN combina cada setor aos seus cartões; WHERE rc.status = 'ready' filtra as rotas válidas e SELECT DISTINCT remove repetições.",
             "JOIN pairs each sector with its cards; WHERE rc.status = 'ready' keeps valid routes and SELECT DISTINCT removes duplicates."}), "open_routes"),
        consulta(r.objetivo(
            {"Setores expostos", "Exposed sectors"},
            {"«Quem ficou sem saída ainda precisa do aviso.»", "“Anyone left without an exit still needs a warning.”"},
            {"Use open_routes para retornar sector_id e head_id de todos os setores sem rota autorizada.",
             "Use open_routes to return sector_id and head_id for every sector without an authorized route."},
            "sectors(id, head_id)\nopen_routes(sector_id, head_id)",
            {"Preserve os setores com LEFT JOIN e filtre onde falta correspondência em open_routes.",
             "Preserve sectors with LEFT JOIN and filter for missing matches in open_routes."},
            "SELECT sec.id AS sector_id, sec.head_id FROM sectors sec LEFT JOIN open_routes rt ON rt.sector_id=sec.id WHERE rt.sector_id IS NULL;",
            {"Os setores que ainda dependem do rádio aparecem em exposed_sectors. Uma voz pede que Duna corte logo o canal. "
             "«Eu corto quando souber quem ainda precisa ouvir», ela diz.",
             "Sectors that still rely on the radio appear in exposed_sectors. A voice tells Duna to cut the channel. "
             "“I will when I know who still needs to hear us,” she says."},
            {"LEFT JOIN / ausência de correspondência", "LEFT JOIN / missing matches"},
            {"Imagine três setores A, B e C, com rota apenas em A. Procure a ausência partindo da lista dos três setores. Se você partir da lista de rotas, B e C nunca chegam ao resultado. Depois da junção, a chave da rota fica NULL para os setores sem par.",
             "Imagine three sectors A, B and C, with an open route only in A. Look for missing routes starting from the list of all three sectors. If you start with the routes, B and C never reach the result. After the join, the route key is NULL for unmatched sectors."},
            {"SELECT a.n FROM (VALUES (1), (2), (3)) AS a(n)\nLEFT JOIN (VALUES (1)) AS b(n) ON b.n = a.n WHERE b.n IS NULL;",
             "SELECT a.n FROM (VALUES (1), (2), (3)) AS a(n)\nLEFT JOIN (VALUES (1)) AS b(n) ON b.n = a.n WHERE b.n IS NULL;"},
            {"LEFT JOIN preserva todos os sectors; WHERE rt.sector_id IS NULL isola os setores que não entraram em open_routes.",
             "LEFT JOIN preserves all sectors; WHERE rt.sector_id IS NULL isolates sectors absent from open_routes."}), "exposed_sectors"),
        consulta(r.objetivo(
            {"Canal seguro para cortar", "A channel safe to cut"},
            {"«Corte só o canal de uma cabeça quando todos os setores dela tiverem saída.»",
             "“Cut a head's channel only when every one of its sectors has an exit.”"},
            {"Retorne apenas o head_id de cada cabeça que controla setores, mas tem zero setores em exposed_sectors.",
             "Return only the head_id of each head that controls sectors and has zero sectors in exposed_sectors."},
            "sectors(id, head_id)\nexposed_sectors(sector_id, head_id)",
            {"Agrupe todos os setores por head_id. HAVING COUNT da chave do lado opcional distingue zero de uma linha sem par.",
             "Group all sectors by head_id. HAVING COUNT of the key on the optional side distinguishes zero from an unmatched row."},
            "SELECT sec.head_id FROM sectors sec LEFT JOIN exposed_sectors ex ON ex.sector_id=sec.id GROUP BY sec.head_id HAVING COUNT(ex.sector_id)=0;",
            {"Duna muda os canais com o rebanho em segurança.", "Duna switches channels with the flock safely out."},
            {"LEFT JOIN / GROUP BY / HAVING COUNT(col) = 0", "LEFT JOIN / GROUP BY / HAVING COUNT(col) = 0"},
            {"COUNT(*) conta até linhas sem correspondência do LEFT JOIN (dando pelo menos 1). Já COUNT(ex.sector_id) ignora NULL e devolve 0 exatamente quando nenhum setor daquela cabeça está exposto.",
             "COUNT(*) counts unmatched LEFT JOIN rows too (yielding at least 1). COUNT(ex.sector_id) skips NULLs and returns 0 precisely when none of that head's sectors is exposed."},
            {"SELECT g FROM (VALUES ('H1', 1), ('H2', NULL::int)) AS v(g, exposto) GROUP BY g HAVING COUNT(exposto) = 0;",
             "SELECT g FROM (VALUES ('H1', 1), ('H2', NULL::int)) AS v(g, exp) GROUP BY g HAVING COUNT(exp) = 0;"},
            {"GROUP BY sec.head_id reúne todos os setores de cada cabeça; HAVING COUNT(ex.sector_id) = 0 garante zero setores expostos.",
             "GROUP BY sec.head_id gathers all sectors under each head; HAVING COUNT(ex.sector_id) = 0 requires zero exposed sectors."}))
    });
    return pastor;
}

Chefe oficina(Idioma idioma) {
    const Roteiro r{idioma, {"A Tesoura de Íris", "Íris's Shears"},
        {"Com os reparos da bancada concluídos, as lâminas gigantes da máquina de tosquia despencam no meio do corredor, tentando aparar todo o cadastro de uma só vez. Íris desliza por trás das baias com o martelo na boca: «A Tesoura só obedece a estruturas fechadas. Se montarmos baias com regras firmes, chaves íntegras e bilhetes conferidos, ela trava sozinha.»",
         "Once the bench repairs finish, the giant blades of the shearing machine slam down across the corridor, trying to trim the entire registry at once. Íris slips behind the pens with a hammer between her teeth: “The Shears only yield to tight structures. If we build pens with firm rules, sound keys, and verified notes, it will jam on its own.”"}};
    // Os três objetivos cobram as três salas do distrito: CREATE TABLE (G), chave
    // estrangeira com ALTER TABLE (H) e DML a partir de outra tabela (I). A tabela pens só
    // existe depois do CREATE TABLE do jogador: query_to_xml adia a leitura das linhas
    // para quando ela existir, e to_regclass consulta o catálogo sem erro.
    constexpr std::string_view cadastrar = "CREATE TABLE pens(code text PRIMARY KEY, slots integer NOT NULL CHECK (slots>0));\n"
                                           "INSERT INTO pens SELECT code, slots FROM pen_plans WHERE approved;";
    constexpr std::string_view mover = "ALTER TABLE flock ADD FOREIGN KEY (pen_code) REFERENCES pens(code);\n"
                                       "UPDATE flock AS fl SET pen_code=mv.code FROM moves AS mv WHERE mv.tag=fl.tag;";
    auto tesoura = r.confronto({"A última ovelha sai da área de corte. Íris desliga a tesoura pelo outro lado.",
                        "The last sheep leaves the cutting area. Íris shuts down the shears from the other side."}, R"SQL(
CREATE TABLE pen_plans(code text PRIMARY KEY, slots integer NOT NULL, approved boolean NOT NULL);
CREATE TABLE flock(tag text PRIMARY KEY, pen_code text);
CREATE TABLE moves(tag text PRIMARY KEY REFERENCES flock, code text NOT NULL);
INSERT INTO pen_plans VALUES ('north',2+(@%3),true), ('south',4,true), ('spare',2,true), ('broken',1,false);
INSERT INTO flock(tag) VALUES ('copper'), ('cloud'), ('dune'), ('spark');
INSERT INTO moves VALUES ('copper','north'), ('dune','south'), ('cloud','south');
)SQL", {
        alteracao(r.objetivo(
            {"Registro de baias", "Pen register"},
            {"«As fichas aprovadas já estão no armário. Abra apenas as baias que passaram na inspeção.»",
             "“The approved plans are in the cabinet. Open only pens that passed inspection.”"},
            {"Crie a tabela pens com code text como chave primária e slots integer obrigatório e maior que zero. "
             "Depois cadastre nela code e slots de todas e somente as baias aprovadas em pen_plans. Use /checar.",
             "Create the pens table with code text as its primary key and slots integer, required and greater than zero. "
             "Then insert the code and slots of every approved pen in pen_plans, and no others. Use /check."},
            "pen_plans(code, slots, approved)",
            {"CREATE TABLE com PRIMARY KEY, NOT NULL e CHECK. Em seguida, INSERT INTO ... SELECT copia as linhas que passaram no WHERE.",
             "CREATE TABLE with PRIMARY KEY, NOT NULL and CHECK. Then INSERT INTO ... SELECT copies the rows that pass the WHERE filter."}, cadastrar,
            {"O cadastro de pens foi aberto para o remanejamento. Faísca pergunta se já pode largar o portão. "
             "«Espera a última passar», diz Íris.",
             "The pens register now accepts transfers. Spark asks if she can let go of the gate. "
             "“Wait until the last one is through,” says Íris."},
            {"CREATE TABLE + INSERT INTO ... SELECT", "CREATE TABLE + INSERT INTO ... SELECT"},
            {"Depois de criar a tabela com PRIMARY KEY, NOT NULL e CHECK (slots > 0), copie as linhas aprovadas de uma vez trocando VALUES por uma consulta: INSERT INTO pens (code, slots) SELECT code, slots FROM pen_plans WHERE approved;",
             "After creating the table with PRIMARY KEY, NOT NULL and CHECK (slots > 0), copy all approved rows in one command by replacing VALUES with a query: INSERT INTO pens (code, slots) SELECT code, slots FROM pen_plans WHERE approved;"},
            {"-- Forma de cópia filtrada:\n-- CREATE TABLE destino (k text PRIMARY KEY, n integer NOT NULL CHECK (n > 0));\n-- INSERT INTO destino SELECT k, n FROM origem WHERE ok;",
             "-- Filtered copy shape:\n-- CREATE TABLE target (k text PRIMARY KEY, n integer NOT NULL CHECK (n > 0));\n-- INSERT INTO target SELECT k, n FROM source WHERE ok;"},
            {"CREATE TABLE define as restrições estruturais de pens; INSERT INTO pens SELECT ... WHERE approved popula apenas as baias inspecionadas.",
             "CREATE TABLE enforces pens' structural constraints; INSERT INTO pens SELECT ... WHERE approved populates only inspected pens."}),
            {"SELECT EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('pens') AND contype='p' AND pg_get_constraintdef(oid)='PRIMARY KEY (code)') "
             "AND EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('pens') AND attname='slots' AND atttypid='integer'::regtype AND attnotnull) "
             "AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('pens') AND contype='c' AND pg_get_expr(conbin, conrelid) IN ('(slots > 0)','(slots >= 1)','(0 < slots)')) AS \"Crie pens com code como chave e slots obrigatório e positivo\", "
             "CASE WHEN to_regclass('pens') IS NULL THEN false ELSE query_to_xml('SELECT (SELECT count(*) FROM pens) = (SELECT count(*) FROM pen_plans WHERE approved) "
             "AND NOT EXISTS (SELECT code, slots FROM pen_plans WHERE approved EXCEPT SELECT code, slots FROM pens) AS ok', false, false, '')::text LIKE '%<ok>true</ok>%' END AS \"Cadastre apenas as baias aprovadas com as capacidades do plano\";",
             "SELECT EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('pens') AND contype='p' AND pg_get_constraintdef(oid)='PRIMARY KEY (code)') "
             "AND EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('pens') AND attname='slots' AND atttypid='integer'::regtype AND attnotnull) "
             "AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('pens') AND contype='c' AND pg_get_expr(conbin, conrelid) IN ('(slots > 0)','(slots >= 1)','(0 < slots)')) AS \"Create pens with code as the key and slots required and positive\", "
             "CASE WHEN to_regclass('pens') IS NULL THEN false ELSE query_to_xml('SELECT (SELECT count(*) FROM pens) = (SELECT count(*) FROM pen_plans WHERE approved) "
             "AND NOT EXISTS (SELECT code, slots FROM pen_plans WHERE approved EXCEPT SELECT code, slots FROM pens) AS ok', false, false, '')::text LIKE '%<ok>true</ok>%' END AS \"Register exactly the approved pens and their planned capacities\";"},
            idioma, {"CREATE TABLE", "INSERT"}, cadastrar),
        alteracao(r.objetivo(
            {"Remanejamento", "Transfers"},
            {"«Mude a posição indicada nos bilhetes. Faísca está no portão e precisa ficar livre.»",
             "“Move the sheep listed on the slips. Spark is at the gate and needs to stay there.”"},
            {"Primeiro, ligue flock.pen_code a pens.code com uma chave estrangeira. Depois atualize pen_code em flock com a baia indicada por moves "
             "para cada tag. Deixe quem não tem bilhete com pen_code NULL. Use /checar.",
             "First, link flock.pen_code to pens.code with a foreign key. Then update pen_code in flock to the pen listed in moves for each tag. "
             "Leave pen_code NULL for sheep without a slip. Use /check."},
            "flock(tag, pen_code)\nmoves(tag, code)\npens(code, slots)",
            {"ALTER TABLE ... ADD FOREIGN KEY (pen_code) REFERENCES pens(code). Em UPDATE ... FROM, compare a tag da linha atual à tag do bilhete.",
             "ALTER TABLE ... ADD FOREIGN KEY (pen_code) REFERENCES pens(code). In UPDATE ... FROM, match the current row's tag to the slip's tag."}, mover,
            {"Os crachás agora registram a baia em que cada ovelha se encontra. Faísca grita do corredor: «Guardaram lugar pra mim?»",
             "The badges now show where each sheep is standing. Spark calls from the corridor, “Did you save me a spot?”"},
            {"ALTER TABLE ... FOREIGN KEY + UPDATE ... FROM", "ALTER TABLE ... FOREIGN KEY + UPDATE ... FROM"},
            {"Ligue a tabela existente com ALTER TABLE flock ADD FOREIGN KEY (pen_code) REFERENCES pens(code). "
             "Para aplicar vários bilhetes de uma vez a partir de moves, use UPDATE flock AS fl SET pen_code = mv.code FROM moves AS mv WHERE mv.tag = fl.tag; "
             "Quem não aparece em moves não passa no WHERE e conserva pen_code NULL.",
             "Link the existing table with ALTER TABLE flock ADD FOREIGN KEY (pen_code) REFERENCES pens(code). "
             "To apply multiple slips at once from moves, write UPDATE flock AS fl SET pen_code = mv.code FROM moves AS mv WHERE mv.tag = fl.tag; "
             "Any row absent from moves fails WHERE and keeps pen_code NULL."},
            {"-- Forma de UPDATE a partir de outra tabela:\n-- UPDATE destino d SET col = o.col FROM origem o WHERE o.chave = d.chave;",
             "-- Joined UPDATE shape:\n-- UPDATE target t SET col = s.col FROM source s WHERE s.key = t.key;"},
            {"A FOREIGN KEY impede apontar para baias inexistentes; UPDATE ... FROM moves atualiza só quem tem bilhete e mantém Faísca com NULL.",
             "FOREIGN KEY blocks invalid pen codes; UPDATE ... FROM moves updates only members with a slip and leaves Spark at NULL."}),
            {"SELECT EXISTS (SELECT FROM pg_constraint WHERE conrelid='flock'::regclass AND contype='f' AND confrelid='pens'::regclass) AS \"Ligue flock.pen_code a pens com uma chave estrangeira\", "
             "(SELECT count(*) FROM flock)=4 AND EXISTS (SELECT FROM flock WHERE tag='spark' AND pen_code IS NULL) AND NOT EXISTS (SELECT tag,code FROM moves EXCEPT SELECT tag,pen_code FROM flock) AS \"Aplique os três bilhetes e preserve Faísca no portão\";",
             "SELECT EXISTS (SELECT FROM pg_constraint WHERE conrelid='flock'::regclass AND contype='f' AND confrelid='pens'::regclass) AS \"Link flock.pen_code to pens with a foreign key\", "
             "(SELECT count(*) FROM flock)=4 AND EXISTS (SELECT FROM flock WHERE tag='spark' AND pen_code IS NULL) AND NOT EXISTS (SELECT tag,code FROM moves EXCEPT SELECT tag,pen_code FROM flock) AS \"Apply the three slips and leave Spark at the gate\";"},
            idioma, {"ALTER TABLE", "UPDATE"}, mover),
        consulta(r.objetivo(
            {"Espaço de manobra", "Room to maneuver"},
            {"«Se a última ovelha tiver de sair do portão, pra onde ela pode ir?»",
             "“If the last sheep has to leave the gate, where can she go?”"},
            {"Para cada baia com vaga, retorne code e o número de vagas. Preserve na contagem as baias sem ovelhas.",
             "For each pen with room, return code and the number of free slots. Include pens even if they have no sheep."},
            "pens(code, slots)\nflock(tag, pen_code)",
            {"Use LEFT JOIN, conte fl.tag e compare a contagem de cada baia com slots no HAVING.",
             "Use LEFT JOIN, count fl.tag and compare each pen's count against slots in HAVING."},
            "SELECT pn.code,pn.slots-COUNT(fl.tag) FROM pens pn LEFT JOIN flock fl ON fl.pen_code=pn.code GROUP BY pn.code,pn.slots HAVING COUNT(fl.tag)<pn.slots;",
            {"Faísca deixa o portão sabendo onde há espaço.", "Spark leaves the gate knowing where there's room."},
            {"LEFT JOIN / vagas restantes", "LEFT JOIN / remaining slots"},
            {"Parta de pens com LEFT JOIN flock para que baias vazias entrem na conta com COUNT(fl.tag) = 0. O número de vagas livres é pn.slots - COUNT(fl.tag), e HAVING COUNT(fl.tag) < pn.slots mantém as baias com espaço.",
             "Start from pens with LEFT JOIN flock so empty pens enter the calculation with COUNT(fl.tag) = 0. Free room is pn.slots - COUNT(fl.tag), and HAVING COUNT(fl.tag) < pn.slots keeps pens with space left."},
            {"SELECT codigo_b, cap - COUNT(ocupante) AS livres\nFROM (VALUES ('N', 2)) AS b(codigo_b, cap)\nLEFT JOIN (VALUES ('N', 'o1')) AS f(codigo_b, ocupante) USING (codigo_b)\nGROUP BY codigo_b, cap;",
             "SELECT b_id, cap - COUNT(member) AS free_room\nFROM (VALUES ('N', 2)) AS b(b_id, cap)\nLEFT JOIN (VALUES ('N', 's1')) AS f(b_id, member) USING (b_id)\nGROUP BY b_id, cap;"},
            {"LEFT JOIN preserva baias vazias, COUNT(fl.tag) conta apenas ocupantes reais e HAVING filtra onde ainda sobra vaga.",
             "LEFT JOIN preserves empty pens, COUNT(fl.tag) counts actual occupants, and HAVING keeps pens with free slots."}))
    });
    for (auto& etapa : tesoura.etapas) {
        etapa.missao.painel = PainelPedagogico::baias;
    }
    return tesoura;
}

Chefe arquivo(Idioma idioma) {
    const Roteiro r{idioma, {"O Arquivista", "The Archivist"},
        {"Os rolos do Arquivo param de repente e uma silhueta feita de carimbos e fichas dobradas emerge detrás das estantes. Tudo o que o Arquivista carimba vai direto para o rádio do pasto — e ele empilhou ordens de teste em cima das originais. Cobre empurra o terminal para você: «Tranque o que ele pode alterar, ensaie sem gravar lixo e só confirme quando o diário estiver limpo.»",
         "The Archive reels stop dead and a figure made of stamps and folded index cards steps out from behind the shelves. Everything the Archivist stamps goes straight to the pasture radio—and he has piled test orders on top of the originals. Cobre pushes the terminal toward you: “Lock down what he can change, rehearse without committing junk, and confirm only when the ledger is clean.”"}};
    constexpr std::string_view direitos = "GRANT SELECT ON orders TO guard; REVOKE UPDATE ON orders FROM guard;";
    return r.confronto({"Cobre lê a correção pelo rádio. Os rascunhos ficam no Arquivo.",
                        "Cobre reads the correction over the radio. The drafts stay in the Archive."}, R"SQL(
CREATE TABLE orders(id integer PRIMARY KEY, authorized boolean NOT NULL, status text NOT NULL);
INSERT INTO orders VALUES (1,true,'queued'),(2,false,'queued'),(3,true,'queued');
CREATE TABLE broadcast_log(order_id integer PRIMARY KEY REFERENCES orders, status text NOT NULL);
INSERT INTO broadcast_log VALUES (1,'queued');
GRANT UPDATE ON orders TO guard;
CREATE FUNCTION audit_order() RETURNS trigger LANGUAGE plpgsql AS $$
BEGIN
 IF NEW.id=2 AND NEW.status='test' THEN
   RAISE NOTICE 'order=test' USING ERRCODE='P0OV1';
 END IF;
 RETURN NEW;
END $$;
CREATE TRIGGER audit_order AFTER UPDATE ON orders FOR EACH ROW EXECUTE FUNCTION audit_order();
)SQL", {
        alteracao(r.objetivo(
            {"Permissão para ler", "Permission to read"},
            {"«O vigia precisa ler as fichas sem poder alterar a ordem pelo rádio.»",
             "“The guard needs to read the slips without being able to change the order over the radio.”"},
            {"Dê SELECT ao papel vigia em orders e retire o UPDATE desse papel. Use /checar.",
             "Grant SELECT on orders to the guard role and revoke its UPDATE privilege. Use /check."},
            "orders(id, authorized, status)",
            {"Use GRANT SELECT e REVOKE UPDATE na mesma tabela.", "Use GRANT SELECT and REVOKE UPDATE on the same table."},
            direitos, {"O vigia pode consultar os originais com a escrita bloqueada. "
                      "Cobre aponta para a luz vermelha do rádio. «Se acender, o Arquivo inteiro ouve. Vamos ensaiar antes.»",
                      "The guard can now consult the originals with writes locked out. "
                      "Cobre points to the radio's red light. “If that comes on, the whole Archive can hear us. Let's rehearse first.”"},
            {"DCL / GRANT SELECT e REVOKE UPDATE", "DCL / GRANT SELECT and REVOKE UPDATE"},
            {"Menor privilégio: GRANT SELECT ON orders TO guard libera a leitura e REVOKE UPDATE ON orders FROM guard retira a permissão de escrita.",
             "Least privilege: GRANT SELECT ON orders TO guard enables read access and REVOKE UPDATE ON orders FROM guard removes write access."},
            {"-- Forma DCL:\n-- GRANT SELECT ON tabela TO papel;\n-- REVOKE UPDATE ON tabela FROM papel;",
             "-- DCL shape:\n-- GRANT SELECT ON table TO role;\n-- REVOKE UPDATE ON table FROM role;"},
            {"GRANT autoriza a consulta das ordens pelo papel guard e REVOKE bloqueia qualquer alteração.",
             "GRANT lets the guard role read orders while REVOKE blocks modifications."}),
            {"SELECT has_table_privilege('guard','orders','SELECT') AND NOT has_table_privilege('guard','orders','UPDATE') AS \"Dê apenas leitura ao vigia\";",
             "SELECT has_table_privilege('guard','orders','SELECT') AND NOT has_table_privilege('guard','orders','UPDATE') AS \"Give the guard read access and remove write access\";"},
            idioma, {"GRANT", "REVOKE"}, direitos),
        alteracao(r.objetivo(
            {"Ensaio das ordens", "Order rehearsal"},
            {"«Agora faça um ensaio na sua bancada. O vigia está acompanhando pela mesa de leitura.»",
             "“Run a rehearsal at your console. The guard is following it at the reading desk.”"},
            {"Em uma transação, mude o status da ordem 2 para 'test' e desfaça com ROLLBACK. Todas as ordens devem continuar 'queued'. Use /checar.",
             "In a transaction, set order 2's status to 'test' and undo it with ROLLBACK. Leave every order 'queued'. Use /check."},
            "orders(id, authorized, status)",
            {"Comece com BEGIN. O painel registra o ensaio mesmo depois do ROLLBACK.",
             "Start with BEGIN. The console records the rehearsal even after ROLLBACK."},
            "BEGIN; UPDATE orders SET status='test' WHERE id=2; ROLLBACK;",
            {"O ensaio foi descartado. A lista de ordens autorizadas está em clearance. "
             "O vigia devolve as fichas. «A voz que sair daqui agora é sua, Cobre.»",
             "The rehearsal was discarded. The authorized orders are now listed in clearance. "
             "The guard hands back the slips. “It's your voice they'll hear now, Cobre.”"},
            {"TCL / BEGIN, UPDATE e ROLLBACK", "TCL / BEGIN, UPDATE and ROLLBACK"},
            {"Dentro de BEGIN ... ROLLBACK, o UPDATE dispara o aviso de ensaio do painel, mas o ROLLBACK desfaz completamente a gravação e deixa todas as ordens como estavam.",
             "Inside BEGIN ... ROLLBACK, UPDATE triggers the console rehearsal notice, while ROLLBACK completely discards the write and leaves every order unchanged."},
            {"-- Roteiro de ensaio:\n-- BEGIN;\n-- UPDATE ...;\n-- ROLLBACK;",
             "-- Rehearsal script:\n-- BEGIN;\n-- UPDATE ...;\n-- ROLLBACK;"},
            {"BEGIN abre a transação de teste, UPDATE ensaia a ordem 2 e ROLLBACK restaura o estado 'queued' das três ordens.",
             "BEGIN opens the test transaction, UPDATE rehearses order 2, and ROLLBACK restores all three orders to 'queued'."}),
            {"SELECT count(*)=3 AND bool_and(status='queued') AS \"Preserve o estado de todas as ordens\" FROM orders;",
             "SELECT count(*)=3 AND bool_and(status='queued') AS \"Preserve the state of every order\" FROM orders;"},
            idioma, {"BEGIN", "order=test", "ROLLBACK"},
            "CREATE TABLE clearance AS SELECT id FROM orders WHERE authorized;", true),
        alteracao(r.objetivo(
            {"Correção definitiva", "Final correction"},
            {"«Só as ordens conferidas podem ir para o ar.»", "“Only cleared orders can go on the air.”"},
            {"Numa transação, mude para 'sent' o status de cada ordem que está em clearance e mantenha as demais em 'queued'. "
             "Depois registre cada ordem enviada em broadcast_log com status 'sent'. A ordem 1 já tem uma linha antiga no diário. Confirme com COMMIT e use /checar.",
             "In a transaction, set the status of every order in clearance to 'sent' and leave the others 'queued'. "
             "Then record each sent order in broadcast_log with status 'sent'. Order 1 already has an old row in the log. COMMIT, then use /check."},
            "orders(id, authorized, status)\nclearance(id)\nbroadcast_log(order_id, status)",
            {"Filtre as ordens pelos IDs da lista clearance: WHERE id IN (SELECT id FROM clearance), ou UPDATE ... FROM clearance, como no remanejamento das baias da Oficina. A ficha «Subconsulta escalar · comparar com a média» do Caderno (guia) mostra uma consulta dentro de outra. No diário, INSERT ... SELECT com ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status.",
             "Filter the orders against the IDs in clearance: WHERE id IN (SELECT id FROM clearance), or UPDATE ... FROM clearance, like the pen shuffle in the Workshop. The «Scalar subquery · compare against the average» card in the Notebook (guide) shows a query inside another. In the log, INSERT ... SELECT with ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status."},
            "BEGIN; UPDATE orders SET status='sent' WHERE id IN (SELECT id FROM clearance);\n"
            "INSERT INTO broadcast_log SELECT id, 'sent' FROM clearance ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status; COMMIT;",
            {"O rádio transmite só o que consta na lista.", "The radio transmits only the cleared orders."},
            {"TCL + INSERT ... SELECT ... ON CONFLICT", "TCL + INSERT ... SELECT ... ON CONFLICT"},
            {"Numa única transação (BEGIN ... COMMIT), atualize orders para os IDs em clearance e sincronize broadcast_log com INSERT INTO broadcast_log SELECT id, 'sent' FROM clearance ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status; para atualizar também a ordem que já tinha linha antiga.",
             "Within one transaction (BEGIN ... COMMIT), update orders for IDs in clearance and sync broadcast_log via INSERT INTO broadcast_log SELECT id, 'sent' FROM clearance ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status; so any existing row is updated too."},
            {"-- Upsert a partir de SELECT:\n-- INSERT INTO diario SELECT id, 'sent' FROM lista\n-- ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status;",
             "-- Upsert from SELECT:\n-- INSERT INTO log_tbl SELECT id, 'sent' FROM list_tbl\n-- ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status;"},
            {"BEGIN e COMMIT tornam a atualização das ordens e o upsert em broadcast_log atômicos: ambos valem juntos.",
             "BEGIN and COMMIT make the order update and the broadcast_log upsert atomic: both take effect together."}),
            {"SELECT count(*)=3 AND bool_and(orders.status=CASE WHEN cl.id IS NULL THEN 'queued' ELSE 'sent' END) AS \"Envie exatamente as ordens autorizadas\", "
             "(SELECT count(*) FROM broadcast_log)=(SELECT count(*) FROM clearance) AND NOT EXISTS (SELECT id, 'sent' FROM clearance EXCEPT SELECT order_id, status FROM broadcast_log) "
             "AS \"Registre no diário só as ordens enviadas\" FROM orders LEFT JOIN clearance cl USING (id);",
             "SELECT count(*)=3 AND bool_and(orders.status=CASE WHEN cl.id IS NULL THEN 'queued' ELSE 'sent' END) AS \"Send only the cleared orders\", "
             "(SELECT count(*) FROM broadcast_log)=(SELECT count(*) FROM clearance) AND NOT EXISTS (SELECT id, 'sent' FROM clearance EXCEPT SELECT order_id, status FROM broadcast_log) "
             "AS \"Log only the sent orders\" FROM orders LEFT JOIN clearance cl USING (id);"},
            idioma, {"BEGIN", "UPDATE", "INSERT", "COMMIT"}, {}, true, {"ON CONFLICT"})
    });
}

Chefe subsolo(Idioma idioma) {
    const Roteiro r{idioma, {"O Relojoeiro", "The Clockmaker"},
        {"No fundo da escada, um pêndulo colossal corta o escuro e o Relojoeiro aparece atrás do mostrador, segurando a alavanca da ponte. Sempre que o ponteiro zera, ele desfaz a travessia e empurra o rebanho de volta à margem. Faísca encontra as marcas de giz que Oito deixou na escada: «Vamos passar um grupo de cada vez, guardando pontos de retorno para que nenhum erro jogue tudo fora.»",
         "At the bottom of the stair, a colossal pendulum slices the dark and the Clockmaker steps from behind the dial, hand on the bridge lever. Whenever the hand hits zero, he rewinds the crossing and shoves the flock back to the bank. Faísca finds the chalk marks Oito left on the stair: “We cross one group at a time, setting savepoints so no single mistake throws everything away.”"}};
    return r.confronto({"O Relojoeiro ouve as últimas patas na ponte e finalmente deixa o relógio parar.",
                        "The Clockmaker hears the last hooves cross the bridge and finally lets the clock stop."}, R"SQL(
CREATE TABLE arrivals(id integer PRIMARY KEY, lane text NOT NULL, urgency integer NOT NULL);
CREATE TABLE signals(name text PRIMARY KEY, status text NOT NULL);
INSERT INTO arrivals VALUES
 (100*@+1,'east',4), (100*@+2,'east',4), (100*@+3,'east',2+(@%2)*3),
 (100*@+4,'west',6), (100*@+5,'west',2), (100*@+6,'south',3);
INSERT INTO arrivals SELECT 100*@+7,'south',4 WHERE @%2=1;
INSERT INTO arrivals SELECT 100*@+8,'west',7 WHERE @%3=2;
INSERT INTO signals VALUES ('bridge','hold'),('decoy','hold');
CREATE FUNCTION audit_signal() RETURNS trigger LANGUAGE plpgsql AS $$
BEGIN
 IF NEW.status='open' THEN
   RAISE NOTICE '%' , NEW.name || '=open' USING ERRCODE='P0OV1';
 END IF;
 RETURN NEW;
END $$;
CREATE TRIGGER audit_signal AFTER UPDATE ON signals FOR EACH ROW EXECUTE FUNCTION audit_signal();
)SQL", {
        consulta(r.objetivo(
            {"Fila de travessia", "Crossing queue"},
            {"«Uma fila por pista. Em todas, as ovelhas mais urgentes passam primeiro.»",
             "“One line per lane. In every line, the sheep with the most urgent requests cross first.”"},
            {"Retorne id, lane e position. Numere a partir de 1 em cada pista, da maior urgency para a menor. Use o menor id para desempatar.",
             "Return id, lane and position. Number each lane from 1, highest urgency first. Break ties with the lowest id."},
            "arrivals(id, lane, urgency)",
            {"A janela de ROW_NUMBER começa com PARTITION BY lane.",
             "The ROW_NUMBER window starts with PARTITION BY lane."},
            "SELECT id,lane,ROW_NUMBER() OVER (PARTITION BY lane ORDER BY urgency DESC,id) AS position FROM arrivals;",
            {"A posição de cada ovelha agora está em crossing_queue. Nuvem olha a ponte. «Eu vou na primeira turma?» "
             "Oito responde: «Vamos chamar uma de cada pista.»",
             "Each sheep's position now appears in crossing_queue. Nuvem looks at the bridge. “Am I in the first group?” "
             "Oito says, “We'll call one from each lane.”"},
            {"ROW_NUMBER() OVER (PARTITION BY ...)", "ROW_NUMBER() OVER (PARTITION BY ...)"},
            {"ROW_NUMBER() OVER (PARTITION BY lane ORDER BY urgency DESC, id) cria uma numeração independente por pista a partir de 1, sem colapsar as linhas.",
             "ROW_NUMBER() OVER (PARTITION BY lane ORDER BY urgency DESC, id) numbers rows from 1 independently inside each lane without collapsing rows."},
            {"SELECT faixa, ROW_NUMBER() OVER (PARTITION BY faixa ORDER BY prio DESC, id) AS pos\nFROM (VALUES (1, 'A', 5), (2, 'A', 9), (3, 'B', 4)) AS v(id, faixa, prio);",
             "SELECT grp, ROW_NUMBER() OVER (PARTITION BY grp ORDER BY prio DESC, id) AS pos\nFROM (VALUES (1, 'A', 5), (2, 'A', 9), (3, 'B', 4)) AS v(id, grp, prio);"},
            {"PARTITION BY lane reinicia a contagem em cada pista e ORDER BY urgency DESC, id define a ordem exata da fila.",
             "PARTITION BY lane restarts numbering per lane and ORDER BY urgency DESC, id sets the exact queue order."}),
            "crossing_queue"),
        consulta(r.objetivo(
            {"Primeiro grupo", "First group"},
            {"«Chame a primeira de cada pista e confira onde ainda vai ficar fila.»",
             "“Call the first sheep in each lane and check where there will still be a line.”"},
            {"Com crossing_queue, retorne lane, id da primeira e o total de ovelhas que ficam esperando naquela pista, incluindo zero.",
             "Using crossing_queue, return each lane, its first id and how many sheep stay behind in that lane, including zero."},
            "crossing_queue(id, lane, position)",
            {"Use uma CTE para contar por lane e junte a fila filtrada na posição 1. Subtraia a primeira da contagem.",
             "Use a CTE to count by lane and join the queue at position 1. Subtract the first sheep from the count."},
            "WITH sizes AS (SELECT lane,COUNT(*)-1 AS waiting FROM crossing_queue GROUP BY lane) SELECT q.lane,q.id,s.waiting FROM crossing_queue q JOIN sizes s USING (lane) WHERE q.position=1;",
            {"O quadro dispatch guarda o primeiro grupo e o número de ovelhas atrás dele. "
             "O Relojoeiro encosta na sirene. «Se ela tocar fora de hora, ninguém dá um passo.»",
             "The dispatch board records the first group and the sheep waiting behind it. "
             "The Clockmaker puts a paw on the siren. “If it goes off at the wrong time, nobody moves.”"},
            {"CTE + JOIN por pista", "CTE + JOIN by lane"},
            {"Calcule COUNT(*) - 1 por lane numa CTE sizes e ligue essa CTE à linha position = 1 de cada pista com ON s.lane = q.lane (ou USING (lane), atalho quando a coluna tem o mesmo nome nos dois lados).",
             "Compute COUNT(*) - 1 per lane in a sizes CTE and join it to each lane's position = 1 row using ON s.lane = q.lane (or USING (lane), a shorthand when both sides share the column name)."},
            {"WITH t AS (SELECT faixa, COUNT(*) - 1 AS resto FROM (VALUES ('A', 1), ('A', 2)) AS f(faixa, p) GROUP BY faixa)\nSELECT f.faixa, t.resto FROM (VALUES ('A', 1)) AS f(faixa, p) JOIN t ON t.faixa = f.faixa WHERE f.p = 1;",
             "WITH t AS (SELECT grp, COUNT(*) - 1 AS rest FROM (VALUES ('A', 1), ('A', 2)) AS f(grp, p) GROUP BY grp)\nSELECT f.grp, t.rest FROM (VALUES ('A', 1)) AS f(grp, p) JOIN t ON t.grp = f.grp WHERE f.p = 1;"},
            {"A CTE sizes calcula quantas ovelhas sobram atrás da líder; o JOIN com q.position = 1 anexa o id da primeira de cada pista.",
             "The sizes CTE computes how many sheep remain behind the leader; joining on q.position = 1 attaches each lane's first id."}), "dispatch"),
        alteracao(r.objetivo(
            {"Marca no relógio", "A mark on the clock"},
            {"«Teste a sirene falsa sem perder a abertura da ponte. Use a marca no relógio.»",
             "“Test the decoy siren without losing the bridge opening. Use the mark on the clock.”"},
            {"Numa transação, abra bridge, crie um SAVEPOINT, teste abrir decoy e volte ao SAVEPOINT. Confirme bridge em 'open' e decoy em 'hold'. Use /checar.",
             "In a transaction, open bridge, set a SAVEPOINT, try opening decoy and roll back to that SAVEPOINT. Commit bridge as 'open' and decoy as 'hold'. Use /check."},
            "signals(name, status)\ndispatch(lane, id, waiting)",
            {"Faça o primeiro UPDATE antes do SAVEPOINT. ROLLBACK TO mantém a transação aberta para COMMIT.",
             "Run the first UPDATE before the SAVEPOINT. ROLLBACK TO keeps the transaction open for COMMIT."},
            "BEGIN; UPDATE signals SET status='open' WHERE name='bridge'; SAVEPOINT test; UPDATE signals SET status='open' WHERE name='decoy'; ROLLBACK TO SAVEPOINT test; COMMIT;",
            {"O aviso falso foi cancelado. A ponte libera só o grupo que já estava no quadro. "
             "Nuvem chama da outra margem: «Ainda vejo gente esperando. A gente fica aqui até todas passarem.»",
             "The false alarm was canceled. The bridge admits only the group already on the board. "
             "Nuvem calls from the far bank, “I can still see sheep waiting. We'll stay here until they're all across.”"},
            {"TCL / SAVEPOINT e ROLLBACK TO", "TCL / SAVEPOINT and ROLLBACK TO"},
            {"BEGIN -> UPDATE bridge -> SAVEPOINT -> UPDATE decoy -> ROLLBACK TO SAVEPOINT -> COMMIT: tudo antes do SAVEPOINT sobrevive, e tudo depois dele é descartado.",
             "BEGIN -> UPDATE bridge -> SAVEPOINT -> UPDATE decoy -> ROLLBACK TO SAVEPOINT -> COMMIT: changes before the SAVEPOINT survive, while changes after it are undone."},
            {"-- Linha do tempo:\n-- BEGIN -> UPDATE bridge -> SAVEPOINT m -> UPDATE decoy -> ROLLBACK TO m -> COMMIT;",
             "-- Timeline:\n-- BEGIN -> UPDATE bridge -> SAVEPOINT m -> UPDATE decoy -> ROLLBACK TO m -> COMMIT;"},
            {"O SAVEPOINT protege a abertura de bridge; ROLLBACK TO desfaz apenas o disparo de decoy antes do COMMIT.",
             "SAVEPOINT protects opening bridge; ROLLBACK TO undoes only the decoy trigger prior to COMMIT."}),
            {"SELECT count(*)=2 AND bool_and(status=CASE name WHEN 'bridge' THEN 'open' ELSE 'hold' END) AS \"Mantenha ponte aberta e sirene falsa em espera\" FROM signals;",
             "SELECT count(*)=2 AND bool_and(status=CASE name WHEN 'bridge' THEN 'open' ELSE 'hold' END) AS \"Keep the bridge open and the decoy on hold\" FROM signals;"},
            idioma, {"BEGIN", "bridge=open", "SAVEPOINT", "decoy=open", "ROLLBACK", "COMMIT"},
            "UPDATE signals SET status='open' WHERE name='bridge'; DELETE FROM crossing_queue USING dispatch WHERE crossing_queue.id=dispatch.id;",
            true, {"ROLLBACK TO"}),
        consulta(r.objetivo(
            {"Última travessia", "Last crossing"},
            {"«A primeira turma já atravessou. Chame quem ficou na fila antes que o relógio volte a rodar.»",
             "“The first group is across. Call everyone still in line before the clock starts again.”"},
            {"Da fila restante, retorne lane e o total de ovelhas daquela pista. Liste só pistas em que ainda há ovelhas.",
             "From the remaining queue, return lane and how many sheep are in it. Include only lanes with sheep still waiting."},
            "crossing_queue(id, lane, position)",
            {"Agrupe a fila restante por lane e conte suas linhas.", "Group the remaining queue by lane and count its rows."},
            "SELECT lane, COUNT(*) FROM crossing_queue GROUP BY lane;",
            {"Oito vê a fila desaparecer do último degrau.", "Oito watches the line disappear from the last step."},
            {"GROUP BY / COUNT(*)", "GROUP BY / COUNT(*)"},
            {"Como crossing_queue só contém quem ainda espera, basta agrupar por lane e contar com COUNT(*).",
             "Because crossing_queue holds only sheep still waiting, grouping by lane and counting with COUNT(*) lists every active lane."},
            {"SELECT faixa, COUNT(*) FROM (VALUES ('A'), ('A'), ('B')) AS v(faixa) GROUP BY faixa;",
             "SELECT grp, COUNT(*) FROM (VALUES ('A'), ('A'), ('B')) AS v(grp) GROUP BY grp;"},
            {"GROUP BY lane agrupa as ovelhas restantes por pista e COUNT(*) devolve o tamanho de cada fila.",
             "GROUP BY lane groups remaining sheep per lane and COUNT(*) returns each queue's headcount."}))
    });
}

Chefe farol(Idioma idioma) {
    const Roteiro r{idioma, {"O Deus Astronauta", "The Astronaut God"},
        {"No topo da torre, o facho gira contra um capacete espelhado do tamanho do próprio Farol. O Deus Astronauta segura o cabo principal no punho e varre o pasto com um feixe cegante, repetindo a ordem incompleta do despertar em eco infinito. Oito dá um passo à frente: «Primeiro escolhemos onde abrigar o rebanho; depois seguimos o sinal dele até desligar esse eco.»",
         "At the top of the tower, the beam spins across a mirrored visor the size of the Lighthouse itself. The Astronaut God grips the main cable in its fist and sweeps the pasture with a blinding glare, looping the incomplete wake-up order forever. Oito steps forward: “First we choose where to shelter the flock; then we trace its signal until that echo stops.”"}};
    auto portas = consulta(r.objetivo(
        {"Porta de transmissão", "Transmission port"},
        {"«Cada circuito abriu um canal na viseira. Descubra o nome da porta no lado em que você está.»",
         "“Each circuit opened a channel in the visor. Find the port name on your side.”"},
        {"Retorne uma coluna port para cada circuito ativo, no formato circuito-lado, por exemplo 'coil-yard'. Use o lado de shelter_control.",
         "Return one port column for each active circuit in circuit-side format, for example 'coil-yard'. Use the side from shelter_control."},
        "active_circuits(circuit)\nshelter_control(id, plan)",
        {"shelter_control tem uma linha só: ponha as duas tabelas no FROM (FROM a, b ou CROSS JOIN) e cada circuito ganha o lado. Junte os textos com ||; o hífen vai entre aspas simples.",
         "shelter_control has a single row: list both tables in FROM (FROM a, b or CROSS JOIN) and every circuit gets the side. Join the text with ||; the hyphen goes in single quotes."},
        "SELECT ac.circuit || '-' || sc.plan AS port FROM active_circuits ac CROSS JOIN shelter_control sc;",
        {"O cabo da viseira entrou na rede de rádio. Use as portas de signal_ports como origem. "
         "Duna escuta o chiado e sussurra: «Dessa vez eu ouvi alguém respirar do outro lado.»",
         "The visor cable joined the radio network. Use the ports in signal_ports as your starting points. "
         "Duna listens to the static and whispers, “This time I heard someone breathing on the other end.”"},
        {"CROSS JOIN / concatenação ||", "CROSS JOIN / || concatenation"},
        {"CROSS JOIN produz todas as combinações. Dois circuitos e um lado produzem duas linhas. Se houvesse três lados, seriam seis. A tabela de abrigo tem uma linha porque sua escolha já foi registrada. O operador || cola textos, como 'arco' || '-' || 'crista'.",
         "CROSS JOIN produces every combination. Two circuits and one side produce two rows. Three sides would produce six rows. The shelter table has one row because your choice has already been recorded. The || operator concatenates strings, such as 'arc' || '-' || 'ridge'."},
        {"SELECT c || '-' || l AS porta FROM (VALUES ('a'), ('b')) AS x(c) CROSS JOIN (VALUES ('norte')) AS y(l);",
         "SELECT c || '-' || s AS p FROM (VALUES ('a'), ('b')) AS x(c) CROSS JOIN (VALUES ('north')) AS y(s);"},
        {"CROSS JOIN pareia cada circuito ativo com a linha única de shelter_control, e || monta o identificador da porta.",
         "CROSS JOIN pairs every active circuit with shelter_control's single row, and || builds the port identifier."}), "signal_ports");
    portas.efeito += R"SQL(
CREATE TABLE links AS
 SELECT * FROM common_links
 UNION ALL SELECT port,'core' FROM signal_ports
 UNION ALL SELECT 'antenna',port FROM signal_ports
 UNION ALL SELECT port,plan || '-beacon' FROM signal_ports CROSS JOIN shelter_control;
)SQL";
    return r.confronto({"O sinal atravessa a viseira. O traje devolve a rede ao Farol e o rádio humano volta a chiar.",
                        "The signal crosses the visor. The suit returns the network to the Lighthouse, and the human radio crackles again."}, R"SQL(
CREATE TABLE shelter_routes(plan text PRIMARY KEY, slots integer NOT NULL);
CREATE TABLE shelter_control(id integer PRIMARY KEY, plan text REFERENCES shelter_routes);
CREATE TABLE armour(part text PRIMARY KEY, side text NOT NULL);
CREATE TABLE shields(part text PRIMARY KEY REFERENCES armour);
CREATE TABLE tendons(circuit text, part text NOT NULL REFERENCES armour, controllable boolean NOT NULL);
CREATE TABLE common_links(origin text NOT NULL, destination text NOT NULL);
INSERT INTO shelter_routes VALUES ('ridge',6),('tunnel',5),('yard',2);
INSERT INTO shelter_control VALUES (1,NULL);
INSERT INTO armour VALUES ('visor','ridge'),('wrist','ridge'),('elbow','tunnel'),('hinge','tunnel'),('back','yard');
INSERT INTO shields SELECT CASE WHEN @%2=0 THEN 'wrist' ELSE 'visor' END
 UNION ALL SELECT CASE WHEN @%2=0 THEN 'elbow' ELSE 'hinge' END;
INSERT INTO tendons VALUES
 ('arc','visor',true), ('arc','elbow',true), ('arc','back',true),
 ('beam-' || (@+1),'wrist',true), ('beam-' || (@+1),'hinge',true), ('coil','visor',true), ('coil','wrist',false),
 ('coil','elbow',true), ('coil','hinge',false), ('decoy','back',true);
INSERT INTO common_links VALUES ('core','antenna'),('antenna','core'),('antenna','lighthouse'),
 ('lighthouse','radio'),('wreck','core'),('far_side','wreck'),('antenna','relay-' || (@+1));
)SQL", {
        alteracao(r.objetivo(
            {"Abrigo do rebanho", "Shelter the flock"},
            {"«Tem cinco ovelhas à luz do refletor. A crista e o túnel têm coberturas diferentes.»",
             "“Five sheep are under the searchlight. The ridge and the tunnel provide different cover.”"},
            {"Escolha em shelter_routes uma rota com pelo menos cinco vagas. Grave seu nome na coluna plan da linha id = 1 de shelter_control. Toda a operação seguinte usará o lado escolhido. "
             "O refletor varre rápido: crie também um índice parcial em tendons(part) só para os tendões controláveis, para o painel achá-los a tempo. Use /checar.",
             "In shelter_control row id = 1, set plan to any route with at least five slots in shelter_routes. The rest of the encounter will use that side. "
             "The searchlight sweeps fast: also create a partial index on tendons(part) for controllable tendons only, so the console finds them in time. Use /check."},
            "shelter_routes(plan, slots)\nshelter_control(id, plan)\ntendons(circuit, part, controllable)",
            {"Escolha ridge para seguir pela crista ou tunnel para seguir pelo túnel. O índice parcial é CREATE INDEX ... ON tendons (part) WHERE controllable.",
             "Choose ridge to take the ridge or tunnel to take the tunnel. The partial index is CREATE INDEX ... ON tendons (part) WHERE controllable."},
            "UPDATE shelter_control SET plan='ridge' WHERE id=1;\nCREATE INDEX tendons_controllable ON tendons (part) WHERE controllable;",
            {"O rebanho sai da luz. O seu lado de acesso agora está marcado no painel. "
             "Oito fala pelo rádio: «Contei cinco. Pode subir. Daqui eu enxergo o refletor.»",
             "The flock is out of the light. Your approach is now marked on the console. "
             "Oito radios in, “I counted five. You can climb now. I can see the searchlight from here.”"},
            {"UPDATE + índice parcial", "UPDATE + partial index"},
            {"Inspecione shelter_routes para achar uma rota onde cabem 5 ovelhas ('ridge' ou 'tunnel'), grave-a em shelter_control com UPDATE e crie o índice parcial CREATE INDEX ON tendons (part) WHERE controllable;",
             "Inspect shelter_routes for a route fitting 5 sheep ('ridge' or 'tunnel'), write it into shelter_control with UPDATE, and create the partial index CREATE INDEX ON tendons (part) WHERE controllable;"},
            {"-- Índice parcial booleano:\n-- CREATE INDEX ON tabela (coluna) WHERE ativo;",
             "-- Boolean partial index:\n-- CREATE INDEX ON table (column) WHERE is_active;"},
            {"O UPDATE escolhe o abrigo com capacidade >= 5 e CREATE INDEX ... WHERE controllable indexa apenas os tendões acionáveis.",
             "UPDATE records a shelter with slots >= 5 and CREATE INDEX ... WHERE controllable indexes only operable tendons."}),
            {"SELECT count(*)=1 AND bool_and(id=1 AND plan IN ('ridge','tunnel') AND slots>=5) IS TRUE AS \"Escolha um abrigo para as cinco ovelhas\", "
             "EXISTS (SELECT FROM pg_index WHERE indrelid='tendons'::regclass AND pg_get_indexdef(indexrelid, 1, true)='part' AND pg_get_expr(indpred, indrelid)='controllable') "
             "AS \"Indexe a peça só nos tendões controláveis\" FROM shelter_control LEFT JOIN shelter_routes USING (plan);",
             "SELECT count(*)=1 AND bool_and(id=1 AND plan IN ('ridge','tunnel') AND slots>=5) IS TRUE AS \"Choose a shelter that fits all five sheep\", "
             "EXISTS (SELECT FROM pg_index WHERE indrelid='tendons'::regclass AND pg_get_indexdef(indexrelid, 1, true)='part' AND pg_get_expr(indpred, indrelid)='controllable') "
             "AS \"Index the part only for controllable tendons\" FROM shelter_control LEFT JOIN shelter_routes USING (plan);"},
            idioma, {"UPDATE", "CREATE INDEX"},
            "UPDATE shelter_control SET plan=:abrigo: WHERE id=1;\nCREATE INDEX tendons_controllable ON tendons (part) WHERE controllable;"),
        consulta(r.objetivo(
            {"Uma abertura na armadura", "A gap in the armor"},
            {"«O abrigo dá acesso a um lado do traje. Procure a junta que ficou sem proteção.»",
             "“The shelter gives us access to one side of the suit. Find the joint left unprotected.”"},
            {"Retorne apenas part de cada peça do lado shelter_control.plan que não consta em shields.",
             "Return only part for every piece on the side in shelter_control.plan that does not appear in shields."},
            "armour(part, side)\nshields(part)\nshelter_control(id, plan)",
            {"Ligue armour ao lado escolhido. Um LEFT JOIN com shields mantém as peças sem escudo.",
             "Join armour to the chosen side. A LEFT JOIN with shields keeps unshielded pieces."},
            "SELECT ar.part FROM armour ar JOIN shelter_control sc ON sc.plan=ar.side LEFT JOIN shields sh ON sh.part=ar.part WHERE sh.part IS NULL;",
            {"As juntas expostas ficaram em weak_points. O braço ainda bloqueia o sinal. "
             "Íris encosta a orelha no traje. «Tem peça que responde e peça que só finge. Escuta antes de mexer.»",
             "The exposed joints appear in weak_points. The arm still blocks the signal. "
             "Íris puts her ear to the suit. “Some parts respond. Some only sound like they do. Listen before you touch anything.”"},
            {"JOIN + LEFT JOIN anti-join", "JOIN + LEFT JOIN anti-join"},
            {"Primeiro filtre armour pelo lado gravado em shelter_control com JOIN; depois use LEFT JOIN shields e WHERE sh.part IS NULL para achar as peças desprotegidas desse lado.",
             "First match armour to the side stored in shelter_control with JOIN; then LEFT JOIN shields and filter WHERE sh.part IS NULL to find unshielded pieces on that side."},
            {"SELECT a.k FROM (VALUES ('p1', 'N'), ('p2', 'N')) AS a(k, s)\nLEFT JOIN (VALUES ('p1')) AS b(k) ON b.k = a.k WHERE b.k IS NULL;",
             "SELECT a.k FROM (VALUES ('p1', 'N'), ('p2', 'N')) AS a(k, s)\nLEFT JOIN (VALUES ('p1')) AS b(k) ON b.k = a.k WHERE b.k IS NULL;"},
            {"JOIN seleciona apenas as peças do lado do abrigo; LEFT JOIN shields com sh.part IS NULL devolve as juntas sem escudo.",
             "JOIN keeps only pieces on the shelter's side; LEFT JOIN shields with sh.part IS NULL returns unshielded joints."}), "weak_points"),
        consulta(r.objetivo(
            {"Tendões do braço", "Arm tendons"},
            {"«Só mexa nos circuitos ligados a uma junta exposta que respondam em todos os seus tendões.»",
             "“Touch only circuits connected to an exposed joint that respond in all their tendons.”"},
            {"Retorne circuit dos circuitos com pelo menos um tendão em weak_points e nenhum tendão incontrolável em toda a tabela tendons.",
             "Return circuit for circuits with at least one tendon at a weak point and no uncontrollable tendon anywhere in tendons."},
            "tendons(circuit, part, controllable)\nweak_points(part)",
            {"Agrupe TODOS os tendões por circuito. Conte no HAVING as linhas expostas e as incontroláveis separadamente, por exemplo com CASE.",
             "Group ALL tendons by circuit. In HAVING, count the exposed and uncontrollable rows separately, for example with CASE."},
            "SELECT tn.circuit FROM tendons tn LEFT JOIN weak_points wp USING (part) GROUP BY tn.circuit HAVING COUNT(wp.part)>0 AND SUM(CASE WHEN NOT tn.controllable THEN 1 ELSE 0 END)=0;",
            {"O braço ergue. O painel active_circuits registra os circuitos que responderam. "
             "«A viseira acendeu», diz Cobre. «Se conseguir chegar até ela, eu passo o cabo daqui.»",
             "The arm rises. The active_circuits panel records the circuits that responded. "
             "“The visor lit up,” says Cobre. “If you can get to it, I'll pass you the cable from here.”"},
            {"GROUP BY / agregação condicional no HAVING", "GROUP BY / conditional aggregation in HAVING"},
            {"Não filtre tendons no WHERE, pois você precisa enxergar todos os tendões do circuito para saber se algum é incontrolável! Faça LEFT JOIN weak_points, agrupe por circuit e exija no HAVING que COUNT(wp.part) > 0 e que a soma de tendões não controláveis (SUM(CASE WHEN NOT tn.controllable THEN 1 ELSE 0 END)) seja zero.",
             "Do not filter tendons in WHERE, because you must inspect every tendon of a circuit to verify none is uncontrollable! LEFT JOIN weak_points, group by circuit, and require in HAVING both COUNT(wp.part) > 0 and SUM(CASE WHEN NOT tn.controllable THEN 1 ELSE 0 END) = 0."},
            {"SELECT g FROM (VALUES ('C1', true), ('C2', true), ('C2', false)) AS v(g, ok)\nGROUP BY g HAVING SUM(CASE WHEN NOT ok THEN 1 ELSE 0 END) = 0;",
             "SELECT g FROM (VALUES ('C1', true), ('C2', true), ('C2', false)) AS v(g, ok)\nGROUP BY g HAVING SUM(CASE WHEN NOT ok THEN 1 ELSE 0 END) = 0;"},
            {"LEFT JOIN weak_points marca quais peças estão expostas sem esconder os demais tendões; HAVING exige ao menos uma peça exposta e zero tendões incontroláveis.",
             "LEFT JOIN weak_points flags exposed pieces without hiding other tendons; HAVING requires at least one exposed piece and zero uncontrollable tendons."}), "active_circuits"),
        std::move(portas),
        consulta(r.objetivo(
            {"O eco da viseira", "The visor's echo"},
            {"«Envie o sinal pelas portas que abrimos. Ouça cada ponto uma vez, mesmo que o eco dê a volta.»",
             "“Send the signal through the ports we opened. Listen to each point once, even if the echo loops around.”"},
            {"Parta de todas as portas em signal_ports. Siga origin → destination em links. Retorne uma coluna com cada ponto alcançável uma vez, incluindo as portas.",
             "Start at every port in signal_ports. Follow origin → destination in links. Return one column with each reachable point once, including the ports."},
            "signal_ports(port)\nlinks(origin, destination)",
            {"Use WITH RECURSIVE e UNION numa CTE de uma coluna. A âncora vem de signal_ports. A ficha «UNION · um catálogo sem duplicatas» do Caderno (guia) mostra por que UNION para a recursão nos pontos repetidos.",
             "Use WITH RECURSIVE and UNION in a one-column CTE. Take the anchor from signal_ports. The «UNION · one catalog without duplicates» card in the Notebook (guide) shows why UNION stops the recursion at repeated points."},
            "WITH RECURSIVE signal(point) AS (SELECT port FROM signal_ports UNION SELECT lk.destination FROM links lk JOIN signal sg ON sg.point=lk.origin) SELECT point FROM signal;",
            {"O último eco chega ao rádio. Uma voz atravessa o ruído.", "The last echo reaches the radio. A voice cuts through the noise."},
            {"WITH RECURSIVE / UNION com múltiplas raízes", "WITH RECURSIVE / multi-root UNION"},
            {"A âncora de WITH RECURSIVE pode ser um SELECT sobre uma tabela inteira (SELECT port FROM signal_ports), iniciando a busca de todas as portas ao mesmo tempo. UNION sem ALL descarta nós já visitados e encerra ciclos.",
             "A WITH RECURSIVE anchor can be a SELECT over an entire table (SELECT port FROM signal_ports), launching traversal from every port simultaneously. UNION without ALL drops already-visited nodes and terminates cycles."},
            {"WITH RECURSIVE r(n) AS (\n  SELECT v FROM (VALUES ('A'), ('B')) AS ini(v)\n  UNION\n  SELECT d FROM (VALUES ('A', 'C'), ('C', 'A')) AS e(o, d) JOIN r ON r.n = e.o\n) SELECT n FROM r ORDER BY n;",
             "WITH RECURSIVE r(n) AS (\n  SELECT v FROM (VALUES ('A'), ('B')) AS init(v)\n  UNION\n  SELECT d FROM (VALUES ('A', 'C'), ('C', 'A')) AS e(o, d) JOIN r ON r.n = e.o\n) SELECT n FROM r ORDER BY n;"},
            {"A âncora carrega todas as portas de signal_ports; o passo recursivo avança por links e UNION garante uma linha por ponto alcançado.",
             "The anchor loads all ports from signal_ports; the recursive step follows links and UNION guarantees one row per reachable node."}))
    });
}

std::string_view nomeEmPortugues(std::string_view nome) {
    static constexpr AliasSql nomes[] = {
        {"active_circuits", "circuitos_ativos"}, {"broadcast_log", "diario_radio"}, {"antenna", "antena"}, {"approved", "aprovada"},
        {"arc", "arco"}, {"armour", "armadura"}, {"arrivals", "chegadas"},
        {"audit_order", "registrar_ordem"}, {"audit_signal", "registrar_sinal"}, {"authorized", "autorizada"},
        {"back", "costas"}, {"badges", "crachas"}, {"beacon", "transmissor"},
        {"beam", "feixe"}, {"blocked", "bloqueado"}, {"bridge", "ponte"}, {"broken", "quebrada"},
        {"clearance", "ordens_liberadas"}, {"cloud", "nuvem"}, {"coil", "bobina"},
        {"common_links", "enlaces_comuns"}, {"controllable", "controlavel"},
        {"copper", "cobre"}, {"core", "nucleo"}, {"crossing_queue", "fila_travessia"},
        {"decoy", "isca"}, {"dispatch", "quadro_travessia"}, {"dune", "duna"},
        {"east", "leste"}, {"elbow", "cotovelo"}, {"exposed_sectors", "setores_expostos"},
        {"far_side", "lado_distante"}, {"flock", "rebanho"}, {"head_id", "cabeca_id"},
        {"hinge", "dobradica"}, {"hold", "espera"}, {"lane", "pista"}, {"lighthouse", "farol"},
        {"moves", "remanejamentos"}, {"north", "norte"}, {"open", "aberta"},
        {"open_routes", "rotas_liberadas"}, {"order", "ordem"}, {"order_id", "ordem_id"}, {"orders", "ordens"},
        {"part", "peca"}, {"pen_plans", "planos_baia"}, {"plan", "rota"},
        {"point", "ponto"}, {"port", "porta"}, {"position", "posicao"},
        {"quarantine", "quarentena"}, {"queued", "fila"}, {"radio", "rádio"}, {"ready", "liberado"},
        {"relay", "rele"}, {"ridge", "crista"}, {"route_cards", "cartoes_rota"},
        {"sent", "enviada"}, {"shelter_control", "controle_abrigo"}, {"shelter_routes", "rotas_abrigo"},
        {"shields", "escudos"}, {"side", "lado"}, {"signal_ports", "portas_sinal"},
        {"signals", "sinais"}, {"sizes", "totais_pista"}, {"slots", "capacidade"},
        {"south", "sul"}, {"spare", "reserva"}, {"spark", "faísca"}, {"status", "estado"},
        {"tag", "etiqueta"}, {"tendons", "tendoes"}, {"tendons_controllable", "tendoes_controlaveis"}, {"test", "teste"}, {"tunnel", "tunel"},
        {"urgency", "urgencia"}, {"waiting", "em_espera"}, {"weak_points", "pontos_fracos"},
        {"west", "oeste"}, {"wreck", "destrocos"}, {"wrist", "pulso"}, {"yard", "patio"}
    };
    const auto it = std::ranges::find(nomes, nome, &AliasSql::first);
    if (it != std::end(nomes)) {
        return it->second;
    }
    const auto existente = identificadorEmPortugues(nome);
    return existente.empty() ? nome : existente;
}

std::string localizarEsquema(std::string_view trecho) {
    return localizarTrecho(trecho, nomeEmPortugues);
}
} // namespace

std::string localizarTrecho(std::string_view trecho, std::string_view (*traduzir)(std::string_view)) {
    const auto letra = [](unsigned char c) { return std::isalnum(c) || c == '_' || c >= 128; };
    std::string saida;
    for (std::size_t inicio = 0; inicio < trecho.size();) {
        if (!letra(trecho[inicio])) {
            saida += trecho[inicio++];
            continue;
        }
        auto fim = inicio + 1;
        while (fim < trecho.size() && letra(trecho[fim])) {
            ++fim;
        }
        saida += traduzir(trecho.substr(inicio, fim - inicio));
        inicio = fim;
    }
    return saida;
}

void localizarEncontro(Chefe& encontro, std::deque<std::string>& textos, std::string (*localizar)(std::string_view)) {
    const auto trocar = [&](std::string_view& trecho) { trecho = textos.emplace_back(localizar(trecho)); };
    trocar(encontro.dados);
    for (auto& etapa : encontro.etapas) {
        auto& m = etapa.missao;
        for (auto* trecho : {&m.tema, &m.fala, &m.licao, &m.objetivo, &m.dados, &m.dica, &m.exemplo,
                             &m.verificacao, &m.recompensa, &m.exemploDidatico, &m.explicacaoDoModelo}) {
            trocar(*trecho);
        }
        for (auto& passo : m.passos) {
            trocar(passo);
        }
        etapa.efeito = localizar(etapa.efeito);
    }
}

void substituir(std::string& sql, std::string_view marcador, std::string_view valor) {
    for (auto pos = sql.find(marcador); pos != sql.npos; pos = sql.find(marcador, pos + valor.size())) {
        sql.replace(pos, marcador.size(), valor);
    }
}

std::string montarEncontro(const Chefe& encontro, int etapa, unsigned perfil) {
    std::string sql(encontro.dados);
    // Os checkpoints são reconstruídos com o efeito equivalente a cada etapa validada.
    // O save só precisa de índices, sem repetir instruções do jogador.
    for (int i = 0; i < etapa; ++i) {
        sql += '\n' + encontro.etapas.at(i).efeito;
    }
    substituir(sql, "@", std::to_string(perfil));
    return sql;
}

namespace {

struct CatalogoChefes {
    std::deque<std::string> textos;
    std::array<Chefe, totalDistritos> chefes;

    explicit CatalogoChefes(Idioma idioma)
        : chefes{pasto(idioma), estacao(idioma), oficina(idioma), arquivo(idioma), subsolo(idioma), farol(idioma)} {
        if (idioma != Idioma::portugues) {
            return;
        }
        // Localiza os nomes, os valores e os avisos dos trechos do catálogo. O SQL do jogador entra no banco como escrito.
        for (auto& chefe : chefes) {
            localizarEncontro(chefe, textos, localizarEsquema);
        }
    }
};

std::string montarBancada(int indice, int etapa, Abrigo abrigo, unsigned perfil) {
    const auto& chefe = chefeDoDistrito(indice);
    if (indice == totalDistritos - 1 && etapa > 0 && abrigo == Abrigo::nenhum) {
        throw std::logic_error(mensagem("Escolha o abrigo antes de avançar no Farol.",
                                       "Choose a shelter before advancing at the Lighthouse."));
    }
    auto sql = montarEncontro(chefe, etapa, perfil);
    std::string rota = "'";
    rota += nomeSqlChefe(abrigo == Abrigo::crista ? "ridge" : "tunnel");
    rota += '\'';
    substituir(sql, ":abrigo:", rota);
    return sql;
}
} // namespace

std::string_view nomeSqlChefe(std::string_view nome) {
    return idiomaAtual() == Idioma::portugues ? nomeEmPortugues(nome) : nome;
}

const Chefe& chefeDoDistrito(int indice) {
    static const CatalogoChefes pt(Idioma::portugues);
    static const CatalogoChefes en(Idioma::ingles);
    return (idiomaAtual() == Idioma::portugues ? pt : en).chefes.at(indice);
}

Missao prepararEtapaChefe(int indice, int etapa, Abrigo abrigo) {
    auto m = chefeDoDistrito(indice).etapas.at(etapa).missao;
    m.seed = montarBancada(indice, etapa, abrigo, 0);
    if (m.consulta) {
        m.seedAlternativo = montarBancada(indice, etapa, abrigo, 1);
    }
    return m;
}

std::string dadosProceduraisChefe(int indice, int etapa, Abrigo abrigo, std::uint32_t semente) {
    // Mantém o mesmo mundo entre as etapas do confronto, inclusive após retomar o save.
    semente ^= (static_cast<std::uint32_t>(indice) + 1) * 0x9e3779b9U;
    semente ^= semente >> 16;
    return montarBancada(indice, etapa, abrigo, 2 + semente % 97);
}
