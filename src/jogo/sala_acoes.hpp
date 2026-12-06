#pragma once

#include "jogo/partida.hpp"
#include "motor/bancada.hpp"

enum class FluxoSala { seguir, mapa, menu, sair, venceu };

void apresentarSala(const Partida& partida, const BancadaSql& bancada, std::string_view titulo = {});
FluxoSala acaoSala(Partida& partida, BancadaSql& bancada, std::string entrada, std::string_view titulo = {});
