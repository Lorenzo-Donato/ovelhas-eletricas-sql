#pragma once

#include "jogo/partida.hpp"
#include "motor/bancada.hpp"

// O resultado é usado só na atualização automática, depois de o SQL do jogador terminar.
void mostrarPainelDaBancada(const Partida& partida, BancadaSql& bancada,
                           const Tentativa* tentativa = nullptr, bool solicitado = false);
