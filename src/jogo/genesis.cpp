#include "campanha/genesis.hpp"
#include "jogo/encontro.hpp"

std::optional<Cena> abrirGenesis(Partida& p) {
    auto& etapas = p.jornada.etapasDoJardim;
    if (!p.jornada.concluiuVigilia()) {
        p.terminal.paragrafo(texto("Conclua a Vigília e vença o chefe do Farol para abrir Gênesis.",
                                  "Complete the Vigil and defeat the Lighthouse boss to unlock Genesis."));
        return std::nullopt;
    }
    p.terminal.titulo(texto("Gênesis · Jardim", "Genesis · Garden"));
    if (etapas == etapasDoJardim) {
        p.terminal.paragrafo(texto("O Jardim já foi restaurado nesta jornada.", "The Garden has been restored in this journey."));
        return std::nullopt;
    }
    p.terminal.paragrafo(texto("Íris recuperou o livro de entrada do Jardim. Separe os registros de setores, baias e ovelhas para reabrir o primeiro viveiro. A jornada guarda cada objetivo concluído.",
                              "Iris recovered the Garden's intake ledger. Separate the sector, pen and sheep records to reopen the first nursery. The journey saves each cleared objective."));
    int dentro = 0;
    const Encontro encontro{etapas, etapasDoJardim, dentro, prepararEtapaJardim, {}};
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    p.terminal.pulso(texto("Jardim restaurado", "Garden restored"));
    return Cena::mapa;
}
