#include "sql/desempenho.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/limites.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>
#include <variant>
#include <vector>

namespace {
// Fase 0: ((g / 250) * 17 + g * 7) % 100 garante exatamente 20 ovelhas com carga < 10 no setor 42 (0,04% de 50.000).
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
       ((g / 250) * 17 + g * 7) % 100,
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

// Parser JSON estrutural mínimo (sem dependências externas) para ler EXPLAIN (ANALYZE, BUFFERS, FORMAT JSON).
struct ValorJson {
    using Lista = std::vector<ValorJson>;
    using Objeto = std::map<std::string, ValorJson, std::less<>>;
    std::variant<std::nullptr_t, bool, double, std::string, Lista, Objeto> dado{nullptr};

    const Objeto* comoObjeto() const { return std::get_if<Objeto>(&dado); }
    const Lista* comoLista() const { return std::get_if<Lista>(&dado); }
    const std::string* comoTexto() const { return std::get_if<std::string>(&dado); }
    std::optional<double> comoNumero() const {
        if (const auto* n = std::get_if<double>(&dado)) {
            return *n;
        }
        return std::nullopt;
    }
    const ValorJson* campo(std::string_view chave) const {
        const auto* obj = comoObjeto();
        if (!obj) return nullptr;
        const auto it = obj->find(chave);
        return it == obj->end() ? nullptr : &it->second;
    }
};

class LeitorJson {
public:
    explicit LeitorJson(std::string_view texto) : s_(texto) {}

    std::optional<ValorJson> lerRaiz() {
        pularEspacos();
        auto v = lerValor(0);
        if (!v) return std::nullopt;
        pularEspacos();
        return pos_ == s_.size() ? std::move(v) : std::nullopt;
    }

private:
    void pularEspacos() {
        while (pos_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[pos_]))) {
            ++pos_;
        }
    }

    std::optional<std::string> lerTexto() {
        if (pos_ >= s_.size() || s_[pos_] != '"') return std::nullopt;
        ++pos_;
        std::string out;
        while (pos_ < s_.size()) {
            const char c = s_[pos_++];
            if (c == '"') return out;
            if (c == '\\') {
                if (pos_ >= s_.size()) return std::nullopt;
                const char esc = s_[pos_++];
                switch (esc) {
                    case '"': case '\\': case '/': out.push_back(esc); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u':
                        if (pos_ + 4 > s_.size()) return std::nullopt;
                        pos_ += 4;
                        out.push_back('?');
                        break;
                    default:
                        return std::nullopt;
                }
            } else {
                out.push_back(c);
            }
        }
        return std::nullopt;
    }

    std::optional<ValorJson> lerNumero() {
        const std::size_t inicio = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') ++pos_;
        if (pos_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[pos_]))) return std::nullopt;
        while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) ++pos_;
        if (pos_ < s_.size() && s_[pos_] == '.') {
            ++pos_;
            if (pos_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[pos_]))) return std::nullopt;
            while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) ++pos_;
        }
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) ++pos_;
            if (pos_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[pos_]))) return std::nullopt;
            while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) ++pos_;
        }
        try {
            const double val = std::stod(std::string(s_.substr(inicio, pos_ - inicio)));
            if (!std::isfinite(val)) return std::nullopt;
            return ValorJson{val};
        } catch (...) {
            return std::nullopt;
        }
    }

    std::optional<ValorJson> lerValor(int profundidade) {
        if (profundidade > 64) return std::nullopt;
        pularEspacos();
        if (pos_ >= s_.size()) return std::nullopt;
        const char c = s_[pos_];
        if (c == '"') {
            auto t = lerTexto();
            if (!t) return std::nullopt;
            return ValorJson{std::move(*t)};
        }
        if (c == '{') {
            ++pos_;
            ValorJson::Objeto obj;
            pularEspacos();
            if (pos_ < s_.size() && s_[pos_] == '}') {
                ++pos_;
                return ValorJson{std::move(obj)};
            }
            while (true) {
                pularEspacos();
                auto chave = lerTexto();
                if (!chave) return std::nullopt;
                pularEspacos();
                if (pos_ >= s_.size() || s_[pos_] != ':') return std::nullopt;
                ++pos_;
                auto val = lerValor(profundidade + 1);
                if (!val) return std::nullopt;
                obj.emplace(std::move(*chave), std::move(*val));
                pularEspacos();
                if (pos_ >= s_.size()) return std::nullopt;
                if (s_[pos_] == '}') {
                    ++pos_;
                    return ValorJson{std::move(obj)};
                }
                if (s_[pos_] != ',') return std::nullopt;
                ++pos_;
            }
        }
        if (c == '[') {
            ++pos_;
            ValorJson::Lista lista;
            pularEspacos();
            if (pos_ < s_.size() && s_[pos_] == ']') {
                ++pos_;
                return ValorJson{std::move(lista)};
            }
            while (true) {
                auto elem = lerValor(profundidade + 1);
                if (!elem) return std::nullopt;
                lista.push_back(std::move(*elem));
                pularEspacos();
                if (pos_ >= s_.size()) return std::nullopt;
                if (s_[pos_] == ']') {
                    ++pos_;
                    return ValorJson{std::move(lista)};
                }
                if (s_[pos_] != ',') return std::nullopt;
                ++pos_;
            }
        }
        if (s_.substr(pos_).starts_with("true")) {
            pos_ += 4;
            return ValorJson{true};
        }
        if (s_.substr(pos_).starts_with("false")) {
            pos_ += 5;
            return ValorJson{false};
        }
        if (s_.substr(pos_).starts_with("null")) {
            pos_ += 4;
            return ValorJson{nullptr};
        }
        return lerNumero();
    }

    std::string_view s_;
    std::size_t pos_ = 0;
};

void inspecionarNoPlano(const ValorJson& no, std::string_view tabelaAlvo, MedicaoDesempenho& m) {
    const auto* tipo = no.campo("Node Type") ? no.campo("Node Type")->comoTexto() : nullptr;
    const auto* relacao = no.campo("Relation Name") ? no.campo("Relation Name")->comoTexto() : nullptr;
    const bool mesmaTabela = (!relacao || *relacao == tabelaAlvo);
    if (tipo && mesmaTabela) {
        if (*tipo == "Seq Scan") {
            m.usaSeqScan = true;
            if (m.plano.empty()) m.plano = *tipo;
        } else if (*tipo == "Index Only Scan") {
            m.usaIndexOnly = true;
            m.usaIndice = true;
            m.plano = *tipo;
        } else if (*tipo == "Index Scan" || *tipo == "Bitmap Index Scan") {
            m.usaIndice = true;
            if (m.plano.empty() || m.plano == "Seq Scan") {
                m.plano = *tipo;
            }
        }
    }
    if (const auto* filhos = no.campo("Plans") ? no.campo("Plans")->comoLista() : nullptr) {
        for (const auto& filho : *filhos) {
            inspecionarNoPlano(filho, tabelaAlvo, m);
        }
    }
}

double mediana(std::vector<double> valores) {
    if (valores.empty()) return 0.0;
    std::sort(valores.begin(), valores.end());
    const std::size_t meio = valores.size() / 2;
    return valores.size() % 2 == 1 ? valores[meio] : (valores[meio - 1] + valores[meio]) / 2.0;
}

std::int64_t medianaInt(std::vector<std::int64_t> valores) {
    if (valores.empty()) return 0;
    std::sort(valores.begin(), valores.end());
    return valores[valores.size() / 2];
}
}

FaseDevoradorInfo infoFaseDevorador(int fase) {
    static constexpr std::array<FaseDevoradorInfo, etapasDoDevorador> pt{{
        {"O Guardião das Duas Portas",
         "Índice B-tree composto · igualdade + intervalo",
         "«Enquanto você varre cinquenta mil linhas uma por uma, eu devoro metade do rebanho.»",
         "A tabela rebanho_largo(id, setor_id, carga, nome, nota) tem 50.000 registros (apenas 20 ovelhas ameaçadas no setor 42 com carga < 10). "
         "A consulta filtra igualdade em setor_id e intervalo em carga, mas hoje obriga o PostgreSQL a ler a tabela inteira (Seq Scan).",
         "Crie um índice B-tree composto eficiente em rebanho_largo para localizar as 20 ovelhas ameaçadas sem Seq Scan e cortar >= 85% dos blocos acessados sem alterar os dados. Use /plano para inspecionar e /atacar (ou /checar) para medir.",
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
         "Crie um índice de cobertura em telemetria_larga para que o PostgreSQL escolha Index Only Scan na consulta alvo e corte >= 75% dos blocos acessados. Rode /atacar.",
         "Inclua carga no índice para cobrir todas as colunas da consulta: CREATE INDEX ... ON telemetria_larga (setor_id, hora) INCLUDE (carga);",
         "telemetria_larga", consultaFase2, false},
        {"O Parasita dos Índices",
         "Trade-off de indexação · acelerar escritas removendo redundâncias",
         "«Você aprendeu a criar índices. Agora prove que sabe quando destruí-los: seis parasitas sufocam cada lote inserido.»",
         "diario_lotes(id, setor_id, hora, carga, tag) tem 25.000 linhas e SEIS índices redundantes/inúteis (use /indices para inspecioná-los). "
         "Cada lote de 2.000 INSERTs paga o custo de atualizar todos eles — enquanto a leitura crítica só precisa de um índice (setor_id, hora).",
         "Use DROP INDEX para eliminar os índices parasitas e deixar no máximo 1 índice útil além da chave primária, acelerando a escrita em lote e reduzindo o espaço de índices em >= 60% sem degradar a leitura crítica. Rode /atacar.",
         "Use /indices para ver os nomes idx_parasita_*. Remova os 5 desnecessários e mantenha apenas idx_parasita_setor_hora (ou idx_parasita_setor_hora_carga).",
         "diario_lotes", consultaLeituraFase3, true},
    }};
    static constexpr std::array<FaseDevoradorInfo, etapasDoDevorador> en{{
        {"The Guardian of Two Gates",
         "Composite B-tree index · equality + range",
         "\"While you scan fifty thousand rows one by one, I devour half the flock.\"",
         "rebanho_largo(id, setor_id, carga, nome, nota) holds 50,000 rows (only 20 threatened sheep in sector 42 with carga < 10). "
         "The query filters equality on setor_id and a range on carga, forcing a full table Seq Scan.",
         "Create an effective composite B-tree index on rebanho_largo to find the 20 threatened sheep without Seq Scan and cut >= 85% of buffer accesses without altering data. Use /plan to inspect and /attack (or /check) to benchmark.",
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
         "Create a covering index on telemetria_larga so PostgreSQL chooses Index Only Scan and cuts >= 75% of buffer reads. Run /attack.",
         "Include carga in the index so every column needed by the query lives in the index: CREATE INDEX ... ON telemetria_larga (setor_id, hora) INCLUDE (carga);",
         "telemetria_larga", consultaFase2, false},
        {"The Index Parasite",
         "Indexing trade-offs · speed up writes by dropping redundant indexes",
         "\"You learned to build indexes. Now prove you know when to tear them down: six parasites choke every incoming batch.\"",
         "diario_lotes(id, setor_id, hora, carga, tag) holds 25,000 rows and SIX redundant/unused indexes (run /indexes to inspect). "
         "Every 2,000-row INSERT batch pays to update all six, while the critical read only needs one index on (setor_id, hora).",
         "Use DROP INDEX to remove parasitic indexes and leave at most 1 non-PK index, slashing write buffers and index storage (>= 60%) without degrading the critical read. Run /attack.",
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

pg::Conexao BatalhaDevorador::abrirSessaoMedicao() const {
    auto conn = laboratorio_.abrirSessaoDaBancada();
    // Sessão independente e limpa com configurações controladas pelo motor (imune a SETs da sessão interativa).
    pg::exigir(conn, "SET statement_timeout = '10s'; SET lock_timeout = '2s'; SET work_mem = '4MB';");
    return conn;
}

BatalhaDevorador::BatalhaDevorador(std::string_view conexao, int fase)
    : dsn_(conexao),
      fase_(fase),
      info_(infoFaseDevorador(fase)),
      missao_(missaoDaFase(fase)),
      laboratorio_(conexao, missao_),
      sessao_(laboratorio_.abrirSessaoDaBancada()) {
    pg::exigir(sessao_, "SET statement_timeout = '10s';");

    auto medicao = abrirSessaoMedicao();
    pg::exigir(medicao, "VACUUM ANALYZE " + std::string(info_.tabela) + ";");

    assinaturaBase_ = assinaturaIntegralConfiavel();
    resultadoBase_ = pg::exigir(medicao, info_.consultaAlvo);
    if (resultadoBase_.linhas.empty()) {
        throw std::runtime_error("A consulta-alvo da fase do Devorador deve retornar ao menos um registro.");
    }
    bytesIndicesBase_ = medirBytesIndicesUsuario(medicao);
    leituraBase_ = medirConsulta(medicao, info_.consultaAlvo, false);
    base_ = info_.focaEscrita ? medirConsulta(medicao, consultaEscritaFase3, true) : leituraBase_;
    if (!base_.valida || !leituraBase_.valida) {
        throw std::runtime_error("Não foi possível coletar a linha de base de desempenho do PostgreSQL.");
    }
}

MedicaoDesempenho BatalhaDevorador::analisarPlanoJson(std::string_view json, std::string_view tabelaAlvo) {
    MedicaoDesempenho m;
    auto raiz = LeitorJson(json).lerRaiz();
    if (!raiz) return m;
    const auto* lista = raiz->comoLista();
    if (!lista || lista->empty()) return m;
    const auto& topo = lista->front();
    const auto tempo = topo.campo("Execution Time") ? topo.campo("Execution Time")->comoNumero() : std::nullopt;
    const auto* plano = topo.campo("Plan");
    if (!tempo || !plano || !plano->comoObjeto()) {
        return m;
    }

    m.tempoMs = *tempo;
    const auto lerInt = [&](std::string_view chave) -> std::int64_t {
        const auto n = plano->campo(chave) ? plano->campo(chave)->comoNumero() : std::nullopt;
        return n ? static_cast<std::int64_t>(std::llround(*n)) : 0;
    };
    // Métricas separadas: cache (hit), armazenamento (read), total acessado, modificados (dirtied) e escritos (written).
    m.blocosCache = lerInt("Shared Hit Blocks");
    m.blocosDisco = lerInt("Shared Read Blocks");
    m.blocosLidos = m.blocosCache + m.blocosDisco;
    m.blocosModificados = lerInt("Shared Dirtied Blocks");
    m.blocosEscritos = lerInt("Shared Written Blocks");

    inspecionarNoPlano(*plano, tabelaAlvo, m);
    if (m.plano.empty()) {
        if (const auto* tipo = plano->campo("Node Type") ? plano->campo("Node Type")->comoTexto() : nullptr) {
            m.plano = *tipo;
        }
    }
    m.valida = !m.plano.empty() && std::isfinite(m.tempoMs);
    return m;
}

MedicaoDesempenho BatalhaDevorador::medirConsulta(pg::Conexao& conn, std::string_view sql, bool emRollback) {
    const std::string explainSql = "EXPLAIN (ANALYZE, BUFFERS, FORMAT JSON) " + std::string(sql);
    auto rodarUma = [&]() -> MedicaoDesempenho {
        if (emRollback) {
            // VACUUM antes de cada rodada de escrita limpa tuplas abortadas da rodada anterior para manter repetibilidade.
            pg::exigir(conn, "VACUUM " + std::string(info_.tabela) + ";");
            pg::exigir(conn, "BEGIN;");
            const auto r = pg::consultar(conn, explainSql);
            pg::exigir(conn, "ROLLBACK;");
            if (!r.erro.empty() || r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
                return {};
            }
            return analisarPlanoJson(*r.linhas.front().front(), info_.tabela);
        }
        const auto r = pg::consultar(conn, explainSql);
        if (!r.erro.empty() || r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
            return {};
        }
        return analisarPlanoJson(*r.linhas.front().front(), info_.tabela);
    };

    const auto aquecimento = rodarUma();
    if (!aquecimento.valida) {
        return {};
    }

    const int rodadas = emRollback ? 3 : 5;
    std::vector<double> tempos;
    std::vector<std::int64_t> cache, disco, lidos, modificados, escritos;
    MedicaoDesempenho ultimo;
    tempos.reserve(static_cast<std::size_t>(rodadas));
    cache.reserve(static_cast<std::size_t>(rodadas));
    disco.reserve(static_cast<std::size_t>(rodadas));
    lidos.reserve(static_cast<std::size_t>(rodadas));
    modificados.reserve(static_cast<std::size_t>(rodadas));
    escritos.reserve(static_cast<std::size_t>(rodadas));

    for (int i = 0; i < rodadas; ++i) {
        ultimo = rodarUma();
        if (!ultimo.valida) {
            return {};
        }
        tempos.push_back(ultimo.tempoMs);
        cache.push_back(ultimo.blocosCache);
        disco.push_back(ultimo.blocosDisco);
        lidos.push_back(ultimo.blocosLidos);
        modificados.push_back(ultimo.blocosModificados);
        escritos.push_back(ultimo.blocosEscritos);
    }
    if (emRollback) {
        pg::exigir(conn, "VACUUM " + std::string(info_.tabela) + ";");
    }
    ultimo.tempoMs = mediana(std::move(tempos));
    ultimo.blocosCache = medianaInt(std::move(cache));
    ultimo.blocosDisco = medianaInt(std::move(disco));
    ultimo.blocosLidos = medianaInt(std::move(lidos));
    ultimo.blocosModificados = medianaInt(std::move(modificados));
    ultimo.blocosEscritos = medianaInt(std::move(escritos));
    ultimo.valida = true;
    return ultimo;
}

std::int64_t BatalhaDevorador::medirBytesIndicesUsuario(pg::Conexao& conn) {
    const auto r = pg::exigir(conn,
        "SELECT COALESCE(SUM(pg_catalog.pg_relation_size(i.indexrelid)), 0)::bigint "
        "FROM pg_catalog.pg_index i "
        "WHERE i.indrelid = '" + std::string(info_.tabela) + "'::regclass AND NOT i.indisprimary AND i.indisvalid;");
    if (r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return 0;
    }
    return std::stoll(*r.linhas.front().front());
}

int BatalhaDevorador::contarIndicesUsuario(pg::Conexao& conn) {
    const auto r = pg::exigir(conn,
        "SELECT COUNT(*)::integer FROM pg_catalog.pg_index i "
        "WHERE i.indrelid = '" + std::string(info_.tabela) + "'::regclass AND NOT i.indisprimary AND i.indisvalid;");
    if (r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return 0;
    }
    return std::stoi(*r.linhas.front().front());
}

std::string BatalhaDevorador::assinaturaIntegralConfiavel() {
    // Calculada em sessão confiável isolada (pastor, search_path = pg_catalog) sobre TODAS as colunas e registros.
    auto confiavel = pg::conectar(dsn_);
    const auto esquemaId = pg::identificadorSql(confiavel, laboratorio_.esquemaPrincipal());
    const auto tabelaId = pg::identificadorSql(confiavel, info_.tabela);
    const auto r = pg::consultar(confiavel,
        "SELECT pg_catalog.count(*)::text || ':' || "
        "COALESCE(pg_catalog.md5(pg_catalog.string_agg(pg_catalog.md5(t::text), ',' ORDER BY t.id)), 'empty') "
        "FROM " + esquemaId + "." + tabelaId + " AS t;");
    if (!r.erro.empty() || r.linhas.empty() || r.linhas.front().empty() || !r.linhas.front().front()) {
        return {};
    }
    return *r.linhas.front().front();
}

bool BatalhaDevorador::verificarPlanejadorLimpo() {
    const auto r = pg::consultar(sessao_,
        "SELECT current_setting('enable_seqscan') = 'on' "
        "AND current_setting('enable_indexscan') = 'on' "
        "AND current_setting('enable_bitmapscan') = 'on' "
        "AND current_setting('enable_indexonlyscan') = 'on' "
        "AND current_setting('random_page_cost')::numeric >= 1.0 "
        "AND current_setting('seq_page_cost')::numeric <= 2.0;");
    return r.erro.empty() && !r.linhas.empty() && !r.linhas.front().empty() && r.linhas.front().front() == Celula{"t"};
}

Resultado BatalhaDevorador::executarSql(std::string_view sql) {
    if (sql.size() > limiteSql) {
        Resultado r;
        r.erro = mensagem("A instrução excede o limite de 64 KiB.", "Statement exceeds the 64 KiB limit.");
        return r;
    }
    auto res = pg::fixo(sessao_, sql);
    laboratorio_.conferirLimites(sessao_);
    return res;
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
    av.leituraBase = leituraBase_;
    av.bytesIndicesBase = bytesIndicesBase_;

    if (PQtransactionStatus(sessao_.get()) != PQTRANS_IDLE) {
        av.motivos.push_back(mensagem("Encerre a transação aberta (COMMIT ou ROLLBACK) antes de atacar.",
                                      "Finish the open transaction (COMMIT or ROLLBACK) before attacking."));
        return av;
    }

    laboratorio_.conferirLimites(sessao_);

    av.planejadorLimpo = verificarPlanejadorLimpo();
    if (!av.planejadorLimpo) {
        av.motivos.push_back(mensagem("Não altere parâmetros do planejador (enable_seqscan/custos). Restaure com RESET ALL.",
                                      "Do not override planner parameters (enable_seqscan/costs). Restore with RESET ALL."));
    }

    // Sessão independente e controlada pelo motor para evitar qualquer interferência de SETs da sessão interativa.
    auto medicao = abrirSessaoMedicao();
    const auto vac = pg::consultar(medicao, "VACUUM ANALYZE " + std::string(info_.tabela) + ";");
    if (!vac.erro.empty()) {
        av.motivos.push_back(mensagem("A tabela da fase está inacessível ou foi alterada de forma inválida.",
                                      "The phase table is inaccessible or was altered in an invalid way."));
        return av;
    }

    const auto assinaturaAtual = assinaturaIntegralConfiavel();
    av.integridadeOk = (!assinaturaAtual.empty() && assinaturaAtual == assinaturaBase_);
    if (!av.integridadeOk) {
        av.motivos.push_back(mensagem("Os dados originais da tabela foram modificados (verificação integral de todas as colunas falhou).",
                                      "Original table data was modified (full-table cryptographic integrity check failed)."));
    }

    const auto leitura = pg::consultar(medicao, info_.consultaAlvo);
    av.equivalenciaOk = leitura.erro.empty()
        && leitura.colunas == resultadoBase_.colunas
        && leitura.linhas == resultadoBase_.linhas;
    if (!av.equivalenciaOk) {
        av.motivos.push_back(mensagem("O resultado da consulta alvo divergiu do esperado.",
                                      "Target query result diverged from baseline."));
    }

    av.indicesUsuario = contarIndicesUsuario(medicao);
    av.bytesIndicesAtual = medirBytesIndicesUsuario(medicao);

    if (info_.focaEscrita) {
        av.atual = medirConsulta(medicao, consultaEscritaFase3, true);
        av.leituraAtual = medirConsulta(medicao, info_.consultaAlvo, false);
    } else {
        av.atual = medirConsulta(medicao, info_.consultaAlvo, false);
        av.leituraAtual = av.atual;
    }

    if (!av.atual.valida || !av.leituraAtual.valida) {
        av.motivos.push_back(mensagem("O PostgreSQL não retornou um plano EXPLAIN JSON completo para medição.",
                                      "PostgreSQL did not return a complete EXPLAIN JSON plan for measurement."));
        return av;
    }

    av.aceleracao = (av.atual.tempoMs > 0.001 && base_.tempoMs > 0.0)
        ? (base_.tempoMs / av.atual.tempoMs) : 1.0;
    av.reducaoBlocos = (base_.blocosLidos > 0)
        ? std::clamp(1.0 - (static_cast<double>(av.atual.blocosLidos) / static_cast<double>(base_.blocosLidos)), -1.0, 1.0)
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
        const int metaPct = static_cast<int>(std::llround(metaReducao * 100.0));
        if (av.reducaoBlocos < metaReducao && av.aceleracao < 3.0) {
            av.motivos.push_back(
                mensagem("O ganho de desempenho ainda é insuficiente (reduza blocos acessados em >= " + std::to_string(metaPct) + "% ou acelere >= 3x).",
                         "Performance gain is still insufficient (cut buffer accesses by >= " + std::to_string(metaPct) + "% or speed up >= 3x)."));
        }
    } else {
        const std::int64_t tetoBlocosLeitura = std::max<std::int64_t>(leituraBase_.blocosLidos * 2, 40);
        if (av.leituraAtual.usaSeqScan || !av.leituraAtual.usaIndice || av.leituraAtual.blocosLidos > tetoBlocosLeitura) {
            av.motivos.push_back(mensagem("A leitura crítica perdeu desempenho! Mantenha um índice útil em (setor_id, hora) sem degradar blocos acessados.",
                                          "The critical read degraded! Keep one useful index on (setor_id, hora) without increasing buffer accesses."));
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
