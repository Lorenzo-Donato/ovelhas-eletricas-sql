#include "campanha/leviata.hpp"
#include "jogo/encontro.hpp"
#include "sql/cronos.hpp"

std::optional<Cena> abrirLeviata(Partida& p) {
    if (p.jornada.etapasDeCronosVencidas < etapasFundamentaisCronos) {
        p.terminal.paragrafo(texto("Conclua Cronos para abrir Leviatã.", "Complete Cronos to unlock Leviathan."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDeLeviataVencidas;
    if (etapas == etapasDeLeviata) {
        p.terminal.paragrafo(texto("O arquivo do Leviatã já foi restaurado.", "Leviathan's archive has been restored."));
        return std::nullopt;
    }
    p.terminal.titulo(texto("Leviatã", "Leviathan"));
    int dentro = 0;
    const Encontro encontro{etapas, etapasDeLeviata, dentro, prepararEtapaLeviata, {}};
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    p.terminal.pulso(texto("Arquivo do Leviatã restaurado", "Leviathan's archive restored"));
    return Cena::mapa;
}
