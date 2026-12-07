#include "campanha/genesis.hpp"
#include "i18n/idioma.hpp"

#include <array>

namespace {
constexpr std::string_view registros = R"SQL(
VALUES ('N','Estufa',1,8,101,'Lume'), ('N','Estufa',1,8,102,'Nuvem'), ('N','Estufa',2,4,103,'Sal'),
       ('S','Viveiro',1,6,104,'Lume'), ('S','Viveiro',1,6,105,'Garoa'), ('S','Viveiro',3,10,106,'Sino')
)SQL";

const std::string livro = std::string(R"SQL(
CREATE TABLE intake(sector_code text NOT NULL, sector_name text NOT NULL, pen_no integer NOT NULL,
                    capacity integer NOT NULL, sheep_id integer PRIMARY KEY, sheep_name text NOT NULL);
INSERT INTO intake
)SQL") + std::string(registros) + ";";

constexpr std::string_view separarBaias = R"SQL(CREATE TABLE sectors(code text PRIMARY KEY, name text NOT NULL);
CREATE TABLE pens(sector_code text REFERENCES sectors(code), pen_no integer,
                  capacity integer NOT NULL, PRIMARY KEY (sector_code, pen_no));
INSERT INTO sectors SELECT DISTINCT sector_code, sector_name FROM intake;
INSERT INTO pens SELECT DISTINCT sector_code, pen_no, capacity FROM intake;)SQL";

constexpr std::string_view separarOvelhas = R"SQL(CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL,
                   sector_code text NOT NULL, pen_no integer NOT NULL,
                   FOREIGN KEY (sector_code, pen_no) REFERENCES pens(sector_code, pen_no));
INSERT INTO sheep SELECT sheep_id, sheep_name, sector_code, pen_no FROM intake;)SQL";

const std::string dadosEsperados = "WITH expected(sector_code, sector_name, pen_no, capacity, sheep_id, sheep_name) AS ("
    + std::string(registros) + ")";

const std::string conferirBaias = dadosEsperados + R"SQL(
SELECT
  ARRAY(SELECT attname || ':' || format_type(atttypid,atttypmod) || CASE WHEN attnotnull THEN '!' ELSE '' END
        FROM pg_attribute WHERE attrelid = 'sectors'::regclass AND attnum > 0 AND NOT attisdropped ORDER BY attname)
    = ARRAY['code:text!', 'name:text!']
    AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
                WHERE c.conrelid = 'sectors'::regclass AND c.contype = 'p' AND a.attname = 'code')
    AS "Defina as colunas e a chave de sectors",
  ARRAY(SELECT attname || ':' || format_type(atttypid,atttypmod) || CASE WHEN attnotnull THEN '!' ELSE '' END
        FROM pg_attribute WHERE attrelid = 'pens'::regclass AND attnum > 0 AND NOT attisdropped ORDER BY attname)
    = ARRAY['capacity:integer!', 'pen_no:integer!', 'sector_code:text!']
    AND EXISTS (SELECT FROM pg_constraint c WHERE c.conrelid = 'pens'::regclass AND c.contype = 'p'
                AND ARRAY(SELECT a.attname::text FROM pg_attribute a
                          WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname)
                    = ARRAY['pen_no', 'sector_code'])
    AS "Identifique cada baia pelo setor e número",
  EXISTS (SELECT FROM pg_constraint c
          JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
          JOIN pg_attribute b ON b.attrelid = c.confrelid AND c.confkey = ARRAY[b.attnum]
          WHERE c.contype = 'f' AND c.convalidated AND c.conrelid = 'pens'::regclass AND c.confrelid = 'sectors'::regclass
            AND a.attname = 'sector_code' AND b.attname = 'code')
    AS "Ligue cada baia ao seu setor com FOREIGN KEY",
  NOT EXISTS (SELECT DISTINCT sector_code, sector_name FROM expected EXCEPT ALL SELECT code, name FROM sectors)
    AND (SELECT COUNT(*) FROM sectors) = (SELECT COUNT(DISTINCT sector_code) FROM expected)
    AS "Migre cada setor uma vez",
  NOT EXISTS (SELECT DISTINCT sector_code, pen_no, capacity FROM expected EXCEPT ALL SELECT sector_code, pen_no, capacity FROM pens)
    AND (SELECT COUNT(*) FROM pens) = (SELECT COUNT(DISTINCT (sector_code, pen_no)) FROM expected)
    AS "Migre cada baia uma vez com a capacidade original";
)SQL";

const std::string conferirOvelhas = dadosEsperados + R"SQL(,
reconstructed AS (
    SELECT s.code, s.name, p.pen_no, p.capacity, sh.id, sh.name AS sheep_name
    FROM sheep AS sh JOIN pens AS p USING (sector_code, pen_no) JOIN sectors AS s ON s.code = p.sector_code
)
SELECT
  ARRAY(SELECT attname || ':' || format_type(atttypid,atttypmod) || CASE WHEN attnotnull THEN '!' ELSE '' END
        FROM pg_attribute WHERE attrelid = 'sheep'::regclass AND attnum > 0 AND NOT attisdropped ORDER BY attname)
    = ARRAY['id:integer!', 'name:text!', 'pen_no:integer!', 'sector_code:text!']
    AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
                WHERE c.conrelid = 'sheep'::regclass AND c.contype = 'p' AND a.attname = 'id')
    AS "Defina as colunas e a chave de sheep",
  EXISTS (SELECT FROM pg_constraint c
          WHERE c.conrelid = 'sheep'::regclass AND c.confrelid = 'pens'::regclass AND c.contype = 'f' AND c.convalidated
            AND ARRAY(SELECT a.attname::text || '=' || b.attname::text
                      FROM unnest(c.conkey, c.confkey) AS k(src, dst)
                      JOIN pg_attribute a ON a.attrelid = c.conrelid AND a.attnum = k.src
                      JOIN pg_attribute b ON b.attrelid = c.confrelid AND b.attnum = k.dst ORDER BY a.attname)
                = ARRAY['pen_no=pen_no', 'sector_code=sector_code'])
    AS "Referencie a chave composta de pens",
  NOT EXISTS (SELECT * FROM expected EXCEPT ALL SELECT * FROM reconstructed)
    AND (SELECT COUNT(*) FROM reconstructed) = (SELECT COUNT(*) FROM expected)
    AND (SELECT COUNT(*) FROM sheep) = (SELECT COUNT(*) FROM expected)
    AS "Reconstrua todos os registros originais sem perdas";
)SQL";

struct EtapaJardim {
    std::string_view titulo;
    std::string_view tema;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view recompensa;
};

constexpr std::array<EtapaJardim, etapasDoJardim> pt{{
    {"O livro de entrada", "Entidades e dependências",
     "Cada linha de intake registra uma ovelha e repete o nome do setor e a capacidade da baia. O código determina o nome do setor. O par setor e número determina a capacidade. Se a capacidade mudar, a planilha exige uma atualização em cada linha da baia. Separar essas informações permite registrá-las uma vez.",
     "Crie sectors(code text, name text) com chave primária em code. Crie pens(sector_code text, pen_no integer, capacity integer) com chave primária em (sector_code, pen_no) e chave estrangeira de sector_code para sectors(code). name e capacity são obrigatórios. Migre todos os setores e baias de intake e rode /checar.",
     "Crie sectors primeiro. Use INSERT INTO ... SELECT DISTINCT para migrar as colunas que pertencem a cada tabela.",
     "Agora a capacidade de uma baia fica em uma linha, mesmo que o rebanho cresça."},
    {"Um registro por ovelha", "Chave composta e junção sem perdas",
     "Os setores e as baias já estão montados nesta bancada. Se o Jardim perder a última ovelha de uma baia, o registro da baia continua disponível. Reunir sheep, pens e sectors pelas chaves recupera o livro original. Como o número da baia se repete entre setores, use as duas partes da chave.",
     "Crie sheep(id integer, name text, sector_code text, pen_no integer). Use id como chave primária e torne as demais colunas obrigatórias. O par (sector_code, pen_no) deve referenciar a chave composta de pens. Migre todas as ovelhas de intake e rode /checar.",
     "Declare FOREIGN KEY (sector_code, pen_no) REFERENCES pens(sector_code, pen_no) e copie sheep_id e sheep_name de intake para id e name.",
     "Íris recompõe o livro e confere os seis registros. Duas ovelhas chamadas Lume mantêm suas identidades."},
}};

constexpr std::array<EtapaJardim, etapasDoJardim> en{{
    {"The intake ledger", "Entities and dependencies",
     "Each intake row records a sheep and repeats its sector name and pen capacity. The code determines the sector name. The sector and pen number together determine capacity. Changing a pen's capacity in the ledger requires updating every row for that pen. Separate the facts so each only needs one record.",
     "Create sectors(code text, name text) with code as its primary key. Create pens(sector_code text, pen_no integer, capacity integer) with (sector_code, pen_no) as its primary key and sector_code as a foreign key to sectors(code). Make name and capacity required. Migrate every sector and pen from intake and run /check.",
     "Create sectors first. Use INSERT INTO ... SELECT DISTINCT to migrate the columns that belong in each table.",
     "A pen's capacity now lives in one row, even as the flock grows."},
    {"One record per sheep", "Composite keys and lossless joins",
     "Sectors and pens are ready in this workbench. When the last sheep leaves a pen, the pen record stays. Joining sheep, pens and sectors on their keys recovers the original ledger. Pen numbers repeat across sectors, so use both parts of the key.",
     "Create sheep(id integer, name text, sector_code text, pen_no integer). Use id as the primary key and make the remaining columns required. The pair (sector_code, pen_no) must refer to the composite key of pens. Migrate all sheep from intake and run /check.",
     "Declare FOREIGN KEY (sector_code, pen_no) REFERENCES pens(sector_code, pen_no) and copy sheep_id and sheep_name from intake into id and name.",
     "Iris rebuilds the ledger and verifies all six records. The two sheep named Lume keep their separate identities."},
}};
}

Missao prepararCapituloGenesis(int etapa);

Missao prepararEtapaGenesis(int etapa) {
    if (etapa >= etapasDoJardim) {
        return prepararCapituloGenesis(etapa - etapasDoJardim);
    }
    const auto& ficha = (idiomaAtual() == Idioma::portugues ? pt : en).at(etapa);
    const bool ovelhas = etapa == 1;
    return {
        .titulo = ficha.titulo,
        .tema = ficha.tema,
        .personagem = texto("Íris", "Iris"),
        .fala = texto("«Vamos pôr o Jardim de pé, um registro por vez.»", "“Let's get the Garden on its feet, one record at a time.”"),
        .licao = ficha.licao,
        .objetivo = ficha.objetivo,
        .dados = ovelhas ? "  intake(sector_code, sector_name, pen_no, capacity, sheep_id, sheep_name)\n"
                          "  sectors(code, name) · pens(sector_code, pen_no, capacity)"
                        : "  intake(sector_code, sector_name, pen_no, capacity, sheep_id, sheep_name)",
        .dica = ficha.dica,
        .exemplo = ovelhas ? separarOvelhas : separarBaias,
        .seed = ovelhas ? livro + '\n' + std::string(separarBaias) : livro,
        .seedAlternativo = {},
        .verificacao = ovelhas ? conferirOvelhas : conferirBaias,
        .recompensa = ficha.recompensa,
        .perfil = PerfilLaboratorio::modelagem,
    };
}
