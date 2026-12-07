#include "jogo/painel.hpp"
#include "campanha/chefes.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
bool escreveuDados(const Resultado& r) {
    const auto comando = std::string_view(r.comando).substr(0, r.comando.find(' '));
    return comando == "UPDATE" || comando == "INSERT" || comando == "DELETE";
}

bool mudouEstado(const Resultado& r) {
    const auto comando = std::string_view(r.comando).substr(0, r.comando.find(' '));
    return escreveuDados(r) || comando == "COMMIT" || comando == "ROLLBACK"
        || comando == "CREATE" || comando == "ALTER" || comando == "DROP" || comando == "TRUNCATE";
}

std::optional<size_t> coluna(const Resultado& r, std::string_view nome) {
    const auto it = std::ranges::find(r.colunas, nome);
    if (it == r.colunas.end()) {
        return std::nullopt;
    }
    return static_cast<size_t>(it - r.colunas.begin());
}

void mostrarBaias(Terminal& terminal, Laboratorio& banco) {
    const auto nomes = banco.tabelas();
    const auto amostra = [&](std::string_view original) {
        auto nome = std::string(nomeSqlChefe(original));
        return std::ranges::find(nomes, nome) == nomes.end() ? Resultado{} : banco.amostra(nome);
    };
    const auto rebanho = amostra("flock");
    const auto baias = amostra("pens");
    const auto etiqueta = coluna(rebanho, nomeSqlChefe("tag"));
    const auto destino = coluna(rebanho, nomeSqlChefe("pen_code"));
    const auto codigo = coluna(baias, nomeSqlChefe("code"));
    const auto lugares = coluna(baias, nomeSqlChefe("slots"));
    if (!etiqueta || !destino) {
        terminal.paragrafo(texto("Cadastro do rebanho indisponível.", "The flock register is unavailable."), 2);
        return;
    }
    const auto optAscii = std::getenv("OVE_ASCII");
    const bool ascii = !terminal.interativo() || terminal.colunas() < 40
        || (optAscii && std::string_view(optAscii) == "1");
    const auto caixa = [&](std::string nome, const Celula& baia, const Celula& vagas) {
        std::vector<std::string> ovelhas;
        for (const auto& linha : rebanho.linhas) {
            if (linha[*destino] == baia && linha[*etiqueta]) {
                ovelhas.push_back(limpo(*linha[*etiqueta]));
            }
        }
        const auto ocupacao = (rebanho.linhas.size() >= 8 ? ">=" : "") + std::to_string(ovelhas.size());
        nome += " [";
        nome += ocupacao;
        if (vagas) {
            nome += '/';
            nome += limpo(*vagas);
        }
        nome += ']';
        terminal.paragrafo(std::string(ascii ? "+-- " : "┌─ ") + nome, 2);
        if (ovelhas.empty()) {
            terminal.paragrafo(texto("(vazio na prévia)", "(empty in this preview)"), 4);
        }
        for (const auto& ovelha : ovelhas) {
            terminal.paragrafo(std::string(ascii ? "| * " : "│ 🐑 ") + ovelha, 2);
        }
        terminal.paragrafo(ascii ? "+--" : "└─", 2);
    };
    if (codigo && lugares) {
        for (const auto& linha : baias.linhas) {
            if (linha[*codigo]) {
                caixa(limpo(*linha[*codigo]), linha[*codigo], linha[*lugares]);
            }
        }
    } else {
        terminal.paragrafo(texto("Cadastro de baias indisponível.", "The pen register is unavailable."), 2);
    }
    caixa(mensagem("Portão", "Gate"), std::nullopt, std::nullopt);
    if (rebanho.linhas.size() >= 8 || baias.linhas.size() >= 8) {
        terminal.paragrafo(texto("Prévia de até oito registros por tabela.", "Preview of up to eight records per table."), 2);
    }
}
}

void mostrarPainelDaBancada(const Partida& p, BancadaSql& b, const Tentativa* tentativa, bool solicitado) {
    const auto painel = b.missao().painel;
    if (p.semAjudas() || painel == PainelPedagogico::nenhum) {
        if (solicitado) {
            p.terminal.paragrafo(texto("Esta bancada não tem painel.", "This workbench has no board."), 2);
        }
        return;
    }
    auto& banco = b.laboratorio();
    const auto estado = banco.estadoDaTransacao();
    const bool pendente = estado == PQTRANS_INTRANS;
    // Um SELECT logo depois de BEGIN pode impedir SET TRANSACTION. Só atualize dentro
    // do bloco quando o último comando do jogador já acessou os dados.
    const bool atualizaPendente = pendente && tentativa && !tentativa->resultados.empty()
        && escreveuDados(tentativa->resultados.back());
    if (estado != PQTRANS_IDLE && !atualizaPendente) {
        if (solicitado) {
            p.terminal.paragrafo(texto("O painel atualiza após uma alteração, COMMIT ou ROLLBACK.",
                                      "The board refreshes after a change, COMMIT, or ROLLBACK."), 2);
        }
        return;
    }
    if (tentativa && !std::ranges::any_of(tentativa->resultados, mudouEstado)) {
        return;
    }
    auto& terminal = p.terminal;
    terminal.titulo(painel == PainelPedagogico::baias ? texto("Monitoramento do rebanho", "Flock monitor")
                                                       : texto("Painel de circuitos", "Circuit board"));
    terminal.paragrafo(pendente ? texto("Alterações pendentes", "Pending changes")
                                : texto("Estado confirmado", "Committed state"), 2);
    if (painel == PainelPedagogico::baias) {
        mostrarBaias(terminal, banco);
    } else {
        const auto nome = std::string(texto("painel", "panel"));
        if (const auto nomes = banco.tabelas(); std::ranges::find(nomes, nome) != nomes.end()) {
            tabela(terminal, banco.amostra(nome));
        } else {
            terminal.paragrafo(texto("Cadastro de circuitos indisponível.", "The circuit register is unavailable."), 2);
        }
    }
}
