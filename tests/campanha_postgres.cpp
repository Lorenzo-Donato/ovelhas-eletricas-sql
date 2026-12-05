#include "motor/bancada.hpp"

#include <cstdlib>
#include <iostream>

int main() {
    const auto* conexao = std::getenv("OVE_TEST_DB");
    if (!conexao || !*conexao) {
        std::cout << "OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.\n";
        return 77;
    }

    Jornada jornada;
    int falhas = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            const LicaoId id{sala, static_cast<Grau>(grau)};
            try {
                BancadaSql bancada(conexao, jornada, id);
                const auto envio = bancada.enviar(std::string(bancada.missao().exemplo));
                const auto resultado = bancada.missao().consulta ? envio : bancada.checar();
                if (resultado.venceu) {
                    continue;
                }
                ++falhas;
                std::cerr << static_cast<char>('A' + sala) << '/' << grau + 1 << ": " << bancada.missao().titulo << '\n';
                for (const auto& falta : resultado.pendencias) {
                    std::cerr << "  " << falta << '\n';
                }
                for (const auto& item : envio.resultados) {
                    if (!item.erro.empty()) {
                        std::cerr << "  " << item.erro << '\n';
                    }
                }
            } catch (const std::exception& erro) {
                ++falhas;
                std::cerr << static_cast<char>('A' + sala) << '/' << grau + 1 << ": " << erro.what() << '\n';
            }
        }
    }
    std::cout << totalSalas * totalGraus - falhas << '/' << totalSalas * totalGraus << " desafios validados.\n";
    return falhas == 0 ? 0 : 1;
}
