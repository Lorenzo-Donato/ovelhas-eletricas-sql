#include "terminal/resultado.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <iostream>

void tabela(const Terminal& terminal, const Resultado& r) {
    for (const auto& aviso : r.avisos) {
        std::cout << "  " << terminal.cor(limpo(aviso), "2") << '\n';
    }
    if (!r.erro.empty()) {
        std::cout << terminal.cor(mensagem("O PostgreSQL respondeu", "PostgreSQL says"), "1;91") << '\n';
        std::string_view msg(r.erro);
        while (!msg.empty()) {
            const auto fim = msg.find('\n');
            std::cout << "  " << limpo(msg.substr(0, fim)) << '\n';
            if (fim == msg.npos) {
                break;
            }
            msg.remove_prefix(fim + 1);
        }
        if (r.codigo == "42601") {
            std::cout << mensagem("  Confira vírgulas, parênteses e a ordem das cláusulas. Para várias linhas, use /editor.\n", "  Check commas, parentheses and clause order. Use /editor for multiple lines.\n");
        } else if (r.codigo == "42P01" || r.codigo == "42703") {
            std::cout << mensagem("  /dados mostra os nomes e as colunas disponíveis.\n", "  /data shows the available tables and columns.\n");
        } else if (r.codigo == "25P02") {
            std::cout << mensagem("  Use ROLLBACK ou volte a um SAVEPOINT antes de seguir.\n", "  Use ROLLBACK or roll back to a SAVEPOINT before continuing.\n");
        } else if (r.codigo == "57014") {
            std::cout << mensagem("  O relógio interrompeu a instrução. Em uma recursão, confira a condição de parada.\n", "  The statement timed out. For a recursive query, check the stopping condition.\n");
        }
        return;
    }
    if (r.colunas.empty()) {
        if (!r.comando.empty()) {
            std::cout << "  " << terminal.cor(limpo(r.comando), "92") << '\n';
        }
        return;
    }
    if (r.colunas.size() == 1 && r.colunas[0] == "QUERY PLAN") {
        for (const auto& linha : r.linhas) {
            std::cout << "  " << limpo(linha.front().value_or("NULL")) << '\n';
        }
        return;
    }

    constexpr std::size_t maxColunas = 10;
    constexpr std::size_t maxLinhas = 12;
    const auto larguraDisponivel = static_cast<std::size_t>(terminal.colunas() - 1);
    const auto ncols = std::min({r.colunas.size(), maxColunas, larguraDisponivel / 8});
    const auto maxCelula = std::min<std::size_t>(26, larguraDisponivel / ncols - 3);
    const auto nlinhas = std::min(r.linhas.size(), maxLinhas);
    std::vector<std::string> rotulos;
    std::vector<std::size_t> larguras;
    std::vector<std::vector<std::string>> linhas(nlinhas);
    for (std::size_t i = 0; i < ncols; ++i) {
        rotulos.push_back(cortar(limpo(r.colunas[i]), maxCelula));
        larguras.push_back(largura(rotulos.back()));
        for (std::size_t j = 0; j < nlinhas; ++j) {
            linhas[j].push_back(cortar(limpo(r.linhas[j][i].value_or("<NULL>")), maxCelula));
            larguras.back() = std::max(larguras.back(), largura(linhas[j].back()));
        }
    }
    const auto imprimir = [&](const auto& linha) {
        for (std::size_t i = 0; i < ncols; ++i) {
            std::cout << "| " << linha[i] << std::string(larguras[i] - largura(linha[i]), ' ') << ' ';
        }
        std::cout << "|\n";
    };
    imprimir(rotulos);
    for (const auto l : larguras) {
        std::cout << '+' << std::string(l + 2, '-');
    }
    std::cout << "+\n";
    for (const auto& linha : linhas) {
        imprimir(linha);
    }
    std::cout << "  " << r.total << (r.total == 1 ? mensagem(" linha", " row") : mensagem(" linhas", " rows"));
    if (nlinhas < static_cast<std::size_t>(r.total) || ncols < r.colunas.size()) {
        std::cout << mensagem(" (prévia)", " (preview)");
    }
    std::cout << '\n';
    // Em terminais estreitos os cabeçalhos são cortados; os nomes completos importam para escrever SQL.
    const bool cortado = ncols < r.colunas.size()
        || std::ranges::any_of(r.colunas.begin(), r.colunas.begin() + static_cast<std::ptrdiff_t>(ncols),
                               [&](const auto& c) { return largura(limpo(c)) > maxCelula; });
    if (cortado) {
        std::string nomes;
        for (const auto& c : r.colunas) {
            nomes += (nomes.empty() ? "" : ", ") + limpo(c);
        }
        terminal.paragrafo(mensagem("Colunas: ", "Columns: ") + nomes, 2);
    }
}

void mostrarTentativa(const Terminal& terminal, const Tentativa& tentativa) {
    for (const auto& resultado : tentativa.resultados) {
        tabela(terminal, resultado);
    }
    if (tentativa.medidor) {
        const auto& medida = *tentativa.medidor;
        constexpr int segmentos = 16;
        const auto acesos = medida.valor * segmentos / 100;
        std::string barra = "[";
        barra.append(acesos, '#').append(segmentos - acesos, '.') += ']';
        std::cout << "  " << terminal.cor(barra, tentativa.venceu ? "1;92" : "96")
                  << ' ' << medida.valor << "%  " << medida.criterio << '\n';
    }
    for (const auto& falta : tentativa.pendencias) {
        std::cout << "  " << terminal.cor("» ", "93") << falta << '\n';
    }
}
