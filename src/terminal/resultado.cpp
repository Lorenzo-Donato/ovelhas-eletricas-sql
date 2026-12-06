#include "terminal/resultado.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <iostream>

namespace {
// O que um iniciante precisa saber sobre os erros mais comuns do PostgreSQL, por SQLSTATE.
std::string explicarErro(std::string_view codigo) {
    struct Explicacao {
        std::string_view codigo, pt, en;
    };
    static constexpr Explicacao explicacoes[] = {
        {"42601", "Confira vírgulas, parênteses e a ordem das cláusulas: SELECT, FROM, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT.",
                  "Check commas, parentheses and clause order: SELECT, FROM, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT."},
        {"42P01", "/dados mostra as tabelas disponíveis nesta sala.", "/data shows the tables available in this room."},
        {"42703", "/dados mostra as colunas de cada tabela. Textos vão entre aspas simples; aspas duplas são nomes.",
                  "/data shows each table's columns. Text values use single quotes; double quotes are for names."},
        {"42803", "Com GROUP BY ou uma agregação, cada coluna do SELECT precisa estar no GROUP BY ou dentro de COUNT, SUM, AVG...",
                  "With GROUP BY or an aggregate, every SELECT column must be in GROUP BY or inside COUNT, SUM, AVG..."},
        {"42702", "Essa coluna existe em mais de uma tabela da consulta. Escreva tabela.coluna ou apelido.coluna.",
                  "That column exists in more than one table in the query. Write table.column or alias.column."},
        {"42883", "Confira o nome da função e os tipos dos argumentos. Comparar texto com número também cai aqui.",
                  "Check the function name and argument types. Comparing text with a number also lands here."},
        {"42804", "O tipo de um valor não combina com o lugar onde ele foi usado.", "A value's type doesn't match where it is used."},
        {"22P02", "Um valor não pôde ser lido como o tipo da coluna. Textos vão entre aspas simples.",
                  "A value couldn't be read as the column's type. Text values use single quotes."},
        {"21000", "Uma subconsulta devolveu mais de uma linha onde só cabia um valor.",
                  "A subquery returned more than one row where only one value fits."},
        {"23505", "Esse valor já existe numa coluna UNIQUE ou PRIMARY KEY. ON CONFLICT trata duplicatas.",
                  "That value already exists in a UNIQUE or PRIMARY KEY column. ON CONFLICT handles duplicates."},
        {"23503", "A chave estrangeira exige que o valor exista na tabela referenciada (ou a linha ainda é referenciada).",
                  "The foreign key requires the value to exist in the referenced table (or the row is still referenced)."},
        {"23502", "Essa coluna é NOT NULL: informe um valor para ela.", "That column is NOT NULL: give it a value."},
        {"23514", "O valor não passa no CHECK da tabela.", "The value fails the table's CHECK constraint."},
        {"42501", "Sem permissão para isso. Se você usou SET ROLE, RESET ROLE devolve o seu papel.",
                  "Permission denied. If you used SET ROLE, RESET ROLE gives your own role back."},
        {"42P07", "Essa tabela já existe. /reiniciar restaura os dados iniciais da sala.",
                  "That table already exists. /reset restores the room's starting data."},
        {"42710", "Esse objeto já existe. /reiniciar restaura os dados iniciais da sala.",
                  "That object already exists. /reset restores the room's starting data."},
        {"25P01", "SAVEPOINT e ROLLBACK TO só funcionam dentro de BEGIN ... COMMIT.",
                  "SAVEPOINT and ROLLBACK TO only work inside BEGIN ... COMMIT."},
        {"3B001", "Esse SAVEPOINT não existe nesta transação. Confira o nome.",
                  "That SAVEPOINT doesn't exist in this transaction. Check the name."},
        {"25P02", "A transação falhou e ignora os próximos comandos. Use ROLLBACK ou ROLLBACK TO um SAVEPOINT.",
                  "The transaction failed and ignores further commands. Use ROLLBACK or ROLLBACK TO a SAVEPOINT."},
        {"57014", "O relógio interrompeu a instrução. Em uma recursão, confira a condição de parada.",
                  "The statement timed out. For a recursive query, check the stopping condition."},
        {"25006", "Esta missão é só de leitura: escreva uma consulta, sem alterar dados.",
                  "This mission is read-only: write a query without changing data."},
    };
    const auto it = std::ranges::find(explicacoes, codigo, &Explicacao::codigo);
    return it == std::end(explicacoes) ? std::string{} : mensagem(it->pt, it->en);
}
}

namespace {
void mostrarErro(const Terminal& terminal, const Resultado& r, bool explicar) {
    std::cout << terminal.cor(texto("O PostgreSQL respondeu", "PostgreSQL says"), "1;91") << '\n';
    std::string_view msg(r.erro);
    while (!msg.empty()) {
        const auto fim = msg.find('\n');
        std::cout << "  " << limpo(msg.substr(0, fim)) << '\n';
        if (fim == msg.npos) {
            break;
        }
        msg.remove_prefix(fim + 1);
    }
    if (!explicar) {
        return;
    }
    if (!r.sugestao.empty()) {
        std::cout << "  " << terminal.cor(r.sugestao, "1;93") << '\n';
    }
    if (const auto explicacao = explicarErro(r.codigo); !explicacao.empty()) {
        terminal.paragrafo(explicacao, 2);
    }
}

void mostrarPlano(const Resultado& r) {
    constexpr std::size_t maxLinhasPlano = 40;
    const auto nlinhas = std::min(r.linhas.size(), maxLinhasPlano);
    for (std::size_t i = 0; i < nlinhas; ++i) {
        std::cout << "  " << limpo(r.linhas[i].front().value_or("NULL")) << '\n';
    }
}

// Uma grade no estilo do psql, ajustada à largura do terminal: até 10 colunas e 12 linhas.
void mostrarGrade(const Terminal& terminal, const Resultado& r) {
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
    std::cout << "  " << r.total << (r.total == 1 ? texto(" linha", " row") : texto(" linhas", " rows"));
    if (nlinhas < static_cast<std::size_t>(r.total) || ncols < r.colunas.size()) {
        std::cout << texto(" (prévia)", " (preview)");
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
}

void tabela(const Terminal& terminal, const Resultado& r, bool explicar) {
    for (const auto& aviso : r.avisos) {
        std::cout << "  " << terminal.cor(limpo(aviso), "2") << '\n';
    }
    if (r.excedeuLimite) {
        std::cout << "  " << terminal.cor(r.erro, "1;91") << '\n';
    } else if (!r.erro.empty()) {
        mostrarErro(terminal, r, explicar);
    } else if (r.colunas.empty()) {
        if (!r.comando.empty()) {
            std::cout << "  " << terminal.cor(limpo(r.comando), "92") << '\n';
        }
    } else if (r.colunas.size() == 1 && r.colunas[0] == "QUERY PLAN") {
        mostrarPlano(r);
    } else {
        mostrarGrade(terminal, r);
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
