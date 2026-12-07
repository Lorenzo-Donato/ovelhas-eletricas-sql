#include "jogo/sala_console.hpp"
#include "sql/tokenizacao.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

std::optional<std::string> lerInstrucaoSql(Terminal& terminal, EnvioSql envio, bool completar, std::string_view estado) {
    auto primeira = terminal.ler(std::string(estado) + "sql> ", Canal::sql, nullptr, completar);
    if (!primeira) {
        return primeira;
    }
    bool cancelado = false;
    std::string sql = std::move(*primeira);
    const auto terminou = [](std::string_view texto) {
        const auto tokens = palavras(texto);
        return !tokens.empty() && tokens.back() == ";" && !sqlIncompleto(texto);
    };
    // No envio automático, uma linha completa sem ';' já vai ao banco. Numa colagem de várias
    // linhas (como a do /modelo), as seguintes já estão esperando: a instrução continua até o
    // ';', uma linha vazia ou /rodar, como uma instrução em aberto.
    const auto continuar = [&] {
        return sqlIncompleto(sql) || (!terminou(sql) && terminal.entradaPendente());
    };
    const auto entrada = aparar(sql);
    if (!entrada.empty() && !entrada.starts_with('/')
        && (envio == EnvioSql::delimitado ? !terminou(sql) : continuar())) {
        const auto prompt = std::string(largura(estado), ' ') + "...> ";
        do {
            const auto mais = terminal.ler(prompt, Canal::sql, &cancelado, completar);
            if (cancelado) {
                std::cout << texto("\n  Instrução descartada.\n", "\n  Statement discarded.\n");
                return std::string{};
            }
            if (!mais) {
                break;
            }
            const auto linha = aparar(*mais);
            if ((linha.empty() || linha.starts_with('/')) && estadoSql(sql) != EstadoSql::textoAberto) {
                const auto comando = minusculas(linha);
                if (comando.empty() || comando == "/rodar" || comando == "/run") {
                    break;
                }
                if (comando == "/checar" || comando == "/check") {
                    std::cout << texto("  Ainda há SQL em edição. Use /rodar para enviar ou Ctrl-C para descartar antes de checar.\n",
                                       "  SQL is still pending. Use /run to submit it or Ctrl-C to discard it before checking.\n");
                    continue;
                }
                if (comando == "/reiniciar" || comando == "/reset" || comando == "/cancelar" || comando == "/cancel") {
                    std::cout << texto("  Instrução descartada.\n", "  Statement discarded.\n");
                    return comando == "/reiniciar" || comando == "/reset" ? comando : std::string{};
                }
            }
            sql += '\n' + *mais;
        } while (!terminou(sql));
    }
    if (sql.find('\n') != sql.npos) {
        auto historico = sql;
        if (historico.find("--") == historico.npos) {
            std::ranges::replace(historico, '\n', ' ');
        }
        terminal.lembrar(Canal::sql, historico);
    }
    return sql;
}

namespace {
void ajudaNormal(const Missao& missao, bool breve) {
    std::cout << '\n' << (missao.consulta ? mensagem("  Envie a consulta para verificar.", "  Submit a query to check it.") : mensagem("  Envie SQL e use /checar para verificar o estado.", "  Run SQL and use /check to verify the database state."))
              << texto("\n  ↑↓ histórico · Tab completa · /dados · /dica · /editor · /voltar", "\n  ↑↓ history · Tab completes · /data · /hint · /editor · /back");
    if (missao.preencher) {
        std::cout << texto(" · /preencher", " · /fill");
    }
    if (missao.exemplo.starts_with("EXPLAIN ")) {
        std::cout << texto(" · /plano", " · /plan");
    }
    std::cout << texto(" · /guia", " · /guide") << '\n';
    if (breve) {
        std::cout << texto("  /comandos abre a lista da sala.\n", "  /help lists the room commands.\n");
        return;
    }
    std::cout << texto("  /licao repete o objetivo; /conversar dá uma pista; /modelo mostra a solução.\n"
                      "  /dados mostra as tabelas da missão; /dados tudo mostra todas. Ctrl-C limpa a linha.\n"
                      "  /editor abre o editor de rascunho SQL. /editar [vim|nvim|vi|nano|pico] abre o editor externo.\n"
                      "  Em rascunho>, /rodar envia o roteiro. No sql>, /rascunho mostra e /rodar envia o rascunho salvo.\n"
                      "  Em ...>, /rodar envia a instrução pendente. Use Ctrl-C para descartá-la.\n"
                      "  /modo vi e /modo emacs mudam as teclas do prompt.\n"
                      "  /reiniciar restaura os dados; /salvar guarda a sessão; /menu volta à estação.\n",
                      "  /lesson repeats the goal, /talk offers a clue, and /solution shows the reference query.\n"
                      "  /data shows the mission's tables, and /data all shows every table. Ctrl-C clears the line.\n"
                      "  /editor opens the built-in SQL editor. /edit [vim|nvim|vi|nano|pico] opens an external editor.\n"
                      "  At draft>, /run submits the script. At sql>, /draft shows and /run submits the saved draft.\n"
                      "  At ...>, /run submits the pending statement. Press Ctrl-C to discard it.\n"
                      "  /mode vi and /mode emacs change line editing.\n"
                      "  /reset restores the data, /save saves the session, and /menu returns to the station.\n");
}

void instrucoes(const Missao& missao) {
    std::cout << '\n' << (missao.consulta
        ? texto("  Envie uma consulta de leitura por vez. A validação é automática.\n",
                "  Submit one read-only query at a time. It is checked automatically.\n")
        : texto("  Execute o SQL e use /checar para validar.\n",
                "  Run your SQL and use /check to validate.\n"));
    std::cout << texto("  Para olhar os dados, use SELECT * FROM tabela; para ver as colunas, consulte information_schema.columns com WHERE table_schema = current_schema().\n",
                       "  To look at the data, use SELECT * FROM table; to list columns, query information_schema.columns WHERE table_schema = current_schema().\n");
}

void requisitos(const Missao& missao) {
    if (missao.termos.empty()) {
        return;
    }
    std::cout << texto("  Técnicas exigidas nesta missão", "  Techniques required in this mission") << '\n';
    for (const auto termo : missao.termos) {
        std::cout << "    " << rotuloDoTermo(termo) << '\n';
    }
}

FluxoSala aposTentativa(Partida& p, const Tentativa& tentativa) {
    for (const auto& alerta : tentativa.alertas) {
        p.terminal.paragrafo("! " + alerta, 2);
    }
    if (tentativa.venceu) {
        return FluxoSala::venceu;
    }
    if (p.jornada.dentroDeChefe < 0) {
        p.salvar();
    }
    return FluxoSala::seguir;
}

void naoValidou() {
    std::cout << texto("  Objetivo ainda não validado.\n", "  Objective not yet met.\n");
}
}

void ajudaDaSala(const Partida& p, const Missao& missao, bool breve) {
    if (!p.semAjudas()) {
        ajudaNormal(missao, breve);
        return;
    }
    instrucoes(missao);
    if (breve) {
        std::cout << texto("  /conversar ouve o personagem. /comandos lista os controles.\n",
                           "  /talk speaks to the character. /help lists the controls.\n");
        return;
    }
    std::cout << texto("  /conversar repete a fala. /licao repete o objetivo.\n"
                       "  /reiniciar restaura o banco da sala.\n"
                       "  /salvar grava a sessão. /voltar retorna ao mapa. /menu volta à estação. /sair encerra.\n"
                       "  ↑↓ percorre o histórico. Ctrl-C limpa a linha. /modo vi ou /modo emacs muda a edição.\n",
                       "  /talk repeats the dialogue. /lesson repeats the objective.\n"
                       "  /reset restores the room database.\n"
                       "  /save records the session. /back returns to the map. /menu returns to the station. /quit exits.\n"
                       "  ↑↓ recalls history. Ctrl-C clears the line. /mode vi or /mode emacs changes line editing.\n");
}

void apresentarSala(const Partida& p, const BancadaSql& b, std::string_view titulo) {
    auto& t = p.terminal;
    const auto id = p.jornada.selecao;
    const auto& m = b.missao();
    const auto faixa = nomeDaFaixa(id);
    if (titulo.empty()) {
        t.titulo(rotuloDaSala(id.sala) + " / " + std::string(faixa) + " · " + std::string(m.titulo));
    } else {
        t.titulo(titulo);
    }
    std::cout << t.cor(m.personagem, "1;93") << '\n';
    t.paragrafo(m.fala);
    if (!p.semAjudas() && !m.tema.empty()) {
        t.titulo(m.tema);
        t.paragrafo(m.licao);
    }
    std::cout << '\n' << t.cor(texto("Seu objetivo", "Your objective"), "1;97") << '\n';
    t.paragrafo(m.objetivo);
    if (!titulo.empty()) {
        std::cout << '\n' << m.dados << '\n';
    }
    if (p.semAjudas()) {
        requisitos(m);
    }
    ajudaDaSala(p, m, true);
}

FluxoSala mostrarEnvio(Partida& p, const Missao& missao, const Tentativa& tentativa) {
    if (!p.semAjudas()) {
        mostrarTentativa(p.terminal, tentativa);
    } else {
        for (const auto& resultado : tentativa.resultados) {
            tabela(p.terminal, resultado, false);
        }
        if (tentativa.resultados.empty() && !tentativa.pendencias.empty()) {
            std::cout << texto("  Nenhuma instrução executada.\n", "  No statement executed.\n");
        } else if (missao.consulta && !tentativa.venceu && !tentativa.resultados.empty()
                   && std::ranges::none_of(tentativa.resultados, [](const auto& r) { return !r.erro.empty(); })) {
            naoValidou();
        }
    }
    return aposTentativa(p, tentativa);
}

FluxoSala mostrarChecagem(Partida& p, const Missao& missao, const Tentativa& tentativa) {
    if (!p.semAjudas()) {
        mostrarTentativa(p.terminal, tentativa);
    } else if (missao.consulta) {
        instrucoes(missao);
    } else if (!tentativa.venceu) {
        naoValidou();
    }
    return aposTentativa(p, tentativa);
}
