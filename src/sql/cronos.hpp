#pragma once

#include "sql/resposta.hpp"

#include <string_view>

enum class ExperimentoCronos {
    rollback, visibilidade, bloqueio, impasse, isolamento, serializacao,
    recuperacao_parcial, recuperacao_sessao, total
};
inline constexpr int etapasFundamentaisCronos = static_cast<int>(ExperimentoCronos::isolamento);
inline constexpr int etapasDeCronos = static_cast<int>(ExperimentoCronos::total);

Resultado executarExperimentoCronos(std::string_view conexao, ExperimentoCronos experimento);
