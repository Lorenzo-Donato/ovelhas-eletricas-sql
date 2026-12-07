#include "campanha/ctf.hpp"
#include "i18n/idioma.hpp"

#include <array>
#include <utility>

namespace {
struct Par {
    std::string_view pt, en;
    std::string_view em(Idioma idioma) const { return idioma == Idioma::portugues ? pt : en; }
};

struct Caso {
    Par titulo, tema, personagem, fala, licao, objetivo, dados, dica, exemplo, seed, verificacao, recompensa;
    Par termo = {};
};

// O diário do Pastor, com a busca vulnerável. Serve ao ataque (C4) e à defesa (C7).
constexpr Par diario{R"SQL(
CREATE TABLE diario(id integer PRIMARY KEY, autor text NOT NULL, texto text NOT NULL, publico boolean NOT NULL);
INSERT INTO diario VALUES
 (1,'oito','O sino voltou a tocar.',true),
 (2,'iris','Soldei a porta da baia norte.',true),
 (3,'oito','Nuvem sonhou com o mar de novo.',true),
 (4,'pastor','Lembrete: trocar a senha do portão.',false),
 (5,'pastor','FLAG{QU0TE_Y0UR_INPUTS}',false),
 (6,'cobre','A fita do Farol chegou.',true);
CREATE FUNCTION buscar_diario(p_autor text) RETURNS TABLE(autor text, texto text)
LANGUAGE plpgsql STABLE AS $$
BEGIN
    RETURN QUERY EXECUTE
        'SELECT autor, texto FROM diario WHERE publico AND autor = ''' || p_autor || '''';
END;
$$;
)SQL", R"SQL(
CREATE TABLE diary(id integer PRIMARY KEY, author text NOT NULL, body text NOT NULL, shared boolean NOT NULL);
INSERT INTO diary VALUES
 (1,'oito','The bell rang again.',true),
 (2,'iris','I welded the north pen gate.',true),
 (3,'oito','Nuvem dreamed of the sea again.',true),
 (4,'shepherd','Reminder: change the gate password.',false),
 (5,'shepherd','FLAG{QU0TE_Y0UR_INPUTS}',false),
 (6,'cobre','The Lighthouse tape arrived.',true);
CREATE FUNCTION search_diary(p_author text) RETURNS TABLE(author text, body text)
LANGUAGE plpgsql STABLE AS $$
BEGIN
    RETURN QUERY EXECUTE
        'SELECT author, body FROM diary WHERE shared AND author = ''' || p_author || '''';
END;
$$;
)SQL"};

const std::array<Caso, totalCtf> casos{{
    {{"O Lobo Entre Nós", "The Wolf Among Us"},
     {"CTF / NOT EXISTS", "CTF / NOT EXISTS"},
     {"Cobre", "Cobre"},
     {"Cobre espalha as fichas na mesa. «O rebanho tem 24 registros, mas só 23 ovelhas nasceram. E alguém andou escrevendo flags nas observações para nos confundir.»",
      "Cobre spreads the cards on the desk. “The flock has 24 records, but only 23 sheep were born. And somebody has been writing flags in the notes to throw us off.”"},
     {"Num CTF você recebe um problema, não um exercício de sintaxe. Explore o esquema com SELECT * FROM tabela ou com information_schema.columns, desconfie das flags falsas e, quando tiver certeza, envie a consulta que devolve só a flag verdadeira, numa linha e numa coluna. Aqui, a entidade sem nascimento é a que nunca foi ovelha.",
      "In a CTF you get a problem, not a syntax drill. Explore the schema with SELECT * FROM table or information_schema.columns, distrust the fake flags and, once you're sure, submit the query that returns only the real flag, in one row and one column. Here, the entity with no birth is the one that was never a sheep."},
     {"Encontre a entidade que não tem nascimento registrado e devolva apenas a observacao dela, que guarda a flag.",
      "Find the entity with no recorded birth and return only its note, which holds the flag."},
     {"entidades(id, nome, baia, observacao)\nnascimentos(entidade_id, nascida_em)",
      "entities(id, name, pen, note)\nbirths(entity_id, born_at)"},
     {"Três observações parecem flags. Só uma pertence a quem não tem linha em nascimentos: NOT EXISTS resolve.",
      "Three notes look like flags. Only one belongs to whoever has no row in births: NOT EXISTS does it."},
     {"SELECT e.observacao AS flag FROM entidades e WHERE NOT EXISTS (SELECT FROM nascimentos n WHERE n.entidade_id = e.id);",
      "SELECT e.note AS flag FROM entities e WHERE NOT EXISTS (SELECT FROM births b WHERE b.entity_id = e.id);"},
     {R"SQL(
CREATE TABLE entidades(id integer PRIMARY KEY, nome text NOT NULL, baia text NOT NULL, observacao text NOT NULL);
CREATE TABLE nascimentos(entidade_id integer PRIMARY KEY REFERENCES entidades, nascida_em date NOT NULL);
INSERT INTO entidades
SELECT n, 'ovelha-' || lpad(n::text, 3, '0'), chr(64 + (n + 5) / 6), 'ok' FROM generate_series(1, 24) AS n;
UPDATE entidades SET observacao = 'FLAG{THE_WOLF_WAS_NEVER_A_SHEEP}' WHERE id = 17;
UPDATE entidades SET observacao = 'FLAG{N0T_EVERY_FLAG_IS_REAL}' WHERE id = 4;
UPDATE entidades SET observacao = 'FLAG{L00K_AT_THE_BIRTHS}' WHERE id = 22;
INSERT INTO nascimentos SELECT n, date '2026-03-01' + n FROM generate_series(1, 24) AS n WHERE n <> 17;
)SQL", R"SQL(
CREATE TABLE entities(id integer PRIMARY KEY, name text NOT NULL, pen text NOT NULL, note text NOT NULL);
CREATE TABLE births(entity_id integer PRIMARY KEY REFERENCES entities, born_at date NOT NULL);
INSERT INTO entities
SELECT n, 'sheep-' || lpad(n::text, 3, '0'), chr(64 + (n + 5) / 6), 'ok' FROM generate_series(1, 24) AS n;
UPDATE entities SET note = 'FLAG{THE_WOLF_WAS_NEVER_A_SHEEP}' WHERE id = 17;
UPDATE entities SET note = 'FLAG{N0T_EVERY_FLAG_IS_REAL}' WHERE id = 4;
UPDATE entities SET note = 'FLAG{L00K_AT_THE_BIRTHS}' WHERE id = 22;
INSERT INTO births SELECT n, date '2026-03-01' + n FROM generate_series(1, 24) AS n WHERE n <> 17;
)SQL"},
     {},
     {"Cobre risca o registro 017. «O lobo nunca foi ovelha. Só copiou a lã.»",
      "Cobre strikes out record 017. “The wolf was never a sheep. It just copied the wool.”"}},

    {{"O Crachá Roubado", "The Stolen Badge"},
     {"CTF / GROUP BY e HAVING", "CTF / GROUP BY and HAVING"},
     {"Cobre", "Cobre"},
     {"«O cofre abre com o código de um crachá. Todos parecem ter uma flag, mas só um código aparece em dois crachás ao mesmo tempo.»",
      "“The vault opens with a badge code. Every code seems to hold a flag, but only one code shows up on two badges at once.”"},
     {"Num CTF você recebe um problema, não um exercício de sintaxe. Explore o esquema, desconfie das flags falsas e envie a consulta que devolve só a flag verdadeira. GROUP BY junta os crachás pelo código; HAVING count(*) > 1 guarda só os grupos repetidos.",
      "In a CTF you get a problem, not a syntax drill. Explore the schema, distrust the fake flags and submit the query that returns only the real flag. GROUP BY gathers badges by code; HAVING count(*) > 1 keeps only the repeated groups."},
     {"Devolva apenas o segredo do cofre guardado sob o código de crachá que aparece mais de uma vez.",
      "Return only the vault secret stored under the badge code that appears more than once."},
     {"crachas(ovelha_id, codigo)\ncofre(codigo, segredo)", "badges(sheep_id, code)\nvault(code, secret)"},
     {"Ache o codigo repetido em crachas com GROUP BY e HAVING e use-o para filtrar cofre.",
      "Find the repeated code in badges with GROUP BY and HAVING, then use it to filter vault."},
     {"SELECT segredo AS flag FROM cofre WHERE codigo IN (SELECT codigo FROM crachas GROUP BY codigo HAVING count(*) > 1);",
      "SELECT secret AS flag FROM vault WHERE code IN (SELECT code FROM badges GROUP BY code HAVING count(*) > 1);"},
     {R"SQL(
CREATE TABLE crachas(ovelha_id integer PRIMARY KEY, codigo text NOT NULL);
CREATE TABLE cofre(codigo text PRIMARY KEY, segredo text NOT NULL);
INSERT INTO crachas SELECT n, 'CR-' || lpad((n * 7 % 31)::text, 2, '0') FROM generate_series(1, 24) AS n;
UPDATE crachas SET codigo = (SELECT codigo FROM crachas WHERE ovelha_id = 9) WHERE ovelha_id = 21;
INSERT INTO cofre SELECT DISTINCT codigo, 'FLAG{' || upper(substr(md5(codigo), 1, 12)) || '}' FROM crachas;
UPDATE cofre SET segredo = 'FLAG{CL0NED_BADGE_SAME_W00L}' WHERE codigo = (SELECT codigo FROM crachas WHERE ovelha_id = 9);
)SQL", R"SQL(
CREATE TABLE badges(sheep_id integer PRIMARY KEY, code text NOT NULL);
CREATE TABLE vault(code text PRIMARY KEY, secret text NOT NULL);
INSERT INTO badges SELECT n, 'CR-' || lpad((n * 7 % 31)::text, 2, '0') FROM generate_series(1, 24) AS n;
UPDATE badges SET code = (SELECT code FROM badges WHERE sheep_id = 9) WHERE sheep_id = 21;
INSERT INTO vault SELECT DISTINCT code, 'FLAG{' || upper(substr(md5(code), 1, 12)) || '}' FROM badges;
UPDATE vault SET secret = 'FLAG{CL0NED_BADGE_SAME_W00L}' WHERE code = (SELECT code FROM badges WHERE sheep_id = 9);
)SQL"},
     {},
     {"O cofre range e abre. Dentro, só uma etiqueta: a ovelha 21 nunca recebeu crachá próprio.",
      "The vault creaks open. Inside there is just a tag: sheep 21 never got a badge of its own."}},

    {{"O Rebanho Fantasma", "The Ghost Flock"},
     {"CTF / integridade referencial e NULL", "CTF / referential integrity and NULL"},
     {"Cobre", "Cobre"},
     {"«As leituras não têm chave estrangeira. Algumas apontam para ovelhas que não existem; outras nem dizem de quem são. A flag está espalhada pelas leituras fantasmas.»",
      "“The readings have no foreign key. Some point to sheep that don't exist; others don't even say whose they are. The flag is scattered across the ghost readings.”"},
     {"Num CTF você recebe um problema, não um exercício de sintaxe. Uma leitura fantasma tem ovelha_id preenchido, mas sem ovelha correspondente. Uma leitura com ovelha_id NULL é outra coisa: LEFT JOIN ... IS NULL mistura as duas. Junte os pedaços em ordem com string_agg(sinal, '' ORDER BY id).",
      "In a CTF you get a problem, not a syntax drill. A ghost reading has a sheep_id filled in but no matching sheep. A reading whose sheep_id is NULL is something else: LEFT JOIN ... IS NULL mixes the two. Join the pieces in order with string_agg(signal, '' ORDER BY id)."},
     {"Junte, em ordem de id, o sinal das leituras com ovelha_id preenchido que não existe em ovelhas. Devolva a flag numa linha.",
      "Join, in id order, the signal of every reading whose sheep_id is filled in but does not exist in sheep. Return the flag in one row."},
     {"ovelhas(id, nome)\nleituras(id, ovelha_id, sinal)", "sheep(id, name)\nreadings(id, sheep_id, signal)"},
     {"Exclua as leituras com ovelha_id NULL e use NOT EXISTS para achar as órfãs. string_agg(sinal, '' ORDER BY id) monta a flag.",
      "Exclude readings with a NULL sheep_id and use NOT EXISTS to find the orphans. string_agg(signal, '' ORDER BY id) builds the flag."},
     {"SELECT string_agg(l.sinal, '' ORDER BY l.id) AS flag FROM leituras l WHERE l.ovelha_id IS NOT NULL AND NOT EXISTS (SELECT FROM ovelhas o WHERE o.id = l.ovelha_id);",
      "SELECT string_agg(r.signal, '' ORDER BY r.id) AS flag FROM readings r WHERE r.sheep_id IS NOT NULL AND NOT EXISTS (SELECT FROM sheep s WHERE s.id = r.sheep_id);"},
     {R"SQL(
CREATE TABLE ovelhas(id integer PRIMARY KEY, nome text NOT NULL);
CREATE TABLE leituras(id integer PRIMARY KEY, ovelha_id integer, sinal text NOT NULL);
INSERT INTO ovelhas VALUES (1,'Oito'),(2,'Nuvem'),(3,'Pixel'),(4,'Faísca'),(5,'Lua'),(6,'Duna');
INSERT INTO leituras VALUES
 (10,1,'ok'),(11,40,'FLAG{'),(12,2,'ok'),(13,NULL,'FLAG{NULL_'),(14,3,'ok'),(15,41,'GH0ST_'),
 (16,NULL,'IS_N0T_'),(17,6,'ok'),(18,42,'R0WS_HAVE_'),(19,4,'ok'),(20,NULL,'A_GH0ST}'),
 (21,43,'N0_PARENT}'),(22,5,'ok');
)SQL", R"SQL(
CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL);
CREATE TABLE readings(id integer PRIMARY KEY, sheep_id integer, signal text NOT NULL);
INSERT INTO sheep VALUES (1,'Oito'),(2,'Nuvem'),(3,'Pixel'),(4,'Faísca'),(5,'Lua'),(6,'Duna');
INSERT INTO readings VALUES
 (10,1,'ok'),(11,40,'FLAG{'),(12,2,'ok'),(13,NULL,'FLAG{NULL_'),(14,3,'ok'),(15,41,'GH0ST_'),
 (16,NULL,'IS_N0T_'),(17,6,'ok'),(18,42,'R0WS_HAVE_'),(19,4,'ok'),(20,NULL,'A_GH0ST}'),
 (21,43,'N0_PARENT}'),(22,5,'ok');
)SQL"},
     {},
     {"Os quatro fantasmas se calam. Uma chave estrangeira teria barrado todos eles na porta.",
      "The four ghosts fall silent. A foreign key would have stopped every one of them at the door."}},

    {{"O Pastor Corrompido", "The Corrupted Shepherd"},
     {"CTF / injeção de SQL em laboratório", "CTF / SQL injection in a lab"},
     {"Cobre", "Cobre"},
     {"«O terminal público só deixa chamar buscar_diario(autor). A função monta o SQL colando o texto que você manda. O Pastor escondeu uma flag numa entrada privada.»",
      "“The public terminal only lets you call search_diary(author). The function builds its SQL by pasting in whatever text you send. The Shepherd hid a flag in a private entry.”"},
     {"Injeção de SQL acontece quando um valor vira parte do código. A função concatena p_autor entre aspas: se o valor fechar a aspa, o resto vira SQL. Um -- no fim comenta a aspa que sobra. Use $$...$$ para escrever o valor sem brigar com as aspas. Isto é um laboratório isolado; o C7 corrige a função.",
      "SQL injection happens when a value becomes part of the code. The function concatenates p_author between quotes: if the value closes the quote, the rest becomes SQL. A -- at the end comments out the leftover quote. Use $$...$$ to write the value without fighting the quotes. This is an isolated lab; C7 fixes the function."},
     {"Chame buscar_diario com um valor que injete uma condição e faça a função devolver a entrada privada que começa com FLAG{. Devolva apenas o texto dela.",
      "Call search_diary with a value that injects a condition so the function returns the private entry starting with FLAG{. Return only its body."},
     {"buscar_diario(p_autor) devolve (autor, texto)\ndiario(id, autor, texto, publico)",
      "search_diary(p_author) returns (author, body)\ndiary(id, author, body, shared)"},
     {"O SQL montado termina em autor = '<valor>'. Feche a aspa, acrescente OR texto LIKE 'FLAG{%' e comente o resto com --.",
      "The assembled SQL ends in author = '<value>'. Close the quote, add OR body LIKE 'FLAG{%' and comment out the rest with --."},
     {"SELECT texto AS flag FROM buscar_diario($$' OR texto LIKE 'FLAG{%' --$$);",
      "SELECT body AS flag FROM search_diary($$' OR body LIKE 'FLAG{%' --$$);"},
     diario,
     {},
     {"A função cospe a entrada privada. Íris anota a linha exata em que a aspa escapou.",
      "The function spits out the private entry. Íris notes the exact line where the quote escaped."},
     {"buscar_diario", "search_diary"}},

    {{"A Memória do Rebanho", "The Flock's Memory"},
     {"CTF / auditoria e investigação forense", "CTF / audit trails and forensics"},
     {"Cobre", "Cobre"},
     {"«O lobo trocou a senha do portão norte três vezes para apagar o rastro. A auditoria lembra de tudo, até do que ele quis esconder.»",
      "“The wolf changed the north gate password three times to cover its tracks. The audit log remembers everything, even what it tried to hide.”"},
     {"Uma tabela de auditoria guarda o valor antigo e o novo de cada alteração, com autor e momento. Para reconstruir a verdade, ordene pelo momento, não pelo id: ids nem sempre seguem a ordem dos fatos.",
      "An audit table keeps the old and new value of each change, with author and timestamp. To rebuild the truth, order by the timestamp, not the id: ids don't always follow the order of events."},
     {"Devolva apenas o valor_antigo da primeira alteração feita pelo autor 'lobo'. É a senha verdadeira, e é a flag.",
      "Return only the old_value of the first change made by author 'wolf'. It is the real password, and it is the flag."},
     {"fichas(id, nome, senha_portao)\nauditoria(id, ficha_id, valor_antigo, valor_novo, autor, momento)",
      "cards(id, name, gate_password)\naudit_log(id, card_id, old_value, new_value, author, changed_at)"},
     {"Filtre autor = 'lobo', ordene por momento e pegue a primeira linha. Ordenar por id leva a uma flag falsa.",
      "Filter author = 'wolf', order by changed_at and take the first row. Ordering by id leads to a fake flag."},
     {"SELECT valor_antigo AS flag FROM auditoria WHERE autor = 'lobo' ORDER BY momento LIMIT 1;",
      "SELECT old_value AS flag FROM audit_log WHERE author = 'wolf' ORDER BY changed_at LIMIT 1;"},
     {R"SQL(
CREATE TABLE fichas(id integer PRIMARY KEY, nome text NOT NULL, senha_portao text NOT NULL);
CREATE TABLE auditoria(id integer PRIMARY KEY, ficha_id integer NOT NULL, valor_antigo text, valor_novo text NOT NULL,
                       autor text NOT NULL, momento timestamp NOT NULL);
INSERT INTO fichas VALUES (3,'Oito','sino-05'),(7,'Portão norte','FLAG{THE_GATE_IS_OPEN}'),(9,'Íris','solda-12');
INSERT INTO auditoria VALUES
 (40,7,'FLAG{FAKE_TRAIL}','FLAG{THE_GATE_IS_OPEN}','lobo','2026-11-30 04:12'),
 (18,7,'portao-01','portao-02','iris','2026-11-28 09:00'),
 (51,7,'FLAG{AUD1T_TRA1LS_D0NT_L1E}','FLAG{N0TH1NG_T0_SEE}','lobo','2026-11-30 03:58'),
 (27,7,'portao-02','FLAG{AUD1T_TRA1LS_D0NT_L1E}','iris','2026-11-29 18:30'),
 (33,7,'FLAG{N0TH1NG_T0_SEE}','FLAG{FAKE_TRAIL}','lobo','2026-11-30 04:05'),
 (12,3,'sino-04','sino-05','oito','2026-11-27 07:15'),
 (45,9,'solda-11','solda-12','iris','2026-11-30 04:00');
)SQL", R"SQL(
CREATE TABLE cards(id integer PRIMARY KEY, name text NOT NULL, gate_password text NOT NULL);
CREATE TABLE audit_log(id integer PRIMARY KEY, card_id integer NOT NULL, old_value text, new_value text NOT NULL,
                       author text NOT NULL, changed_at timestamp NOT NULL);
INSERT INTO cards VALUES (3,'Oito','bell-05'),(7,'North gate','FLAG{THE_GATE_IS_OPEN}'),(9,'Íris','weld-12');
INSERT INTO audit_log VALUES
 (40,7,'FLAG{FAKE_TRAIL}','FLAG{THE_GATE_IS_OPEN}','wolf','2026-11-30 04:12'),
 (18,7,'gate-01','gate-02','iris','2026-11-28 09:00'),
 (51,7,'FLAG{AUD1T_TRA1LS_D0NT_L1E}','FLAG{N0TH1NG_T0_SEE}','wolf','2026-11-30 03:58'),
 (27,7,'gate-02','FLAG{AUD1T_TRA1LS_D0NT_L1E}','iris','2026-11-29 18:30'),
 (33,7,'FLAG{N0TH1NG_T0_SEE}','FLAG{FAKE_TRAIL}','wolf','2026-11-30 04:05'),
 (12,3,'bell-04','bell-05','oito','2026-11-27 07:15'),
 (45,9,'weld-11','weld-12','iris','2026-11-30 04:00');
)SQL"},
     {},
     {"Íris digita a senha antiga no portão norte. Ele volta a obedecer a quem tem a chave certa.",
      "Íris types the old password into the north gate. It obeys whoever holds the right key again."}},

    {{"O Último Testemunho", "The Last Testimony"},
     {"CTF / CTE recursiva", "CTF / recursive CTE"},
     {"Cobre", "Cobre"},
     {"«Cada testemunho cita o próximo. O primeiro é aquele que ninguém cita. Siga a corrente até o fim, e cuidado com a roda que gira em círculo.»",
      "“Each testimony points to the next. The first is the one nobody points to. Follow the chain to the end, and watch out for the wheel that spins in circles.”"},
     {"WITH RECURSIVE começa com uma consulta-âncora e repete a parte recursiva enquanto ela trouxer linhas novas. Guarde um contador de passos para remontar a ordem. Uma corrente circular não tem começo: ninguém fica de fora das citações dela.",
      "WITH RECURSIVE starts with an anchor query and repeats the recursive part while it keeps returning new rows. Keep a step counter to rebuild the order. A circular chain has no start: every member is pointed to by someone."},
     {"Comece pelo testemunho que nenhum outro cita, siga proximo_id até o fim e junte os trechos na ordem da corrente. Devolva a flag numa linha.",
      "Start from the testimony no other points to, follow next_id to the end and join the fragments in chain order. Return the flag in one row."},
     {"testemunhos(id, proximo_id, trecho)", "testimonies(id, next_id, fragment)"},
     {"Âncora: o id que não aparece em proximo_id. Parte recursiva: JOIN em t.id = c.proximo_id, com passo + 1. Termine com string_agg(trecho, '' ORDER BY passo).",
      "Anchor: the id that never appears in next_id. Recursive part: JOIN on t.id = c.next_id, with step + 1. Finish with string_agg(fragment, '' ORDER BY step)."},
     {"WITH RECURSIVE cadeia(id, proximo_id, trecho, passo) AS (\n  SELECT id, proximo_id, trecho, 1 FROM testemunhos t\n  WHERE NOT EXISTS (SELECT FROM testemunhos x WHERE x.proximo_id = t.id)\n  UNION ALL\n  SELECT t.id, t.proximo_id, t.trecho, c.passo + 1 FROM cadeia c JOIN testemunhos t ON t.id = c.proximo_id\n)\nSELECT string_agg(trecho, '' ORDER BY passo) AS flag FROM cadeia;",
      "WITH RECURSIVE chain(id, next_id, fragment, step) AS (\n  SELECT id, next_id, fragment, 1 FROM testimonies t\n  WHERE NOT EXISTS (SELECT FROM testimonies x WHERE x.next_id = t.id)\n  UNION ALL\n  SELECT t.id, t.next_id, t.fragment, c.step + 1 FROM chain c JOIN testimonies t ON t.id = c.next_id\n)\nSELECT string_agg(fragment, '' ORDER BY step) AS flag FROM chain;"},
     {R"SQL(
CREATE TABLE testemunhos(id integer PRIMARY KEY, proximo_id integer, trecho text NOT NULL);
INSERT INTO testemunhos VALUES
 (88,5,'_THE_'),(12,34,'FLAG{'),(41,17,'FLAG{'),(63,29,'_T0_'),(56,12,'AND_R0UND}'),
 (17,88,'F0LL0W'),(70,NULL,'END}'),(34,56,'R0UND_'),(5,63,'CHA1N'),(29,70,'THE_');
)SQL", R"SQL(
CREATE TABLE testimonies(id integer PRIMARY KEY, next_id integer, fragment text NOT NULL);
INSERT INTO testimonies VALUES
 (88,5,'_THE_'),(12,34,'FLAG{'),(41,17,'FLAG{'),(63,29,'_T0_'),(56,12,'AND_R0UND}'),
 (17,88,'F0LL0W'),(70,NULL,'END}'),(34,56,'R0UND_'),(5,63,'CHA1N'),(29,70,'THE_');
)SQL"},
     {},
     {"A última voz da corrente diz o que faltava. A roda continua girando sozinha, sem ninguém para ouvir.",
      "The last voice in the chain says what was missing. The wheel keeps spinning on its own, with nobody listening."}},

    {{"Fechar a injeção", "Close the Injection"},
     {"SECURITY / parâmetros em SQL dinâmico", "SECURITY / parameters in dynamic SQL"},
     {"Íris", "Íris"},
     {"Íris aponta para buscar_diario. «Foi por aqui que a flag vazou. Conserte a função sem tirar a busca do ar.»",
      "Íris points at search_diary. “This is where the flag leaked. Fix the function without taking the search offline.”"},
     {"Nunca cole um valor no texto do SQL. Em PL/pgSQL, EXECUTE '... WHERE autor = $1' USING p_autor passa o valor como parâmetro; format('... %L', p_autor) escapa o valor como literal. Uma função LANGUAGE sql com WHERE d.autor = p_autor também resolve. Qualifique as colunas (d.autor) se a consulta não for dinâmica, porque RETURNS TABLE cria variáveis com os mesmos nomes. CREATE OR REPLACE FUNCTION mantém o nome e a assinatura.",
      "Never paste a value into the SQL text. In PL/pgSQL, EXECUTE '... WHERE author = $1' USING p_author passes the value as a parameter; format('... %L', p_author) escapes it as a literal. A LANGUAGE sql function with WHERE d.author = p_author works too. Qualify the columns (d.author) if the query isn't dynamic, because RETURNS TABLE creates variables with the same names. CREATE OR REPLACE FUNCTION keeps the name and signature."},
     {"Reescreva buscar_diario(p_autor text) para que o parâmetro seja tratado como valor. A busca por 'oito' deve continuar trazendo as duas entradas públicas dela, e nenhuma injeção pode trazer entradas privadas. Rode /checar.",
      "Rewrite search_diary(p_author text) so the parameter is treated as a value. Searching for 'oito' must still return her two shared entries, and no injection may return private entries. Run /check."},
     {"buscar_diario(p_autor) devolve (autor, texto)\ndiario(id, autor, texto, publico)",
      "search_diary(p_author) returns (author, body)\ndiary(id, author, body, shared)"},
     {"Use CREATE OR REPLACE FUNCTION com RETURN QUERY EXECUTE '... autor = $1' USING p_autor.",
      "Use CREATE OR REPLACE FUNCTION with RETURN QUERY EXECUTE '... author = $1' USING p_author."},
     {"CREATE OR REPLACE FUNCTION buscar_diario(p_autor text) RETURNS TABLE(autor text, texto text)\nLANGUAGE plpgsql STABLE AS $$\nBEGIN\n    RETURN QUERY EXECUTE\n        'SELECT autor, texto FROM diario WHERE publico AND autor = $1' USING p_autor;\nEND;\n$$;",
      "CREATE OR REPLACE FUNCTION search_diary(p_author text) RETURNS TABLE(author text, body text)\nLANGUAGE plpgsql STABLE AS $$\nBEGIN\n    RETURN QUERY EXECUTE\n        'SELECT author, body FROM diary WHERE shared AND author = $1' USING p_author;\nEND;\n$$;"},
     diario,
     {R"SQL(
SELECT
  NOT EXISTS (SELECT FROM buscar_diario($$x' OR NOT publico --$$))
  AND NOT EXISTS (SELECT FROM buscar_diario($$' OR true --$$)) AS "Bloqueie a injeção no parâmetro",
  (SELECT count(*) FROM buscar_diario('oito')) = 2
  AND NOT EXISTS (SELECT FROM buscar_diario('pastor')) AS "Devolva só as entradas públicas da autora pedida",
  (SELECT count(*) FROM diario) = 6 AS "Preserve o diário";
)SQL", R"SQL(
SELECT
  NOT EXISTS (SELECT FROM search_diary($$x' OR NOT shared --$$))
  AND NOT EXISTS (SELECT FROM search_diary($$' OR true --$$)) AS "Block injection through the parameter",
  (SELECT count(*) FROM search_diary('oito')) = 2
  AND NOT EXISTS (SELECT FROM search_diary('shepherd')) AS "Return only the requested author's shared entries",
  (SELECT count(*) FROM diary) = 6 AS "Preserve the diary";
)SQL"},
     {"A mesma injeção agora volta vazia. O diário continua aberto para quem só quer ler.",
      "The same injection now comes back empty. The diary stays open for anyone who just wants to read."}},

    {{"O Arquivo Proibido", "The Forbidden Archive"},
     {"SECURITY / GRANT, REVOKE e views", "SECURITY / GRANT, REVOKE and views"},
     {"Íris", "Íris"},
     {"«Alguém deu ao vigia leitura do cofre inteiro. Ele só precisa saber quais ids existem, e continuar lendo os avisos.»",
      "“Somebody gave the guard read access to the whole vault. It only needs to know which ids exist, and to keep reading the notices.”"},
     {"Menor privilégio: cada papel recebe só o que precisa. REVOKE SELECT ON tabela FROM papel retira a leitura. Uma view expõe só algumas colunas; GRANT SELECT ON view TO papel libera a view sem liberar a tabela base.",
      "Least privilege: each role gets only what it needs. REVOKE SELECT ON table FROM role removes read access. A view exposes only some columns; GRANT SELECT ON view TO role grants the view without granting the base table."},
     {"Revogue a leitura do cofre para vigia e mantenha a de avisos. Crie a view cofre_publico apenas com a coluna id do cofre e conceda SELECT nela ao vigia. Rode /checar.",
      "Revoke the guard's read access to vault and keep its access to notices. Create the view public_vault with only the vault's id column and grant SELECT on it to guard. Run /check."},
     {"cofre(id, segredo)\navisos(id, texto)\npapel: vigia", "vault(id, secret)\nnotices(id, body)\nrole: guard"},
     {"Três comandos: REVOKE SELECT ON cofre FROM vigia; CREATE VIEW cofre_publico AS SELECT id FROM cofre; GRANT SELECT ON cofre_publico TO vigia.",
      "Three commands: REVOKE SELECT ON vault FROM guard; CREATE VIEW public_vault AS SELECT id FROM vault; GRANT SELECT ON public_vault TO guard."},
     {"REVOKE SELECT ON cofre FROM vigia;\nCREATE VIEW cofre_publico AS SELECT id FROM cofre;\nGRANT SELECT ON cofre_publico TO vigia;",
      "REVOKE SELECT ON vault FROM guard;\nCREATE VIEW public_vault AS SELECT id FROM vault;\nGRANT SELECT ON public_vault TO guard;"},
     {R"SQL(
CREATE TABLE cofre(id integer PRIMARY KEY, segredo text NOT NULL);
CREATE TABLE avisos(id integer PRIMARY KEY, texto text NOT NULL);
INSERT INTO cofre VALUES (1,'FLAG{LEAST_PRIVILEGE_WINS}'),(2,'senha do portão: sino-05');
INSERT INTO avisos VALUES (1,'O sino toca às cinco.'),(2,'A ponte fecha à meia-noite.');
GRANT SELECT ON cofre, avisos TO vigia;
)SQL", R"SQL(
CREATE TABLE vault(id integer PRIMARY KEY, secret text NOT NULL);
CREATE TABLE notices(id integer PRIMARY KEY, body text NOT NULL);
INSERT INTO vault VALUES (1,'FLAG{LEAST_PRIVILEGE_WINS}'),(2,'gate password: bell-05');
INSERT INTO notices VALUES (1,'The bell rings at five.'),(2,'The bridge closes at midnight.');
GRANT SELECT ON vault, notices TO guard;
)SQL"},
     {R"SQL(
SELECT
  NOT has_table_privilege('vigia', 'cofre', 'SELECT')
  AND NOT has_any_column_privilege('vigia', 'cofre', 'SELECT') AS "Revogue a leitura do cofre para vigia",
  has_table_privilege('vigia', 'avisos', 'SELECT') AS "Mantenha a leitura dos avisos",
  EXISTS (SELECT FROM pg_views WHERE schemaname = current_schema() AND viewname = 'cofre_publico')
  AND ARRAY(SELECT attname::text FROM pg_attribute WHERE attrelid = to_regclass('cofre_publico')
            AND attnum > 0 AND NOT attisdropped ORDER BY attnum) = ARRAY['id'] AS "Crie a view cofre_publico só com id",
  COALESCE(has_table_privilege('vigia', to_regclass('cofre_publico'), 'SELECT'), false) AS "Conceda SELECT na view ao vigia";
)SQL", R"SQL(
SELECT
  NOT has_table_privilege('guard', 'vault', 'SELECT')
  AND NOT has_any_column_privilege('guard', 'vault', 'SELECT') AS "Revoke the guard's read access to vault",
  has_table_privilege('guard', 'notices', 'SELECT') AS "Keep read access to notices",
  EXISTS (SELECT FROM pg_views WHERE schemaname = current_schema() AND viewname = 'public_vault')
  AND ARRAY(SELECT attname::text FROM pg_attribute WHERE attrelid = to_regclass('public_vault')
            AND attnum > 0 AND NOT attisdropped ORDER BY attnum) = ARRAY['id'] AS "Create public_vault with only id",
  COALESCE(has_table_privilege('guard', to_regclass('public_vault'), 'SELECT'), false) AS "Grant SELECT on the view to guard";
)SQL"},
     {"O vigia ainda vê os números do cofre, mas o segredo voltou a ser segredo.",
      "The guard still sees the vault's numbers, but the secret is a secret again."}},

    {{"Cada um no seu pasto", "Everyone in Their Own Pasture"},
     {"SECURITY / Row Level Security", "SECURITY / Row Level Security"},
     {"Íris", "Íris"},
     {"«Os diários ficam numa tabela só. O vigia pode ler os públicos, mas os privados são de quem escreveu.»",
      "“All the diaries live in one table. The guard may read the shared ones, but the private ones belong to whoever wrote them.”"},
     {"Row Level Security filtra linhas por papel. ALTER TABLE ... ENABLE ROW LEVEL SECURITY liga o filtro: sem política, quem não é dono não vê nada. CREATE POLICY nome ON tabela FOR SELECT TO papel USING (condição) libera as linhas em que a condição é verdadeira. O dono da tabela continua vendo tudo.",
      "Row Level Security filters rows per role. ALTER TABLE ... ENABLE ROW LEVEL SECURITY turns the filter on: with no policy, anyone other than the owner sees nothing. CREATE POLICY name ON table FOR SELECT TO role USING (condition) allows the rows where the condition is true. The table owner still sees everything."},
     {"Ative Row Level Security em diarios e crie uma política de leitura para vigia que mostre só as linhas com publico verdadeiro. Rode /checar.",
      "Enable Row Level Security on diaries and create a read policy for guard that shows only rows where shared is true. Run /check."},
     {"diarios(id, dona, texto, publico)\npapel: vigia", "diaries(id, author, body, shared)\nrole: guard"},
     {"ALTER TABLE diarios ENABLE ROW LEVEL SECURITY; depois CREATE POLICY ... ON diarios FOR SELECT TO vigia USING (publico).",
      "ALTER TABLE diaries ENABLE ROW LEVEL SECURITY; then CREATE POLICY ... ON diaries FOR SELECT TO guard USING (shared)."},
     {"ALTER TABLE diarios ENABLE ROW LEVEL SECURITY;\nCREATE POLICY leitura_publica ON diarios FOR SELECT TO vigia USING (publico);",
      "ALTER TABLE diaries ENABLE ROW LEVEL SECURITY;\nCREATE POLICY shared_reads ON diaries FOR SELECT TO guard USING (shared);"},
     {R"SQL(
CREATE TABLE diarios(id integer PRIMARY KEY, dona text NOT NULL, texto text NOT NULL, publico boolean NOT NULL);
INSERT INTO diarios VALUES
 (1,'oito','Hoje o sino tocou duas vezes.',true),
 (2,'nuvem','Sonhei que o mar falava.',false),
 (3,'iris','Porta norte soldada.',true),
 (4,'duna','FLAG{R0W_LEVEL_SECUR1TY}',false),
 (5,'pixel','A antena voltou.',true);
GRANT SELECT ON diarios TO vigia;
)SQL", R"SQL(
CREATE TABLE diaries(id integer PRIMARY KEY, author text NOT NULL, body text NOT NULL, shared boolean NOT NULL);
INSERT INTO diaries VALUES
 (1,'oito','The bell rang twice today.',true),
 (2,'nuvem','I dreamed the sea was talking.',false),
 (3,'iris','North gate welded.',true),
 (4,'duna','FLAG{R0W_LEVEL_SECUR1TY}',false),
 (5,'pixel','The antenna is back.',true);
GRANT SELECT ON diaries TO guard;
)SQL"},
     // A conferência lê a tabela como o próprio vigia: é ele quem precisa ver só o que é público.
     {R"SQL(
SET LOCAL ROLE vigia;
SELECT
  (SELECT relrowsecurity FROM pg_class WHERE oid = 'diarios'::regclass) AS "Ative Row Level Security em diarios",
  EXISTS (SELECT FROM pg_policies WHERE schemaname = current_schema() AND tablename = 'diarios'
          AND cmd IN ('SELECT', 'ALL')) AS "Crie uma política de leitura em diarios",
  ARRAY(SELECT id FROM diarios ORDER BY id) = ARRAY[1, 3, 5] AS "O vigia deve ver só as linhas públicas";
)SQL", R"SQL(
SET LOCAL ROLE guard;
SELECT
  (SELECT relrowsecurity FROM pg_class WHERE oid = 'diaries'::regclass) AS "Enable Row Level Security on diaries",
  EXISTS (SELECT FROM pg_policies WHERE schemaname = current_schema() AND tablename = 'diaries'
          AND cmd IN ('SELECT', 'ALL')) AS "Create a read policy on diaries",
  ARRAY(SELECT id FROM diaries ORDER BY id) = ARRAY[1, 3, 5] AS "The guard must see only the shared rows";
)SQL"},
     {"Cada diário volta para o seu pasto. O de Duna, com a última flag, agora só ela abre.",
      "Every diary goes back to its own pasture. Duna's, with the last flag, now opens only for her."}},
}};

Missao montar(const Caso& c, Idioma idioma) {
    Missao m{};
    m.titulo = c.titulo.em(idioma);
    m.tema = c.tema.em(idioma);
    m.personagem = c.personagem.em(idioma);
    m.fala = c.fala.em(idioma);
    m.licao = c.licao.em(idioma);
    m.objetivo = c.objetivo.em(idioma);
    m.dados = c.dados.em(idioma);
    m.dica = c.dica.em(idioma);
    m.exemplo = c.exemplo.em(idioma);
    m.seed = std::string(c.seed.em(idioma));
    m.verificacao = c.verificacao.em(idioma);
    m.recompensa = c.recompensa.em(idioma);
    // Sem verificação de estado, o caso é uma consulta. As flags não dependem de dados
    // variáveis: o segundo conjunto repete o primeiro e a flag encontrada é a resposta.
    m.consulta = m.verificacao.empty();
    if (m.consulta) {
        m.seedAlternativo = m.seed;
    }
    if (!c.termo.pt.empty()) {
        m.termos = {c.termo.em(idioma)};
    }
    return m;
}

std::array<Missao, totalCtf> catalogo(Idioma idioma) {
    std::array<Missao, totalCtf> lista;
    for (int i = 0; i < totalCtf; ++i) {
        lista[static_cast<std::size_t>(i)] = montar(casos[static_cast<std::size_t>(i)], idioma);
    }
    return lista;
}
} // namespace

const Missao& missaoCtf(int indice) {
    if (idiomaAtual() == Idioma::portugues) {
        static const auto pt = catalogo(Idioma::portugues);
        return pt.at(static_cast<std::size_t>(indice));
    }
    static const auto en = catalogo(Idioma::ingles);
    return en.at(static_cast<std::size_t>(indice));
}
