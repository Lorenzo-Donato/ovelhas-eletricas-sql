#pragma once

#include "jogo/sala_acoes.hpp"

void ajudaDaSala(const Partida& partida, const Missao& missao, bool breve);
FluxoSala mostrarEnvio(Partida& partida, const Missao& missao, const Tentativa& tentativa);
FluxoSala mostrarChecagem(Partida& partida, const Missao& missao, const Tentativa& tentativa);
