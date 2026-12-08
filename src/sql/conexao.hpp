#pragma once

#include "nucleo/resposta.hpp"

#include <libpq-fe.h>

#include <chrono>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace pg {
using Conexao = std::unique_ptr<PGconn, decltype(&PQfinish)>;
using Resposta = std::unique_ptr<PGresult, decltype(&PQclear)>;

inline constexpr int totalSlotsExecucao = 16;
inline constexpr int totalSlotsSeguranca = 4;

Conexao conectar(std::string_view dsn);
Conexao conectarExecutor(std::string_view dsn, std::string_view papel, bool somenteLeitura);
std::string identificadorSql(Conexao& conn, std::string_view nome);

Resultado converter(PGresult* res, PGconn* conn);
Resultado fixo(Conexao& conn, std::string_view sql);
Resultado exigir(Conexao& conn, std::string_view sql);
Resultado consultar(Conexao& conn, std::string_view sql);
Resultado consultarParametros(Conexao& conn, std::string_view sql, std::span<const std::string_view> parametros);

enum class ProtocoloSql { consulta, roteiro };
enum class MotivoInterrupcao { jogador, prazo, armazenamento, medicao };

class EnvioInterrompido : public std::runtime_error {
public:
    explicit EnvioInterrompido(MotivoInterrupcao motivo);
    MotivoInterrupcao motivo() const { return motivo_; }

private:
    MotivoInterrupcao motivo_;
};

class LeitorResultados {
public:
    LeitorResultados(Conexao& conn, std::string_view sql, ProtocoloSql protocolo,
                     std::span<const std::string_view> parametros = {});
    std::optional<Resultado> proximo();

private:
    void conferirPrazo();
    void esperar(bool escrita = false);
    void descarregar();
    void terminarCopia(ExecStatusType estado);
    [[noreturn]] void falhaDeTransporte();

    Conexao& conn_;
    std::string sqlOriginal_;
    std::chrono::steady_clock::time_point inicio_;
    std::chrono::steady_clock::time_point inicioInstrucao_;
    std::chrono::steady_clock::time_point prazo_;
    bool enviado_ = false;
    bool emCopia_ = false;
    bool cancelarAoExceder_;
    bool limiteAtingido_ = false;
    std::size_t linhas_ = 0;
    std::size_t bytes_ = 0;
};
}
