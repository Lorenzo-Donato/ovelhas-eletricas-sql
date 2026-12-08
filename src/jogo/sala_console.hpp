#pragma once

#include "jogo/sala_acoes.hpp"

std::optional<std::string> lerInstrucaoSql(Terminal& terminal, EnvioSql envio, bool completar = true,
                                           std::string_view estado = {}, bool stringsConformes = true);
void ajudaDaSala(const Partida& partida, const Missao& missao, bool breve);
FluxoSala mostrarEnvio(Partida& partida, BancadaSql& bancada, const Tentativa& tentativa);
FluxoSala mostrarChecagem(Partida& partida, const Missao& missao, const Tentativa& tentativa);
