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
    p.terminal.evento("retrato", "leviathan");
    p.terminal.titulo(texto("Leviatã", "Leviathan"));
    const int limite = etapas < etapasFundamentaisLeviata ? etapasFundamentaisLeviata : etapasDeLeviata;
    int dentro = 0;
    const Encontro encontro{etapas, limite, dentro, prepararEtapaLeviata, {}};
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    if (limite == etapasFundamentaisLeviata) {
        p.terminal.pulso(texto("Arquivo do Leviatã restaurado", "Leviathan's archive restored"));
        p.terminal.paragrafo(texto("Horizonte disponível. Volte a Leviatã para medir páginas e praticar recuperação.",
                                  "Horizon is available. Return to Leviathan to measure pages and practice recovery."));
    } else {
        p.terminal.pulso(texto("Arquivo recuperado pelo diário", "Archive recovered from the log"));
    }
    return Cena::mapa;
}
