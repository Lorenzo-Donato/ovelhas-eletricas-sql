#include "motor/bancada.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"
#include "sql/tokenizacao.hpp"

#include <algorithm>
#include <array>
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

bool contemFuncoesVolateis(std::string_view sql, bool stringsConformes) {
    static constexpr std::array palavrasVolateis{
        std::string_view("CURRENT_TIMESTAMP"), std::string_view("CURRENT_TIME"),
        std::string_view("CURRENT_DATE"), std::string_view("LOCALTIME"),
        std::string_view("LOCALTIMESTAMP"),
    };
    static constexpr std::array funcoesVolateis{
        std::string_view("RANDOM"), std::string_view("GEN_RANDOM_UUID"),
        std::string_view("CLOCK_TIMESTAMP"), std::string_view("STATEMENT_TIMESTAMP"),
        std::string_view("TRANSACTION_TIMESTAMP"), std::string_view("NOW"),
        std::string_view("TIMEOFDAY"), std::string_view("TXID_CURRENT"),
        std::string_view("PG_CURRENT_XACT_ID"), std::string_view("PG_BACKEND_PID"),
        std::string_view("PG_CURRENT_WAL_LSN"), std::string_view("PG_CURRENT_WAL_INSERT_LSN"),
        std::string_view("SETSEED"),
    };
    const auto tokens = palavras(sql, stringsConformes);
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const std::string_view tk = tokens[i];
        if (std::ranges::find(palavrasVolateis, tk) != palavrasVolateis.end()) {
            return true;
        }
        if (i + 1 < tokens.size() && tokens[i + 1] == "("
            && std::ranges::find(funcoesVolateis, tk) != funcoesVolateis.end()) {
            return true;
        }
    }
    return false;
}

struct AnaliseRoteiro {
    bool houveErro = false;
    bool houveSucesso = false;
    bool houveCommitAntesDoErro = false;
};

AnaliseRoteiro analisarResultados(const std::vector<Resultado>& resultados) {
    AnaliseRoteiro analise;
    bool commitVisto = false;
    for (const auto& r : resultados) {
        if (!r.erro.empty()) {
            analise.houveErro = true;
            if (commitVisto) {
                analise.houveCommitAntesDoErro = true;
            }
        } else if (!r.comando.empty() || !r.colunas.empty()) {
            analise.houveSucesso = true;
            if (r.comando == "COMMIT") {
                commitVisto = true;
            }
        }
    }
    return analise;
}

std::string montarRoteiroAprovado(const Rascunho& r) {
    if (r.comandos.empty()) {
        return r.ultimoEnvio;
    }
    std::string roteiro;
    for (const auto& cmd : r.comandos) {
        const std::size_t extra = cmd.size() + (roteiro.empty() ? 0 : 1);
        if (roteiro.size() + extra > limiteSql) {
            break;
        }
        if (!roteiro.empty()) {
            roteiro += '\n';
        }
        roteiro += cmd;
    }
    return roteiro;
}

void registrarEnvioDml(Rascunho& rascunho, Tentativa& t, const std::string& sql,
                       PGTransactionStatusType estadoAntes, PGTransactionStatusType estadoDepois,
                       bool conformesAntes) {
    const auto analise = analisarResultados(t.resultados);
    // No protocolo simples do PostgreSQL, várias instruções sem COMMIT explícito rodam numa
    // transação implícita: um erro desfaz tudo o que veio antes, sem deixar efeito parcial.
    const bool desfeitoSemEfeito =
        estadoAntes == PQTRANS_IDLE && estadoDepois == PQTRANS_IDLE
        && analise.houveErro && !analise.houveCommitAntesDoErro;
    if (desfeitoSemEfeito) {
        if (analise.houveSucesso) {
            t.alertas.push_back(mensagem(
                "O erro desfez a transação implícita deste envio: nenhuma alteração anterior foi gravada.",
                "The error rolled back this submission's implicit transaction: none of its earlier changes were kept."));
        }
        return;
    }
    if (rascunho.comandos.empty()) {
        rascunho.idioma = idiomaAtual() == Idioma::ingles ? IdiomaBancada::ingles : IdiomaBancada::portugues;
    }
    rascunho.comandos.push_back(sql);
    if (analise.houveErro && (analise.houveCommitAntesDoErro || analise.houveSucesso)) {
        t.alertas.push_back(estadoDepois == PQTRANS_INERROR
            ? mensagem("Efeito parcial: parte do roteiro executou antes do erro e a transação ficou abortada. Use ROLLBACK ou ROLLBACK TO para recuperar.",
                       "Partial effect: part of the script ran before the error and the transaction is now aborted. Use ROLLBACK or ROLLBACK TO to recover.")
            : mensagem("Efeito parcial: instruções já confirmadas com COMMIT neste envio alteraram a bancada antes do erro. Use /reiniciar se quiser voltar ao estado inicial.",
                       "Partial effect: statements already committed in this submission changed the workbench before the error. Use /reset to restore the initial state."));
    }
    if (contemFuncoesVolateis(sql, conformesAntes)) {
        t.alertas.push_back(mensagem(
            "Este envio usa funções que variam entre execuções (como random() ou relógio). Se a bancada for retomada depois, os valores gerados podem diferir.",
            "This submission uses functions that vary across runs (such as random() or clock values). If the console is resumed later, generated values may differ."));
    }
}
}

BancadaSql::BancadaSql(std::string_view conexao, Jornada& jornada, LicaoId id)
    : BancadaSql(conexao, licao(id), jornada.bancada(id), jornada.stats(id), !jornada.dificil(),
          jornada.dificuldade == Dificuldade::pesadelo
          ? dadosProcedurais(id, jornada.semente, jornada.versaoProcedural) : std::string{}) {
    const auto idiomaCorrente = idiomaAtual() == Idioma::ingles ? IdiomaBancada::ingles : IdiomaBancada::portugues;
    const bool traduzirLegado = rascunho_.idioma == IdiomaBancada::legado && idiomaAtual() == Idioma::ingles;
    if (!rascunho_.comandos.empty() && rascunho_.idioma != IdiomaBancada::legado && rascunho_.idioma != idiomaCorrente) {
        resumoRetomada_.idiomaDiferente = true;
    }
    for (const auto& sql : rascunho_.comandos) {
        // Preserva literalmente o SQL gravado pelo jogador (sem traduzir literais ou dollar-quoting).
        // A tradução automática só é usada para migração de saves legados sem idioma registrado.
        const auto efetivo = traduzirLegado ? sqlEmIngles(sql) : sql;
        const bool conformes = laboratorio_->stringsConformes();
        if (contemFuncoesVolateis(efetivo, conformes)) {
            ++resumoRetomada_.comVolateis;
        }
        const auto tentativa = laboratorio_->executar(efetivo);
        exigirConexao();
        ++resumoRetomada_.reaplicados;
        const auto analise = analisarResultados(tentativa.resultados);
        if (analise.houveErro) {
            ++resumoRetomada_.comErro;
            if (analise.houveSucesso) {
                ++resumoRetomada_.comEfeitoParcial;
            }
        }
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
    const auto estadoAntes = laboratorio_->estadoDaTransacao();
    const bool conformesAntes = laboratorio_->stringsConformes();
    auto t = laboratorio_->executar(sql);
    // Um envio interrompido tem resultado incerto. Nunca o inclua no histórico de retomada.
    exigirConexao();
    const auto estadoDepois = laboratorio_->estadoDaTransacao();
    ++estatistica_.envios;
    if (std::ranges::any_of(t.resultados, [](const auto& r) { return !r.excedeuLimite && !r.erro.empty(); })) {
        ++estatistica_.errosSql;
    }
    if (missao_.consulta) {
        estatistica_.conferir(t.venceu);
        if (t.venceu) {
            rascunho_.solucaoAprovada = sql;
        }
    } else {
        registrarEnvioDml(rascunho_, t, sql, estadoAntes, estadoDepois, conformesAntes);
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
        if (t.venceu) {
            rascunho_.solucaoAprovada = montarRoteiroAprovado(rascunho_);
        }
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
    rascunho_.idioma = idiomaAtual() == Idioma::ingles ? IdiomaBancada::ingles : IdiomaBancada::portugues;
    resumoRetomada_ = {};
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
