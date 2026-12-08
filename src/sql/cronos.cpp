#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"

#include <array>
#include <stdexcept>

namespace {
std::string carga(pg::Conexao& sessao) {
    const auto leitura = pg::exigir(sessao, "SELECT charge FROM reserves WHERE station = 1;");
    return leitura.linhas.at(0).at(0).value();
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
        case ExperimentoCronos::total:
            throw std::out_of_range("Experimento Cronos");
    }
    saida.total = static_cast<int>(saida.linhas.size());
    return saida;
}
