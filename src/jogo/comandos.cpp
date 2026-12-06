#include "jogo/comandos.hpp"

#include <array>

bool atende(std::string_view nomes, std::string_view digitado) {
    while (true) {
        const auto corte = nomes.find('|');
        if (nomes.substr(0, corte) == digitado) {
            return true;
        }
        if (corte == nomes.npos) {
            return false;
        }
        nomes.remove_prefix(corte + 1);
    }
}

namespace {
constexpr std::array<ComandoDeCena, 5> comuns{{
    {"estatisticas|estatísticas|stats", [](Partida& p) -> std::optional<Cena> {
        estatisticas(p);
        return std::nullopt;
    }},
    {"revisao|revisão|review", [](Partida& p) -> std::optional<Cena> {
        return abrirRevisao(p) ? std::optional{Cena::sala} : std::nullopt;
    }},
    {"guia|guide", [](Partida& p) -> std::optional<Cena> {
        guiaSql(p);
        return std::nullopt;
    }},
    {"modo vi|mode vi", [](Partida& p) -> std::optional<Cena> {
        p.terminal.modoVi(true);
        return std::nullopt;
    }},
    {"modo emacs|mode emacs", [](Partida& p) -> std::optional<Cena> {
        p.terminal.modoVi(false);
        return std::nullopt;
    }},
}};
}

std::span<const ComandoDeCena> comandosComuns() {
    return comuns;
}

const ComandoDeCena* comandoDeCena(std::span<const ComandoDeCena> tabela, std::string_view digitado) {
    if (const auto* comando = procurar(tabela, digitado)) {
        return comando;
    }
    return procurar(comandosComuns(), digitado);
}
