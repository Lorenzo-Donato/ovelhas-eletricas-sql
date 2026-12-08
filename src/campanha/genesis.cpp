#include "campanha/genesis.hpp"
#include "campanha/chefes.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <array>
#include <deque>
#include <map>
#include <utility>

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
    = ARRAY(SELECT x FROM unnest(ARRAY['code:text!', 'name:text!']) AS x ORDER BY x COLLATE "C")
    AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
                WHERE c.conrelid = 'sectors'::regclass AND c.contype = 'p' AND a.attname = 'code')
    AS "Defina as colunas e a chave de sectors",
  ARRAY(SELECT attname || ':' || format_type(atttypid,atttypmod) || CASE WHEN attnotnull THEN '!' ELSE '' END
        FROM pg_attribute WHERE attrelid = 'pens'::regclass AND attnum > 0 AND NOT attisdropped ORDER BY attname)
    = ARRAY(SELECT x FROM unnest(ARRAY['capacity:integer!', 'pen_no:integer!', 'sector_code:text!']) AS x ORDER BY x COLLATE "C")
    AND EXISTS (SELECT FROM pg_constraint c WHERE c.conrelid = 'pens'::regclass AND c.contype = 'p'
                AND ARRAY(SELECT a.attname::text FROM pg_attribute a
                          WHERE a.attrelid = c.conrelid AND a.attnum = ANY(c.conkey) ORDER BY a.attname)
                    = ARRAY(SELECT x FROM unnest(ARRAY['pen_no', 'sector_code']) AS x ORDER BY x COLLATE "C"))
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
    = ARRAY(SELECT x FROM unnest(ARRAY['id:integer!', 'name:text!', 'pen_no:integer!', 'sector_code:text!']) AS x ORDER BY x COLLATE "C")
    AND EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
                WHERE c.conrelid = 'sheep'::regclass AND c.contype = 'p' AND a.attname = 'id')
    AS "Defina as colunas e a chave de sheep",
  EXISTS (SELECT FROM pg_constraint c
          WHERE c.conrelid = 'sheep'::regclass AND c.confrelid = 'pens'::regclass AND c.contype = 'f' AND c.convalidated
            AND ARRAY(SELECT a.attname::text || '=' || b.attname::text
                      FROM unnest(c.conkey, c.confkey) AS k(src, dst)
                      JOIN pg_attribute a ON a.attrelid = c.conrelid AND a.attnum = k.src
                      JOIN pg_attribute b ON b.attrelid = c.confrelid AND b.attnum = k.dst ORDER BY a.attname)
                = ARRAY(SELECT x FROM unnest(ARRAY['pen_no=pen_no', 'sector_code=sector_code']) AS x ORDER BY x COLLATE "C"))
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

namespace {
// Na jornada em português, as tabelas e colunas do Gênesis também ficam em português,
// como no resto da campanha. O SQL de referência, os dados e as verificações passam pelo
// mesmo dicionário, então continuam coerentes entre si.
using Par = std::pair<std::string_view, std::string_view>;
constexpr Par nomesEmPortugues[] = {
    {"attr", "atributo"}, {"attrs", "atributos"}, {"badge", "cracha"}, {"beacon", "sinal"},
    {"beacons", "sinais"}, {"capacity", "capacidade"}, {"channel", "canal"}, {"channels", "canais"},
    {"charge", "carga"}, {"closure", "fecho"}, {"code", "codigo"}, {"cols", "colunas"},
    {"complete", "completo"}, {"courier", "entregador"}, {"courier_permit", "entregador_licenca"},
    {"deliveries", "entregas"}, {"dependencies", "dependencias"}, {"description", "descricao"},
    {"dispatches", "despachos"}, {"district", "bairro"}, {"expected", "esperado"}, {"flock", "rebanho"},
    {"inspector", "inspetor"}, {"intake", "registro_entrada"}, {"keys", "chaves"},
    {"ledger_entries", "lancamentos"}, {"legacy_shifts", "turnos_antigos"}, {"name", "nome"},
    {"new_attrs", "novos_atributos"}, {"notebook", "caderno"}, {"orbit", "orbita"},
    {"orbit_channels", "orbita_canais"}, {"pen_no", "baia_num"}, {"pens", "baias"}, {"permit", "licenca"},
    {"post_code", "posto_codigo"}, {"post_shifts", "turnos_posto"}, {"posts", "postos"}, {"probe", "sonda"},
    {"probe_assignments", "atribuicoes_sonda"}, {"probe_orbits", "sonda_orbitas"}, {"protocol", "protocolo"},
    {"radio_channels", "radio_canais"}, {"raw_assignments", "atribuicoes_brutas"}, {"rebuilt", "remontado"},
    {"reconstructed", "reconstruido"}, {"registry", "cadastro"}, {"required_protocols", "protocolos_exigidos"},
    {"route", "rota"}, {"route_courier", "rota_entregador"}, {"route_permit", "rota_licenca"},
    {"sector", "setor"}, {"sector_code", "setor_codigo"}, {"sector_name", "setor_nome"},
    {"sector_totals", "totais_setor"}, {"sectors", "setores"}, {"sheep", "ovelhas"}, {"sheep_id", "ovelha_id"},
    {"sheep_name", "ovelha_nome"}, {"source", "origem"}, {"spurious", "espurios"},
    {"start_attributes", "atributos_iniciais"}, {"station", "estacao"}, {"station_protocols", "estacao_protocolos"},
    {"sync_sector_totals", "sincronizar_totais_setor"}, {"target", "alvo"}, {"total_charge", "carga_total"},
    {"trg_sync_sector_totals", "trg_sincronizar_totais_setor"}, {"watch", "vigia"}, {"watches", "vigias"},
};

std::string_view nomeEmPortugues(std::string_view nome) {
    const auto it = std::ranges::find(nomesEmPortugues, nome, &Par::first);
    return it == std::end(nomesEmPortugues) ? nome : it->second;
}

std::string traduzir(std::string_view trecho) {
    return localizarTrecho(trecho, nomeEmPortugues);
}

Missao emPortugues(Missao m, std::deque<std::string>& textos) {
    const auto trocar = [&](std::string_view& trecho) { trecho = textos.emplace_back(traduzir(trecho)); };
    for (auto* trecho : {&m.titulo, &m.tema, &m.fala, &m.licao, &m.objetivo, &m.dados, &m.dica, &m.exemplo,
                         &m.verificacao, &m.recompensa, &m.exemploDidatico, &m.explicacaoDoModelo}) {
        trocar(*trecho);
    }
    for (auto& passo : m.passos) {
        trocar(passo);
    }
    m.seed = traduzir(m.seed);
    m.seedAlternativo = traduzir(m.seedAlternativo);
    return m;
}
}

Missao montarEtapaGenesis(int etapa);

Missao prepararEtapaGenesis(int etapa) {
    if (idiomaAtual() != Idioma::portugues) {
        return montarEtapaGenesis(etapa);
    }
    static std::deque<std::string> textos;
    static std::map<int, Missao> cache;
    if (const auto it = cache.find(etapa); it != cache.end()) {
        return it->second;
    }
    return cache.emplace(etapa, emPortugues(montarEtapaGenesis(etapa), textos)).first->second;
}

Missao montarEtapaGenesis(int etapa) {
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
