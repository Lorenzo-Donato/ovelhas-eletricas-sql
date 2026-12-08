#pragma once

#include "nucleo/modelo.hpp"
#include "sql/laboratorio.hpp"
#include "nucleo/resposta.hpp"

#include <array>
#include <memory>
#include <optional>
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
    ~BancadaCronos();

    // Execução síncrona completa (mantém compatibilidade com testes e chamadas simples).
    Resultado executar(SessaoCronos sessao, std::string_view sql);
    // Execução com suporte assíncrono: retorna std::nullopt se a sessão ficar aguardando bloqueio além de esperaMs.
    std::optional<Resultado> executarOuAguardar(SessaoCronos sessao, std::string_view sql, int esperaMs = 450);
    std::optional<Resultado> tentarColetar(SessaoCronos sessao, int esperaMs = 0);
    bool emExecucao(SessaoCronos sessao) const;
    bool cancelar(SessaoCronos sessao);
    Resultado inspecionarBloqueios();
    // Recria o esquema inteiro, dados, estruturas e ambas as sessões A e B (limpando qualquer SET/DDL).
    void reiniciar();
    std::string estado(SessaoCronos sessao) const;
    bool conectada(SessaoCronos sessao) const;

private:
    static std::size_t indice(SessaoCronos sessao) { return sessao == SessaoCronos::a ? 0 : 1; }
    pg::Conexao& conexaoDa(SessaoCronos sessao);
    const pg::Conexao& conexaoDa(SessaoCronos sessao) const;
    void garantirConexao(SessaoCronos sessao);
    void abrirSessoes();
    Resultado coletarResultadosProntos(SessaoCronos sessao);
    static Missao missaoBase();

    std::string dsn_;
    Missao missao_;
    std::unique_ptr<Laboratorio> laboratorio_;
    std::array<pg::Conexao, 2> sessoes_{{ {nullptr, PQfinish}, {nullptr, PQfinish} }};
    std::array<bool, 2> ocupadas_{{false, false}};
    std::array<std::string, 2> sqlPendente_{};
};

Resultado executarExperimentoCronos(std::string_view conexao, ExperimentoCronos experimento);
