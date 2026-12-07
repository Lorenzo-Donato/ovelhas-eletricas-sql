#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"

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
    }
    saida.total = static_cast<int>(saida.linhas.size());
    return saida;
}
