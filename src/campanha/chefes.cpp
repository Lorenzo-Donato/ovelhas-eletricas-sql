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
        {"Uma ovelha aparece dos dois lados da cerca. Oito segura o portão enquanto você confere os crachás.",
         "A sheep appears on both sides of the fence. Oito holds the gate while you check the badges."}};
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
         "Nuvem asks, “Will you follow me?” Oito says, “I'll follow whoever carries the signal.”"}),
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
            {"A guia dá o primeiro passo e o rebanho passa em fila.", "The guide takes the first step and the flock follows in single file."}))
    });
}

Chefe estacao(Idioma idioma) {
    const Roteiro r{idioma, {"O Pastor de Três Cabeças", "The Three-Headed Shepherd"},
        {"Três vozes emitem ordens diferentes no mesmo alto-falante. Duna passa uma lista de setores.",
         "Three voices give different orders through the same speaker. Duna hands you a list of sectors."}};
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
            {"Filtre os cartões por status. Um setor com dois cartões aparece duas vezes: agrupe por setor com GROUP BY, ou use SELECT DISTINCT, que descarta linhas repetidas.",
             "Filter cards by status. A sector with two cards shows up twice: group by sector with GROUP BY, or use SELECT DISTINCT, which drops repeated rows."},
            "SELECT DISTINCT sec.id AS sector_id, sec.head_id FROM sectors sec JOIN route_cards rc ON rc.sector_id=sec.id WHERE rc.status='ready';",
            {"As rotas confirmadas aparecem em open_routes. Duna tira o fone. «Tem gente chamando de um setor que nem aparece na lista.»",
             "The confirmed routes appear in open_routes. Duna takes off her headset. “Someone's calling from a sector that isn't even on the list.”"}), "open_routes"),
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
             "“I will when I know who still needs to hear us,” she says."}), "exposed_sectors"),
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
            {"Duna muda os canais com o rebanho em segurança.", "Duna switches channels with the flock safely out."}))
    });
    pastor.etapas[1].missao.licao = Frase{
        "Imagine três setores A, B e C, com rota apenas em A. Procure a ausência partindo da lista dos três setores. Se você partir da lista de rotas, B e C nunca chegam ao resultado. Depois da junção, a chave da rota fica NULL para os setores sem par.",
        "Imagine three sectors A, B and C, with an open route only in A. Look for missing routes starting from the list of all three sectors. If you start with the routes, B and C never reach the result. After the join, the route key is NULL for unmatched sectors."
    }.em(idioma);
    pastor.etapas[1].missao.tema = Frase{"LEFT JOIN / ausência de correspondência", "LEFT JOIN / missing matches"}.em(idioma);
    return pastor;
}

Chefe oficina(Idioma idioma) {
    const Roteiro r{idioma, {"A Tesoura de Íris", "Íris's Shears"},
        {"A máquina de tosquia fechou o corredor. Íris abre uma passagem por trás das baias.",
         "The shearing machine seals off the corridor. Íris opens a passage behind the pens."}};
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
             "“Wait until the last one is through,” says Íris."}),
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
             "The badges now show where each sheep is standing. Spark calls from the corridor, “Did you save me a spot?”"}),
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
            {"Faísca deixa o portão sabendo onde há espaço.", "Spark leaves the gate knowing where there's room."}))
    });
    for (auto& etapa : tesoura.etapas) {
        etapa.missao.painel = PainelPedagogico::baias;
    }
    return tesoura;
}

Chefe arquivo(Idioma idioma) {
    const Roteiro r{idioma, {"O Arquivista", "The Archivist"},
        {"Toda ordem carimbada no Arquivo vira uma ordem no rádio. Cobre encontrou uma pilha de testes em cima dos originais.",
         "Every order stamped in the Archive goes out over the radio. Cobre found a stack of test orders on top of the originals."}};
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
                      "Cobre points to the radio's red light. “If that comes on, the whole Archive can hear us. Let's rehearse first.”"}),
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
             "The guard hands back the slips. “It's your voice they'll hear now, Cobre.”"}),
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
            {"Filtre as ordens pelos IDs da lista clearance: WHERE id IN (SELECT id FROM clearance), ou UPDATE ... FROM clearance, como no remanejamento das baias da Oficina. No diário, INSERT ... SELECT com ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status.",
             "Filter the orders against the IDs in clearance: WHERE id IN (SELECT id FROM clearance), or UPDATE ... FROM clearance, like the pen shuffle in the Workshop. In the log, INSERT ... SELECT with ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status."},
            "BEGIN; UPDATE orders SET status='sent' WHERE id IN (SELECT id FROM clearance);\n"
            "INSERT INTO broadcast_log SELECT id, 'sent' FROM clearance ON CONFLICT (order_id) DO UPDATE SET status = EXCLUDED.status; COMMIT;",
            {"O rádio transmite só o que consta na lista.", "The radio transmits only the cleared orders."}),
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
        {"O Relojoeiro reinicia a ponte sempre que o relógio chega a zero. Há tempo para passar um grupo de cada vez.",
         "The Clockmaker resets the bridge every time the clock hits zero. There is time to cross one group at a time."}};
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
             "Oito says, “We'll call one from each lane.”"}),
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
             "The Clockmaker puts a paw on the siren. “If it goes off at the wrong time, nobody moves.”"}), "dispatch"),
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
             "Nuvem calls from the far bank, “I can still see sheep waiting. We'll stay here until they're all across.”"}),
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
            {"Oito vê a fila desaparecer do último degrau.", "Oito watches the line disappear from the last step."}))
    });
}

Chefe farol(Idioma idioma) {
    const Roteiro r{idioma, {"O Deus Astronauta", "The Astronaut God"},
        {"No alto do Farol há um traje do tamanho da torre. Seu braço intercepta o sinal e seu refletor varre o rebanho.",
         "A suit as tall as the tower stands atop the Lighthouse. Its arm blocks the signal and its searchlight sweeps the flock."}};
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
         "Duna listens to the static and whispers, “This time I heard someone breathing on the other end.”"}), "signal_ports");
    portas.missao.licao = Frase{
        "CROSS JOIN produz todas as combinações. Dois circuitos e um lado produzem duas linhas. Se houvesse três lados, seriam seis. A tabela de abrigo tem uma linha porque sua escolha já foi registrada.",
        "CROSS JOIN produces every combination. Two circuits and one side produce two rows. Three sides would produce six rows. The shelter table has one row because your choice has already been recorded."
    }.em(idioma);
    portas.missao.tema = "CROSS JOIN";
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
             "Oito radios in, “I counted five. You can climb now. I can see the searchlight from here.”"}),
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
             "Íris puts her ear to the suit. “Some parts respond. Some only sound like they do. Listen before you touch anything.”"}), "weak_points"),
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
             "“The visor lit up,” says Cobre. “If you can get to it, I'll pass you the cable from here.”"}), "active_circuits"),
        std::move(portas),
        consulta(r.objetivo(
            {"O eco da viseira", "The visor's echo"},
            {"«Envie o sinal pelas portas que abrimos. Ouça cada ponto uma vez, mesmo que o eco dê a volta.»",
             "“Send the signal through the ports we opened. Listen to each point once, even if the echo loops around.”"},
            {"Parta de todas as portas em signal_ports. Siga origin → destination em links. Retorne uma coluna com cada ponto alcançável uma vez, incluindo as portas.",
             "Start at every port in signal_ports. Follow origin → destination in links. Return one column with each reachable point once, including the ports."},
            "signal_ports(port)\nlinks(origin, destination)",
            {"Use WITH RECURSIVE e UNION numa CTE de uma coluna. A âncora vem de signal_ports.",
             "Use WITH RECURSIVE and UNION in a one-column CTE. Take the anchor from signal_ports."},
            "WITH RECURSIVE signal(point) AS (SELECT port FROM signal_ports UNION SELECT lk.destination FROM links lk JOIN signal sg ON sg.point=lk.origin) SELECT point FROM signal;",
            {"O último eco chega ao rádio. Uma voz atravessa o ruído.", "The last echo reaches the radio. A voice cuts through the noise."}))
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
        for (auto* trecho : {&m.fala, &m.objetivo, &m.dados, &m.dica, &m.exemplo, &m.verificacao, &m.recompensa}) {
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
