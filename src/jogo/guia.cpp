#include "jogo/comandos.hpp"
#include "campanha/guia.hpp"
#include "jogo/partida.hpp"
#include "jogo/sala_console.hpp"
#include "sql/laboratorio.hpp"
#include "sql/limites.hpp"
#include "terminal/completar.hpp"
#include "terminal/resultado.hpp"

#include <charconv>
#include <iostream>

namespace {
void listarFichas(Partida& p, std::span<const FichaSql> fichas, std::span<const FichaSql> praticas) {
    p.terminal.titulo(texto("Caderno SQL de Bolso", "SQL Pocket Notebook"));
    for (std::size_t i = 0; i < fichas.size(); ++i) {
        std::cout << "  [" << i + 1 << "] " << fichas[i].titulo << '\n';
    }
    std::cout << '\n' << texto("  Lições com prática", "  Lessons with practice") << '\n';
    for (std::size_t i = 0; i < praticas.size(); ++i) {
        std::cout << "  [" << fichas.size() + i + 1 << "] " << praticas[i].titulo << '\n';
    }
    std::cout << texto("  Escolha uma ficha. Enter ou voltar fecha o caderno.\n",
                       "  Pick a card. Enter or back closes the notebook.\n");
}

void demonstrar(Partida& p, const FichaSql& ficha) {
    try {
        const auto demonstra = ficha.prepararMissao();
        Laboratorio laboratorio(p.conexao, demonstra);
        const auto tentativa = laboratorio.executar(ficha.exemplo);
        for (const auto& resultado : tentativa.resultados) {
            tabela(p.terminal, resultado);
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  Falha no exemplo: ", "  Example failed: ") << limpo(erro.what()) << '\n';
    }
}

// Comandos com barra da prática. Devolve false quando o jogador pede para voltar.
bool comandoDaPratica(Partida& p, const FichaSql& ficha, const Missao& missao, Laboratorio& laboratorio,
                      std::string_view cmd) {
    if (atende("/voltar|/back", cmd)) {
        return false;
    }
    if (atende("/dados|/data", cmd)) {
        for (const auto& nome : laboratorio.tabelas()) {
            std::cout << '\n' << limpo(nome) << '\n';
            tabela(p.terminal, laboratorio.amostra(nome));
        }
    } else if (atende("/dica|/hint", cmd)) {
        p.terminal.paragrafo(ficha.dica);
    } else if (atende("/modelo|/solution", cmd)) {
        std::cout << '\n' << missao.exemplo << '\n';
    } else if (atende("/expandir|/expand|/x", cmd)) {
        p.modoExpandido = !p.modoExpandido;
        std::cout << (p.modoExpandido
            ? texto("  Exibição vertical ativada (/expandir volta à grade).\n",
                    "  Expanded vertical view enabled (/expand switches back to grid).\n")
            : texto("  Exibição em grade ativada.\n", "  Grid view enabled.\n"));
    } else {
        std::cout << texto("  Use /dados, /dica, /modelo, /expandir ou /voltar.\n",
                           "  Use /data, /hint, /solution, /expand or /back.\n");
    }
    return true;
}

void praticar(Partida& p, const FichaSql& ficha) {
    try {
        const auto missao = ficha.prepararMissao(true);
        Laboratorio laboratorio(p.conexao, missao);
        EscopoCatalogo escopoCatalogo(p.terminal, [&] { return laboratorio.catalogo(); });
        p.terminal.titulo(ficha.titulo);
        p.terminal.paragrafo(ficha.objetivo);
        std::cout << texto("  Envie SQL com ; no fim ou uma linha vazia. /dados inspeciona as tabelas.\n"
                           "  /dica dá uma pista. /modelo mostra a solução. /voltar retorna ao caderno.\n",
                           "  Finish SQL with ; or an empty line. /data inspects the tables.\n"
                           "  /hint offers a clue. /solution shows a solution. /back returns to the notebook.\n");
        while (const auto linha = lerInstrucaoSql(p.terminal, EnvioSql::pratica)) {
            const auto sql = aparar(*linha);
            if (sql.empty()) {
                continue;
            }
            if (sql.starts_with('/')) {
                if (!comandoDaPratica(p, ficha, missao, laboratorio, minusculas(sql))) {
                    return;
                }
            } else if (sql.size() > limiteSql || sql.find('\0') != sql.npos) {
                std::cout << texto("  Use até 64 KiB de texto SQL por envio.\n",
                                   "  Submit at most 64 KiB of SQL text.\n");
            } else {
                const auto tentativa = laboratorio.executar(sql);
                OpcoesGrade opcoes;
                opcoes.expandido = p.modoExpandido;
                mostrarTentativa(p.terminal, tentativa, opcoes);
                if (tentativa.venceu) {
                    std::cout << texto("  Exercício concluído.\n", "  Exercise complete.\n");
                    return;
                }
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  Falha na prática: ", "  Exercise failed: ") << limpo(erro.what()) << '\n';
    }
}

const FichaSql* escolher(std::span<const FichaSql> fichas, std::span<const FichaSql> praticas, std::string_view cmd) {
    std::size_t numero = 0;
    const auto fim = cmd.data() + cmd.size();
    const auto leitura = std::from_chars(cmd.data(), fim, numero);
    if (leitura.ec != std::errc{} || leitura.ptr != fim || numero == 0 || numero > fichas.size() + praticas.size()) {
        return nullptr;
    }
    return numero <= fichas.size() ? &fichas[numero - 1] : &praticas[numero - fichas.size() - 1];
}

void abrirFicha(const Partida& p, const FichaSql& ficha) {
    p.terminal.titulo(ficha.titulo);
    p.terminal.paragrafo(ficha.ideia);
    std::cout << '\n' << ficha.exemplo << "\n\n"
              << texto("  r roda o exemplo sem contar tentativa. m lista as fichas.",
                       "  r runs the example without counting an attempt. m lists the cards.");
    if (ficha.pratica) {
        std::cout << texto(" p abre o exercício.", " p opens the exercise.");
    }
    std::cout << '\n';
}
}

void guiaSql(Partida& p) {
    if (p.semAjudas()) {
        avisarSemAjuda(p);
        return;
    }
    const auto fichas = fichasSql();
    const auto praticas = fichasDePraticaSql();
    listarFichas(p, fichas, praticas);
    const FichaSql* aberta = nullptr;
    while (const auto linha = p.terminal.ler(texto("guia> ", "guide> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || atende("voltar|back", cmd)) {
            return;
        }
        if (atende("m|lista|list", cmd)) {
            listarFichas(p, fichas, praticas);
        } else if (aberta && atende("r|rodar|run", cmd)) {
            demonstrar(p, *aberta);
        } else if (aberta && aberta->pratica && atende("p|praticar|practice", cmd)) {
            praticar(p, *aberta);
        } else if (const auto ficha = escolher(fichas, praticas, cmd)) {
            aberta = ficha;
            abrirFicha(p, *ficha);
        } else {
            std::cout << texto("  Digite o número de uma ficha ou m para listar.\n",
                               "  Enter a card number or m for the list.\n");
        }
    }
}
