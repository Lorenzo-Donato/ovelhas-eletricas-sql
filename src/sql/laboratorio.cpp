#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/limites.hpp"
#include "sql/sugestao.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>

using namespace pg;

namespace {
constexpr int chaveTravaPid = 20310;
constexpr int chaveTravaSlotExec = 20311;
constexpr int chaveTravaSlotSec = 20312;
constexpr int chaveTravaSeguranca = 20320;

void ignorarAvisoInterno(void*, const PGresult*) noexcept {}

bool mencionaPapelDeTreino(std::string_view trecho) {
    return trecho.find("vigia") != trecho.npos || trecho.find("guard") != trecho.npos
        || trecho.find("has_table_privilege") != trecho.npos
        || trecho.find("has_column_privilege") != trecho.npos
        || trecho.find("relrowsecurity") != trecho.npos
        || trecho.find("ROW LEVEL SECURITY") != trecho.npos;
}

std::optional<int> pidDoEsquemaDeBancada(std::string_view nome) {
    if (!nome.starts_with("ov_")) {
        return std::nullopt;
    }
    nome.remove_prefix(3);
    const auto sub = nome.find('_');
    if (sub == nome.npos || sub == 0) {
        return std::nullopt;
    }
    int pid = 0;
    const auto partePid = nome.substr(0, sub);
    const auto r = std::from_chars(partePid.data(), partePid.data() + partePid.size(), pid);
    if (r.ec != std::errc{} || r.ptr != partePid.data() + partePid.size() || pid <= 0) {
        return std::nullopt;
    }
    auto resto = nome.substr(sub + 1);
    if (resto.ends_with("_eco")) {
        resto.remove_suffix(4);
    } else if (resto.ends_with("_sonho")) {
        resto.remove_suffix(6);
    }
    if (resto.empty() || !std::ranges::all_of(resto, [](unsigned char c) { return c >= '0' && c <= '9'; })) {
        return std::nullopt;
    }
    return pid;
}

void encerrarBackend(Conexao& prep, int pid, int meuPid) noexcept {
    if (!prep || PQstatus(prep.get()) != CONNECTION_OK || pid <= 0 || pid == meuPid) {
        return;
    }
    try {
        const auto pidTexto = std::to_string(pid);
        const std::string_view params[] = {pidTexto};
        consultarParametros(prep,
            "SELECT pg_catalog.pg_terminate_backend($1::integer)"
            " WHERE EXISTS (SELECT FROM pg_catalog.pg_stat_activity"
            "               WHERE pid = $1::integer AND datname = pg_catalog.current_database());",
            params);
        using namespace std::chrono_literals;
        const auto limite = std::chrono::steady_clock::now() + 300ms;
        while (std::chrono::steady_clock::now() < limite) {
            const auto ativo = consultarParametros(prep,
                "SELECT EXISTS (SELECT FROM pg_catalog.pg_stat_activity"
                "               WHERE pid = $1::integer AND datname = pg_catalog.current_database());",
                params);
            if (!ativo.linhas.empty() && ativo.linhas.front().front() == Celula{"f"}) {
                break;
            }
            std::this_thread::sleep_for(15ms);
        }
    } catch (...) {
    }
}
}

void verificarConexao(std::string_view conexao) {
    conectar(conexao);
}

PerfilLaboratorio perfilDaMissao(const Missao& missao) {
    if (missao.perfil) {
        return *missao.perfil;
    }
    if (missao.consulta) {
        return missao.tema.starts_with("CTF") ? PerfilLaboratorio::ctf : PerfilLaboratorio::consulta;
    }
    if (mencionaPapelDeTreino(missao.seed) || mencionaPapelDeTreino(missao.verificacao)
        || mencionaPapelDeTreino(missao.exemplo)) {
        return PerfilLaboratorio::seguranca;
    }
    if (missao.tema.starts_with("SECURITY") || missao.tema.starts_with("CTF")) {
        return PerfilLaboratorio::ctf;
    }
    if (missao.exemplo.starts_with("EXPLAIN ")
        || std::ranges::find(missao.passos, "EXPLAIN") != missao.passos.end()) {
        return PerfilLaboratorio::desempenho;
    }
    if (missao.painel == PainelPedagogico::circuitos
        || std::ranges::find(missao.passos, "BEGIN") != missao.passos.end()
        || std::ranges::find(missao.passos, "SAVEPOINT") != missao.passos.end()) {
        return PerfilLaboratorio::transacoes;
    }
    if (std::ranges::any_of(missao.passos, [](std::string_view p) {
            return p.starts_with("CREATE") || p.starts_with("ALTER") || p.starts_with("DROP");
        })) {
        return PerfilLaboratorio::modelagem;
    }
    return PerfilLaboratorio::manipulacao;
}

Laboratorio::JanelaSeguranca::JanelaSeguranca(Laboratorio& lab) : lab_(lab) {
    if (lab_.perfil_ != PerfilLaboratorio::seguranca) {
        return;
    }
    const auto esquemaId = identificadorSql(lab_.prepConn_, lab_.esquema_);
    exigir(lab_.prepConn_,
           "SELECT pg_catalog.pg_advisory_lock(" + std::to_string(chaveTravaSeguranca) + ", 1);"
           " GRANT USAGE ON SCHEMA " + esquemaId + " TO vigia, guard;");
    ativa_ = true;
}

Laboratorio::JanelaSeguranca::~JanelaSeguranca() {
    if (!ativa_ || !lab_.prepConn_ || PQstatus(lab_.prepConn_.get()) != CONNECTION_OK) {
        return;
    }
    try {
        const auto esquemaId = identificadorSql(lab_.prepConn_, lab_.esquema_);
        fixo(lab_.prepConn_,
             "REVOKE USAGE ON SCHEMA " + esquemaId + " FROM vigia, guard;"
             " SELECT pg_catalog.pg_advisory_unlock(" + std::to_string(chaveTravaSeguranca) + ", 1);");
    } catch (...) {
    }
}

Laboratorio::Laboratorio(std::string_view conexao, const Missao& missao, bool errosDetalhados,
                         std::string_view dadosProcedurais)
    : dsn_(conexao), missao_(missao), perfil_(perfilDaMissao(missao)), errosDetalhados_(errosDetalhados),
      prepConn_(conectar(conexao)), execConn_(nullptr, PQfinish), valConn_(nullptr, PQfinish) {
    // Só a sessão em que o jogador envia SQL publica os avisos no terminal.
    PQsetNoticeReceiver(prepConn_.get(), ignorarAvisoInterno, nullptr);
    prepPid_ = PQbackendPID(prepConn_.get());
    const auto sufixo = std::chrono::steady_clock::now().time_since_epoch().count();
    esquema_ = "ov_" + std::to_string(prepPid_) + "_" + std::to_string(sufixo);
    usarPainel_ = std::ranges::find(missao_.passos, "BEGIN") != missao_.passos.end();

    try {
        exigir(prepConn_, "SELECT pg_catalog.pg_advisory_lock(" + std::to_string(chaveTravaPid)
                          + ", " + std::to_string(prepPid_) + ");");
        recolherEsquemasOrfaos();
        reservarSlot();

        criarEsquemaPrincipal(missao_.seed);
        execConn_ = conectarExecutor(dsn_, papelExecutor_, missao_.consulta);
        execPid_ = PQbackendPID(execConn_.get());
        if (!errosDetalhados_) {
            PQsetErrorVerbosity(execConn_.get(), PQERRORS_TERSE);
        }
        PQsetNoticeReceiver(execConn_.get(), receberAviso, this);
        const auto esquemaId = identificadorSql(execConn_, esquema_);
        // Omitir pg_catalog da lista explícita garante que o PostgreSQL o pesquise antes do esquema
        // da bancada, impedindo sombreamento de funções/operadores internos e mantendo current_schema().
        exigir(execConn_, "SET search_path TO " + esquemaId + ", pg_temp;");

        if (missao_.consulta) {
            prepararConjunto(esquema_, {}, {});
            if (!missao_.naoConfiavel || !missao_.seedAlternativo.empty()) {
                prepararConjunto(esquema_ + "_eco", missao_.seedAlternativo,
                                 mensagem("Bateu com os dados que você vê, mas errou num segundo conjunto com outros valores. "
                                          "Confira os limites (> ou >=), empates e NULL, e não dependa de ids ou nomes específicos.",
                                          "It matched the data you can see but failed on a second dataset with different values. "
                                          "Check boundaries (> or >=), ties and NULL, and don't rely on specific ids or names."));
            }
            if (!dadosProcedurais.empty()) {
                prepararConjunto(esquema_ + "_sonho", dadosProcedurais,
                                 mensagem("A lógica divergiu no conjunto procedural.", "The logic differed on the procedural dataset."));
            }
        }
        if (missao_.exemplo.starts_with("EXPLAIN ")) {
            sqlPlano_ = missao_.exemplo.substr(0, missao_.exemplo.find(';') + 1);
            planoOriginal_ = exigir(execConn_, sqlPlano_);
        }
        nomesIniciais_ = nomesDoEsquema();
        catalogoInicial_ = catalogo();
        avisos_.clear();
        avisosDoPainel_.clear();
    } catch (...) {
        limpar();
        throw;
    }
}

Laboratorio::~Laboratorio() {
    limpar();
}

void Laboratorio::reservarSlot() {
    const bool seguranca = perfil_ == PerfilLaboratorio::seguranca;
    const int chave = seguranca ? chaveTravaSlotSec : chaveTravaSlotExec;
    const int total = seguranca ? totalSlotsSeguranca : totalSlotsExecucao;
    for (int candidato = 1; candidato <= total; ++candidato) {
        const auto r = exigir(prepConn_, "SELECT pg_catalog.pg_try_advisory_lock("
                                         + std::to_string(chave) + ", " + std::to_string(candidato) + ");");
        if (!r.linhas.empty() && r.linhas.front().front() == Celula{"t"}) {
            slot_ = candidato;
            break;
        }
    }
    if (slot_ == 0) {
        slot_ = (prepPid_ % total) + 1;
        exigir(prepConn_, "SELECT pg_catalog.pg_advisory_lock("
                          + std::to_string(chave) + ", " + std::to_string(slot_) + ");");
    }
    papelExecutor_ = (seguranca ? "ovelhas_sec_" : "ovelhas_exec_") + std::to_string(slot_);
    papelValidador_ = "ovelhas_val_" + std::to_string(((slot_ - 1) % totalSlotsExecucao) + 1);
}

void Laboratorio::recolherEsquemasOrfaos() noexcept {
    try {
        const auto lista = exigir(prepConn_,
            "SELECT n.nspname::text FROM pg_catalog.pg_namespace n"
            " WHERE n.nspname LIKE 'ov\\_%' ESCAPE '\\';");
        for (const auto& linha : lista.linhas) {
            if (!linha.front()) {
                continue;
            }
            const auto& nome = *linha.front();
            const auto pid = pidDoEsquemaDeBancada(nome);
            if (!pid || *pid == prepPid_) {
                continue;
            }
            const auto nomeId = identificadorSql(prepConn_, nome);
            fixo(prepConn_, "BEGIN; SET LOCAL lock_timeout = '200ms';");
            const auto livre = fixo(prepConn_,
                "SELECT pg_catalog.pg_try_advisory_xact_lock("
                + std::to_string(chaveTravaPid) + ", " + std::to_string(*pid) + ")"
                " AND NOT EXISTS (SELECT FROM pg_catalog.pg_stat_activity"
                "                 WHERE pid = " + std::to_string(*pid)
                + " AND datname = pg_catalog.current_database());");
            if (livre.erro.empty() && !livre.linhas.empty() && livre.linhas.front().front() == Celula{"t"}) {
                fixo(prepConn_, "DROP SCHEMA IF EXISTS " + nomeId + " CASCADE;");
            }
            fixo(prepConn_, "COMMIT;");
        }
    } catch (...) {
        if (prepConn_ && PQtransactionStatus(prepConn_.get()) != PQTRANS_IDLE) {
            try { fixo(prepConn_, "ROLLBACK;"); } catch (...) {}
        }
    }
}

void Laboratorio::prepararConjunto(std::string esquema, std::string_view seed, std::string falha) {
    auto& conjunto = conjuntos_.emplace_back(Conjunto{std::move(esquema), {}, std::move(falha)});
    if (conjunto.esquema != esquema_) {
        criarEsquemaValidacao(conjunto.esquema, seed);
    }
    conjunto.esperado = consultaReferencia(missao_.exemplo, conjunto.esquema);
    if (!conjunto.esperado.erro.empty()) {
        throw std::runtime_error(mensagem("Falha na consulta de referência: ", "Reference query failed: ")
                                 + conjunto.esperado.erro);
    }
}

void Laboratorio::criarEsquemaPrincipal(std::string_view seed) {
    const auto esquemaId = identificadorSql(prepConn_, esquema_);
    const auto execId = identificadorSql(prepConn_, papelExecutor_);
    if (missao_.naoConfiavel) {
        // Conteúdo não confiável (ex.: desafios personalizados .ovdesafio): nunca executa como pastor.
        // O esquema é populado numa conexão restrita do papel executor (com timeouts, sem privilégios
        // administrativos e sujeita às cotas de armazenamento e objetos) e depois fechado para leitura.
        exigir(prepConn_, "BEGIN; CREATE SCHEMA " + esquemaId + ";"
                          " REVOKE ALL ON SCHEMA " + esquemaId + " FROM PUBLIC;"
                          " GRANT USAGE, CREATE ON SCHEMA " + esquemaId + " TO " + execId + ";"
                          " COMMIT;");
        if (!seed.empty()) {
            auto seedConn = conectarExecutor(dsn_, papelExecutor_, false);
            PQsetNoticeReceiver(seedConn.get(), ignorarAvisoInterno, nullptr);
            const auto esquemaSeedId = identificadorSql(seedConn, esquema_);
            exigir(seedConn, "SET search_path TO " + esquemaSeedId + ", pg_temp;");
            LeitorResultados leitor(seedConn, seed, ProtocoloSql::roteiro);
            while (auto res = leitor.proximo()) {
                if (!res->erro.empty()) {
                    throw std::runtime_error(res->erro);
                }
            }
            if (PQtransactionStatus(seedConn.get()) != PQTRANS_IDLE) {
                fixo(seedConn, "ROLLBACK;");
                throw std::runtime_error(mensagem("O SQL de preparo deixou uma transação aberta.",
                                                  "Setup SQL left an open transaction."));
            }
            conferirLimites(seedConn);
        }
        if (missao_.consulta) {
            exigir(prepConn_, "BEGIN; REVOKE CREATE ON SCHEMA " + esquemaId + " FROM " + execId + ";"
                              " GRANT USAGE ON SCHEMA " + esquemaId + " TO " + execId + ";"
                              " COMMIT;");
        }
        return;
    }
    if (missao_.consulta) {
        exigir(prepConn_, "BEGIN; CREATE SCHEMA " + esquemaId + ";"
                          " REVOKE ALL ON SCHEMA " + esquemaId + " FROM PUBLIC;"
                          " SET LOCAL search_path TO " + esquemaId + ", pg_temp;");
        if (!seed.empty()) {
            exigir(prepConn_, seed);
        }
        exigir(prepConn_, "GRANT USAGE ON SCHEMA " + esquemaId + " TO " + execId + ";"
                          " GRANT SELECT ON ALL TABLES IN SCHEMA " + esquemaId + " TO " + execId + ";"
                          " GRANT USAGE, SELECT ON ALL SEQUENCES IN SCHEMA " + esquemaId + " TO " + execId + ";"
                          " GRANT EXECUTE ON ALL FUNCTIONS IN SCHEMA " + esquemaId + " TO " + execId + ";"
                          " COMMIT;");
        return;
    }

    std::string abertura = "BEGIN; CREATE SCHEMA " + esquemaId + ";"
                           " REVOKE ALL ON SCHEMA " + esquemaId + " FROM PUBLIC;"
                           " GRANT USAGE, CREATE ON SCHEMA " + esquemaId + " TO " + execId + ";";
    if (perfil_ == PerfilLaboratorio::seguranca) {
        abertura += " SELECT pg_catalog.pg_advisory_xact_lock(" + std::to_string(chaveTravaSeguranca) + ", 1);"
                    " GRANT USAGE ON SCHEMA " + esquemaId + " TO vigia, guard;";
    }
    abertura += " SET LOCAL ROLE " + execId + "; SET LOCAL search_path TO " + esquemaId + ", pg_temp;";
    exigir(prepConn_, abertura);
    if (!seed.empty()) {
        exigir(prepConn_, seed);
    }
    std::string fechamento = "RESET ROLE;";
    if (perfil_ == PerfilLaboratorio::seguranca) {
        fechamento += " REVOKE USAGE ON SCHEMA " + esquemaId + " FROM vigia, guard;";
    }
    fechamento += " COMMIT;";
    exigir(prepConn_, fechamento);
}

void Laboratorio::criarEsquemaValidacao(const std::string& esquema, std::string_view seed) {
    const auto esquemaId = identificadorSql(prepConn_, esquema);
    if (missao_.naoConfiavel) {
        const auto execId = identificadorSql(prepConn_, papelExecutor_);
        exigir(prepConn_, "BEGIN; CREATE SCHEMA " + esquemaId + ";"
                          " REVOKE ALL ON SCHEMA " + esquemaId + " FROM PUBLIC;"
                          " GRANT USAGE, CREATE ON SCHEMA " + esquemaId + " TO " + execId + ";"
                          " COMMIT;");
        if (!seed.empty()) {
            auto seedConn = conectarExecutor(dsn_, papelExecutor_, false);
            PQsetNoticeReceiver(seedConn.get(), ignorarAvisoInterno, nullptr);
            const auto esquemaSeedId = identificadorSql(seedConn, esquema);
            exigir(seedConn, "SET search_path TO " + esquemaSeedId + ", pg_temp;");
            LeitorResultados leitor(seedConn, seed, ProtocoloSql::roteiro);
            while (auto res = leitor.proximo()) {
                if (!res->erro.empty()) {
                    throw std::runtime_error(res->erro);
                }
            }
            if (PQtransactionStatus(seedConn.get()) != PQTRANS_IDLE) {
                fixo(seedConn, "ROLLBACK;");
                throw std::runtime_error(mensagem("O SQL de preparo deixou uma transação aberta.",
                                                  "Setup SQL left an open transaction."));
            }
            conferirLimites(seedConn);
        }
        exigir(prepConn_, "REVOKE ALL ON SCHEMA " + esquemaId + " FROM " + execId + ";");
        return;
    }
    exigir(prepConn_, "BEGIN; CREATE SCHEMA " + esquemaId + ";"
                      " REVOKE ALL ON SCHEMA " + esquemaId + " FROM PUBLIC;"
                      " SET LOCAL search_path TO " + esquemaId + ", pg_temp;");
    if (!seed.empty()) {
        exigir(prepConn_, seed);
    }
    exigir(prepConn_, "COMMIT;");
}

void Laboratorio::limpar() noexcept {
    valConn_.reset();
    execConn_.reset();
    if (!prepConn_ || PQstatus(prepConn_.get()) != CONNECTION_OK) {
        return;
    }
    try {
        if (PQtransactionStatus(prepConn_.get()) != PQTRANS_IDLE) {
            fixo(prepConn_, "ROLLBACK;");
        }
        fixo(prepConn_, "RESET ROLE; SET search_path TO pg_catalog; SET client_min_messages TO warning;"
                        " SET statement_timeout = '3s'; SET lock_timeout = '1s';");
        encerrarBackend(prepConn_, valPid_, prepPid_);
        encerrarBackend(prepConn_, execPid_, prepPid_);
        valPid_ = 0;
        execPid_ = 0;
        for (const auto& conjunto : conjuntos_) {
            if (conjunto.esquema != esquema_) {
                const auto id = identificadorSql(prepConn_, conjunto.esquema);
                fixo(prepConn_, "DROP SCHEMA IF EXISTS " + id + " CASCADE;");
            }
        }
        if (!esquema_.empty()) {
            const auto id = identificadorSql(prepConn_, esquema_);
            fixo(prepConn_, "DROP SCHEMA IF EXISTS " + id + " CASCADE;");
        }
        if (slot_ > 0) {
            const int chave = perfil_ == PerfilLaboratorio::seguranca ? chaveTravaSlotSec : chaveTravaSlotExec;
            fixo(prepConn_, "SELECT pg_catalog.pg_advisory_unlock("
                            + std::to_string(chave) + ", " + std::to_string(slot_) + ");");
            slot_ = 0;
        }
    } catch (...) {
    }
}

Resultado Laboratorio::consultaReferencia(std::string_view sql, const std::string& esquema) {
    if (missao_.naoConfiavel) {
        return consultaValidacao(sql, esquema);
    }
    const auto esquemaId = identificadorSql(prepConn_, esquema);
    const auto inicio = fixo(prepConn_, "BEGIN READ ONLY; SET LOCAL search_path TO " + esquemaId + ", pg_temp;");
    if (!inicio.erro.empty()) {
        fixo(prepConn_, "ROLLBACK;");
        return inicio;
    }
    auto r = consultar(prepConn_, sql);
    fixo(prepConn_, "ROLLBACK;");
    return r;
}

Resultado Laboratorio::consultaExecutor(std::string_view sql) {
    const auto esquemaId = identificadorSql(execConn_, esquema_);
    const auto inicio = fixo(execConn_, "BEGIN READ ONLY; SET LOCAL search_path TO " + esquemaId + ", pg_temp;");
    if (!inicio.erro.empty()) {
        fixo(execConn_, "ROLLBACK;");
        return inicio;
    }
    avisos_.clear();
    avisosRecebidos_ = 0;
    eventosDoPainelRecebidos_ = 0;
    auto r = consultar(execConn_, sql);
    r.avisos = std::exchange(avisos_, {});
    fixo(execConn_, "ROLLBACK;");
    sugerir(r);
    return r;
}

Conexao& Laboratorio::conexaoValidacao() {
    if (!valConn_ || PQstatus(valConn_.get()) != CONNECTION_OK) {
        valConn_ = conectarExecutor(dsn_, papelValidador_, true);
        PQsetNoticeReceiver(valConn_.get(), ignorarAvisoInterno, nullptr);
        valPid_ = PQbackendPID(valConn_.get());
        if (!errosDetalhados_) {
            PQsetErrorVerbosity(valConn_.get(), PQERRORS_TERSE);
        }
    }
    return valConn_;
}

Conexao Laboratorio::abrirConexaoChecagem() const {
    auto conn = conectarExecutor(dsn_, papelExecutor_, false);
    PQsetNoticeReceiver(conn.get(), ignorarAvisoInterno, nullptr);
    if (!errosDetalhados_) {
        PQsetErrorVerbosity(conn.get(), PQERRORS_TERSE);
    }
    return conn;
}

Conexao Laboratorio::abrirSessaoDaBancada() const {
    auto conn = conectarExecutor(dsn_, papelExecutor_, missao_.consulta);
    if (!errosDetalhados_) {
        PQsetErrorVerbosity(conn.get(), PQERRORS_TERSE);
    }
    PQsetNoticeReceiver(conn.get(), ignorarAvisoInterno, nullptr);
    exigir(conn, "SET search_path TO " + identificadorSql(conn, esquema_) + ", pg_temp;");
    return conn;
}

Resultado Laboratorio::consultaValidacao(std::string_view sql, const std::string& esquema) {
    auto& val = conexaoValidacao();
    const auto esquemaPrepId = identificadorSql(prepConn_, esquema);
    const auto valId = identificadorSql(prepConn_, papelValidador_);
    exigir(prepConn_,
           "GRANT USAGE ON SCHEMA " + esquemaPrepId + " TO " + valId + ";"
           " GRANT SELECT ON ALL TABLES IN SCHEMA " + esquemaPrepId + " TO " + valId + ";"
           " GRANT USAGE, SELECT ON ALL SEQUENCES IN SCHEMA " + esquemaPrepId + " TO " + valId + ";"
           " GRANT EXECUTE ON ALL FUNCTIONS IN SCHEMA " + esquemaPrepId + " TO " + valId + ";");

    struct RevogarAoSair {
        Conexao& prep;
        std::string esquemaId;
        std::string papelId;
        ~RevogarAoSair() {
            if (!prep || PQstatus(prep.get()) != CONNECTION_OK) {
                return;
            }
            try {
                fixo(prep,
                     "REVOKE ALL ON ALL FUNCTIONS IN SCHEMA " + esquemaId + " FROM " + papelId + ";"
                     " REVOKE ALL ON ALL SEQUENCES IN SCHEMA " + esquemaId + " FROM " + papelId + ";"
                     " REVOKE ALL ON ALL TABLES IN SCHEMA " + esquemaId + " FROM " + papelId + ";"
                     " REVOKE ALL ON SCHEMA " + esquemaId + " FROM " + papelId + ";");
            } catch (...) {
            }
        }
    } guarda{prepConn_, esquemaPrepId, valId};

    const auto esquemaValId = identificadorSql(val, esquema);
    const auto inicio = fixo(val, "BEGIN READ ONLY; SET LOCAL search_path TO " + esquemaValId + ", pg_temp;");
    if (!inicio.erro.empty()) {
        fixo(val, "ROLLBACK;");
        return inicio;
    }
    auto r = consultar(val, sql);
    if (val && PQstatus(val.get()) == CONNECTION_OK) {
        fixo(val, "ROLLBACK;");
    }
    return r;
}

std::pair<std::vector<std::string>, std::vector<std::string>> Laboratorio::nomesDoEsquema() {
    std::pair<std::vector<std::string>, std::vector<std::string>> nomes;
    if (!prepConn_ || PQstatus(prepConn_.get()) != CONNECTION_OK) {
        return nomesIniciais_;
    }
    const std::string_view params[] = {esquema_};
    const auto ler = [&](std::string_view sql, std::vector<std::string>& destino) {
        for (const auto& linha : consultarParametros(prepConn_, sql, params).linhas) {
            if (linha[0]) {
                destino.push_back(*linha[0]);
            }
        }
    };
    ler("SELECT c.relname::text FROM pg_catalog.pg_class c"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " WHERE n.nspname = $1 AND c.relkind IN ('r','v','m','p') ORDER BY c.relname;", nomes.first);
    ler("SELECT DISTINCT a.attname::text FROM pg_catalog.pg_attribute a"
        " JOIN pg_catalog.pg_class c ON c.oid = a.attrelid"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " WHERE n.nspname = $1 AND c.relkind IN ('r','v','m','p')"
        " AND a.attnum > 0 AND NOT a.attisdropped ORDER BY 1;", nomes.second);
    return nomes;
}

std::vector<TabelaCatalogo> Laboratorio::catalogo() {
    if (!prepConn_ || PQstatus(prepConn_.get()) != CONNECTION_OK) {
        return catalogoInicial_;
    }
    return lerCatalogo(prepConn_);
}

pg::Conexao& Laboratorio::conexaoDeInspecao() {
    return estadoDaTransacao() == PQTRANS_INTRANS ? execConn_ : prepConn_;
}

std::vector<TabelaCatalogo> Laboratorio::relacoes() {
    return lerCatalogo(conexaoDeInspecao());
}

std::vector<TabelaCatalogo> Laboratorio::lerCatalogo(pg::Conexao& conexao) {
    const std::string_view params[] = {esquema_, papelExecutor_};
    const auto r = consultarParametros(conexao,
        "SELECT c.relname::text, a.attname::text, c.relkind::text"
        " FROM pg_catalog.pg_class c"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " LEFT JOIN pg_catalog.pg_attribute a"
        "   ON a.attrelid = c.oid AND a.attnum > 0 AND NOT a.attisdropped"
        " WHERE n.nspname = $1 AND c.relkind IN ('r','v','m','p')"
        "   AND pg_catalog.has_table_privilege($2::name, c.oid, 'SELECT')"
        " ORDER BY c.relname, a.attnum;",
        params);
    std::vector<TabelaCatalogo> saida;
    for (const auto& linha : r.linhas) {
        if (!linha[0]) {
            continue;
        }
        if (saida.empty() || saida.back().nome != *linha[0]) {
            saida.push_back(TabelaCatalogo{*linha[0], {}, linha[2]->front()});
        }
        if (linha[1]) {
            saida.back().colunas.push_back(*linha[1]);
        }
    }
    return saida;
}

std::size_t Laboratorio::contarObjetosNoEsquema() {
    if (!prepConn_ || PQstatus(prepConn_.get()) != CONNECTION_OK) {
        return 0;
    }
    const std::string_view params[] = {esquema_};
    const auto r = consultarParametros(prepConn_,
        "SELECT ("
        "  (SELECT count(*) FROM pg_catalog.pg_class c"
        "   JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace WHERE n.nspname = $1)"
        "  + (SELECT count(*) FROM pg_catalog.pg_proc p"
        "     JOIN pg_catalog.pg_namespace n ON n.oid = p.pronamespace WHERE n.nspname = $1)"
        ")::bigint;",
        params);
    if (r.linhas.empty() || !r.linhas.front().front()) {
        return 0;
    }
    std::size_t total = 0;
    const auto& s = *r.linhas.front().front();
    std::from_chars(s.data(), s.data() + s.size(), total);
    return total;
}

void Laboratorio::conferirArmazenamento(Conexao& conexao) {
    // Tabelas, materializados e sequências têm armazenamento próprio. A função inclui
    // índices e TOAST das tabelas, portanto esses objetos não entram uma segunda vez.
    // A própria sessão enxerga alterações pendentes e sua tabela temporária.
    const auto limite = std::to_string(limiteArmazenamentoBancada);
    const std::string_view params[] = {esquema_, limite};
    const auto medida = consultarParametros(conexao, R"SQL(
SELECT COALESCE(pg_catalog.sum(pg_catalog.pg_total_relation_size(c.oid)), 0)
       OPERATOR(pg_catalog.>) $2::pg_catalog.numeric
FROM pg_catalog.pg_class c
JOIN pg_catalog.pg_namespace n ON n.oid OPERATOR(pg_catalog.=) c.relnamespace
WHERE (n.nspname OPERATOR(pg_catalog.=) $1::pg_catalog.name
       OR n.oid OPERATOR(pg_catalog.=) pg_catalog.pg_my_temp_schema())
  AND c.relkind OPERATOR(pg_catalog.=) ANY(ARRAY['r','m','S']::pg_catalog."char"[]);
)SQL", params);
    if (!medida.erro.empty() || medida.linhas.size() != 1 || medida.linhas.front().size() != 1
        || !medida.linhas.front().front()) {
        throw EnvioInterrompido(MotivoInterrupcao::medicao);
    }
    if (medida.linhas.front().front() == Celula{"t"}) {
        throw EnvioInterrompido(MotivoInterrupcao::armazenamento);
    }
}

void Laboratorio::conferirLimites(Conexao& sessao) {
    if (sessao && PQstatus(sessao.get()) == CONNECTION_OK && PQtransactionStatus(sessao.get()) != PQTRANS_INERROR) {
        conferirArmazenamento(sessao);
    }
    if (contarObjetosNoEsquema() > limiteObjetosBancada) {
        throw std::runtime_error(mensagem(
            "A bancada ultrapassou o limite de " + std::to_string(limiteObjetosBancada) + " objetos no esquema.",
            "The workbench exceeded the limit of " + std::to_string(limiteObjetosBancada) + " objects in the schema."));
    }
}

void Laboratorio::sugerir(Resultado& r) {
    if (!errosDetalhados_ || r.erro.empty() || (r.codigo != "42P01" && r.codigo != "42703")) {
        return;
    }
    if (r.codigo == "42703") {
        const auto coluna = nomeDesconhecido(r.erro);
        std::vector<std::string> candidatas;
        for (const auto& relacao : catalogo()) {
            if (std::ranges::find(relacao.colunas, coluna) != relacao.colunas.end()) {
                candidatas.push_back(relacao.nome);
            }
        }
        if (candidatas.size() == 1) {
            const auto& nome = candidatas.front();
            r.sugestao = mensagem("A relação " + nome + " tem a coluna " + coluna + ". Use /dados " + nome + " para inspecioná-la.",
                                 "The relation " + nome + " has the column " + coluna + ". Use /data " + nome + " to inspect it.");
            return;
        }
    }
    const auto nomes = estadoDaTransacao() == PQTRANS_IDLE ? nomesDoEsquema() : nomesIniciais_;
    r.sugestao = sugerirNome(r.erro, r.codigo, nomes.first, nomes.second);
}

void Laboratorio::receberAviso(void* contexto, const PGresult* aviso) noexcept {
    try {
        auto& lab = *static_cast<Laboratorio*>(contexto);
        const char* codigo = PQresultErrorField(aviso, PG_DIAG_SQLSTATE);
        if (lab.usarPainel_ && codigo && std::string_view(codigo) == "P0OV1") {
            if (const char* teste = PQresultErrorField(aviso, PG_DIAG_MESSAGE_PRIMARY);
                teste && lab.eventosDoPainelRecebidos_ < limiteAvisosPorEnvio) {
                const auto evento = std::string_view(teste);
                if (evento.size() <= 128) {
                    ++lab.eventosDoPainelRecebidos_;
                    lab.avisosDoPainel_.emplace_back(evento);
                }
            }
        } else if (const char* texto = PQresultErrorMessage(aviso)) {
            if (lab.avisosRecebidos_ >= limiteAvisosPorEnvio) {
                if (lab.avisosRecebidos_ == limiteAvisosPorEnvio) {
                    ++lab.avisosRecebidos_;
                    lab.avisos_.emplace_back(mensagem("Avisos adicionais foram omitidos neste envio.",
                                                        "Additional notices were omitted for this submission."));
                }
                return;
            }
            ++lab.avisosRecebidos_;
            const auto original = std::string_view(texto);
            std::string linha(original.substr(0, limiteBytesDiagnostico));
            while (!linha.empty() && (linha.back() == '\n' || linha.back() == '\r')) {
                linha.pop_back();
            }
            if (!linha.empty()) {
                if (original.size() > limiteBytesDiagnostico) {
                    linha += " ...";
                }
                lab.avisos_.push_back(std::move(linha));
            }
        }
    } catch (...) {
    }
}

std::vector<Resultado> Laboratorio::script(std::string_view sql) {
    JanelaSeguranca janela(*this);
    avisosDoPainel_.clear();
    avisos_.clear();
    avisosRecebidos_ = 0;
    eventosDoPainelRecebidos_ = 0;
    LeitorResultados leitor(execConn_, sql, ProtocoloSql::roteiro);
    std::vector<Resultado> respostas;
    while (auto resultado = leitor.proximo()) {
        auto& r = *resultado;
        r.avisos = std::exchange(avisos_, {});
        if (!r.erro.empty()) {
            r.sugestao = r.codigo == "42P01" ? tabelaPerdida(r.erro, tabelasPerdidas_) : std::string{};
            if (r.sugestao.empty()) {
                r.sugestao = sugerirNome(r.erro, r.codigo, nomesIniciais_.first, nomesIniciais_.second);
            }
        }
        if (!r.comando.empty()) {
            comandos_.push_back(r.comando);
            comandos_.insert(comandos_.end(), avisosDoPainel_.begin(), avisosDoPainel_.end());
        }
        avisosDoPainel_.clear();
        respostas.push_back(std::move(r));
    }
    return respostas;
}

std::vector<std::string> Laboratorio::conferirRebanho() {
    const auto estado = estadoDaTransacao();
    if (estado == PQTRANS_INERROR) {
        return {};
    }
    std::vector<std::string> atuais;
    if (estado == PQTRANS_INTRANS && execConn_ && PQstatus(execConn_.get()) == CONNECTION_OK) {
        const std::string_view params[] = {esquema_};
        for (const auto& linha : consultarParametros(execConn_,
                 "SELECT c.relname::text FROM pg_catalog.pg_class c"
                 " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
                 " WHERE n.nspname = $1 AND c.relkind IN ('r','v','m','p') ORDER BY c.relname;",
                 params).linhas) {
            if (linha[0]) {
                atuais.push_back(*linha[0]);
            }
        }
    } else {
        atuais = nomesDoEsquema().first;
    }
    std::vector<std::string> perdidas, novas;
    for (const auto& tabela : nomesIniciais_.first) {
        if (std::ranges::find(atuais, tabela) == atuais.end()) {
            if (std::ranges::find(tabelasPerdidas_, tabela) == tabelasPerdidas_.end()) {
                novas.push_back(tabela);
            }
            perdidas.push_back(tabela);
        }
    }
    tabelasPerdidas_ = std::move(perdidas);
    return novas;
}

std::vector<std::string> Laboratorio::tabelas() {
    std::vector<std::string> nomes;
    for (auto& relacao : relacoes()) {
        nomes.push_back(std::move(relacao.nome));
    }
    return nomes;
}

std::pair<Resultado, Resultado> Laboratorio::esquemaDaRelacao(std::string_view nome) {
    const std::string_view params[] = {esquema_, nome, papelExecutor_};
    auto& conexao = conexaoDeInspecao();
    auto colunas = consultarParametros(conexao, R"SQL(
SELECT a.attname::text, pg_catalog.format_type(a.atttypid, a.atttypmod),
       CASE WHEN a.attnotnull THEN 'NOT NULL' ELSE 'NULL' END,
       CASE WHEN a.attgenerated = '' AND a.attidentity = '' THEN pg_catalog.pg_get_expr(d.adbin, d.adrelid) END,
       CASE WHEN a.attgenerated <> '' THEN pg_catalog.pg_get_expr(d.adbin, d.adrelid)
            WHEN a.attidentity = 'a' THEN 'IDENTITY ALWAYS'
            WHEN a.attidentity = 'd' THEN 'IDENTITY BY DEFAULT' END
FROM pg_catalog.pg_class c
JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace
JOIN pg_catalog.pg_attribute a ON a.attrelid = c.oid AND a.attnum > 0 AND NOT a.attisdropped
LEFT JOIN pg_catalog.pg_attrdef d ON d.adrelid = a.attrelid AND d.adnum = a.attnum
WHERE n.nspname = $1 AND c.relname = $2 AND c.relkind IN ('r','v','m','p')
  AND pg_catalog.has_table_privilege($3::name, c.oid, 'SELECT')
ORDER BY a.attnum;
)SQL", params);
    auto chaves = consultarParametros(conexao, R"SQL(
SELECT k.conname::text, pg_catalog.pg_get_constraintdef(k.oid)
FROM pg_catalog.pg_constraint k
JOIN pg_catalog.pg_class c ON c.oid = k.conrelid
JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace
LEFT JOIN pg_catalog.pg_class alvo ON alvo.oid = k.confrelid
WHERE n.nspname = $1 AND c.relname = $2 AND c.relkind IN ('r','v','m','p')
  AND pg_catalog.has_table_privilege($3::name, c.oid, 'SELECT')
  AND (k.contype IN ('p','u') OR (k.contype = 'f' AND alvo.relnamespace = n.oid
       AND pg_catalog.has_table_privilege($3::name, alvo.oid, 'SELECT')))
ORDER BY k.contype, k.conname;
)SQL", params);
    if (colunas.erro.empty()) {
        colunas.colunas = {mensagem("Coluna", "Column"), mensagem("Tipo", "Type"),
                           mensagem("Nulabilidade", "Nullability"), mensagem("Padrão", "Default"),
                           mensagem("Gerada", "Generated")};
    }
    if (chaves.erro.empty()) {
        chaves.colunas = {mensagem("Chave", "Key"), mensagem("Definição", "Definition")};
    }
    return {std::move(colunas), std::move(chaves)};
}

Resultado Laboratorio::amostra(const std::string& tabela) {
    if (!conectado()) {
        return converter(nullptr, execConn_.get());
    }
    JanelaSeguranca janela(*this);
    const auto esquemaId = identificadorSql(execConn_, esquema_);
    const auto tabelaId = identificadorSql(execConn_, tabela);
    auto r = consultar(execConn_, "SELECT * FROM " + esquemaId + "." + tabelaId + " LIMIT 8;");
    if (r.erro.empty()) {
        r.comando = tabela + mensagem(" (até oito linhas)", " (up to eight rows)");
    }
    return r;
}

std::optional<std::pair<Resultado, Tentativa>> Laboratorio::plano() {
    if (!planoOriginal_) {
        return std::nullopt;
    }
    return std::pair{*planoOriginal_, executar(sqlPlano_)};
}

bool Laboratorio::conectado() const {
    return prepConn_ && PQstatus(prepConn_.get()) == CONNECTION_OK
        && execConn_ && PQstatus(execConn_.get()) == CONNECTION_OK;
}

bool Laboratorio::stringsConformes() const {
    if (!execConn_) {
        return true;
    }
    const char* valor = PQparameterStatus(execConn_.get(), "standard_conforming_strings");
    return !(valor && std::string_view(valor) == "off");
}

PGTransactionStatusType Laboratorio::estadoDaTransacao() const {
    return execConn_ ? PQtransactionStatus(execConn_.get()) : PQTRANS_UNKNOWN;
}

std::string Laboratorio::statusTransacao() const {
    switch (estadoDaTransacao()) {
        case PQTRANS_INTRANS: return mensagem("[transação aberta] ", "[open transaction] ");
        case PQTRANS_INERROR: return mensagem("[transação abortada] ", "[aborted transaction] ");
        case PQTRANS_UNKNOWN: return mensagem("[conexão indisponível] ", "[connection unavailable] ");
        default: return {};
    }
}
