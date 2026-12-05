#include "campanha/guia.hpp"
#include "jogo/partida.hpp"
#include "sql/laboratorio.hpp"
#include "terminal/resultado.hpp"

#include <charconv>
#include <iostream>

namespace {
void listarFichas(Partida& p, std::span<const FichaSql> fichas) {
    p.terminal.titulo(texto("Caderno SQL de Bolso", "SQL Pocket Notebook"));
    for (std::size_t i = 0; i < fichas.size(); ++i) {
        std::cout << "  [" << i + 1 << "] " << fichas[i].titulo << '\n';
    }
    std::cout << texto("  Escolha uma ficha. Enter ou voltar fecha o caderno.\n",
                       "  Pick a card. Enter or back closes the notebook.\n");
}

void demonstrar(Partida& p, const FichaSql& ficha) {
    try {
        Missao demonstra;
        demonstra.exemplo = ficha.exemplo;
        demonstra.consulta = true;
        Laboratorio laboratorio(p.conexao, demonstra);
        const auto tentativa = laboratorio.executar(ficha.exemplo);
        for (const auto& resultado : tentativa.resultados) {
            tabela(p.terminal, resultado);
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  Falha no exemplo: ", "  Example failed: ") << limpo(erro.what()) << '\n';
    }
}

const FichaSql* escolher(std::span<const FichaSql> fichas, std::string_view cmd) {
    std::size_t numero = 0;
    const auto fim = cmd.data() + cmd.size();
    const auto leitura = std::from_chars(cmd.data(), fim, numero);
    if (leitura.ec != std::errc{} || leitura.ptr != fim || numero == 0 || numero > fichas.size()) {
        return nullptr;
    }
    return &fichas[numero - 1];
}
}

void guiaSql(Partida& p) {
    if (p.jornada.dificil()) {
        avisarSemAjuda(p.jornada.dificuldade);
        return;
    }
    const auto fichas = fichasSql();
    listarFichas(p, fichas);
    const FichaSql* aberta = nullptr;
    while (const auto linha = p.terminal.ler(texto("guia> ", "guide> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "back") {
            return;
        }
        if (cmd == "m" || cmd == "lista" || cmd == "list") {
            listarFichas(p, fichas);
        } else if (aberta && (cmd == "r" || cmd == "rodar" || cmd == "run")) {
            demonstrar(p, *aberta);
        } else if (const auto ficha = escolher(fichas, cmd)) {
            aberta = ficha;
            p.terminal.titulo(ficha->titulo);
            p.terminal.paragrafo(ficha->ideia);
            std::cout << '\n' << ficha->exemplo << "\n\n"
                      << texto("  r roda o exemplo sem contar tentativa. m lista as fichas.\n",
                               "  r runs the example without counting an attempt. m lists the cards.\n");
        } else {
            std::cout << texto("  Digite o número de uma ficha ou m para listar.\n",
                               "  Enter a card number or m for the list.\n");
        }
    }
}
