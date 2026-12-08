#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#else
#include <poll.h>
#endif

#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"
#include "sql/limites.hpp"

#include <array>
#include <cerrno>
#include <chrono>
#include <stdexcept>
#include <thread>

namespace {
std::string cargaDaEstacao(pg::Conexao& sessao, int estacao) {
    const auto leitura = pg::exigir(sessao, "SELECT charge FROM reserves WHERE station = " + std::to_string(estacao) + ";");
    return leitura.linhas.at(0).at(0).value();
}

std::string carga(pg::Conexao& sessao) {
    return cargaDaEstacao(sessao, 1);
}

void exigirObservacao(bool correta) {
    if (!correta) {
        throw std::runtime_error(mensagem("O PostgreSQL retornou um estado inesperado para esta demonstração.",
                                         "PostgreSQL returned an unexpected state for this demonstration."));
    }
}

void compararIsolamento(pg::Conexao& a, pg::Conexao& b, Resultado& saida) {
    struct Nivel {
        std::string_view nome;
        std::string_view segundaLeitura;
    };
    constexpr std::array niveis{
        Nivel{"READ UNCOMMITTED", "35"}, Nivel{"READ COMMITTED", "35"},
        Nivel{"REPEATABLE READ", "20"}, Nivel{"SERIALIZABLE", "20"},
    };
    saida.colunas = {mensagem("Isolamento de A", "Isolation of A"),
                    mensagem("Antes do COMMIT de B", "Before B commits"),
                    mensagem("Depois do COMMIT de B", "After B commits")};
    for (const auto& nivel : niveis) {
        pg::exigir(b, "UPDATE reserves SET charge = 20 WHERE station = 1;");
        pg::exigir(a, "BEGIN ISOLATION LEVEL " + std::string(nivel.nome) + ";");
        pg::exigir(b, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;");
        const auto antes = carga(a);
        pg::exigir(b, "COMMIT;");
        const auto depois = carga(a);
        pg::exigir(a, "COMMIT;");
        exigirObservacao(antes == "20" && depois == nivel.segundaLeitura);
        saida.linhas.push_back({std::string(nivel.nome), antes, depois});
    }
}

void repetirAposSerializacao(pg::Conexao& a, pg::Conexao& b, Resultado& saida) {
    constexpr auto iniciar = "BEGIN ISOLATION LEVEL SERIALIZABLE;";
    constexpr auto contar = "SELECT COUNT(*) FROM reserves WHERE charge > 0;";
    constexpr auto desligarB = "UPDATE reserves SET charge = 0 WHERE station = 2;";
    const auto ativas = [&](pg::Conexao& sessao) {
        return pg::exigir(sessao, contar).linhas.at(0).at(0).value();
    };
    pg::exigir(a, iniciar);
    pg::exigir(b, iniciar);
    const auto antesA = ativas(a);
    const auto antesB = ativas(b);
    pg::exigir(a, "UPDATE reserves SET charge = 0 WHERE station = 1; COMMIT;");
    auto tentativa = pg::consultar(b, desligarB);
    if (tentativa.erro.empty()) {
        tentativa = pg::consultar(b, "COMMIT;");
    }
    exigirObservacao(antesA == "2" && antesB == "2" && tentativa.codigo == "40001");
    if (PQtransactionStatus(b.get()) == PQTRANS_INERROR) {
        pg::exigir(b, "ROLLBACK;");
    }
    // A repetição abre outro snapshot e refaz a decisão inteira.
    pg::exigir(b, iniciar);
    const auto novaLeitura = ativas(b);
    if (novaLeitura == "2") {
        pg::exigir(b, desligarB);
    }
    pg::exigir(b, "COMMIT;");
    const auto final = ativas(a);
    exigirObservacao(novaLeitura == "1" && final == "1");
    saida.linhas = {{"A", "SELECT COUNT", antesA}, {"B", "SELECT COUNT", antesB},
                   {"A", "UPDATE + COMMIT", "OK"}, {"B", "UPDATE + COMMIT", tentativa.codigo},
                   {"B", "BEGIN + SELECT COUNT", novaLeitura}, {"B", "COMMIT", "OK"},
                   {"A", "SELECT COUNT", final}};
}

void recuperarParcial(pg::Conexao& a, pg::Conexao& b, Resultado& saida) {
    pg::exigir(a, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1; SAVEPOINT antes_da_falha;");
    const auto duplicado = pg::consultar(a, "INSERT INTO reserves VALUES (1, 99);");
    const auto abortado = pg::consultar(a, "SELECT charge FROM reserves WHERE station = 1;");
    exigirObservacao(duplicado.codigo == "23505" && abortado.codigo == "25P02"
                     && PQtransactionStatus(a.get()) == PQTRANS_INERROR);
    pg::exigir(a, "ROLLBACK TO SAVEPOINT antes_da_falha; COMMIT;");
    const auto apos = cargaDaEstacao(b, 1);
    exigirObservacao(apos == "35");
    saida.linhas = {
        {"A", "UPDATE + SAVEPOINT", "35"},
        {"A", "INSERT (1, 99)", duplicado.codigo},
        {"A", "SELECT", abortado.codigo},
        {"A", "ROLLBACK TO + COMMIT", "OK"},
        {"B", "SELECT", apos},
    };
}

void recuperarAposQueda(std::string_view conexao, pg::Conexao& a, pg::Conexao& b, Resultado& saida) {
    pg::exigir(a, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1; COMMIT;");
    pg::exigir(a, "BEGIN; UPDATE reserves SET charge = 90 WHERE station = 2;");
    const int pidA = PQbackendPID(a.get());
    exigirObservacao(pidA > 0);
    const auto pidTexto = std::to_string(pidA);
    const std::string_view params[] = {pidTexto};
    auto controle = pg::conectar(conexao);
    const auto encerrado = pg::consultarParametros(controle,
        "SELECT pg_catalog.pg_terminate_backend($1::integer);", params);
    exigirObservacao(encerrado.erro.empty() && encerrado.linhas == std::vector<Linha>{{"t"}});
    using namespace std::chrono_literals;
    const auto limite = std::chrono::steady_clock::now() + 1s;
    while (std::chrono::steady_clock::now() < limite) {
        const auto ativo = pg::consultarParametros(controle,
            "SELECT EXISTS (SELECT FROM pg_catalog.pg_stat_activity"
            "               WHERE pid = $1::integer AND datname = pg_catalog.current_database());",
            params);
        if (!ativo.linhas.empty() && ativo.linhas.front().front() == Celula{"f"}) {
            break;
        }
        std::this_thread::sleep_for(15ms);
    }
    a.reset();
    const auto estacao1 = cargaDaEstacao(b, 1);
    const auto estacao2 = cargaDaEstacao(b, 2);
    exigirObservacao(estacao1 == "35" && estacao2 == "40");
    saida.linhas = {
        {"A", "UPDATE 1 + COMMIT", "35"},
        {"A", "BEGIN + UPDATE 2", "90"},
        {mensagem("controle", "control"), "terminate_backend(A)", "t"},
        {"B", "SELECT station = 1", estacao1},
        {"B", "SELECT station = 2", estacao2},
    };
}
}

Resultado executarExperimentoCronos(std::string_view conexao, ExperimentoCronos experimento) {
    Missao missao;
    missao.perfil = PerfilLaboratorio::transacoes;
    missao.seed = "CREATE TABLE reserves(station integer PRIMARY KEY, charge integer NOT NULL);"
                  "INSERT INTO reserves VALUES (1,20),(2,40);";
    Laboratorio laboratorio(conexao, missao);
    auto a = laboratorio.abrirSessaoDaBancada();
    auto b = laboratorio.abrirSessaoDaBancada();
    Resultado saida;
    saida.colunas = {mensagem("Sessão", "Session"), mensagem("Operação", "Operation"), mensagem("Resultado", "Result")};
    switch (experimento) {
        case ExperimentoCronos::rollback: {
            pg::exigir(a, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;");
            const auto emA = carga(a);
            const auto emB = carga(b);
            pg::exigir(a, "ROLLBACK;");
            const auto apos = carga(b);
            exigirObservacao(emA == "35" && emB == "20" && apos == "20");
            saida.linhas = {{"A", "SELECT", emA}, {"B", "SELECT", emB},
                            {"A", "ROLLBACK", "OK"}, {"B", "SELECT", apos}};
            break;
        }
        case ExperimentoCronos::visibilidade: {
            pg::exigir(a, "BEGIN ISOLATION LEVEL REPEATABLE READ;");
            const auto antes = carga(a);
            pg::exigir(b, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1; COMMIT;");
            const auto durante = carga(a);
            pg::exigir(a, "COMMIT;");
            const auto apos = carga(a);
            exigirObservacao(antes == "20" && durante == "20" && apos == "35");
            saida.linhas = {{"A", "SELECT", antes}, {"B", "UPDATE + COMMIT", "35"}, {"A", "SELECT", durante},
                            {"A", "COMMIT", "OK"}, {"A", "SELECT", apos}};
            break;
        }
        case ExperimentoCronos::bloqueio: {
            pg::exigir(a, "BEGIN; UPDATE reserves SET charge = 35 WHERE station = 1;");
            pg::exigir(b, "SET lock_timeout = '150ms';");
            const auto bloqueada = pg::consultar(b, "UPDATE reserves SET charge = 50 WHERE station = 1;");
            pg::exigir(a, "ROLLBACK;");
            pg::exigir(b, "UPDATE reserves SET charge = 50 WHERE station = 1;");
            const auto final = carga(b);
            exigirObservacao(bloqueada.codigo == "55P03" && final == "50");
            saida.linhas = {{"A", "BEGIN + UPDATE", "35"}, {"B", "UPDATE", bloqueada.codigo},
                            {"A", "ROLLBACK", "OK"}, {"B", "UPDATE + SELECT", final}};
            break;
        }
        case ExperimentoCronos::impasse: {
            pg::exigir(a, "BEGIN; SET LOCAL lock_timeout = '3s'; UPDATE reserves SET charge = 35 WHERE station = 1;");
            pg::exigir(b, "BEGIN; SET LOCAL lock_timeout = '3s'; UPDATE reserves SET charge = 50 WHERE station = 2;");
            pg::LeitorResultados espera(a, "UPDATE reserves SET charge = 45 WHERE station = 2;", pg::ProtocoloSql::consulta);
            const auto cruzadoB = pg::consultar(b, "UPDATE reserves SET charge = 25 WHERE station = 1;");
            const auto cruzadoA = espera.proximo().value();
            while (espera.proximo()) {
            }
            const bool perdeuA = cruzadoA.codigo == "40P01" && cruzadoB.erro.empty();
            const bool perdeuB = cruzadoB.codigo == "40P01" && cruzadoA.erro.empty();
            exigirObservacao(perdeuA || perdeuB);
            pg::exigir(a, "ROLLBACK;");
            pg::exigir(b, "ROLLBACK;");
            saida.linhas = {{"A", "UPDATE station = 1", "OK"}, {"B", "UPDATE station = 2", "OK"},
                            {"A", "UPDATE station = 2", perdeuA ? "40P01" : "OK"},
                            {"B", "UPDATE station = 1", perdeuB ? "40P01" : "OK"}};
            break;
        }
        case ExperimentoCronos::isolamento:
            compararIsolamento(a, b, saida);
            break;
        case ExperimentoCronos::serializacao:
            repetirAposSerializacao(a, b, saida);
            break;
        case ExperimentoCronos::recuperacao_parcial:
            recuperarParcial(a, b, saida);
            break;
        case ExperimentoCronos::recuperacao_sessao:
            recuperarAposQueda(conexao, a, b, saida);
            break;
        case ExperimentoCronos::total:
            throw std::out_of_range("Experimento Cronos");
    }
    saida.total = static_cast<int>(saida.linhas.size());
    return saida;
}

Missao BancadaCronos::missaoBase() {
    Missao missao;
    missao.perfil = PerfilLaboratorio::transacoes;
    missao.seed = "CREATE TABLE reserves(station integer PRIMARY KEY, charge integer NOT NULL);"
                  "INSERT INTO reserves VALUES (1,20),(2,40);";
    return missao;
}

namespace {
int aguardarSocket(int fd, short eventos, int ms) {
    if (fd < 0) return -1;
#ifdef _WIN32
    WSAPOLLFD desc{static_cast<SOCKET>(fd), eventos, 0};
    const auto r = WSAPoll(&desc, 1, ms);
    if (r == SOCKET_ERROR && WSAGetLastError() == WSAEINTR) return 0;
#else
    pollfd desc{fd, eventos, 0};
    const auto r = poll(&desc, 1, ms);
    if (r < 0 && errno == EINTR) return 0;
#endif
    return r > 0 ? desc.revents : r;
}
}

BancadaCronos::BancadaCronos(std::string_view conexao)
    : dsn_(conexao),
      missao_(missaoBase()) {
    reiniciar();
}

BancadaCronos::~BancadaCronos() {
    for (const auto s : {SessaoCronos::a, SessaoCronos::b}) {
        if (emExecucao(s)) {
            (void)cancelar(s);
        }
    }
    sessoes_[0].reset();
    sessoes_[1].reset();
}

void BancadaCronos::abrirSessoes() {
    sessoes_[0] = laboratorio_->abrirSessaoDaBancada();
    sessoes_[1] = laboratorio_->abrirSessaoDaBancada();
    ocupadas_ = {false, false};
    sqlPendente_ = {};
}

pg::Conexao& BancadaCronos::conexaoDa(SessaoCronos sessao) {
    return sessoes_[indice(sessao)];
}

const pg::Conexao& BancadaCronos::conexaoDa(SessaoCronos sessao) const {
    return sessoes_[indice(sessao)];
}

bool BancadaCronos::conectada(SessaoCronos sessao) const {
    const auto& conn = conexaoDa(sessao);
    return conn && PQstatus(conn.get()) == CONNECTION_OK;
}

bool BancadaCronos::emExecucao(SessaoCronos sessao) const {
    return ocupadas_[indice(sessao)];
}

void BancadaCronos::garantirConexao(SessaoCronos sessao) {
    auto& conn = conexaoDa(sessao);
    if (!conn || PQstatus(conn.get()) != CONNECTION_OK) {
        conn = laboratorio_->abrirSessaoDaBancada();
        ocupadas_[indice(sessao)] = false;
        sqlPendente_[indice(sessao)].clear();
    }
}

std::string BancadaCronos::estado(SessaoCronos sessao) const {
    if (emExecucao(sessao)) {
        return mensagem("espera", "wait");
    }
    const auto& conn = conexaoDa(sessao);
    if (!conn || PQstatus(conn.get()) != CONNECTION_OK) {
        return "off";
    }
    switch (PQtransactionStatus(conn.get())) {
        case PQTRANS_IDLE:
            return "idle";
        case PQTRANS_INTRANS:
            return "tx";
        case PQTRANS_INERROR:
            return mensagem("erro!", "aborted!");
        default:
            return "?";
    }
}

Resultado BancadaCronos::coletarResultadosProntos(SessaoCronos sessao) {
    auto& conn = conexaoDa(sessao);
    const std::size_t idx = indice(sessao);
    Resultado ultimo;
    while (true) {
        pg::Resposta res(PQgetResult(conn.get()), PQclear);
        if (!res) {
            break;
        }
        auto conv = pg::converter(res.get(), conn.get());
        if (!conv.erro.empty()) {
            conv.sqlOriginal = sqlPendente_[idx];
        }
        if (ultimo.erro.empty()) {
            ultimo = std::move(conv);
        }
    }
    ocupadas_[idx] = false;
    sqlPendente_[idx].clear();
    if (PQstatus(conn.get()) != CONNECTION_OK) {
        conn.reset();
        if (ultimo.erro.empty()) {
            ultimo.erro = mensagem("A conexão desta sessão caiu e será recriada na próxima instrução.",
                                   "This session connection dropped and will be recreated on the next statement.");
        }
        return ultimo;
    }
    laboratorio_->conferirLimites(conn);
    return ultimo;
}

std::optional<Resultado> BancadaCronos::tentarColetar(SessaoCronos sessao, int esperaMs) {
    const std::size_t idx = indice(sessao);
    if (!ocupadas_[idx]) {
        return std::nullopt;
    }
    auto& conn = conexaoDa(sessao);
    if (!conn || PQstatus(conn.get()) != CONNECTION_OK) {
        ocupadas_[idx] = false;
        conn.reset();
        Resultado r;
        r.erro = mensagem("A conexão desta sessão foi perdida.", "This session connection was lost.");
        return r;
    }

    const auto prazo = std::chrono::steady_clock::now() + std::chrono::milliseconds(std::max(0, esperaMs));
    while (true) {
        if (!PQconsumeInput(conn.get())) {
            ocupadas_[idx] = false;
            Resultado r;
            r.erro = PQerrorMessage(conn.get());
            conn.reset();
            return r;
        }
        if (!PQisBusy(conn.get())) {
            return coletarResultadosProntos(sessao);
        }
        const auto agora = std::chrono::steady_clock::now();
        if (agora >= prazo) {
            return std::nullopt;
        }
        const int restante = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(prazo - agora).count());
        const int ev = aguardarSocket(PQsocket(conn.get()), POLLIN, std::clamp(restante, 1, 40));
        if (ev < 0 || (ev & POLLNVAL)) {
            ocupadas_[idx] = false;
            conn.reset();
            Resultado r;
            r.erro = mensagem("Falha no socket da sessão.", "Session socket failure.");
            return r;
        }
    }
}

std::optional<Resultado> BancadaCronos::executarOuAguardar(SessaoCronos sessao, std::string_view sql, int esperaMs) {
    if (sql.size() > limiteSql) {
        Resultado r;
        r.erro = mensagem("A instrução excede o limite de 64 KiB.", "Statement exceeds the 64 KiB limit.");
        return r;
    }
    const std::size_t idx = indice(sessao);
    if (ocupadas_[idx]) {
        if (auto pronto = tentarColetar(sessao, 20)) {
            return pronto;
        }
        Resultado r;
        r.erro = mensagem("Esta sessão já está aguardando uma operação em andamento. Use /locks ou /cancelar.",
                          "This session already has a query in flight. Use /locks or /cancel.");
        return r;
    }
    garantirConexao(sessao);
    auto& conn = conexaoDa(sessao);
    // Na bancada assíncrona manual, desabilitamos o lock_timeout curto padrão para permitir observar bloqueios e deadlocks reais.
    if (PQtransactionStatus(conn.get()) == PQTRANS_IDLE) {
        pg::exigir(conn, "SET statement_timeout = '30s'; SET lock_timeout = '0';");
    }
    if (PQsetnonblocking(conn.get(), 1) != 0) {
        conn.reset();
        throw std::runtime_error(mensagem("Não foi possível configurar a sessão assíncrona.",
                                          "Could not configure asynchronous session."));
    }
    sqlPendente_[idx] = std::string(sql);
    if (!PQsendQuery(conn.get(), sqlPendente_[idx].c_str())) {
        Resultado r;
        r.erro = PQerrorMessage(conn.get());
        sqlPendente_[idx].clear();
        return r;
    }
    while (true) {
        const int flush = PQflush(conn.get());
        if (flush == 0) break;
        if (flush < 0) {
            Resultado r;
            r.erro = PQerrorMessage(conn.get());
            conn.reset();
            sqlPendente_[idx].clear();
            return r;
        }
        (void)aguardarSocket(PQsocket(conn.get()), POLLOUT | POLLIN, 30);
    }
    ocupadas_[idx] = true;
    return tentarColetar(sessao, esperaMs);
}

Resultado BancadaCronos::executar(SessaoCronos sessao, std::string_view sql) {
    if (sql.size() > limiteSql) {
        Resultado r;
        r.erro = mensagem("A instrução excede o limite de 64 KiB.", "Statement exceeds the 64 KiB limit.");
        return r;
    }
    garantirConexao(sessao);
    auto res = pg::fixo(conexaoDa(sessao), sql);
    laboratorio_->conferirLimites(conexaoDa(sessao));
    return res;
}

bool BancadaCronos::cancelar(SessaoCronos sessao) {
    const std::size_t idx = indice(sessao);
    auto& conn = conexaoDa(sessao);
    if (!conn) {
        ocupadas_[idx] = false;
        return false;
    }
    const int pid = PQbackendPID(conn.get());
    if (pid <= 0) {
        return false;
    }
    auto controle = pg::conectar(dsn_);
    const std::string pidStr = std::to_string(pid);
    const std::string_view params[] = {pidStr};
    const auto r = pg::consultarParametros(controle, "SELECT pg_catalog.pg_cancel_backend($1::integer);", params);
    const bool pediu = r.erro.empty() && !r.linhas.empty() && r.linhas.front().front() == Celula{"t"};
    if (ocupadas_[idx]) {
        (void)tentarColetar(sessao, 750);
    }
    return pediu;
}

Resultado BancadaCronos::inspecionarBloqueios() {
    auto controle = pg::conectar(dsn_);
    const int pidA = conectada(SessaoCronos::a) ? PQbackendPID(sessoes_[0].get()) : -1;
    const int pidB = conectada(SessaoCronos::b) ? PQbackendPID(sessoes_[1].get()) : -1;
    const std::string sA = std::to_string(pidA);
    const std::string sB = std::to_string(pidB);
    const std::string_view params[] = {sA, sB};
    return pg::consultarParametros(controle, R"SQL(
        SELECT CASE WHEN a.pid = $1::integer THEN 'A' ELSE 'B' END AS sessao,
               a.pid::text AS pid,
               COALESCE(a.state, '-') AS estado,
               COALESCE(a.wait_event_type || ':' || a.wait_event, '-') AS espera,
               COALESCE((
                   SELECT string_agg(CASE WHEN bp = $1::integer THEN 'A' WHEN bp = $2::integer THEN 'B' ELSE bp::text END, ',')
                   FROM unnest(pg_catalog.pg_blocking_pids(a.pid)) AS bp
               ), '-') AS bloqueada_por
        FROM pg_catalog.pg_stat_activity a
        WHERE a.pid IN ($1::integer, $2::integer)
        ORDER BY sessao;
    )SQL", params);
}

void BancadaCronos::reiniciar() {
    for (const auto s : {SessaoCronos::a, SessaoCronos::b}) {
        if (emExecucao(s)) {
            (void)cancelar(s);
        }
    }
    sessoes_[0].reset();
    sessoes_[1].reset();
    ocupadas_ = {false, false};
    sqlPendente_ = {};
    // Recria o esquema inteiro do zero (restaura dados, DDL/estruturas e configurações de sessão).
    laboratorio_.reset();
    laboratorio_ = std::make_unique<Laboratorio>(dsn_, missao_);
    abrirSessoes();
}
