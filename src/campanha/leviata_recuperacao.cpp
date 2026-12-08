#include "campanha/leviata.hpp"
#include "i18n/idioma.hpp"

namespace {
constexpr auto paginas = R"SQL(
CREATE TABLE signals(id int PRIMARY KEY, note text NOT NULL);
CREATE TABLE spare_signals(id int PRIMARY KEY);
INSERT INTO signals SELECT n, repeat('signal ', 32) FROM generate_series(1, 450) AS t(n);
)SQL";
constexpr auto paginasAlternativas = R"SQL(
CREATE TABLE signals(id int PRIMARY KEY, note text NOT NULL);
CREATE TABLE spare_signals(id int PRIMARY KEY);
INSERT INTO signals SELECT n, repeat('reserve ', 16) FROM generate_series(1, 2800) AS t(n);
INSERT INTO spare_signals SELECT generate_series(1, 150);
)SQL";
constexpr auto medir = R"SQL(
SELECT name, current_setting('block_size')::int AS block_bytes,
       pg_relation_size(name::regclass) / current_setting('block_size')::int AS pages
FROM (VALUES ('signals'), ('spare_signals')) AS relations(name)
ORDER BY name;
)SQL";

constexpr auto esquemaDiario = R"SQL(
CREATE TABLE checkpoint_meta(lsn pg_lsn PRIMARY KEY);
CREATE TABLE checkpoint_pages(page_id int PRIMARY KEY, charge int NOT NULL);
CREATE TABLE journal(lsn pg_lsn PRIMARY KEY, tx int NOT NULL, kind text NOT NULL,
                     page_id int, charge int);
)SQL";
const std::string diario = std::string(esquemaDiario) + R"SQL(
INSERT INTO checkpoint_meta VALUES ('0/20');
INSERT INTO checkpoint_pages VALUES (1,10),(2,20),(3,30);
INSERT INTO journal VALUES
 ('0/10',1,'page',3,25),('0/18',1,'commit',NULL,NULL),
 ('0/21',2,'page',1,15),('0/25',2,'commit',NULL,NULL),
 ('0/30',3,'page',1,99),('0/34',3,'abort',NULL,NULL),
 ('0/38',4,'page',2,22),('0/39',4,'page',2,24),('0/3A',4,'commit',NULL,NULL),
 ('0/3B',5,'page',2,59),
 ('0/40',6,'page',4,41),('0/42',6,'commit',NULL,NULL);
)SQL";
const std::string diarioAlternativo = std::string(esquemaDiario) + R"SQL(
INSERT INTO checkpoint_meta VALUES ('0/A0');
INSERT INTO checkpoint_pages VALUES (4,40),(8,80),(9,90);
INSERT INTO journal VALUES
 ('0/92',10,'page',9,95),('0/95',10,'commit',NULL,NULL),
 ('0/A1',11,'page',4,41),('0/A3',11,'commit',NULL,NULL),
 ('0/A4',12,'page',8,81),('0/A5',12,'commit',NULL,NULL),
 ('0/A6',13,'page',4,47),('0/A7',13,'commit',NULL,NULL),
 ('0/B0',14,'page',8,88),('0/B1',14,'abort',NULL,NULL),
 ('0/B2',15,'page',5,55),('0/B3',15,'page',8,89),
 ('0/B4',16,'page',6,60),('0/B6',16,'commit',NULL,NULL);
)SQL";

constexpr auto reproduzir = R"SQL(
WITH candidatos AS (
    SELECT p.page_id, p.charge, c.lsn FROM checkpoint_pages AS p CROSS JOIN checkpoint_meta AS c
    UNION ALL
    SELECT w.page_id, w.charge, w.lsn
    FROM journal AS w CROSS JOIN checkpoint_meta AS c
    WHERE w.kind = 'page' AND w.lsn > c.lsn AND EXISTS (
        SELECT FROM journal AS f WHERE f.tx = w.tx AND f.kind = 'commit' AND f.lsn > w.lsn
    )
)
SELECT DISTINCT ON (page_id) page_id, charge
FROM candidatos ORDER BY page_id, lsn DESC;
)SQL";
}

Missao prepararRecuperacaoLeviata(int etapa) {
    if (etapa == 0) {
        return {
            .titulo = texto("Quantas páginas tem o arquivo?", "How many pages does the archive use?"),
            .tema = texto("Páginas de armazenamento", "Storage pages"),
            .personagem = "Oito",
            .fala = {},
            .licao = texto("As linhas ocupam páginas de tamanho fixo. current_setting('block_size') devolve esse tamanho em bytes. pg_relation_size lê o tamanho de uma relação em disco. Seu argumento regclass escolhe a relação, e a chamada padrão mede o arquivo principal. Uma tabela vazia pode ocupar zero páginas nesse arquivo.",
                           "Rows occupy fixed-size pages. current_setting('block_size') gives the page size in bytes. pg_relation_size measures on-disk space for a relation named by regclass. Its default measures the main fork. An empty table can use zero pages in that fork."),
            .objetivo = texto("Para signals e spare_signals, devolva o nome, o tamanho de uma página em bytes e o número de páginas do arquivo principal. Ordene pelo nome.",
                              "For signals and spare_signals, return the name, the page size in bytes, and the number of pages in the main fork. Sort by name."),
            .dados = "  signals(id, note) · spare_signals(id)",
            .dica = texto("Liste os nomes com VALUES e divida pg_relation_size(name::regclass) pelo tamanho de página convertido para inteiro.",
                          "List the names using VALUES and divide pg_relation_size(name::regclass) by the page size cast to an integer."),
            .exemplo = medir,
            .seed = std::string(paginas),
            .seedAlternativo = std::string(paginasAlternativas),
            .verificacao = {},
            .recompensa = texto("Você mediu as páginas reais das duas tabelas.", "You measured the actual pages used by the two tables."),
            .consulta = true,
            .ordemImporta = true,
        };
    }
    return {
        .titulo = texto("O diário do Escriba", "The scribe's log"),
        .tema = texto("Checkpoint e recuperação", "Checkpoint and recovery"),
        .personagem = "Oito",
        .fala = {},
        .licao = texto("O PostgreSQL registra mudanças no WAL antes de persistir as páginas correspondentes. Um LSN marca uma posição no log. Aqui o diário representa um modelo lógico simplificado. Parta do retrato no checkpoint, aplique as gravações confirmadas posteriores e ignore as transações sem COMMIT. Se a mesma página recebeu duas gravações elegíveis, vence a de maior LSN. No PostgreSQL real, a recuperação pode refazer mudanças físicas de transações que continuam invisíveis por não terem sido confirmadas.",
                       "PostgreSQL records changes in WAL before writing the corresponding pages to disk. An LSN marks a position in the log. This journal is a simplified logical model. Start from the checkpoint snapshot, apply committed writes after it, and ignore transactions without COMMIT. For multiple eligible writes to one page, keep the greatest LSN. Real PostgreSQL recovery can redo physical changes from transactions whose rows remain invisible because they never committed."),
        .objetivo = texto("Reconstrua page_id e charge após a falha. Use checkpoint_pages e journal. Aplique só gravações posteriores ao LSN do checkpoint com um commit da mesma transação após a gravação. Inclua páginas novas e páginas do checkpoint sem mudanças. Ordene por page_id.",
                          "Reconstruct page_id and charge after the crash using checkpoint_pages and journal. Apply only writes after the checkpoint LSN that have a later commit for the same transaction. Include new pages and unchanged checkpoint pages. Sort by page_id."),
        .dados = "  checkpoint_meta(lsn) · checkpoint_pages(page_id, charge) · journal(lsn, tx, kind, page_id, charge)",
        .dica = texto("Combine o retrato e as gravações elegíveis com UNION ALL. Use DISTINCT ON (page_id) com LSN decrescente.",
                      "Combine the snapshot and eligible writes with UNION ALL. Use DISTINCT ON (page_id) ordered by descending LSN."),
        .exemplo = reproduzir,
        .seed = diario,
        .seedAlternativo = diarioAlternativo,
        .verificacao = {},
        .recompensa = texto("O retrato e o diário confirmaram o estado recuperado.", "The snapshot and log confirmed the recovered state."),
        .consulta = true,
        .ordemImporta = true,
    };
}
