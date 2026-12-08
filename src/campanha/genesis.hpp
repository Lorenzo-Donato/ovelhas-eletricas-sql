#pragma once

#include "campanha/modelo.hpp"

#include <array>

inline constexpr int etapasDoJardim = 2;
// Os saves gravam o último objetivo vencido. Acrescente IDs ao fim da sequência.
inline constexpr int etapasFundamentaisGenesis = 7;
inline constexpr std::array<std::string_view, 13> marcosDeGenesis{
    "inicio", "jardim-livro", "jardim-ovelhas", "cidade-fecho", "cidade-crachas",
    "pantano-canais", "catedral-escalas", "deus-relatorio", "arquivo-bcnf", "arquivo-5fn",
    "arquivo-algebra", "arquivo-decomposicao", "arquivo-desnormalizacao",
};
inline constexpr int etapasDeGenesis = static_cast<int>(marcosDeGenesis.size()) - 1;

Missao prepararEtapaGenesis(int etapa);
