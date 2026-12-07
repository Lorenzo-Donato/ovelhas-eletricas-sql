#include "motor/bancada.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
Tentativa aviso(std::string texto) {
    Tentativa t;
    t.pendencias.push_back(std::move(texto));
    return t;
}

std::string historicoCheio() {
    return
    mensagem("A bancada atingiu o limite de histórico. Use /reiniciar para limpar o estado e manter o rascunho.", "The console history is full. Use /reset to restore the data and keep your draft.");
}
}

BancadaSql::BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id)
    : BancadaSql(conexao, licao(id), jornada.bancada(id), jornada.stats(id), !jornada.dificil(),
          jornada.dificuldade == Dificuldade::pesadelo
          ? dadosProcedurais(id, jornada.semente, jornada.versaoProcedural) : std::string{}) {
    for (const auto& sql : rascunho_.comandos) {
        laboratorio_->executar(idiomaAtual() == Idioma::ingles ? sqlEmIngles(sql) : sql);
        exigirConexao();
    }
}

BancadaSql::BancadaSql(std::string_view conexao, const Missao& missao, Rascunho& rascunho,
                       Estatistica& stats, bool errosDetalhados, std::string dadosProcedurais)
    : conexao_(conexao), missao_(missao), rascunho_(rascunho), estatistica_(stats),
      errosDetalhados_(errosDetalhados), dadosProcedurais_(std::move(dadosProcedurais)),
      laboratorio_(std::make_unique<Laboratorio>(conexao_, missao_, errosDetalhados_, dadosProcedurais_)) {}

void BancadaSql::exigirConexao() const {
    if (!laboratorio_->conectado()) {
        throw std::runtime_error(mensagem("A conexão com o PostgreSQL caiu. Volte ao mapa e reabra a bancada para retomar o histórico salvo.",
                                         "The PostgreSQL connection was lost. Return to the map and reopen the console to resume saved work."));
    }
}

Tentativa BancadaSql::enviar(std::string sql) {
    if (sql.size() > limiteSql || sql.find('\0') != sql.npos) {
        return aviso(mensagem("Use até 64 KiB de texto SQL por envio.", "Submit at most 64 KiB of SQL text."));
    }
    if (sql.find_first_not_of(" \t\n\r") == sql.npos) {
        return aviso(mensagem("O rascunho está vazio.", "The draft is empty."));
    }
    if (!missao_.consulta && !rascunho_.cabeNoHistorico(sql)) {
        return aviso(historicoCheio());
    }
    exigirConexao();
    auto t = laboratorio_->executar(sql);
    // Um envio interrompido tem resultado incerto. Nunca o inclua no histórico de retomada.
    exigirConexao();
    ++estatistica_.envios;
    if (std::ranges::any_of(t.resultados, [](const auto& r) { return !r.excedeuLimite && !r.erro.empty(); })) {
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

Tentativa BancadaSql::rodarRascunho(bool repetir) {
    if (!repetir && !missao_.consulta
        && std::ranges::find(rascunho_.comandos, rascunho_.texto) != rascunho_.comandos.end()) {
        return aviso(mensagem("Este rascunho já foi enviado nesta bancada. Use /rodar de novo para repetir de propósito.",
                              "This draft was already submitted here. Use /run again to repeat it explicitly."));
    }
    return enviar(rascunho_.texto);
}

Tentativa BancadaSql::checar() {
    exigirConexao();
    auto t = laboratorio_->checar();
    exigirConexao();
    if (!missao_.consulta) {
        estatistica_.conferir(t.venceu);
    }
    return t;
}

std::optional<std::pair<Resultado, Tentativa>> BancadaSql::plano() {
    exigirConexao();
    const auto sql = laboratorio_->sqlDoPlano();
    if (!sql.empty() && !rascunho_.cabeNoHistorico(sql)) {
        throw std::runtime_error(historicoCheio());
    }
    auto resultado = laboratorio_->plano();
    exigirConexao();
    if (resultado) {
        rascunho_.comandos.emplace_back(sql);
    }
    return resultado;
}

void BancadaSql::reiniciar() {
    laboratorio_ = std::make_unique<Laboratorio>(conexao_, missao_, errosDetalhados_, dadosProcedurais_);
    rascunho_.comandos.clear();
    ultimoResultado_.reset();
    cursorResultado_ = 0;
}

void BancadaSql::guardarResultadoPaginado(Resultado resultado, std::size_t exibidas) {
    cursorResultado_ = std::min(exibidas, resultado.linhas.size());
    ultimoResultado_ = std::move(resultado);
}

void BancadaSql::avancarCursorPaginado(std::size_t quantidade) {
    if (!ultimoResultado_) {
        return;
    }
    cursorResultado_ = std::min(ultimoResultado_->linhas.size(), cursorResultado_ + quantidade);
}
