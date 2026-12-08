#pragma once

#include "campanha/modelo.hpp"
#include "sql/laboratorio.hpp"
#include "sql/resposta.hpp"

#include <string>
#include <string_view>

enum class ExperimentoCronos {
    rollback, visibilidade, bloqueio, impasse, isolamento, serializacao,
    recuperacao_parcial, recuperacao_sessao, total
};
inline constexpr int etapasFundamentaisCronos = static_cast<int>(ExperimentoCronos::isolamento);
inline constexpr int etapasDeCronos = static_cast<int>(ExperimentoCronos::total);

enum class SessaoCronos { a, b };

class BancadaCronos {
public:
    explicit BancadaCronos(std::string_view conexao);

    Resultado executar(SessaoCronos sessao, std::string_view sql);
    void reiniciar();
    std::string estado(SessaoCronos sessao) const;
    bool conectada(SessaoCronos sessao) const;

private:
    pg::Conexao& conexaoDa(SessaoCronos sessao);
    const pg::Conexao& conexaoDa(SessaoCronos sessao) const;
    void garantirConexao(SessaoCronos sessao);
    static Missao missaoBase();

    Missao missao_;
    Laboratorio laboratorio_;
    pg::Conexao sessaoA_;
    pg::Conexao sessaoB_;
};

Resultado executarExperimentoCronos(std::string_view conexao, ExperimentoCronos experimento);
