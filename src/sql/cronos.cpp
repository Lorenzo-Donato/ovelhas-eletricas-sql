#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"
#include "sql/limites.hpp"

#include <array>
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

BancadaCronos::BancadaCronos(std::string_view conexao)
    : missao_(missaoBase()),
      laboratorio_(conexao, missao_),
      sessaoA_(laboratorio_.abrirSessaoDaBancada()),
      sessaoB_(laboratorio_.abrirSessaoDaBancada()) {}

pg::Conexao& BancadaCronos::conexaoDa(SessaoCronos sessao) {
    return sessao == SessaoCronos::a ? sessaoA_ : sessaoB_;
}

const pg::Conexao& BancadaCronos::conexaoDa(SessaoCronos sessao) const {
    return sessao == SessaoCronos::a ? sessaoA_ : sessaoB_;
}

bool BancadaCronos::conectada(SessaoCronos sessao) const {
    const auto& conn = conexaoDa(sessao);
    return conn && PQstatus(conn.get()) == CONNECTION_OK;
}

void BancadaCronos::garantirConexao(SessaoCronos sessao) {
    auto& conn = conexaoDa(sessao);
    if (!conn || PQstatus(conn.get()) != CONNECTION_OK) {
        conn = laboratorio_.abrirSessaoDaBancada();
    }
}

std::string BancadaCronos::estado(SessaoCronos sessao) const {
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

Resultado BancadaCronos::executar(SessaoCronos sessao, std::string_view sql) {
    if (sql.size() > limiteSql) {
        Resultado r;
        r.erro = mensagem("A instrução excede o limite de 64 KiB.", "Statement exceeds the 64 KiB limit.");
        return r;
    }
    garantirConexao(sessao);
    return pg::fixo(conexaoDa(sessao), sql);
}

void BancadaCronos::reiniciar() {
    for (const auto s : {SessaoCronos::a, SessaoCronos::b}) {
        garantirConexao(s);
        const auto status = PQtransactionStatus(conexaoDa(s).get());
        if (status == PQTRANS_INTRANS || status == PQTRANS_INERROR) {
            pg::exigir(conexaoDa(s), "ROLLBACK;");
        }
    }
    pg::exigir(sessaoA_, "DELETE FROM reserves; INSERT INTO reserves VALUES (1,20),(2,40);");
}
