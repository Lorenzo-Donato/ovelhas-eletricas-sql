#pragma once

#include "jogo/sala_acoes.hpp"

enum class EnvioSql { automatico, delimitado };
std::optional<std::string> lerInstrucaoSql(Terminal& terminal, EnvioSql envio, bool completar = true,
                                           std::string_view estado = {});
void ajudaDaSala(const Partida& partida, const Missao& missao, bool breve);
FluxoSala mostrarEnvio(Partida& partida, const Missao& missao, const Tentativa& tentativa);
FluxoSala mostrarChecagem(Partida& partida, const Missao& missao, const Tentativa& tentativa);
