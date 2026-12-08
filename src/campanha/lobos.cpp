#include "campanha/lobos.hpp"
#include "campanha/roteiro.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <deque>

namespace {
using namespace encontro;

// O rebanho tem 24 membros em quatro baias (A a D, seis em cada). § marca o id do lobo
// no conjunto; @ escolhe o conjunto, como nos chefes.
constexpr std::string_view rebanho = R"SQL(
CREATE TABLE flock (id integer PRIMARY KEY, pen text NOT NULL, charge integer NOT NULL);
INSERT INTO flock SELECT n, chr(64+(n+5)/6), 40+(n*37+@*13)%55 FROM generate_series(1,24) AS n;
)SQL";

std::string comRebanho(std::string_view resto) {
    return std::string(rebanho) + std::string(resto);
}

// Cada lobo guarda o SQL do seu banco; os textos dos encontros apontam para cá.
std::deque<std::string>& bancos() {
    static std::deque<std::string> textos;
    return textos;
}

std::string_view guardar(std::string sql) {
    return bancos().emplace_back(std::move(sql));
}

Chefe semCadastro(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo sem Cadastro", "The Unregistered Wolf"},
        {"O contador do portão marca 24 cabeças, mas o cartório genético só conhece 23 nascimentos. Uma delas nunca foi registrada.",
         "The gate counter shows 24 heads, but the genetic registry only knows 23 births. One of them was never registered."}};
    return r.confronto({"Sem registro, sem rebanho. O lobo baixa as orelhas e a lã falsa cai no chão da quarentena.",
                        "No record, no flock. The wolf lowers its ears and the fake wool falls on the quarantine floor."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE genetics (sheep_id integer PRIMARY KEY, species text NOT NULL);
INSERT INTO genetics SELECT id, 'sheep' FROM flock WHERE id <> §;
INSERT INTO genetics VALUES (90+@, 'sheep');
)SQL")), {
        consulta(r.objetivo(
            {"Quem não nasceu aqui", "Who wasn't born here"},
            {"«Todo mundo que pasta aqui tem certidão. Quase todo mundo.»", "“Everyone grazing here has a certificate. Almost everyone.”"},
            {"Retorne o id de cada membro de flock que não tem registro em genetics.",
             "Return the id of every flock member with no record in genetics."},
            "flock(id, pen, charge)\ngenetics(sheep_id, species)",
            {"Use NOT EXISTS, ou LEFT JOIN com WHERE g.sheep_id IS NULL. Um registro em genetics sem ovelha não importa aqui. A ficha «EXISTS e NOT EXISTS · testar se há correspondência» do Caderno (guia) mostra o teste.",
             "Use NOT EXISTS, or LEFT JOIN with WHERE g.sheep_id IS NULL. A genetics record without a sheep doesn't matter here. The «EXISTS and NOT EXISTS · test for a row» card in the Notebook (guide) shows the test."},
            "SELECT f.id FROM flock f WHERE NOT EXISTS (SELECT 1 FROM genetics g WHERE g.sheep_id = f.id);",
            {"Um nome aparece em suspect. O crachá dele treme. Oito encosta no ferrolho. «Fica na tela. Eu cuido da porteira.»",
             "One name appears in suspect. Its badge trembles. Oito reaches for the latch. “Keep your eyes on the screen. I've got the gate.”"},
            {"Anti-join / NOT EXISTS ou LEFT JOIN", "Anti-join / NOT EXISTS or LEFT JOIN"},
            {"Para achar quem está em flock mas falta em genetics, você tem dois caminhos equivalentes:\n"
             "  1) LEFT JOIN genetics g ON g.sheep_id = f.id WHERE g.sheep_id IS NULL (como na Estação).\n"
             "  2) WHERE NOT EXISTS (SELECT 1 FROM genetics g WHERE g.sheep_id = f.id), que testa diretamente se não há linha correspondente.",
             "To find rows present in flock and absent from genetics, you have two equivalent tools:\n"
             "  1) LEFT JOIN genetics g ON g.sheep_id = f.id WHERE g.sheep_id IS NULL (as in Bridge Station).\n"
             "  2) WHERE NOT EXISTS (SELECT 1 FROM genetics g WHERE g.sheep_id = f.id), which directly tests for the absence of a matching row."},
            {"SELECT a.n FROM (VALUES (1), (2)) AS a(n)\nWHERE NOT EXISTS (SELECT 1 FROM (VALUES (1)) AS b(n) WHERE b.n = a.n);\n-- devolve apenas 2.",
             "SELECT a.n FROM (VALUES (1), (2)) AS a(n)\nWHERE NOT EXISTS (SELECT 1 FROM (VALUES (1)) AS b(n) WHERE b.n = a.n);\n-- returns only 2."},
            {"FROM flock f percorre cada membro na baia. NOT EXISTS procura a certidão com g.sheep_id = f.id e só deixa passar o id sem registro.",
             "FROM flock f scans each member in the pens. NOT EXISTS looks up a certificate with g.sheep_id = f.id and keeps only the id with no record."}), "suspect"),
        alteracao(r.objetivo(
            {"Quarentena", "Quarantine"},
            {"«Leve só quem está na lista. Ninguém mais sai da baia.»", "“Take only who is on the list. Nobody else leaves their pen.”"},
            {"Mude para 'quarantine' a pen do membro de flock listado em suspect. Os outros ficam onde estão. Use /checar.",
             "Set pen to 'quarantine' for the flock member listed in suspect. Everyone else stays put. Use /check."},
            "flock(id, pen, charge)\nsuspect(id)",
            {"UPDATE flock SET pen = ... WHERE id IN (SELECT id FROM suspect).",
             "UPDATE flock SET pen = ... WHERE id IN (SELECT id FROM suspect)."},
            "UPDATE flock SET pen = 'quarantine' WHERE id IN (SELECT id FROM suspect);",
            {"A porteira da quarentena fecha.", "The quarantine gate closes."},
            {"DML / UPDATE com WHERE ... IN", "DML / UPDATE with WHERE ... IN"},
            {"UPDATE tabela SET coluna = novo_valor WHERE condição altera linhas já existentes sem mexer nas demais. "
             "Quando os alvos estão guardados noutra tabela de uma coluna (suspect), WHERE id IN (SELECT id FROM suspect) seleciona exatamente quem aparece nessa lista. Sem WHERE, o UPDATE mudaria o rebanho inteiro! Depois de rodar o comando, valide com /checar.",
             "UPDATE table SET column = new_value WHERE condition modifies existing rows while leaving every other row untouched. "
             "When target IDs live in a one-column helper table (suspect), WHERE id IN (SELECT id FROM suspect) selects only those IDs. Without WHERE, UPDATE would move the entire flock! After running your SQL, verify with /check."},
            {"-- Exemplo de forma:\n-- UPDATE tabela SET coluna = 'valor' WHERE id IN (SELECT id FROM lista);",
             "-- Shape example:\n-- UPDATE table SET column = 'value' WHERE id IN (SELECT id FROM list);"},
            {"UPDATE flock escolhe a tabela; SET pen = 'quarantine' grava a nova baia; WHERE id IN (SELECT id FROM suspect) restringe a mudança ao suspeito.",
             "UPDATE flock chooses the table; SET pen = 'quarantine' sets the new pen; WHERE id IN (SELECT id FROM suspect) restricts the change to the suspect."}),
            {"SELECT (SELECT array_agg(id ORDER BY id) FROM flock WHERE pen = 'quarantine') = (SELECT array_agg(id ORDER BY id) FROM suspect) AND (SELECT count(*) FROM flock WHERE pen IN ('A','B','C','D')) = 23 AS \"Isole só o suspeito\";",
             "SELECT (SELECT array_agg(id ORDER BY id) FROM flock WHERE pen = 'quarantine') = (SELECT array_agg(id ORDER BY id) FROM suspect) AND (SELECT count(*) FROM flock WHERE pen IN ('A','B','C','D')) = 23 AS \"Isolate only the suspect\";"},
            idioma, {"UPDATE"})
    });
}

Chefe crachaRoubado(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo do Crachá Roubado", "The Stolen Badge Wolf"},
        {"Dois crachás iguais passaram pelo leitor com um mês de diferença. Um deles foi copiado.",
         "Two identical badges went through the reader a month apart. One of them was copied."}};
    return r.confronto({"Com UNIQUE no lugar, o leitor recusa a cópia. O lobo fica do lado de fora da cerca.",
                        "With UNIQUE in place, the reader refuses the copy. The wolf is left outside the fence."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE badges (code text NOT NULL, sheep_id integer NOT NULL, issued_at timestamp NOT NULL);
INSERT INTO badges SELECT 'C-'||(100+n), n, timestamp '2142-05-01' + n * interval '1 day'
  FROM generate_series(1,24) AS n WHERE n <> §;
INSERT INTO badges VALUES ('C-'||(100 + § % 24 + 1), §, timestamp '2142-06-15' + @ * interval '1 hour');
)SQL")), {
        consulta(r.objetivo(
            {"O código repetido", "The repeated code"},
            {"«Um crachá é de uma ovelha só. Ache o código que aparece duas vezes.»",
             "“A badge belongs to one sheep only. Find the code that shows up twice.”"},
            {"Retorne o code de cada crachá que aparece em mais de uma linha de badges.",
             "Return the code of every badge that appears in more than one row of badges."},
            "badges(code, sheep_id, issued_at)",
            {"Agrupe por code e filtre os grupos com HAVING COUNT(*) > 1.",
             "Group by code and keep the groups with HAVING COUNT(*) > 1."},
            "SELECT code FROM badges GROUP BY code HAVING COUNT(*) > 1;",
            {"O código vai para stolen. Íris ergue dois crachás. «O leitor acha que são iguais. Qual das duas ovelhas ele reconheceu primeiro?»",
             "The code goes into stolen. Íris holds up two badges. “The reader thinks they're the same. Which sheep did it recognize first?”"},
            {"GROUP BY / HAVING COUNT(*) > 1", "GROUP BY / HAVING COUNT(*) > 1"},
            {"GROUP BY reúne todas as linhas com o mesmo code num grupo só. HAVING COUNT(*) > 1 mantém apenas os códigos que apareceram duas ou mais vezes.",
             "GROUP BY gathers all rows sharing the same code into a single group. HAVING COUNT(*) > 1 keeps only codes that appeared twice or more."},
            {"SELECT v FROM (VALUES ('A'), ('B'), ('A')) AS t(v) GROUP BY v HAVING COUNT(*) > 1;\n-- devolve 'A'.",
             "SELECT v FROM (VALUES ('A'), ('B'), ('A')) AS t(v) GROUP BY v HAVING COUNT(*) > 1;\n-- returns 'A'."},
            {"GROUP BY code forma um grupo por crachá e HAVING COUNT(*) > 1 filtra apenas o código clonado.",
             "GROUP BY code forms one group per badge code and HAVING COUNT(*) > 1 filters for the cloned code."}), "stolen"),
        consulta(r.objetivo(
            {"Quem copiou", "Who copied it"},
            {"«A dona de verdade recebeu primeiro. A cópia veio depois.»", "“The real owner got it first. The copy came later.”"},
            {"Entre as linhas de badges com o code de stolen, retorne o sheep_id de quem recebeu o crachá por último.",
             "Among the badges rows whose code is in stolen, return the sheep_id of whoever got the badge last."},
            "badges(code, sheep_id, issued_at)\nstolen(code)",
            {"Junte badges a stolen pelo code, ordene por issued_at DESC e fique com a primeira linha.",
             "Join badges to stolen on code, sort by issued_at DESC and keep the first row."},
            "SELECT b.sheep_id FROM badges b JOIN stolen s ON s.code = b.code ORDER BY b.issued_at DESC LIMIT 1;",
            {"O suspeito vai para suspect. O leitor apita outra vez. «Segura a fila», diz Íris. «Ainda tem dois crachás abrindo a mesma porteira.»",
             "The suspect goes into suspect. The reader beeps again. “Hold the line,” says Íris. “Two badges still open the same gate.”"},
            {"JOIN / ORDER BY DESC / LIMIT 1", "JOIN / ORDER BY DESC / LIMIT 1"},
            {"Ligue badges à lista stolen pelo code em comum. Em datas e carimbos de tempo (timestamp), ORDER BY issued_at DESC coloca o registro mais recente no topo, e LIMIT 1 entrega quem chegou por último.",
             "Join badges to stolen on their shared code. On timestamps, ORDER BY issued_at DESC puts the latest timestamp first, and LIMIT 1 picks the last recipient."},
            {"SELECT quem FROM (VALUES (10, TIMESTAMP '2142-05-01'), (22, TIMESTAMP '2142-06-15')) AS v(quem, ts)\nORDER BY ts DESC LIMIT 1;",
             "SELECT who FROM (VALUES (10, TIMESTAMP '2142-05-01'), (22, TIMESTAMP '2142-06-15')) AS v(who, ts)\nORDER BY ts DESC LIMIT 1;"},
            {"O JOIN isola os portadores do código roubado; ORDER BY b.issued_at DESC LIMIT 1 aponta quem emitiu a cópia depois.",
             "The JOIN isolates holders of the stolen code; ORDER BY b.issued_at DESC LIMIT 1 picks the later copy."}), "suspect"),
        alteracao(r.objetivo(
            {"Um código, um dono", "One code, one owner"},
            {"«Tire a cópia e garanta que o leitor nunca mais aceite duas iguais.»",
             "“Remove the copy and make sure the reader never accepts two of the same again.”"},
            {"Apague de badges a linha do sheep_id que está em suspect. Depois adicione UNIQUE na coluna code. Use /checar.",
             "Delete from badges the row of the sheep_id in suspect. Then add UNIQUE to the code column. Use /check."},
            "badges(code, sheep_id, issued_at)\nsuspect(sheep_id)",
            {"Primeiro DELETE ... WHERE sheep_id IN (SELECT sheep_id FROM suspect); depois ALTER TABLE badges ADD UNIQUE (code). Com a cópia lá, o UNIQUE falharia.",
             "First DELETE ... WHERE sheep_id IN (SELECT sheep_id FROM suspect); then ALTER TABLE badges ADD UNIQUE (code). With the copy still there, UNIQUE would fail."},
            "DELETE FROM badges WHERE sheep_id IN (SELECT sheep_id FROM suspect);\nALTER TABLE badges ADD UNIQUE (code);",
            {"O leitor aprende a regra.", "The reader learns the rule."},
            {"DELETE + ALTER TABLE ... ADD UNIQUE", "DELETE + ALTER TABLE ... ADD UNIQUE"},
            {"Uma restrição UNIQUE verifica imediatamente as linhas que já estão na tabela. Se você tentar criar o UNIQUE antes de remover a duplicata, o PostgreSQL recusará com erro 23505. Primeiro apague a linha do suspeito com DELETE FROM badges WHERE sheep_id IN (SELECT sheep_id FROM suspect); em seguida trave a coluna com ALTER TABLE badges ADD UNIQUE (code).",
             "A UNIQUE constraint immediately validates existing rows. Trying to add UNIQUE while a duplicate still exists fails with SQLSTATE 23505. First remove the suspect's row with DELETE FROM badges WHERE sheep_id IN (SELECT sheep_id FROM suspect); then lock the column down with ALTER TABLE badges ADD UNIQUE (code)."},
            {"-- Ordem obrigatória:\n-- 1. DELETE FROM ... WHERE ... IN (SELECT ...);\n-- 2. ALTER TABLE ... ADD UNIQUE (...);",
             "-- Required sequence:\n-- 1. DELETE FROM ... WHERE ... IN (SELECT ...);\n-- 2. ALTER TABLE ... ADD UNIQUE (...);"},
            {"DELETE remove a cópia identificada em suspect, permitindo que ALTER TABLE badges ADD UNIQUE (code) valide as 23 linhas restantes e impeça novas cópias.",
             "DELETE removes the copy listed in suspect, allowing ALTER TABLE badges ADD UNIQUE (code) to validate the 23 remaining rows and block future duplicates."}),
            {"SELECT NOT EXISTS (SELECT FROM badges WHERE sheep_id IN (SELECT sheep_id FROM suspect)) AND (SELECT count(*) FROM badges) = 23 AS \"Apague só o crachá copiado\", EXISTS (SELECT FROM pg_constraint WHERE conrelid = to_regclass('badges') AND contype = 'u' AND pg_get_constraintdef(oid) = 'UNIQUE (code)') AS \"Proteja code com UNIQUE\";",
             "SELECT NOT EXISTS (SELECT FROM badges WHERE sheep_id IN (SELECT sheep_id FROM suspect)) AND (SELECT count(*) FROM badges) = 23 AS \"Delete only the copied badge\", EXISTS (SELECT FROM pg_constraint WHERE conrelid = to_regclass('badges') AND contype = 'u' AND pg_get_constraintdef(oid) = 'UNIQUE (code)') AS \"Protect code with UNIQUE\";"},
            idioma, {"DELETE", "ALTER TABLE"}, {}, true)
    });
}

Chefe invisivel(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo Invisível", "The Invisible Wolf"},
        {"Todo mundo tem registro em genetics. Mesmo assim, o farejador de Oito não para de latir para a baia.",
         "Everyone has a record in genetics. Even so, Oito's sniffer keeps barking at the pen."}};
    return r.confronto({"Com NOT NULL, ninguém mais se esconde num campo vazio. O lobo aparece na tela, nítido.",
                        "With NOT NULL, nobody can hide in an empty field again. The wolf shows up on screen, sharp."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE genetics (sheep_id integer PRIMARY KEY, species text);
INSERT INTO genetics SELECT id, CASE WHEN id = § THEN NULL ELSE 'sheep' END FROM flock;
)SQL")), {
        consulta(r.objetivo(
            {"O campo vazio", "The empty field"},
            {"«Se a espécie não diz ovelha, eu quero ver.»", "“If the species doesn't say sheep, I want to see it.”"},
            {"Retorne o sheep_id de cada registro de genetics cujo species não é 'sheep'.",
             "Return the sheep_id of every genetics record whose species is not 'sheep'."},
            "genetics(sheep_id, species)",
            {"species <> 'sheep' não devolve as linhas com NULL: comparar NULL dá desconhecido, e o WHERE descarta. Use IS DISTINCT FROM 'sheep' ou acrescente OR species IS NULL.",
             "species <> 'sheep' does not return NULL rows: comparing NULL gives unknown, and WHERE drops it. Use IS DISTINCT FROM 'sheep' or add OR species IS NULL."},
            "SELECT sheep_id FROM genetics WHERE species IS DISTINCT FROM 'sheep';",
            {"O vazio tem dono. O id vai para suspect. Cobre vira a ficha para a luz. «Por trás desse borrão ainda dá pra ver a marca da unha.»",
             "The empty field has an owner. The id goes into suspect. Cobre lifts the card to the light. “You can still see the claw mark under that smudge.”"},
            {"Lógica de três valores / IS DISTINCT FROM", "Three-valued logic / IS DISTINCT FROM"},
            {"Em SQL, comparar qualquer valor com NULL usando = ou <> produz UNKNOWN (desconhecido), e o WHERE descarta linhas desconhecidas! Por isso WHERE species <> 'sheep' perde justamente quem deixou species em NULL.\n"
             "Você pode cobrir o NULL explicitamente com WHERE species <> 'sheep' OR species IS NULL, ou usar o operador IS DISTINCT FROM, que trata NULL como diferente de qualquer valor preenchido (e igual apenas a outro NULL).",
             "In SQL, comparing anything with NULL using = or <> yields UNKNOWN, and WHERE drops unknown rows! As a result, WHERE species <> 'sheep' misses anyone whose species is NULL.\n"
             "Cover NULL explicitly with WHERE species <> 'sheep' OR species IS NULL, or use IS DISTINCT FROM, which treats NULL as distinct from any non-null value (and equal only to NULL)."},
            {"SELECT v, (v <> 'ok') AS diferente_comum, (v IS DISTINCT FROM 'ok') AS distinto\nFROM (VALUES ('ok'), ('erro'), (NULL)) AS t(v);",
             "SELECT v, (v <> 'ok') AS plain_not_equal, (v IS DISTINCT FROM 'ok') AS distinct_from\nFROM (VALUES ('ok'), ('err'), (NULL)) AS t(v);"},
            {"IS DISTINCT FROM 'sheep' devolve TRUE tanto para valores diferentes ('wolf') quanto para NULL, revelando o registro apagado.",
             "IS DISTINCT FROM 'sheep' evaluates to TRUE both for other strings ('wolf') and for NULL, exposing the blanked-out row."}), "suspect"),
        alteracao(r.objetivo(
            {"Nome aos bois", "Calling it what it is"},
            {"«Escreva o que ele é e não deixe ninguém mais ficar sem espécie.»", "“Write down what it is and don't let anyone go without a species again.”"},
            {"Em genetics, grave 'wolf' no species dos sheep_id de suspect. Depois torne species obrigatória com SET NOT NULL. Use /checar.",
             "In genetics, set species to 'wolf' for the sheep_id in suspect. Then make species required with SET NOT NULL. Use /check."},
            "genetics(sheep_id, species)\nsuspect(sheep_id)",
            {"UPDATE genetics SET species = 'wolf' WHERE sheep_id IN (...); depois ALTER TABLE genetics ALTER COLUMN species SET NOT NULL.",
             "UPDATE genetics SET species = 'wolf' WHERE sheep_id IN (...); then ALTER TABLE genetics ALTER COLUMN species SET NOT NULL."},
            "UPDATE genetics SET species = 'wolf' WHERE sheep_id IN (SELECT sheep_id FROM suspect);\nALTER TABLE genetics ALTER COLUMN species SET NOT NULL;",
            {"O farejador finalmente se acalma.", "The sniffer finally calms down."},
            {"ALTER COLUMN ... SET NOT NULL", "ALTER COLUMN ... SET NOT NULL"},
            {"Para tornar obrigatória uma coluna que já existe numa tabela, a sintaxe do DDL é:\n"
             "  ALTER TABLE nome_da_tabela ALTER COLUMN nome_da_coluna SET NOT NULL;\n"
             "O PostgreSQL confere todas as linhas antes de aceitar: primeiro preencha o NULL com UPDATE, e só depois aplique SET NOT NULL.",
             "To make an existing column mandatory, PostgreSQL DDL uses:\n"
             "  ALTER TABLE table_name ALTER COLUMN column_name SET NOT NULL;\n"
             "PostgreSQL checks every existing row first: fill in the NULL row with UPDATE before applying SET NOT NULL."},
            {"-- Primeiro preencha o NULL, depois trave a coluna:\n-- UPDATE ... SET ... WHERE ...;\n-- ALTER TABLE ... ALTER COLUMN ... SET NOT NULL;",
             "-- Fill the NULL value first, then enforce NOT NULL:\n-- UPDATE ... SET ... WHERE ...;\n-- ALTER TABLE ... ALTER COLUMN ... SET NOT NULL;"},
            {"O UPDATE preenche o único registro NULL com 'wolf'; em seguida ALTER TABLE genetics ALTER COLUMN species SET NOT NULL impede novos campos vazios.",
             "UPDATE fills the single NULL record with 'wolf'; ALTER TABLE genetics ALTER COLUMN species SET NOT NULL then prevents any future blank values."}),
            {"SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM genetics WHERE species = 'wolf') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM genetics WHERE species = 'sheep') = 23 AS \"Grave wolf só no suspeito\", EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('genetics') AND attname = 'species' AND attnotnull) AS \"Torne species NOT NULL\";",
             "SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM genetics WHERE species = 'wolf') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM genetics WHERE species = 'sheep') = 23 AS \"Write wolf only for the suspect\", EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('genetics') AND attname = 'species' AND attnotnull) AS \"Make species NOT NULL\";"},
            idioma, {"UPDATE", "ALTER TABLE"}, {}, true)
    });
}

Chefe madrugada(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo da Madrugada", "The Small-Hours Wolf"},
        {"Os sensores do Subsolo registram passos entre as baias quando o rebanho deveria estar dormindo.",
         "The Basement sensors record footsteps between the pens when the flock should be asleep."}};
    return r.confronto({"O registro de quarentena ganha uma linha. Na madrugada seguinte, os sensores ficam em silêncio.",
                        "The quarantine log gets a new line. The next night, the sensors stay quiet."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE movements (sheep_id integer NOT NULL, origin text NOT NULL, destination text NOT NULL, moved_at timestamp NOT NULL);
CREATE TABLE quarantine_log (sheep_id integer NOT NULL, reason text NOT NULL);
INSERT INTO movements SELECT n, 'A', 'B', timestamp '2142-05-18 08:00' + (n + @) * interval '7 minutes' FROM generate_series(1,24) AS n;
INSERT INTO movements SELECT n, 'B', 'A', timestamp '2142-05-18 15:00' + n * interval '3 minutes' FROM generate_series(1,24) AS n;
INSERT INTO movements VALUES
 (§, 'C', 'D', timestamp '2142-05-19 01:10'), (§, 'D', 'B', timestamp '2142-05-19 02:40'),
 (§, 'B', 'C', timestamp '2142-05-20 03:55'),
 ((§ + 5) % 24 + 1, 'A', 'C', timestamp '2142-05-19 04:00'),
 ((§ + 5) % 24 + 1, 'C', 'A', timestamp '2142-05-19 00:59'),
 ((§ + 11) % 24 + 1, 'D', 'A', timestamp '2142-05-19 02:00');
)SQL")), {
        consulta(r.objetivo(
            {"Passos fora de hora", "Footsteps at the wrong hour"},
            {"«Uma saída de madrugada pode ser sonambulismo. Duas já é plano.»", "“One trip in the small hours could be sleepwalking. Two is a plan.”"},
            {"Retorne o sheep_id de quem se moveu pelo menos duas vezes entre 01:00 (inclusive) e 04:00 (exclusive), em qualquer dia.",
             "Return the sheep_id of anyone who moved at least twice between 01:00 (inclusive) and 04:00 (exclusive), on any day."},
            "movements(sheep_id, origin, destination, moved_at)",
            {"Compare só a hora: moved_at::time >= '01:00' AND moved_at::time < '04:00'. Depois GROUP BY sheep_id com HAVING COUNT(*) >= 2.",
             "Compare the time only: moved_at::time >= '01:00' AND moved_at::time < '04:00'. Then GROUP BY sheep_id with HAVING COUNT(*) >= 2."},
            "SELECT sheep_id FROM movements WHERE moved_at::time >= '01:00' AND moved_at::time < '04:00' GROUP BY sheep_id HAVING COUNT(*) >= 2;",
            {"Os passos levam a uma baia só. O id vai para suspect. Nuvem sussurra: «Eu ouvi esses passos ontem. Achei que era o relógio.»",
             "The footsteps lead to a single pen. The id goes into suspect. Nuvem whispers, “I heard those steps last night. I thought it was the clock.”"},
            {"Conversão ::time / faixa semiaberta", "Casting ::time / half-open window"},
            {"No PostgreSQL, valor::tipo converte um dado para outro tipo. Converter um timestamp com moved_at::time extrai apenas o relógio do dia (por exemplo '02:40:00'), ignorando a data. Use >= '01:00' e < '04:00' para incluir 01:00 e excluir 04:00 em ponto.",
             "In PostgreSQL, value::type casts a value to another data type. Casting a timestamp with moved_at::time extracts just the time of day (such as '02:40:00'), ignoring the calendar date. Use >= '01:00' and < '04:00' to include 01:00 and exclude 04:00 sharp."},
            {"SELECT (TIMESTAMP '2142-05-19 02:40')::time AS relogio,\n       (TIMESTAMP '2142-05-19 04:00')::time < TIME '04:00' AS antes_das_quatro;",
             "SELECT (TIMESTAMP '2142-05-19 02:40')::time AS clock_time,\n       (TIMESTAMP '2142-05-19 04:00')::time < TIME '04:00' AS before_four;"},
            {"WHERE filtra apenas movimentos na madrugada independentemente do dia; GROUP BY sheep_id HAVING COUNT(*) >= 2 acha quem reincidiu.",
             "WHERE keeps only small-hours movements across all days; GROUP BY sheep_id HAVING COUNT(*) >= 2 finds repeat walkers."}), "suspect"),
        alteracao(r.objetivo(
            {"Livro da quarentena", "The quarantine log"},
            {"«Anote no livro. O que não está escrito, o Farol esquece.»", "“Write it in the log. What isn't written, the Lighthouse forgets.”"},
            {"Insira em quarantine_log uma linha para cada sheep_id de suspect, com reason 'nocturnal', usando INSERT ... SELECT. Use /checar.",
             "Insert into quarantine_log one row for each sheep_id in suspect, with reason 'nocturnal', using INSERT ... SELECT. Use /check."},
            "quarantine_log(sheep_id, reason)\nsuspect(sheep_id)",
            {"INSERT INTO quarantine_log (sheep_id, reason) SELECT sheep_id, 'nocturnal' FROM suspect;",
             "INSERT INTO quarantine_log (sheep_id, reason) SELECT sheep_id, 'nocturnal' FROM suspect;"},
            "INSERT INTO quarantine_log (sheep_id, reason) SELECT sheep_id, 'nocturnal' FROM suspect;",
            {"A linha fica no livro.", "The line stays in the log."},
            {"DML / INSERT INTO ... SELECT", "DML / INSERT INTO ... SELECT"},
            {"Em vez de digitar valores fixos com VALUES, INSERT INTO destino (col1, col2) SELECT expr1, expr2 FROM origem insere diretamente todas as linhas devolvidas pela consulta. Uma constante como 'nocturnal' no SELECT preenche a mesma razão para cada linha copiada.",
             "Instead of hardcoding VALUES, INSERT INTO target (col1, col2) SELECT expr1, expr2 FROM source inserts every row returned by the query. A literal constant like 'nocturnal' in SELECT supplies the same reason for each copied row."},
            {"-- Forma de INSERT ... SELECT:\n-- INSERT INTO destino (col_a, col_b) SELECT col_a, 'constante' FROM origem;",
             "-- INSERT ... SELECT shape:\n-- INSERT INTO target (col_a, col_b) SELECT col_a, 'constant' FROM source;"},
            {"O SELECT lê cada sheep_id de suspect junto com a constante 'nocturnal', e o INSERT grava o resultado em quarantine_log.",
             "SELECT reads every sheep_id from suspect alongside the literal 'nocturnal', and INSERT writes those rows into quarantine_log."}),
            {"SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM quarantine_log WHERE reason = 'nocturnal') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM quarantine_log) = (SELECT count(*) FROM suspect) AS \"Registre cada suspeito uma vez\";",
             "SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM quarantine_log WHERE reason = 'nocturnal') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM quarantine_log) = (SELECT count(*) FROM suspect) AS \"Log each suspect once\";"},
            idioma, {"INSERT"})
    });
}

Chefe faminto(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo Faminto", "The Hungry Wolf"},
        {"O estoque de feno do Farol caiu pela metade numa semana. Alguém está comendo por três.",
         "The Lighthouse hay stock dropped by half in a week. Someone is eating for three."}};
    return r.confronto({"Na quarentena, com a carga zerada, o lobo para de fingir que gosta de feno.",
                        "In quarantine, with its charge at zero, the wolf stops pretending to like hay."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE meals (sheep_id integer NOT NULL, food text NOT NULL, amount integer NOT NULL);
INSERT INTO meals SELECT n, CASE WHEN k % 2 = 0 THEN 'hay' ELSE 'grass' END,
  CASE WHEN n = § THEN 10 + k WHEN n = (§ + 3) % 24 + 1 THEN 6 + (k > 1)::int ELSE 2 + (n * k + @) % 4 END
  FROM generate_series(1,24) AS n, generate_series(1,3) AS k;
)SQL")), {
        consulta(r.objetivo(
            {"Quem come por três", "Who eats for three"},
            {"«Comer bem não é crime. Comer o dobro do rebanho inteiro já é suspeito.»",
             "“Eating well is no crime. Eating twice what the flock does is suspicious.”"},
            {"Retorne o sheep_id de quem comeu, somando todas as refeições, mais que o dobro da média dos totais do rebanho.",
             "Return the sheep_id of anyone whose total across all meals is more than twice the average of the flock's totals."},
            "meals(sheep_id, food, amount)",
            {"Some amount por sheep_id numa CTE. Depois compare cada total com 2 * (SELECT AVG(total) FROM a CTE). A média é dos totais, não das refeições.",
             "Sum amount per sheep_id in a CTE. Then compare each total with 2 * (SELECT AVG(total) FROM the CTE). Average the totals, not the meals."},
            "WITH totals AS (SELECT sheep_id, SUM(amount) AS total FROM meals GROUP BY sheep_id) SELECT sheep_id FROM totals WHERE total > 2 * (SELECT AVG(total) FROM totals);",
            {"Um prato fica sempre vazio. O id vai para suspect. Faísca recolhe a tigela. «Raspou até o esmalte. Amanhã o rebanho come em paz.»",
             "One plate is always empty. The id goes into suspect. Spark picks up the bowl. “Scraped right through the glaze. Tomorrow the flock eats in peace.”"},
            {"CTE + subconsulta escalar", "CTE + scalar subquery"},
            {"Há duas etapas de granularidade diferentes: primeiro somar as refeições de cada indivíduo numa CTE totals; depois comparar o total de cada linha com uma subconsulta escalar entre parênteses, 2 * (SELECT AVG(total) FROM totals), que devolve um único número para o filtro.",
             "Two grains are involved: first sum each member's meals in a totals CTE; then compare each row's total against a parenthesized scalar subquery, 2 * (SELECT AVG(total) FROM totals), which produces a single number for WHERE."},
            {"WITH s AS (SELECT id, v FROM (VALUES (1, 10), (2, 12), (3, 40)) AS t(id, v))\nSELECT id FROM s WHERE v > 2 * (SELECT AVG(v) FROM s);",
             "WITH s AS (SELECT id, v FROM (VALUES (1, 10), (2, 12), (3, 40)) AS t(id, v))\nSELECT id FROM s WHERE v > 2 * (SELECT AVG(v) FROM s);"},
            {"A CTE totals agrega SUM(amount) por sheep_id; a consulta externa lê totals duas vezes: uma para listar candidatos e outra na subconsulta escalar AVG(total).",
             "The totals CTE aggregates SUM(amount) per sheep_id; the outer query reads totals twice: once to scan candidates and once in the scalar AVG(total) subquery."}), "suspect"),
        alteracao(r.objetivo(
            {"Dieta de quarentena", "Quarantine diet"},
            {"«Mude a baia e corte a energia de uma vez, para ele não ter tempo de fugir.»",
             "“Change the pen and cut the power in one go, so it has no time to run.”"},
            {"Num único UPDATE, mude a pen para 'quarantine' e a charge para 0 do membro de flock listado em suspect. Use /checar.",
             "In a single UPDATE, set pen to 'quarantine' and charge to 0 for the flock member listed in suspect. Use /check."},
            "flock(id, pen, charge)\nsuspect(sheep_id)",
            {"SET aceita várias colunas separadas por vírgula: SET pen = ..., charge = ...",
             "SET takes several columns separated by commas: SET pen = ..., charge = ..."},
            "UPDATE flock SET pen = 'quarantine', charge = 0 WHERE id IN (SELECT sheep_id FROM suspect);",
            {"A tigela do lobo fica guardada.", "The wolf's bowl is put away."},
            {"UPDATE de múltiplas colunas", "Multi-column UPDATE"},
            {"Um único UPDATE pode alterar várias colunas da mesma linha atomicamente separando as atribuições por vírgula depois de SET: SET pen = 'quarantine', charge = 0.",
             "A single UPDATE can modify multiple columns of the same row atomically by separating assignments with commas after SET: SET pen = 'quarantine', charge = 0."},
            {"-- Forma de UPDATE múltiplo:\n-- UPDATE tabela SET col1 = 'a', col2 = 0 WHERE id IN (SELECT ...);",
             "-- Multi-column UPDATE shape:\n-- UPDATE table SET col1 = 'a', col2 = 0 WHERE id IN (SELECT ...);"},
            {"SET altera pen e charge na mesma instrução para todos os ids presentes em suspect.",
             "SET updates both pen and charge in a single statement for every id present in suspect."}),
            {"SELECT (SELECT array_agg(id ORDER BY id) FROM flock WHERE pen = 'quarantine' AND charge = 0) = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM flock WHERE pen IN ('A','B','C','D') AND charge > 0) = 23 AS \"Isole e zere só o suspeito\";",
             "SELECT (SELECT array_agg(id ORDER BY id) FROM flock WHERE pen = 'quarantine' AND charge = 0) = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM flock WHERE pen IN ('A','B','C','D') AND charge > 0) = 23 AS \"Isolate and drain only the suspect\";"},
            idioma, {"UPDATE"})
    });
}

Chefe falsificador(Idioma idioma) {
    const Roteiro r{idioma, {"O Lobo Falsificador", "The Forger Wolf"},
        {"Em genetics, as 24 cabeças são ovelhas. Mas alguém mexeu nos registros, e o Farol guarda cada alteração em audit_log.",
         "In genetics, all 24 heads are sheep. But someone tampered with the records, and the Lighthouse keeps every change in audit_log."}};
    return r.confronto({"A verdade volta para genetics. O lobo olha para a tela, e pela primeira vez a tela olha de volta.",
                        "The truth goes back into genetics. The wolf looks at the screen, and for the first time the screen looks back."},
                       guardar(comRebanho(R"SQL(
CREATE TABLE genetics (sheep_id integer PRIMARY KEY, species text NOT NULL);
CREATE TABLE audit_log (id integer PRIMARY KEY, sheep_id integer NOT NULL, field text NOT NULL,
  old_value text, new_value text, changed_at timestamp NOT NULL);
INSERT INTO genetics SELECT id, 'sheep' FROM flock;
INSERT INTO audit_log SELECT n, n, 'charge', (40 + n)::text, (45 + n)::text, timestamp '2142-05-10 09:00' + n * interval '1 hour'
  FROM generate_series(1,24) AS n WHERE n % 3 = @ % 3;
INSERT INTO audit_log VALUES
 (101, §, 'species', 'wolf', 'sheep', timestamp '2142-05-12 03:12'),
 (102, (§ + 7) % 24 + 1, 'species', 'sheep', 'wolf', timestamp '2142-05-12 10:00'),
 (103, (§ + 7) % 24 + 1, 'species', 'wolf', 'sheep', timestamp '2142-05-12 10:05');
)SQL")), {
        consulta(r.objetivo(
            {"A primeira mentira", "The first lie"},
            {"«Quem errou e corrigiu deixa duas linhas. Quem nasceu lobo começa a história como lobo.»",
             "“Whoever made a mistake and fixed it leaves two lines. Whoever was born a wolf starts the story as a wolf.”"},
            {"Usando audit_log, retorne o sheep_id cuja primeira alteração de species, pela ordem de changed_at, tinha old_value 'wolf'.",
             "Using audit_log, return the sheep_id whose first species change, ordered by changed_at, had old_value 'wolf'."},
            "audit_log(id, sheep_id, field, old_value, new_value, changed_at)",
            {"Numere as alterações de species de cada sheep_id com ROW_NUMBER() OVER (PARTITION BY sheep_id ORDER BY changed_at) e fique com a número 1. Filtrar só old_value = 'wolf' pega também quem corrigiu um erro.",
             "Number each sheep_id's species changes with ROW_NUMBER() OVER (PARTITION BY sheep_id ORDER BY changed_at) and keep number 1. Filtering only old_value = 'wolf' also catches whoever fixed a mistake."},
            "SELECT sheep_id FROM (SELECT sheep_id, old_value, ROW_NUMBER() OVER (PARTITION BY sheep_id ORDER BY changed_at) AS n FROM audit_log WHERE field = 'species') a WHERE n = 1 AND old_value = 'wolf';",
            {"A falsificação tem data e hora. O id vai para suspect. Cobre aponta a primeira linha. «Essa é a que ele achou que ninguém ia ler.»",
             "The forgery has a date and time. The id goes into suspect. Cobre points to the first line. “That's the one he thought nobody would read.”"},
            {"ROW_NUMBER() em CTE ou subconsulta", "ROW_NUMBER() in a CTE or subquery"},
            {"Funções de janela são calculadas depois do WHERE da mesma consulta, então você não pode escrever WHERE ROW_NUMBER() ... = 1 diretamente. Calcule ROW_NUMBER() OVER (PARTITION BY sheep_id ORDER BY changed_at) AS n numa CTE (WITH) ou subconsulta no FROM (WHERE field = 'species') e filtre n = 1 AND old_value = 'wolf' do lado de fora.",
             "Window functions run after WHERE in the same query block, so WHERE ROW_NUMBER() ... = 1 is not allowed directly. Compute ROW_NUMBER() OVER (PARTITION BY sheep_id ORDER BY changed_at) AS n inside a CTE (WITH) or FROM subquery (filtering field = 'species' first), then filter n = 1 AND old_value = 'wolf' in the outer query."},
            {"WITH hist AS (\n  SELECT id, antes, ROW_NUMBER() OVER (PARTITION BY id ORDER BY passo) AS n\n  FROM (VALUES (1, 1, 'wolf'), (2, 1, 'sheep'), (2, 2, 'wolf')) AS v(id, passo, antes)\n) SELECT id FROM hist WHERE n = 1 AND antes = 'wolf';",
             "WITH hist AS (\n  SELECT id, prev, ROW_NUMBER() OVER (PARTITION BY id ORDER BY step) AS n\n  FROM (VALUES (1, 1, 'wolf'), (2, 1, 'sheep'), (2, 2, 'wolf')) AS v(id, step, prev)\n) SELECT id FROM hist WHERE n = 1 AND prev = 'wolf';"},
            {"A subconsulta filtra field = 'species' e numera cada histórico por changed_at; a consulta externa fica com n = 1 cujo old_value original era 'wolf'.",
             "The inner query filters field = 'species' and numbers each history by changed_at; the outer query keeps n = 1 where the original old_value was 'wolf'."}), "suspect"),
        alteracao(r.objetivo(
            {"Restaurar a verdade", "Restoring the truth"},
            {"«Desfaça a mentira no registro, usando a lista que você montou.»", "“Undo the lie in the record, using the list you built.”"},
            {"Em genetics, grave 'wolf' no species de quem está em suspect, com UPDATE ... FROM suspect. Use /checar.",
             "In genetics, set species to 'wolf' for whoever is in suspect, using UPDATE ... FROM suspect. Use /check."},
            "genetics(sheep_id, species)\nsuspect(sheep_id)",
            {"No PostgreSQL, o FROM do UPDATE junta outra tabela, como um JOIN: UPDATE genetics g SET ... FROM suspect s WHERE g.sheep_id = s.sheep_id. Sem o WHERE, todas as linhas mudariam.",
             "In PostgreSQL, an UPDATE's FROM joins another table, like a JOIN: UPDATE genetics g SET ... FROM suspect s WHERE g.sheep_id = s.sheep_id. Without the WHERE, every row would change."},
            "UPDATE genetics g SET species = 'wolf' FROM suspect s WHERE g.sheep_id = s.sheep_id;",
            {"O registro volta a dizer a verdade.", "The record tells the truth again."},
            {"DML / UPDATE ... FROM", "DML / UPDATE ... FROM"},
            {"No PostgreSQL, UPDATE destino SET coluna = valor FROM outra_tabela WHERE destino.chave = outra_tabela.chave liga outra relação ao UPDATE, permitindo filtrar ou copiar valores dela. Sem a condição de igualdade no WHERE, toda linha da tabela destino seria alterada!",
             "In PostgreSQL, UPDATE target SET column = value FROM other_table WHERE target.key = other_table.key joins another relation into UPDATE, letting you filter or copy columns from it. Without the key match in WHERE, every row in target would be modified!"},
            {"-- Forma de UPDATE ... FROM:\n-- UPDATE genetics g SET species = 'wolf' FROM suspect s WHERE g.sheep_id = s.sheep_id;",
             "-- UPDATE ... FROM shape:\n-- UPDATE genetics g SET species = 'wolf' FROM suspect s WHERE g.sheep_id = s.sheep_id;"},
            {"FROM suspect s traz o id desmascarado e WHERE g.sheep_id = s.sheep_id garante que apenas a linha do falsificador receba 'wolf'.",
             "FROM suspect s brings in the unmasked id and WHERE g.sheep_id = s.sheep_id ensures only the forger's row is updated to 'wolf'."}),
            {"SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM genetics WHERE species = 'wolf') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM genetics WHERE species = 'sheep') = 23 AS \"Restaure só o falsificador\";",
             "SELECT (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM genetics WHERE species = 'wolf') = (SELECT array_agg(sheep_id ORDER BY sheep_id) FROM suspect) AND (SELECT count(*) FROM genetics WHERE species = 'sheep') = 23 AS \"Restore only the forger\";"},
            idioma, {"UPDATE"})
    });
}

std::string_view nomeEmPortugues(std::string_view nome) {
    static constexpr AliasSql nomes[] = {
        {"amount", "quantidade"}, {"audit_log", "auditoria"}, {"badges", "crachas"},
        {"changed_at", "alterado_em"}, {"charge", "carga"}, {"code", "codigo"},
        {"destination", "destino"}, {"field", "campo"}, {"flock", "rebanho"}, {"food", "alimento"},
        {"genetics", "registros_geneticos"}, {"grass", "capim"}, {"hay", "feno"}, {"issued_at", "emitido_em"},
        {"meals", "alimentacao"}, {"moved_at", "horario"}, {"movements", "movimentacoes"},
        {"new_value", "valor_novo"}, {"nocturnal", "noturno"}, {"old_value", "valor_antigo"},
        {"origin", "origem"}, {"pen", "baia"}, {"quarantine", "quarentena"},
        {"quarantine_log", "registro_quarentena"}, {"reason", "motivo"}, {"sheep", "ovelha"},
        {"sheep_id", "ovelha_id"}, {"species", "especie"}, {"stolen", "roubados"}, {"suspect", "suspeito"},
        {"total", "total"}, {"totals", "totais"}, {"wolf", "lobo"},
    };
    const auto it = std::ranges::find(nomes, nome, &AliasSql::first);
    return it != std::end(nomes) ? it->second : nome;
}

std::string localizar(std::string_view trecho) {
    return localizarTrecho(trecho, nomeEmPortugues);
}

struct CatalogoLobos {
    std::deque<std::string> textos;
    std::array<Chefe, totalLobos> lobos;

    explicit CatalogoLobos(Idioma idioma)
        : lobos{semCadastro(idioma), crachaRoubado(idioma), invisivel(idioma),
                madrugada(idioma), faminto(idioma), falsificador(idioma)} {
        if (idioma == Idioma::portugues) {
            for (auto& lobo : lobos) {
                localizarEncontro(lobo, textos, localizar);
            }
        }
    }
};

// O lobo muda de lugar em cada conjunto, para que nenhuma resposta dependa de um id fixo.
int idNoConjunto(int lobo, unsigned perfil) {
    return 1 + static_cast<int>((3 + 7 * static_cast<unsigned>(lobo) + 5 * perfil) % 24);
}

std::string montar(int lobo, int etapa, unsigned perfil) {
    auto sql = montarEncontro(loboDoRebanho(lobo), etapa, perfil);
    const auto id = std::to_string(idNoConjunto(lobo, perfil));
    for (auto pos = sql.find("§"); pos != sql.npos; pos = sql.find("§", pos + id.size())) {
        sql.replace(pos, std::string_view("§").size(), id);
    }
    return sql;
}
} // namespace

const Chefe& loboDoRebanho(int lobo) {
    static const CatalogoLobos pt(Idioma::portugues);
    static const CatalogoLobos en(Idioma::ingles);
    return (idiomaAtual() == Idioma::portugues ? pt : en).lobos.at(lobo);
}

Missao prepararEtapaLobo(int lobo, int etapa) {
    auto m = loboDoRebanho(lobo).etapas.at(etapa).missao;
    m.seed = montar(lobo, etapa, 0);
    if (m.consulta) {
        m.seedAlternativo = montar(lobo, etapa, 1);
    }
    return m;
}

std::string dadosProceduraisLobo(int lobo, int etapa, std::uint32_t semente) {
    semente ^= (static_cast<std::uint32_t>(lobo) + 11) * 0x9e3779b9U;
    semente ^= semente >> 16;
    return montar(lobo, etapa, 2 + semente % 97);
}

int idDoLobo(int lobo) {
    return idNoConjunto(lobo, 0);
}
