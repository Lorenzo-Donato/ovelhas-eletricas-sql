#pragma once

#include "sql/resposta.hpp"

#include <string_view>

enum class ExperimentoCronos { rollback, visibilidade, bloqueio, impasse };
inline constexpr int etapasDeCronos = 4;

Resultado executarExperimentoCronos(std::string_view conexao, ExperimentoCronos experimento);
