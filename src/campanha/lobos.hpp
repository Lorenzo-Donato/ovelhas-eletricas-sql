#pragma once

// O Lobo Elétrico: depois da sexta sala, a cada duas salas da Vigília um lobo se disfarça
// no rebanho. O jogador o encontra com consultas e o isola com uma alteração. Cada lobo é
// um encontro curto, montado com as mesmas peças dos chefes.

#include "campanha/chefes.hpp"

#include <cstdint>

inline constexpr int totalLobos = 6;
inline constexpr std::array etapasPorLobo{2, 3, 2, 2, 2, 2};
static_assert(etapasPorLobo.size() == totalLobos);

// Quantas salas da Vigília liberam o lobo: 8, 10, ..., 18.
constexpr int salasParaLobo(int lobo) { return 8 + 2 * lobo; }

const Chefe& loboDoRebanho(int lobo);
Missao prepararEtapaLobo(int lobo, int etapa);
std::string dadosProceduraisLobo(int lobo, int etapa, std::uint32_t semente);
// O id disfarçado no conjunto principal, para o quadro do rebanho.
int idDoLobo(int lobo);
