#include "i18n/idioma.hpp"
#include "motor/bancada.hpp"

#include <cstdlib>
#include <iostream>

namespace {
bool conferirSolucao(const char* conexao, Jornada& jornada, LicaoId id) {
    try {
        BancadaSql bancada(conexao, jornada, id);
        const auto envio = bancada.enviar(std::string(bancada.missao().exemplo));
        const auto resultado = bancada.missao().consulta ? envio : bancada.checar();
        if (resultado.venceu) {
            return true;
        }
        std::cerr << rotuloDaSala(id.sala) << " · " << bancada.missao().titulo << '\n';
        for (const auto& falta : resultado.pendencias) {
            std::cerr << "  " << falta << '\n';
        }
        for (const auto& item : envio.resultados) {
            if (!item.erro.empty()) {
                std::cerr << "  " << item.erro << '\n';
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << rotuloDaSala(id.sala) << ": " << erro.what() << '\n';
    }
    return false;
}

int conferirCampanha(const char* conexao, Idioma idioma) {
    mudarIdioma(idioma);
    Jornada jornada;
    int falhas = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            falhas += !conferirSolucao(conexao, jornada, {sala, static_cast<Grau>(grau)});
        }
    }
    for (int sala = totalSalas; sala < totalSalas + totalQueries; ++sala) {
        falhas += !conferirSolucao(conexao, jornada, {sala, Grau::vigilia});
    }
    std::cout << (idioma == Idioma::portugues ? "PT" : "EN") << ": "
              << totalDesafios - falhas << '/' << totalDesafios << " valid SQL solutions.\n";
    return falhas;
}

bool conferirCasosLimite(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    struct Caso {
        int query;
        std::size_t coluna;
        std::vector<Celula> esperado;
    };
    const Caso casos[] = {
        {2, 2, {"12", "1", "2", "4", "20"}},           // Cursor exclusivo, inclusive no mesmo instante.
        {5, 0, {"4", "5"}},                            // Exclui vínculos pendentes, recusados e equipe.
        {6, 0, {"13", "14", "20"}},                    // Empate na revisão, data limite e cartão novo.
        {7, 3, {"0", "2", "0", "2"}},                  // Cota por coleção e saldo nunca negativo.
        {8, 1, {"4", "3", "2", "0"}},                  // As interações não multiplicam os cartões.
    };
    for (const auto& caso : casos) {
        const auto& missao = licao({totalSalas + caso.query - 1, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        const auto tentativa = lab.executar(missao.exemplo);
        if (!tentativa.venceu || tentativa.resultados.empty()) {
            return false;
        }
        std::vector<Celula> valores;
        for (const auto& linha : tentativa.resultados.front().linhas) {
            valores.push_back(linha.at(caso.coluna));
        }
        if (valores != caso.esperado) {
            std::cerr << "Resultado inesperado no caso limite Q" << caso.query << '\n';
            return false;
        }
    }
    return true;
}

}

int main() {
    const auto* conexao = std::getenv("OVE_TEST_DB");
    if (!conexao || !*conexao) {
        std::cout << "OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.\n";
        return 77;
    }
    const int falhasPt = conferirCampanha(conexao, Idioma::portugues);
    const int falhasEn = conferirCampanha(conexao, Idioma::ingles);
    return falhasPt + falhasEn == 0 && conferirCasosLimite(conexao) ? 0 : 1;
}
