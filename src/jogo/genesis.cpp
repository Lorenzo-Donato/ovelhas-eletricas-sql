#include "campanha/genesis.hpp"
#include "jogo/encontro.hpp"

#include <algorithm>
#include <array>

namespace {
struct Capitulo {
    int fim;
    std::string_view tituloPt;
    std::string_view tituloEn;
    std::string_view conclusaoPt;
    std::string_view conclusaoEn;
};

constexpr std::array capitulos{
    Capitulo{etapasDoJardim, "Gênesis · Jardim", "Genesis · Garden", "Jardim restaurado", "Garden restored"},
    Capitulo{4, "Gênesis · Cidade", "Genesis · City", "Cidade registrada", "City registered"},
    Capitulo{5, "Gênesis · Pântano", "Genesis · Swamp", "Rádios do Pântano ligados", "Swamp radios restored"},
    Capitulo{6, "Gênesis · Catedral", "Genesis · Cathedral", "Catedral restaurada", "Cathedral restored"},
    Capitulo{etapasFundamentaisGenesis, "Gênesis · Deus da Redundância", "Genesis · God of Redundancy",
        "Gênesis concluído · Cronos disponível", "Genesis complete · Cronos available"},
    Capitulo{9, "Gênesis · Arquivo de Íris", "Genesis · Iris's archive",
        "Arquivo de Íris restaurado", "Iris's archive restored"},
    Capitulo{etapasDeGenesis, "Gênesis · Oficina de Modelos", "Genesis · Model Workshop",
        "Oficina de Modelos concluída", "Model Workshop complete"},
};
}

std::optional<Cena> abrirGenesis(Partida& p) {
    auto& etapas = p.jornada.etapasDeGenesisVencidas;
    if (!p.jornada.concluiuVigilia()) {
        p.terminal.paragrafo(texto("Conclua a Vigília e vença o chefe do Farol para abrir Gênesis.",
                                  "Complete the Vigil and defeat the Lighthouse boss to unlock Genesis."));
        return std::nullopt;
    }
    const auto capitulo = std::ranges::find_if(capitulos, [&](const auto& cap) { return etapas < cap.fim; });
    if (capitulo == capitulos.end()) {
        p.terminal.paragrafo(texto("Gênesis já foi concluído nesta jornada.", "Genesis has been completed in this journey."));
        return std::nullopt;
    }
    p.terminal.titulo(texto(capitulo->tituloPt, capitulo->tituloEn));
    int dentro = 0;
    const Encontro encontro{
        etapas, capitulo->fim, dentro, prepararEtapaGenesis, [](int) { return std::string{}; },
    };
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    p.terminal.pulso(texto(capitulo->conclusaoPt, capitulo->conclusaoEn));
    return Cena::mapa;
}
