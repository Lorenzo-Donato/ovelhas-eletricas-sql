#include "jogo/sala_console.hpp"
#include "jogo/painel.hpp"
#include "sql/tokenizacao.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

std::optional<std::string> lerInstrucaoSql(Terminal& terminal, EnvioSql envio, bool completar,
                                           std::string_view estado, bool stringsConformes) {
    auto primeira = terminal.ler(std::string(estado) + "sql> ", Canal::sql, nullptr, completar);
    if (!primeira) {
        return primeira;
    }
    bool cancelado = false;
    std::string sql = std::move(*primeira);
    const auto terminou = [stringsConformes](std::string_view texto) {
        const auto tokens = palavras(texto, stringsConformes);
        return !tokens.empty() && tokens.back() == ";" && !sqlIncompleto(texto, stringsConformes);
    };
    // No envio automático, uma linha completa sem ';' já vai ao banco. Numa colagem de várias
    // linhas (como a do /modelo), as seguintes já estão esperando: a instrução continua até o
    // ';', uma linha vazia ou /rodar, como uma instrução em aberto.
    const auto continuar = [&] {
        return sqlIncompleto(sql, stringsConformes) || (!terminou(sql) && terminal.entradaPendente());
    };
    const auto entrada = aparar(sql);
    if (!entrada.empty() && !entrada.starts_with('/')
        && (envio != EnvioSql::automatico ? !terminou(sql) : continuar())) {
        const auto prompt = std::string(largura(estado), ' ') + "...> ";
        do {
            const auto mais = terminal.ler(prompt, Canal::sql, &cancelado, completar);
            if (cancelado) {
                std::cout << texto("\n  Instrução descartada.\n", "\n  Statement discarded.\n");
                return std::string{};
            }
            if (!mais) {
                return std::nullopt;
            }
            const auto linha = aparar(*mais);
            if ((linha.empty() || linha.starts_with('/')) && estadoSql(sql, stringsConformes) != EstadoSql::textoAberto) {
                const auto comando = minusculas(linha);
                if (comando.empty() || comando == "/rodar" || comando == "/run") {
                    if (envio != EnvioSql::delimitado) {
                        break;
                    }
                    if (!comando.empty()) {
                        std::cout << texto("  Termine com ; para enviar ou use Ctrl-C para descartar.\n",
                                           "  Finish with ; to submit or press Ctrl-C to discard.\n");
                        continue;
                    }
                }
                if (comando == "/checar" || comando == "/check") {
                    std::cout << (envio == EnvioSql::delimitado
                        ? texto("  Ainda há SQL em edição. Termine com ; ou use Ctrl-C antes de checar.\n",
                                "  SQL is still pending. Finish with ; or press Ctrl-C before checking.\n")
                        : texto("  Ainda há SQL em edição. Use /rodar para enviar ou Ctrl-C para descartar antes de checar.\n",
                                "  SQL is still pending. Use /run to submit it or Ctrl-C to discard it before checking.\n"));
                    continue;
                }
                if (comando == "/reiniciar" || comando == "/reset" || comando == "/cancelar" || comando == "/cancel") {
                    std::cout << texto("  Instrução descartada.\n", "  Statement discarded.\n");
                    return comando == "/reiniciar" || comando == "/reset" ? comando : std::string{};
                }
                if (reconheceComandoDaSala(comando)) {
                    std::cout << (envio == EnvioSql::delimitado
                        ? texto("  Termine o SQL pendente com ; ou use Ctrl-C antes de usar esse comando.\n",
                                "  Finish the pending SQL with ; or press Ctrl-C before using that command.\n")
                        : texto("  Use /rodar para enviar o SQL pendente ou Ctrl-C para descartá-lo antes de usar esse comando.\n",
                                "  Use /run to submit the pending SQL or Ctrl-C to discard it before using that command.\n"));
                    continue;
                }
            }
            sql += '\n' + *mais;
        } while (!terminou(sql));
    }
    if (sql.find('\n') != sql.npos) {
        terminal.lembrar(Canal::sql, sql);
    }
    return sql;
}

namespace {
void ajudaNormal(const Terminal& terminal, const Missao& missao, bool breve) {
    std::cout << '\n';
    terminal.paragrafo(missao.consulta
        ? texto("Envie a consulta para verificar (não há uma única forma certa: qualquer SQL equivalente que devolva o resultado exato passa).",
                "Submit a query to check it (there is no single right way: any equivalent SQL returning the exact result passes).")
        : texto("Envie SQL e use /checar para verificar o estado (qualquer roteiro que atinja o estado exato pedido é aceito).",
                "Run SQL and use /check to verify the database state (any script reaching the exact required state is accepted)."), 2);
    std::string atalhos(texto("↑↓ histórico · Tab completa · /dados · /dica · /editor · /voltar", "↑↓ history · Tab completes · /data · /hint · /editor · /back"));
    if (missao.preencher) {
        atalhos += texto(" · /preencher", " · /fill");
    }
    if (missao.exemplo.starts_with("EXPLAIN ")) {
        atalhos += texto(" · /plano", " · /plan");
    }
    if (missao.painel != PainelPedagogico::nenhum) {
        atalhos += texto(" · /painel", " · /board");
    }
    atalhos += texto(" · /guia", " · /guide");
    terminal.paragrafo(atalhos, 2);
    if (breve) {
        std::cout << texto("  /comandos abre a lista da sala.\n", "  /help lists the room commands.\n");
        return;
    }
    std::cout << texto("  /licao repete o objetivo; /cena repete a arte; /limpar limpa a tela mantendo o contexto.\n"
                      "  /conversar dá uma pista; /modelo mostra a solução.\n"
                      "  /relacoes lista as relações; /esquema nome mostra a estrutura.\n"
                      "  /dados nome abre uma amostra; /dados tudo mostra todas. Ctrl-C limpa a linha.\n"
                      "  /mais pagina resultados com mais de 12 linhas; /expandir (/x) alterna grade e visão vertical.\n"
                      "  /editor abre o editor de rascunho SQL. /editar [vim|nvim|vi|nano|pico] abre o editor externo.\n"
                      "  Em rascunho>, /rodar envia o roteiro. No sql>, /rascunho mostra e /rodar envia o rascunho salvo.\n"
                      "  Em ...>, /rodar envia a instrução pendente. Use Ctrl-C para descartá-la.\n"
                      "  /modo vi e /modo emacs mudam as teclas do prompt.\n"
                      "  /reiniciar restaura os dados; /salvar guarda a sessão; /menu volta à estação.\n",
                      "  /lesson repeats the goal, /scene replays the art, /clear cleans the screen with context.\n"
                      "  /talk offers a clue, and /solution shows the reference query.\n"
                      "  /relations lists relations; /schema name shows their structure.\n"
                      "  /data name opens a sample; /data all shows every relation. Ctrl-C clears the line.\n"
                      "  /more pages through results past 12 rows; /expand (/x) toggles grid and vertical record views.\n"
                      "  /editor opens the built-in SQL editor. /edit [vim|nvim|vi|nano|pico] opens an external editor.\n"
                      "  At draft>, /run submits the script. At sql>, /draft shows and /run submits the saved draft.\n"
                      "  At ...>, /run submits the pending statement. Press Ctrl-C to discard it.\n"
                      "  /mode vi and /mode emacs change line editing.\n"
                      "  /reset restores the data, /save saves the session, and /menu returns to the station.\n");
}

void instrucoes(const Terminal& terminal, const Missao& missao) {
    std::cout << '\n' << (missao.consulta
        ? texto("  Envie uma consulta de leitura por vez. A validação é automática.\n",
                "  Submit one read-only query at a time. It is checked automatically.\n")
        : texto("  Execute o SQL e use /checar para validar.\n",
                "  Run your SQL and use /check to validate.\n"));
    terminal.paragrafo(texto("/tabelas lista as tabelas. /esquema nome mostra colunas e chaves. /dados nome mostra registros.",
                             "/tables lists tables. /schema name shows columns and keys. /data name shows rows."), 2);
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
        p.terminal.paragrafo("! " + limpo(alerta), 2);
    }
    if (tentativa.venceu) {
        return FluxoSala::venceu;
    }
    if (p.jornada.dentroDeChefe < 0) {
        p.salvar();
    }
    return FluxoSala::seguir;
}

void mostrarCriteriosParciais(const Terminal& t, const Tentativa& tentativa) {
    for (const auto& item : tentativa.criterios) {
        const auto marca = item.ok ? t.cor("[ok]", "1;92") : t.cor("[ x]", "1;93");
        std::cout << "    " << marca << ' ' << limpo(item.nome) << '\n';
    }
}

void naoValidou() {
    std::cout << texto("  Objetivo ainda não validado.\n", "  Objective not yet met.\n");
}
}

void ajudaDaSala(const Partida& p, const Missao& missao, bool breve) {
    p.terminal.paragrafo(p.envioSql == EnvioSql::delimitado
        ? texto("Entrada psql · ; envia · /entrada auto troca o modo",
                "psql input · ; submits · /input auto switches mode")
        : texto("Entrada automática · uma linha completa pode executar ao pressionar Enter · /entrada psql espera ;",
                "Automatic input · Enter can submit a complete line · /input psql waits for ;"), 2);
    if (!p.semAjudas()) {
        ajudaNormal(p.terminal, missao, breve);
        return;
    }
    instrucoes(p.terminal, missao);
    if (breve) {
        std::cout << texto("  /conversar ouve o personagem. /comandos lista os controles.\n",
                           "  /talk speaks to the character. /help lists the controls.\n");
        return;
    }
    std::cout << texto("  /tabelas (/relacoes) lista as tabelas. /esquema nome mostra colunas e chaves.\n"
                       "  /dados nome mostra registros; /dados tudo mostra todas as tabelas.\n"
                       "  /conversar repete a fala. /licao repete o objetivo.\n"
                       "  /mais pagina resultados longos. /expandir (/x) alterna grade e visão vertical.\n"
                       "  /reiniciar restaura o banco da sala.\n"
                       "  /salvar grava a sessão. /voltar retorna ao mapa. /menu volta à estação. /sair encerra.\n"
                       "  ↑↓ percorre o histórico. Ctrl-C limpa a linha. /modo vi ou /modo emacs muda a edição.\n",
                       "  /tables (/relations) lists tables. /schema name shows columns and keys.\n"
                       "  /data name shows rows; /data all shows every table.\n"
                       "  /talk repeats the dialogue. /lesson repeats the objective.\n"
                       "  /more pages through long results. /expand (/x) toggles grid and vertical views.\n"
                       "  /reset restores the room database.\n"
                       "  /save records the session. /back returns to the map. /menu returns to the station. /quit exits.\n"
                       "  ↑↓ recalls history. Ctrl-C clears the line. /mode vi or /mode emacs changes line editing.\n");
}

void mostrarEsquemaDaSala(const Terminal& t, const std::vector<TabelaCatalogo>& catalogo) {
    if (catalogo.empty()) {
        return;
    }
    std::cout << '\n' << t.cor(texto("Banco desta sala", "Room schema"), "1;96") << '\n';
    for (const auto& tabela : catalogo) {
        std::cout << "  " << t.cor(limpo(tabela.nome), "1;96") << '(';
        for (std::size_t i = 0; i < tabela.colunas.size(); ++i) {
            const auto& col = tabela.colunas[i];
            const bool pk = std::ranges::find(tabela.chavesPrimarias, col) != tabela.chavesPrimarias.end();
            const auto fk = std::ranges::find(tabela.chavesEstrangeiras, col, &std::pair<std::string, std::string>::first);
            std::cout << (i ? ", " : "") << t.cor(limpo(col), pk ? "1;93" : "97");
            if (pk) {
                std::cout << t.cor(" [PK]", "93");
            }
            if (fk != tabela.chavesEstrangeiras.end()) {
                std::cout << t.cor(" [FK->" + limpo(fk->second) + "]", "95");
            }
        }
        std::cout << ")\n";
    }
    std::cout << t.cor(texto("  Inspecione: /dados <tabela> · /esquema <tabela> · /tabelas\n",
                             "  Inspect: /data <table> · /schema <table> · /tables\n"), "2");
}

void apresentarSala(const Partida& p, BancadaSql& b, std::string_view titulo) {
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
    if (!p.semAjudas() && (!m.tema.empty() || !m.licao.empty())) {
        if (!m.tema.empty()) {
            t.titulo(m.tema);
        }
        if (!m.licao.empty()) {
            t.paragrafo(m.licao);
        }
    }
    std::cout << '\n' << t.cor(texto("Seu objetivo", "Your objective"), "1;97") << '\n';
    t.paragrafo(m.objetivo);
    if (!titulo.empty()) {
        std::cout << '\n' << m.dados << '\n';
    } else if (!fazParteDeExpansao(id.sala)) {
        mostrarEsquemaDaSala(t, b.laboratorio().catalogo());
    }
    if (p.semAjudas()) {
        requisitos(m);
    }
    mostrarPainelDaBancada(p, b);
    ajudaDaSala(p, m, true);
}

void mostrarFeedbackSemAjudas(const Partida& p, const BancadaSql& b, const Tentativa& tentativa, const OpcoesGrade& opcoes) {
    for (const auto& resultado : tentativa.resultados) {
        tabela(p.terminal, resultado, opcoes);
    }
    if (tentativa.resultados.empty() && !tentativa.pendencias.empty()) {
        std::cout << texto("  Nenhuma instrução executada.\n", "  No statement executed.\n");
        return;
    }
    if (b.missao().consulta && !tentativa.venceu && !tentativa.resultados.empty()
        && std::ranges::none_of(tentativa.resultados, [](const auto& r) { return !r.erro.empty(); })) {
        if (p.dificuldade() == Dificuldade::dificil && !tentativa.criterios.empty()) {
            mostrarCriteriosParciais(p.terminal, tentativa);
        }
        naoValidou();
    }
}

FluxoSala mostrarEnvio(Partida& p, BancadaSql& b, const Tentativa& tentativa) {
    for (auto it = tentativa.resultados.rbegin(); it != tentativa.resultados.rend(); ++it) {
        if (it->erro.empty() && !it->colunas.empty()
            && !(it->colunas.size() == 1 && it->colunas[0] == "QUERY PLAN")) {
            b.guardarResultadoPaginado(*it, 12);
            break;
        }
    }
    OpcoesGrade opcoes;
    opcoes.explicar = !p.semAjudas();
    opcoes.expandido = p.modoExpandido;
    opcoes.sugerirMais = true;
    if (!p.semAjudas()) {
        mostrarTentativa(p.terminal, tentativa, opcoes);
        mostrarPainelDaBancada(p, b, &tentativa);
    } else {
        mostrarFeedbackSemAjudas(p, b, tentativa, opcoes);
    }
    return aposTentativa(p, tentativa);
}

FluxoSala mostrarChecagem(Partida& p, const Missao& missao, const Tentativa& tentativa) {
    if (!p.semAjudas()) {
        mostrarTentativa(p.terminal, tentativa);
    } else if (missao.consulta) {
        instrucoes(p.terminal, missao);
    } else if (!tentativa.venceu) {
        if (p.dificuldade() == Dificuldade::dificil && !tentativa.criterios.empty()) {
            mostrarCriteriosParciais(p.terminal, tentativa);
        }
        naoValidou();
    }
    return aposTentativa(p, tentativa);
}
