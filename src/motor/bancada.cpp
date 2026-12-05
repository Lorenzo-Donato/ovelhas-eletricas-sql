#include "motor/bancada.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
Tentativa aviso(std::string texto) {
    Tentativa t;
    t.pendencias.push_back(std::move(texto));
    return t;
}

constexpr auto historicoCheio =
    "A bancada atingiu o limite de histórico. Use /reiniciar para limpar o estado e manter o rascunho.";
}

BancadaSql::BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id)
    : conexao_(conexao), missao_(licao(id)), rascunho_(jornada.bancada(id)),
      estatistica_(jornada.stats(id)), laboratorio_(std::make_unique<Laboratorio>(conexao_, missao_)) {
    for (const auto& sql : rascunho_.comandos) {
        laboratorio_->executar(sql);
    }
}

Tentativa BancadaSql::enviar(std::string sql) {
    if (sql.size() > limiteSql || sql.find('\0') != sql.npos) {
        return aviso("Use até 64 KiB de texto SQL por envio.");
    }
    if (sql.find_first_not_of(" \t\n\r") == sql.npos) {
        return aviso("O rascunho está vazio.");
    }
    if (!missao_.consulta && !rascunho_.cabeNoHistorico(sql)) {
        return aviso(historicoCheio);
    }
    auto t = laboratorio_->executar(sql);
    ++estatistica_.envios;
    if (std::ranges::any_of(t.resultados, [](const auto& r) { return !r.erro.empty(); })) {
        ++estatistica_.errosSql;
    }
    if (missao_.consulta) {
        estatistica_.conferir(t.venceu);
    } else {
        rascunho_.comandos.push_back(sql);
    }
    rascunho_.ultimoEnvio = std::move(sql);
    return t;
}

Tentativa BancadaSql::checar() {
    auto t = laboratorio_->checar();
    if (!missao_.consulta) {
        estatistica_.conferir(t.venceu);
    }
    return t;
}

std::optional<std::pair<Resultado, Tentativa>> BancadaSql::plano() {
    const auto sql = laboratorio_->sqlDoPlano();
    if (!sql.empty() && !rascunho_.cabeNoHistorico(sql)) {
        throw std::runtime_error(historicoCheio);
    }
    auto resultado = laboratorio_->plano();
    if (resultado) {
        rascunho_.comandos.emplace_back(sql);
    }
    return resultado;
}

void BancadaSql::reiniciar() {
    laboratorio_ = std::make_unique<Laboratorio>(conexao_, missao_);
    rascunho_.comandos.clear();
}
