#include "sql/desempenho.hpp"
#include "i18n/idioma.hpp"
#include "sql/limites.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
constexpr auto seedFase0 = R"SQL(
CREATE TABLE rebanho_largo (
    id integer PRIMARY KEY,
    setor_id integer NOT NULL,
    carga integer NOT NULL,
    nome text NOT NULL,
    nota text NOT NULL
);
INSERT INTO rebanho_largo (id, setor_id, carga, nome, nota)
SELECT g,
       (g % 250) + 1,
       (g * 37) % 100,
       'ovelha-' || lpad(g::text, 6, '0'),
       repeat('pulso-', 12) || (g % 97)
FROM generate_series(1, 50000) AS g;
)SQL";

constexpr auto seedFase1 = R"SQL(
CREATE TABLE alertas_farol (
    id integer PRIMARY KEY,
    estado text NOT NULL,
    codigo text NOT NULL,
    setor_id integer NOT NULL,
    carga integer NOT NULL
);
INSERT INTO alertas_farol (id, estado, codigo, setor_id, carga)
SELECT g,
       CASE WHEN g % 50 = 0 THEN 'critico' ELSE 'arquivado' END,
       CASE
           WHEN g IN (2500, 17500, 42500) THEN CASE g WHEN 2500 THEN 'Ovelha-0042' WHEN 17500 THEN 'OVELHA-0042' ELSE 'ovelha-0042' END
           ELSE 'Ovelha-' || lpad(((g * 13) % 9000 + 100)::text, 4, '0')
       END,
       (g % 120) + 1,
       (g * 19) % 100
FROM generate_series(1, 60000) AS g;
)SQL";

constexpr auto seedFase2 = R"SQL(
CREATE TABLE telemetria_larga (
    id integer PRIMARY KEY,
    setor_id integer NOT NULL,
    hora integer NOT NULL,
    carga integer NOT NULL,
    payload text NOT NULL
);
INSERT INTO telemetria_larga (id, setor_id, hora, carga, payload)
SELECT g,
       (g % 150) + 1,
       g % 5000,
       (g * 29) % 100,
       repeat('telemetria-farol-', 10) || g
FROM generate_series(1, 45000) AS g;
)SQL";

constexpr auto seedFase3 = R"SQL(
CREATE TABLE diario_lotes (
    id integer PRIMARY KEY,
    setor_id integer NOT NULL,
    hora integer NOT NULL,
    carga integer NOT NULL,
    tag text NOT NULL
);
INSERT INTO diario_lotes (id, setor_id, hora, carga, tag)
SELECT g,
       (g % 80) + 1,
       g,
       (g * 17) % 100,
       'lote-' || lpad(g::text, 6, '0')
FROM generate_series(1, 25000) AS g;
CREATE INDEX idx_parasita_setor ON diario_lotes (setor_id);
CREATE INDEX idx_parasita_setor_hora ON diario_lotes (setor_id, hora);
CREATE INDEX idx_parasita_setor_hora_carga ON diario_lotes (setor_id, hora, carga);
CREATE INDEX idx_parasita_tag ON diario_lotes (tag);
CREATE INDEX idx_parasita_lower_tag ON diario_lotes (lower(tag));
CREATE INDEX idx_parasita_hora_setor ON diario_lotes (hora, setor_id);
)SQL";

constexpr std::string_view consultaFase0 =
    "SELECT nome, carga FROM rebanho_largo WHERE setor_id = 42 AND carga < 10 ORDER BY carga, id;";
constexpr std::string_view consultaFase1 =
    "SELECT id, carga FROM alertas_farol WHERE estado = 'critico' AND lower(codigo) = 'ovelha-0042' ORDER BY id;";
constexpr std::string_view consultaFase2 =
    "SELECT hora, carga FROM telemetria_larga WHERE setor_id = 17 AND hora BETWEEN 1000 AND 1250 ORDER BY hora;";
constexpr std::string_view consultaLeituraFase3 =
    "SELECT id, carga FROM diario_lotes WHERE setor_id = 7 AND hora >= 23500 ORDER BY hora LIMIT 10;";
constexpr std::string_view consultaEscritaFase3 =
    "INSERT INTO diario_lotes (id, setor_id, hora, carga, tag) "
    "SELECT 100000 + g, (g % 80) + 1, 30000 + g, g % 100, 'lote-' || (100000 + g) "
    "FROM generate_series(1, 2000) AS g;";

std::vector<double> extrairNumerosJson(std::string_view json, std::string_view chave) {
    std::vector<double> valores;
    const std::string padrao = "\"" + std::string(chave) + "\":";
    std::size_t pos = 0;
    while ((pos = json.find(padrao, pos)) != std::string_view::npos) {
        pos += padrao.size();
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) {
            ++pos;
        }
        std::size_t fim = pos;
        while (fim < json.size() && (std::isdigit(static_cast<unsigned char>(json[fim]))
                                     || json[fim] == '.' || json[fim] == '-' || json[fim] == '+')) {
            ++fim;
        }
        if (fim > pos) {
            try {
                valores.push_back(std::stod(std::string(json.substr(pos, fim - pos))));
            } catch (...) {
            }
        }
        pos = fim;
    }
    return valores;
}

std::vector<std::string> extrairStringsJson(std::string_view json, std::string_view chave) {
    std::vector<std::string> valores;
    const std::string padrao = "\"" + std::string(chave) + "\":";
    std::size_t pos = 0;
    while ((pos = json.find(padrao, pos)) != std::string_view::npos) {
        pos += padrao.size();
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) {
            ++pos;
        }
        if (pos >= json.size() || json[pos] != '"') {
            continue;
        }
        ++pos;
        const std::size_t fim = json.find('"', pos);
        if (fim == std::string_view::npos) {
            break;
        }
        valores.emplace_back(json.substr(pos, fim - pos));
        pos = fim + 1;
    }
    return valores;
}

double mediana(std::vector<double> valores) {
    if (valores.empty()) {
        return 0.0;
    }
    std::sort(valores.begin(), valores.end());
    const std::size_t meio = valores.size() / 2;
    if (valores.size() % 2 == 1) {
        return valores[meio];
    }
    return (valores[meio - 1] + valores[meio]) / 2.0;
}

std::int64_t medianaInt(std::vector<std::int64_t> valores) {
    if (valores.empty()) {
        return 0;
    }
    std::sort(valores.begin(), valores.end());
    return valores[valores.size() / 2];
}
}

FaseDevoradorInfo infoFaseDevorador(int fase) {
    static constexpr std::array<FaseDevoradorInfo, etapasDoDevorador> pt{{
        {"O Guardião das Duas Portas",
         "Índice B-tree composto · igualdade + intervalo",
         "«Enquanto você varre cinquenta mil linhas uma por uma, eu devoro metade do rebanho.»",
         "A tabela rebanho_largo(id, setor_id, carga, nome, nota) tem 50.000 registros. "
         "A consulta filtra igualdade em setor_id e intervalo em carga, mas hoje obriga o PostgreSQL a ler a tabela inteira (Seq Scan).",
         "Crie um índice B-tree composto eficiente em rebanho_largo para acelerar drasticamente a consulta alvo (reduzindo blocos e eliminando Seq Scan) sem alterar os dados. Use /plano para inspecionar e /atacar (ou /checar) para medir.",
         "Coloque primeiro a coluna de igualdade (setor_id) e depois a de intervalo (carga): CREATE INDEX ... ON rebanho_largo (setor_id, carga);",
         "rebanho_largo", consultaFase0, false},
        {"A Ovelha Invisível e o Espelho Distorcido",
         "Índice parcial + por expressão · economia de disco",
         "«Noventa e oito por cento dos alertas já morreram no arquivo. Por que indexar o cemitério inteiro?»",
         "alertas_farol(id, estado, codigo, setor_id, carga) tem 60.000 linhas, mas só 2% estão com estado = 'critico' e os códigos variam em maiúsculas/minúsculas. "
         "Um índice comum em codigo não atende lower(codigo), e indexar toda a tabela desperdiça megabytes com alertas arquivados.",
         "Crie um índice parcial por expressão enxuto (<= 512 KiB) que acelere lower(codigo) = 'ovelha-0042' somente para estado = 'critico'. Rode /atacar para medir.",
         "Combine expressão e predicado: CREATE INDEX ... ON alertas_farol (lower(codigo)) WHERE estado = 'critico';",
         "alertas_farol", consultaFase1, false},
        {"O Arquivista Cego",
         "Índice de cobertura · Index Only Scan com INCLUDE",
         "«Cada ida à tabela principal custa caro. Responda sem abrir o cofre pesado do payload.»",
         "telemetria_larga(id, setor_id, hora, carga, payload) tem 45.000 linhas com um payload pesado em cada registro. "
         "Um índice apenas em (setor_id, hora) ainda obriga o PostgreSQL a visitar a heap para buscar carga.",
         "Crie um índice de cobertura em telemetria_larga para que o PostgreSQL escolha Index Only Scan na consulta alvo e corte quase todas as leituras de blocos. Rode /atacar.",
         "Inclua carga no índice para cobrir todas as colunas da consulta: CREATE INDEX ... ON telemetria_larga (setor_id, hora) INCLUDE (carga);",
         "telemetria_larga", consultaFase2, false},
        {"O Parasita dos Índices",
         "Trade-off de indexação · acelerar escritas removendo redundâncias",
         "«Você aprendeu a criar índices. Agora prove que sabe quando destruí-los: seis parasitas sufocam cada lote inserido.»",
         "diario_lotes(id, setor_id, hora, carga, tag) tem 25.000 linhas e SEIS índices redundantes/inúteis (use /indices para inspecioná-los). "
         "Cada lote de 2.000 INSERTs paga o custo de atualizar todos eles — enquanto a leitura crítica só precisa de um índice (setor_id, hora).",
         "Use DROP INDEX para eliminar os índices parasitas e deixar no máximo 1 índice útil além da chave primária, acelerando a escrita em lote e reduzindo o espaço de índices em >= 60% sem fazer a leitura voltar a Seq Scan. Rode /atacar.",
         "Use /indices para ver os nomes idx_parasita_*. Remova os 5 desnecessários e mantenha apenas idx_parasita_setor_hora (ou idx_parasita_setor_hora_carga).",
         "diario_lotes", consultaLeituraFase3, true},
    }};
    static constexpr std::array<FaseDevoradorInfo, etapasDoDevorador> en{{
        {"The Guardian of Two Gates",
         "Composite B-tree index · equality + range",
         "\"While you scan fifty thousand rows one by one, I devour half the flock.\"",
         "rebanho_largo(id, setor_id, carga, nome, nota) holds 50,000 rows. "
         "The query filters equality on setor_id and a range on carga, forcing a full table Seq Scan.",
         "Create an effective composite B-tree index on rebanho_largo to eliminate Seq Scan and slash buffer reads without altering data. Use /plan to inspect and /attack (or /check) to benchmark.",
         "Put the equality column first (setor_id) and the range column second (carga): CREATE INDEX ... ON rebanho_largo (setor_id, carga);",
         "rebanho_largo", consultaFase0, false},
        {"The Invisible Sheep & Distorted Mirror",
         "Partial + expression index · disk efficiency",
         "\"Ninety-eight percent of these alerts are dead archive noise. Why index the entire graveyard?\"",
         "alertas_farol(id, estado, codigo, setor_id, carga) holds 60,000 rows, but only 2% have estado = 'critico' and codes mix letter cases. "
         "A plain index on codigo cannot serve lower(codigo), and indexing all rows wastes megabytes.",
         "Create a lean partial expression index (<= 512 KiB) accelerating lower(codigo) = 'ovelha-0042' where estado = 'critico'. Run /attack to benchmark.",
         "Combine expression and predicate: CREATE INDEX ... ON alertas_farol (lower(codigo)) WHERE estado = 'critico';",
         "alertas_farol", consultaFase1, false},
        {"The Blind Archivist",
         "Covering index · Index Only Scan with INCLUDE",
         "\"Every trip back to the heap costs time. Answer without touching the heavy payload.\"",
         "telemetria_larga(id, setor_id, hora, carga, payload) holds 45,000 rows with a wide payload column. "
         "An index on (setor_id, hora) alone still forces heap fetches to read carga.",
         "Create a covering index on telemetria_larga so PostgreSQL chooses Index Only Scan and slashes buffer reads. Run /attack.",
         "Include carga in the index so every column needed by the query lives in the index: CREATE INDEX ... ON telemetria_larga (setor_id, hora) INCLUDE (carga);",
         "telemetria_larga", consultaFase2, false},
        {"The Index Parasite",
         "Indexing trade-offs · speed up writes by dropping redundant indexes",
         "\"You learned to build indexes. Now prove you know when to tear them down: six parasites choke every incoming batch.\"",
         "diario_lotes(id, setor_id, hora, carga, tag) holds 25,000 rows and SIX redundant/unused indexes (run /indexes to inspect). "
         "Every 2,000-row INSERT batch pays to update all six, while the critical read only needs one index on (setor_id, hora).",
         "Use DROP INDEX to remove parasitic indexes and leave at most 1 non-PK index, slashing write buffers and index storage (>= 60%) without degrading the read query to Seq Scan. Run /attack.",
         "Run /indexes to see the idx_parasita_* names. Drop the 5 unnecessary ones and keep only idx_parasita_setor_hora (or idx_parasita_setor_hora_carga).",
         "diario_lotes", consultaLeituraFase3, true},
    }};
    const auto idx = static_cast<std::size_t>(std::clamp(fase, 0, etapasDoDevorador - 1));
    return (idiomaAtual() == Idioma::portugues ? pt : en).at(idx);
}

Missao BatalhaDevorador::missaoDaFase(int fase) {
    Missao missao;
    missao.perfil = PerfilLaboratorio::desempenho;
    missao.consulta = false;
    switch (fase) {
        case 0: missao.seed = seedFase0; break;
        case 1: missao.seed = seedFase1; break;
        case 2: missao.seed = seedFase2; break;
        case 3: missao.seed = seedFase3; break;
        default: throw std::out_of_range("Fase do Devorador inválida.");
    }
    return missao;
}

BatalhaDevorador::BatalhaDevorador(std::string_view conexao, int fase)
    : fase_(fase),
      info_(infoFaseDevorador(fase)),
      missao_(missaoDaFase(fase)),
      laboratorio_(conexao, missao_),
      sessao_(laboratorio_.abrirSessaoDaBancada()) {
    // Atualiza estatísticas e visibility map pela própria sessão dona da tabela (necessário para Index Only Scan real).
    pg::exigir(sessao_, "SET statement_timeout = '10s';");
    pg::exigir(sessao_, "VACUUM ANALYZE " + std::string(info_.tabela) + ";");

    assinaturaBase_ = assinaturaTabela();
    resultadoBase_ = pg::exigir(sessao_, info_.consultaAlvo);
    bytesIndicesBase_ = medirBytesIndicesUsuario();
    base_ = info_.focaEscrita ? medirConsulta(consultaEscritaFase3, true)
                              : medirConsulta(info_.consultaAlvo, false);
}

MedicaoDesempenho BatalhaDevorador::analisarPlanoJson(std::string_view json, std::string_view tabelaAlvo) {
    MedicaoDesempenho m;
    const auto tempos = extrairNumerosJson(json, "Execution Time");
    if (!tempos.empty()) {
        m.tempoMs = tempos.back();
    }
    // No topo do plano (Plan), Shared Hit Blocks + Shared Read Blocks + Shared Dirtied/Written já agregam a árvore inteira.
    const auto hits = extrairNumerosJson(json, "Shared Hit Blocks");
    const auto reads = extrairNumerosJson(json, "Shared Read Blocks");
    const auto dirtied = extrairNumerosJson(json, "Shared Dirtied Blocks");
    if (!hits.empty()) {
        m.blocos += static_cast<std::int64_t>(std::llround(hits.front()));
    }
    if (!reads.empty()) {
        m.blocos += static_cast<std::int64_t>(std::llround(reads.front()));
    }
    if (!dirtied.empty()) {
        m.blocos += static_cast<std::int64_t>(std::llround(dirtied.front()));
    }

    const auto nos = extrairStringsJson(json, "Node Type");
    for (const auto& no : nos) {
        if (no == "Seq Scan") {
            m.usaSeqScan = true;
            if (m.plano.empty()) m.plano = no;
        } else if (no == "Index Only Scan") {
            m.usaIndexOnly = true;
            m.usaIndice = true;
            m.plano = no;
        } else if (no == "Index Scan" || no == "Bitmap Index Scan") {
            m.usaIndice = true;
            if (m.plano.empty() || m.plano == "Seq Scan") {
                m.plano = no;
            }
        }
    }
    if (m.plano.empty() && !nos.empty()) {
        m.plano = nos.front();
    }
    (void)tabelaAlvo;
    return m;
}

MedicaoDesempenho BatalhaDevorador::medirConsulta(std::string_view sql, bool emRollback) {
    const std::string explainSql = "EXPLAIN (ANALYZE, BUFFERS, FORMAT JSON) " + std::string(sql);
    auto rodarUma = [&]() -> MedicaoDesempenho {
        if (emRollback) {
            pg::exigir(sessao_, "BEGIN;");
            const auto r = pg::exigir(sessao_, explainSql);
            pg::exigir(sessao_, "ROLLBACK;");
            const std::string json = (!r.linhas.empty() && !r.linhas.front().empty() && r.linhas.front().front())
                ? *r.linhas.front().front() : std::string{};
            return analisarPlanoJson(json, info_.tabela);
        }
        const auto r = pg::exigir(sessao_, explainSql);
        const std::string json = (!r.linhas.empty() && !r.linhas.front().empty() && r.linhas.front().front())
            ? *r.linhas.front().front() : std::string{};
        return analisarPlanoJson(json, info_.tabela);
    };

    // 1 aquecimento para estabilizar cache compartilhado + 5 medições (mediana).
    (void)rodarUma();
    std::vector<double> tempos;
    std::vector<std::int64_t> blocos;
    MedicaoDesempenho ultimo;
    constexpr int rodadas = 5;
    tempos.reserve(rodadas);
    blocos.reserve(rodadas);
    for (int i = 0; i < rodadas; ++i) {
        ultimo = rodarUma();
        tempos.push_back(ultimo.tempoMs);
        blocos.push_back(ultimo.blocos);
    }
    ultimo.tempoMs = mediana(std::move(tempos));
    ultimo.blocos = medianaInt(std::move(blocos));
    return ultimo;
}

std::int64_t BatalhaDevorador::medirBytesIndicesUsuario() {
    const auto r = pg::exigir(sessao_,
        "SELECT COALESCE(SUM(pg_catalog.pg_relation_size(i.indexrelid)), 0)::bigint "
        "FROM pg_catalog.pg_index i "
        "WHERE i.indrelid = '" + std::string(info_.tabela) + "'::regclass AND NOT i.indisprimary AND i.indisvalid;");
    if (r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return 0;
    }
    return std::stoll(*r.linhas.front().front());
}

int BatalhaDevorador::contarIndicesUsuario() {
    const auto r = pg::exigir(sessao_,
        "SELECT COUNT(*)::integer FROM pg_catalog.pg_index i "
        "WHERE i.indrelid = '" + std::string(info_.tabela) + "'::regclass AND NOT i.indisprimary AND i.indisvalid;");
    if (r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return 0;
    }
    return std::stoi(*r.linhas.front().front());
}

std::string BatalhaDevorador::assinaturaTabela() {
    const std::string t(info_.tabela);
    const auto r = pg::exigir(sessao_,
        "SELECT COUNT(*)::text || ':' || COALESCE(SUM(id)::text, '0') || ':' || COALESCE(SUM(carga)::text, '0') "
        "FROM " + t + ";");
    if (r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return {};
    }
    return *r.linhas.front().front();
}

bool BatalhaDevorador::verificarPlanejadorLimpo() {
    const auto r = pg::exigir(sessao_,
        "SELECT current_setting('enable_seqscan') = 'on' "
        "AND current_setting('enable_indexscan') = 'on' "
        "AND current_setting('enable_bitmapscan') = 'on' "
        "AND current_setting('enable_indexonlyscan') = 'on';");
    return !r.linhas.empty() && !r.linhas.front().empty() && r.linhas.front().front() == Celula{"t"};
}

Resultado BatalhaDevorador::executarSql(std::string_view sql) {
    if (sql.size() > limiteSql) {
        Resultado r;
        r.erro = mensagem("A instrução excede o limite de 64 KiB.", "Statement exceeds the 64 KiB limit.");
        return r;
    }
    return pg::fixo(sessao_, sql);
}

Resultado BatalhaDevorador::listarIndices() {
    return pg::exigir(sessao_,
        "SELECT c.relname AS indice, "
        "       CASE WHEN i.indisprimary THEN 'PK' ELSE 'usuario' END AS tipo, "
        "       pg_catalog.pg_size_pretty(pg_catalog.pg_relation_size(i.indexrelid)) AS tamanho, "
        "       pg_catalog.pg_get_indexdef(i.indexrelid) AS definicao "
        "FROM pg_catalog.pg_index i "
        "JOIN pg_catalog.pg_class c ON c.oid = i.indexrelid "
        "WHERE i.indrelid = '" + std::string(info_.tabela) + "'::regclass "
        "ORDER BY i.indisprimary DESC, c.relname;");
}

Resultado BatalhaDevorador::esquemaTabela() {
    return laboratorio_.esquemaDaRelacao(info_.tabela).first;
}

Resultado BatalhaDevorador::amostraTabela() {
    return laboratorio_.amostra(std::string(info_.tabela));
}

Resultado BatalhaDevorador::explicarAlvo() {
    if (PQtransactionStatus(sessao_.get()) == PQTRANS_INERROR) {
        Resultado r;
        r.erro = mensagem("A transação está abortada. Execute ROLLBACK antes de rodar /plano.",
                          "Transaction is aborted. Run ROLLBACK before running /plan.");
        return r;
    }
    return pg::fixo(sessao_, "EXPLAIN (ANALYZE, BUFFERS) " + std::string(info_.consultaAlvo));
}

AvaliacaoDevorador BatalhaDevorador::avaliar() {
    AvaliacaoDevorador av;
    av.base = base_;
    av.bytesIndicesBase = bytesIndicesBase_;

    if (PQtransactionStatus(sessao_.get()) != PQTRANS_IDLE) {
        av.motivos.push_back(mensagem("Encerre a transação aberta (COMMIT ou ROLLBACK) antes de atacar.",
                                      "Finish the open transaction (COMMIT or ROLLBACK) before attacking."));
        return av;
    }

    av.planejadorLimpo = verificarPlanejadorLimpo();
    if (!av.planejadorLimpo) {
        av.motivos.push_back(mensagem("Não desative opções do planejador (enable_seqscan/enable_indexscan). Restaure com RESET ALL.",
                                      "Do not force planner switches (enable_seqscan/enable_indexscan). Restore with RESET ALL."));
    }

    // Atualiza estatísticas e visibility map com VACUUM ANALYZE antes de medir.
    pg::exigir(sessao_, "VACUUM ANALYZE " + std::string(info_.tabela) + ";");

    av.integridadeOk = (assinaturaTabela() == assinaturaBase_);
    if (!av.integridadeOk) {
        av.motivos.push_back(mensagem("Os dados originais da tabela foram modificados. Restaure a tabela sem apagar ou alterar registros.",
                                      "Original table data was modified. Keep all rows intact without deleting or altering records."));
    }

    const auto leitura = pg::exigir(sessao_, info_.consultaAlvo);
    av.equivalenciaOk = (leitura.colunas == resultadoBase_.colunas && leitura.linhas == resultadoBase_.linhas);
    if (!av.equivalenciaOk) {
        av.motivos.push_back(mensagem("O resultado da consulta alvo divergiu do esperado.",
                                      "Target query result diverged from baseline."));
    }

    av.indicesUsuario = contarIndicesUsuario();
    av.bytesIndicesAtual = medirBytesIndicesUsuario();

    if (info_.focaEscrita) {
        av.atual = medirConsulta(consultaEscritaFase3, true);
        av.leituraAtual = medirConsulta(info_.consultaAlvo, false);
    } else {
        av.atual = medirConsulta(info_.consultaAlvo, false);
        av.leituraAtual = av.atual;
    }

    av.aceleracao = (av.atual.tempoMs > 0.001 && base_.tempoMs > 0.0)
        ? (base_.tempoMs / av.atual.tempoMs) : 1.0;
    av.reducaoBlocos = (base_.blocos > 0)
        ? std::clamp(1.0 - (static_cast<double>(av.atual.blocos) / static_cast<double>(base_.blocos)), -1.0, 1.0)
        : 0.0;

    if (!info_.focaEscrita) {
        if (av.atual.usaSeqScan || !av.atual.usaIndice) {
            av.motivos.push_back(mensagem("O plano ainda recorre a Seq Scan em vez de usar um índice adequado.",
                                          "The plan still falls back to Seq Scan instead of using an index."));
        }
        if (fase_ == 2 && !av.atual.usaIndexOnly) {
            av.motivos.push_back(mensagem("O plano precisa atingir Index Only Scan (use INCLUDE (carga) para cobrir a consulta sem visitar a heap).",
                                          "The plan must reach Index Only Scan (use INCLUDE (carga) to cover the query without heap fetches)."));
        }
        if (fase_ == 1 && av.bytesIndicesAtual > 512 * 1024) {
            av.motivos.push_back(mensagem("O índice ocupou espaço demais (> 512 KiB). Use um índice parcial com WHERE estado = 'critico'.",
                                          "The index used too much space (> 512 KiB). Use a partial index with WHERE estado = 'critico'."));
        }
        const double metaReducao = fase_ == 2 ? 0.75 : 0.85;
        if (av.reducaoBlocos < metaReducao && av.aceleracao < 3.0) {
            av.motivos.push_back(mensagem("O ganho de desempenho ainda é insuficiente (reduza blocos lidos em >= 85% ou acelere >= 3x).",
                                          "Performance gain is still insufficient (cut buffer reads by >= 85% or speed up >= 3x)."));
        }
    } else {
        if (av.leituraAtual.usaSeqScan || !av.leituraAtual.usaIndice) {
            av.motivos.push_back(mensagem("A leitura crítica caiu para Seq Scan! Mantenha um índice útil em (setor_id, hora).",
                                          "The critical read degraded to Seq Scan! Keep one useful index on (setor_id, hora)."));
        }
        if (av.indicesUsuario > 1) {
            av.motivos.push_back(mensagem("Ainda há índices parasitas sobrando (deixe no máximo 1 índice de usuário além da PK).",
                                          "Parasitic indexes still remain (leave at most 1 user index besides the primary key)."));
        }
        const double reducaoEspaco = bytesIndicesBase_ > 0
            ? (1.0 - static_cast<double>(av.bytesIndicesAtual) / static_cast<double>(bytesIndicesBase_)) : 0.0;
        if (reducaoEspaco < 0.60) {
            av.motivos.push_back(mensagem("O espaço dos índices precisa cair pelo menos 60% removendo os parasitas.",
                                          "Index storage must drop by at least 60% by removing parasitic indexes."));
        }
        if (av.reducaoBlocos < 0.45 && av.aceleracao < 1.5) {
            av.motivos.push_back(mensagem("A escrita em lote ainda toca blocos demais; remova os índices redundantes.",
                                          "Batch writes still touch too many buffers; drop the redundant indexes."));
        }
    }

    av.venceu = av.motivos.empty();
    av.semForcaBruta = av.venceu && av.planejadorLimpo && av.integridadeOk && av.indicesUsuario <= 1;
    return av;
}
