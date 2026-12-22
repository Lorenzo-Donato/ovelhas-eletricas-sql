#include "terminal/resultado.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {
// O que um iniciante precisa saber sobre os erros mais comuns do PostgreSQL, por SQLSTATE.
std::string explicarErro(std::string_view codigo, std::string_view detalhe) {
    if (codigo == "57014") {
        const auto textoBaixo = minusculas(std::string(detalhe));
        if (textoBaixo.find("statement timeout") != textoBaixo.npos
            || textoBaixo.find("tempo limite") != textoBaixo.npos) {
            return mensagem("O PostgreSQL encerrou a instrução pelo limite de tempo (statement_timeout). Confira junções sem condição ou recursões sem parada.",
                            "PostgreSQL stopped the statement due to statement_timeout. Check for missing join conditions or non-terminating recursion.");
        }
        if (textoBaixo.find("user request") != textoBaixo.npos
            || textoBaixo.find("solicitação do usuário") != textoBaixo.npos
            || textoBaixo.find("pedido do usuário") != textoBaixo.npos) {
            return mensagem("A instrução foi cancelada pelo usuário. A bancada continua pronta para o próximo comando.",
                            "The statement was canceled at the user's request. The workbench is ready for the next command.");
        }
        return mensagem("O PostgreSQL interrompeu a instrução. Em uma recursão, confira a condição de parada.",
                        "PostgreSQL stopped the statement. For a recursive query, check the stopping condition.");
    }
    struct Explicacao {
        std::string_view codigo, pt, en;
    };
    static constexpr Explicacao explicacoes[] = {
        {"42601", "Confira vírgulas, parênteses e a ordem das cláusulas: SELECT, FROM, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT.",
                  "Check commas, parentheses and clause order: SELECT, FROM, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT."},
        {"42P01", "/relacoes lista as tabelas e views da bancada.", "/relations lists the workbench's tables and views."},
        {"42703", "/esquema nome mostra as colunas da relação. Textos vão entre aspas simples; aspas duplas são nomes.",
                  "/schema name shows a relation's columns. Text values use single quotes; double quotes are for names."},
        {"42803", "Com GROUP BY ou uma agregação, cada coluna do SELECT precisa estar no GROUP BY ou dentro de COUNT, SUM, AVG...",
                  "With GROUP BY or an aggregate, every SELECT column must be in GROUP BY or inside COUNT, SUM, AVG..."},
        {"42702", "Essa coluna existe em mais de uma tabela da consulta. Escreva tabela.coluna ou apelido.coluna.",
                  "That column exists in more than one table in the query. Write table.column or alias.column."},
        {"42883", "Confira o nome da função e os tipos dos argumentos. Comparar texto com número também cai aqui.",
                  "Check the function name and argument types. Comparing text with a number also lands here."},
        {"42804", "O tipo de um valor não combina com o lugar onde ele foi usado.", "A value's type doesn't match where it is used."},
        {"42809", "A operação foi usada no tipo errado de objeto (por exemplo, tabela em vez de visão ou função).",
                  "That operation was used on the wrong kind of object (for example, a table instead of a view or function)."},
        {"42P10", "Com SELECT DISTINCT, toda expressão do ORDER BY também precisa aparecer na lista do SELECT.",
                  "With SELECT DISTINCT, every ORDER BY expression must also appear in the SELECT list."},
        {"42P18", "O PostgreSQL não conseguiu deduzir o tipo de um valor; indique-o explicitamente com ::tipo.",
                  "PostgreSQL could not deduce a value's data type; specify it explicitly with ::type."},
        {"22P02", "Um valor não pôde ser lido como o tipo da coluna. Textos vão entre aspas simples.",
                  "A value couldn't be read as the column's type. Text values use single quotes."},
        {"22P06", "Uso não padrão de barra invertida em texto. Prefira aspas dobradas ('') ou literais E'...' com standard_conforming_strings = on.",
                  "Nonstandard backslash escape in a string literal. Prefer doubled quotes ('') or E'...' literals with standard_conforming_strings = on."},
        {"22021", "Sequência de bytes inválida para a codificação UTF-8 do banco.",
                  "Invalid byte sequence for the database UTF-8 encoding."},
        {"22012", "Divisão por zero. Use NULLIF(divisor, 0) para devolver NULL quando o denominador for zero.",
                  "Division by zero. Use NULLIF(divisor, 0) to return NULL when the denominator is zero."},
        {"22003", "Valor numérico fora da faixa do tipo. Tipos como bigint ou numeric comportam números maiores que integer.",
                  "Numeric value out of range. Types like bigint or numeric hold larger values than integer."},
        {"22001", "O texto ultrapassa o tamanho máximo declarado na coluna.",
                  "The text is longer than the column's declared maximum length."},
        {"22007", "Formato de data ou hora inválido. Prefira o padrão ISO, como '2142-05-18 21:15:00'.",
                  "Invalid date or time format. Prefer ISO format, such as '2142-05-18 21:15:00'."},
        {"22008", "Valor de data ou hora fora do calendário (confira mês, dia e fuso).",
                  "Date or time field out of range (check month, day, and time zone)."},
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
        {"40001", "Conflito de serialização: outra transação concorrente alterou os dados. Desfaça com ROLLBACK e tente de novo.",
                  "Serialization failure: a concurrent transaction modified the data. Issue ROLLBACK and retry."},
        {"40P01", "Deadlock detectado: duas sessões esperavam bloqueios uma da outra e o PostgreSQL interrompeu o ciclo.",
                  "Deadlock detected: two sessions waited on each other's locks and PostgreSQL broke the cycle."},
        {"55P03", "O bloqueio pedido não ficou livre a tempo (lock_timeout ou NOWAIT).",
                  "The requested lock was not available in time (lock_timeout or NOWAIT)."},
        {"53100", "Espaço temporário esgotado na operação.", "Temporary disk space exhausted during the operation."},
        {"53200", "Memória insuficiente para concluir a operação. Filtre ou reduza o volume intermediário.",
                  "Out of memory for this operation. Filter or reduce intermediate rows."},
        {"53400", "Limite de configuração atingido (como temp_file_limit de 64 MB). Evite cruzamentos sem condição de junção.",
                  "Configuration limit exceeded (such as the 64 MB temp_file_limit). Check for missing join conditions."},
        {"25001", "Esta configuração de transação precisa ser definida antes da primeira consulta da transação.",
                  "This transaction setting must be set before the first query in the transaction."},
        {"25006", "Esta missão é só de leitura: escreva uma consulta, sem alterar dados.",
                  "This mission is read-only: write a query without changing data."},
        {"08000", "Falha de conexão com o PostgreSQL. Volte ao mapa e reabra a bancada para reconectar.",
                  "PostgreSQL connection failure. Return to the map and reopen the console to reconnect."},
        {"08003", "A conexão com o PostgreSQL não está ativa. Volte ao mapa e reabra a bancada.",
                  "The PostgreSQL connection is not active. Return to the map and reopen the console."},
        {"08006", "A conexão com o PostgreSQL foi encerrada. Volte ao mapa e reabra a bancada.",
                  "The PostgreSQL connection was closed. Return to the map and reopen the console."},
        {"57P01", "A sessão do PostgreSQL foi encerrada pelo servidor. Volte ao mapa para abrir outra bancada.",
                  "The PostgreSQL session was terminated by the server. Return to the map to open a fresh console."},
        {"57P02", "O servidor PostgreSQL reiniciou após uma falha interna. Volte ao mapa e reabra a bancada.",
                  "The PostgreSQL server restarted after an internal crash. Return to the map and reopen the console."},
        {"57P03", "O PostgreSQL ainda não está aceitando conexões. Aguarde um instante e tente de novo.",
                  "PostgreSQL is not accepting connections yet. Wait a moment and try again."},
    };
    const auto it = std::ranges::find(explicacoes, codigo, &Explicacao::codigo);
    return it == std::end(explicacoes) ? std::string{} : mensagem(it->pt, it->en);
}

std::string formatarCelula(const Celula& celula) {
    if (!celula.has_value()) {
        return "<NULL>";
    }
    if (celula->empty()) {
        return "\"\"";
    }
    return limpo(*celula);
}

std::string formatarDuracao(double duracaoMs) {
    if (duracaoMs <= 0.0) {
        return {};
    }
    if (duracaoMs < 100.0) {
        const auto decimos = std::max(1L, std::lround(duracaoMs * 10.0));
        return " · " + std::to_string(decimos / 10) + "." + std::to_string(decimos % 10) + " ms";
    }
    return " · " + std::to_string(std::lround(duracaoMs)) + " ms";
}

void mostrarPosicaoErro(const Terminal& terminal, const Resultado& r) {
    if (r.posicaoErro <= 0 || r.sqlOriginal.empty()) {
        return;
    }
    const std::string_view sql(r.sqlOriginal);
    int caractere = 0;
    int numeroLinha = 1;
    std::size_t inicioLinha = 0;
    std::size_t byteAlvo = sql.npos;
    for (std::size_t i = 0; i < sql.size(); ++i) {
        if ((static_cast<unsigned char>(sql[i]) & 0xc0) != 0x80) {
            ++caractere;
            if (caractere == r.posicaoErro) {
                byteAlvo = i;
                break;
            }
        }
        if (sql[i] == '\n') {
            ++numeroLinha;
            inicioLinha = i + 1;
        }
    }
    if (byteAlvo == sql.npos && r.posicaoErro == caractere + 1) {
        byteAlvo = sql.size();
    }
    if (byteAlvo == sql.npos || inicioLinha > sql.size()) {
        return;
    }
    auto fimLinha = sql.find('\n', inicioLinha);
    if (fimLinha == sql.npos) {
        fimLinha = sql.size();
    }
    auto linhaBruta = sql.substr(inicioLinha, fimLinha - inicioLinha);
    if (!linhaBruta.empty() && linhaBruta.back() == '\r') {
        linhaBruta.remove_suffix(1);
    }
    if (linhaBruta.empty()) {
        return;
    }
    const auto bytesAntes = std::min(byteAlvo - inicioLinha, linhaBruta.size());
    const std::string prefixoRotulo = sql.find('\n') != sql.npos
        ? (mensagem("  Linha ", "  Line ") + std::to_string(numeroLinha) + ": ")
        : "  ";
    const auto linhaLimpa = limpo(linhaBruta);
    const auto colunaAlvo = largura(limpo(linhaBruta.substr(0, bytesAntes)));
    const auto disponivel = static_cast<std::size_t>(std::max(30, terminal.colunas() - 2));
    const auto larguraPrefixo = largura(prefixoRotulo);
    const auto orcamento = disponivel > larguraPrefixo + 8 ? disponivel - larguraPrefixo : std::size_t{24};

    if (largura(linhaLimpa) <= orcamento) {
        std::cout << terminal.cor(prefixoRotulo, "2") << linhaLimpa << '\n'
                  << std::string(larguraPrefixo + colunaAlvo, ' ') << terminal.cor("^", "1;93") << '\n';
        return;
    }
    // Recorta uma janela horizontal centrada na posição do erro quando a linha é longa demais.
    const std::size_t recuo = colunaAlvo > orcamento / 2 ? colunaAlvo - orcamento / 2 : 0;
    std::size_t col = 0;
    std::size_t byteIni = 0;
    while (byteIni < linhaLimpa.size() && col < recuo) {
        const auto c = static_cast<unsigned char>(linhaLimpa[byteIni]);
        if ((c & 0xc0) != 0x80) {
            ++col;
        }
        ++byteIni;
    }
    while (byteIni < linhaLimpa.size() && (static_cast<unsigned char>(linhaLimpa[byteIni]) & 0xc0) == 0x80) {
        ++byteIni;
    }
    const auto trecho = cortar(std::string_view(linhaLimpa).substr(byteIni), orcamento);
    const auto deslocado = colunaAlvo >= col ? colunaAlvo - col : 0;
    std::cout << terminal.cor(prefixoRotulo, "2") << trecho << '\n'
              << std::string(larguraPrefixo + std::min(deslocado, orcamento), ' ') << terminal.cor("^", "1;93") << '\n';
}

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
    mostrarPosicaoErro(terminal, r);
    if (!r.sugestao.empty()) {
        std::cout << "  " << terminal.cor(limpo(r.sugestao), "1;93") << '\n';
    }
    if (const auto explicacao = explicarErro(r.codigo, r.erro); !explicacao.empty()) {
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

void imprimirRodapeLinhas(const Resultado& r, std::size_t inicio, std::size_t fim,
                          bool colunasCortadas, bool sugerirMais) {
    std::cout << "  " << r.total << (r.total == 1 ? texto(" linha", " row") : texto(" linhas", " rows"));
    const auto totalLinhas = static_cast<std::size_t>(std::max(0, r.total));
    if (inicio > 0 && inicio < fim) {
        std::cout << " (" << (inicio + 1) << "-" << fim;
        if (fim < totalLinhas && sugerirMais) {
            std::cout << texto(" · /mais", " · /more");
        }
        std::cout << ")";
    } else if (fim < totalLinhas || colunasCortadas) {
        if (fim < totalLinhas && sugerirMais) {
            std::cout << texto(" (prévia · /mais)", " (preview · /more)");
        } else {
            std::cout << texto(" (prévia)", " (preview)");
        }
    }
    std::cout << formatarDuracao(r.duracaoMs) << '\n';
}

void mostrarExpandido(const Terminal& terminal, const Resultado& r, const OpcoesGrade& opcoes) {
    const auto inicio = std::min(opcoes.deslocamento, r.linhas.size());
    const auto fim = std::min(r.linhas.size(), inicio + opcoes.limiteLinhas);
    const auto larguraDisponivel = static_cast<std::size_t>(std::max(24, terminal.colunas() - 1));
    const auto maxRotulo = std::max<std::size_t>(8, larguraDisponivel / 3);

    std::vector<std::string> rotulos;
    rotulos.reserve(r.colunas.size());
    std::size_t larguraColuna = 0;
    for (const auto& col : r.colunas) {
        rotulos.push_back(cortar(limpo(col), maxRotulo));
        larguraColuna = std::max(larguraColuna, largura(rotulos.back()));
    }
    const auto maxValor = larguraDisponivel > larguraColuna + 6 ? larguraDisponivel - larguraColuna - 5 : std::size_t{16};

    for (std::size_t j = inicio; j < fim; ++j) {
        const std::string cabecalho = std::string("-[ ") + texto("Registro ", "Record ").data()
                                      + std::to_string(j + 1) + " ]";
        const auto tracos = larguraDisponivel > largura(cabecalho) ? larguraDisponivel - largura(cabecalho) : std::size_t{3};
        std::cout << cabecalho << std::string(tracos, '-') << '\n';
        for (std::size_t i = 0; i < r.colunas.size(); ++i) {
            const auto valor = i < r.linhas[j].size() ? cortar(formatarCelula(r.linhas[j][i]), maxValor) : std::string{"<NULL>"};
            std::cout << rotulos[i] << std::string(larguraColuna - largura(rotulos[i]), ' ')
                      << " | " << valor << '\n';
        }
    }
    imprimirRodapeLinhas(r, inicio, fim, false, opcoes.sugerirMais);
}

// Uma grade no estilo do psql, ajustada à largura do terminal: até 10 colunas e 12 linhas por página.
void mostrarGrade(const Terminal& terminal, const Resultado& r, const OpcoesGrade& opcoes) {
    if (opcoes.expandido || terminal.colunas() < 24 || r.colunas.empty()) {
        mostrarExpandido(terminal, r, opcoes);
        return;
    }
    constexpr std::size_t maxColunas = 10;
    const auto larguraDisponivel = static_cast<std::size_t>(terminal.colunas() - 1);
    const auto ncols = std::max<std::size_t>(1, std::min({r.colunas.size(), maxColunas, larguraDisponivel / 8}));
    const auto maxCelula = std::min<std::size_t>(26, std::max<std::size_t>(4, larguraDisponivel / ncols - 3));
    const auto inicio = std::min(opcoes.deslocamento, r.linhas.size());
    const auto fim = std::min(r.linhas.size(), inicio + opcoes.limiteLinhas);
    const auto nlinhas = fim - inicio;
    std::vector<std::string> rotulos;
    std::vector<std::size_t> larguras;
    std::vector<std::vector<std::string>> linhas(nlinhas);
    for (std::size_t i = 0; i < ncols; ++i) {
        rotulos.push_back(cortar(limpo(r.colunas[i]), maxCelula));
        larguras.push_back(largura(rotulos.back()));
        for (std::size_t j = 0; j < nlinhas; ++j) {
            linhas[j].push_back(cortar(formatarCelula(r.linhas[inicio + j][i]), maxCelula));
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
    imprimirRodapeLinhas(r, inicio, fim, ncols < r.colunas.size(), opcoes.sugerirMais);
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
    OpcoesGrade opcoes;
    opcoes.explicar = explicar;
    tabela(terminal, r, opcoes);
}

void tabela(const Terminal& terminal, const Resultado& r, const OpcoesGrade& opcoes) {
    for (const auto& aviso : r.avisos) {
        std::cout << "  " << terminal.cor(limpo(aviso), "2") << '\n';
    }
    if (r.excedeuLimite) {
        std::cout << "  " << terminal.cor(limpo(r.erro), "1;91") << '\n';
    } else if (!r.erro.empty()) {
        mostrarErro(terminal, r, opcoes.explicar);
    } else if (r.colunas.empty()) {
        if (!r.comando.empty()) {
            std::cout << "  " << terminal.cor(limpo(r.comando), "92")
                      << terminal.cor(formatarDuracao(r.duracaoMs), "2") << '\n';
        }
    } else if (r.colunas.size() == 1 && r.colunas[0] == "QUERY PLAN") {
        mostrarPlano(r);
    } else {
        mostrarGrade(terminal, r, opcoes);
    }
}

void mostrarTentativa(const Terminal& terminal, const Tentativa& tentativa, const OpcoesGrade& opcoes) {
    for (const auto& resultado : tentativa.resultados) {
        tabela(terminal, resultado, opcoes);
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
    if (!tentativa.venceu && !tentativa.criterios.empty()) {
        for (const auto& item : tentativa.criterios) {
            const auto marca = item.ok ? terminal.cor("[ok]", "1;92") : terminal.cor("[ x]", "1;93");
            std::cout << "    " << marca << ' ' << limpo(item.nome) << '\n';
        }
    }
    for (const auto& falta : tentativa.pendencias) {
        std::cout << "  " << terminal.cor("» ", "93") << limpo(falta, true) << '\n';
    }
}
