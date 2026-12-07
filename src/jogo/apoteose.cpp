#include "campanha/apoteose.hpp"
#include "jogo/encontro.hpp"
#include "motor/horizonte.hpp"

std::optional<Cena> abrirApoteose(Partida& p) {
    if (p.jornada.etapasDeHorizonteVencidas != etapasDeHorizonte) {
        p.terminal.paragrafo(texto("Conclua Horizonte para abrir Apoteose.", "Complete Horizon to unlock Apotheosis."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDaApoteoseVencidas;
    if (etapas == etapasDaApoteose) {
        p.terminal.paragrafo(texto("A Cidade dos Sonhos já foi restaurada.", "The City of Dreams has been restored."));
        return std::nullopt;
    }
    p.terminal.titulo(texto("Apoteose", "Apotheosis"));
    int dentro = 0;
    const Encontro encontro{etapas, etapasDaApoteose, dentro, prepararEtapaApoteose, [](int) { return std::string{}; }};
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    p.terminal.pulso(texto("Cidade dos Sonhos restaurada", "City of Dreams restored"));
    return Cena::mapa;
}
