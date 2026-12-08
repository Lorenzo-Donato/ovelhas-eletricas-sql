#include "jogo/comandos.hpp"
#include "campanha/guia.hpp"
#include "jogo/partida.hpp"
#include "jogo/sala_console.hpp"
#include "sql/laboratorio.hpp"
#include "nucleo/limites.hpp"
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
    std::cout << '\n' << texto("  [B] Boas Práticas SQL · caixa alta, quebras de linha, apelidos e clareza\n",
                               "  [B] SQL Best Practices · uppercase keywords, line breaks, aliases & clarity\n");
    std::cout << texto("  Escolha o número de uma ficha, B para Boas Práticas ou digite um termo (ex.: join, cte, null). Enter ou voltar fecha.\n",
                       "  Pick a card number, B for Best Practices, or type a keyword (e.g. join, cte, null). Enter or back closes.\n");
}

void mostrarBoasPraticas(const Partida& p) {
    p.terminal.titulo(texto("Boas Práticas SQL · Estilo, Legibilidade e Convenções",
                            "SQL Best Practices · Style, Readability & Conventions"));
    p.terminal.paragrafo(texto(
        "SQL não exige maiúsculas nem quebras de linha para rodar, mas consultas bem formatadas revelam imediatamente o grão dos dados, os filtros e a intenção de quem escreveu — sem depender de cores de editor.",
        "SQL does not require uppercase or line breaks to run, yet well-formatted queries immediately reveal data grain, filters, and intent — even without syntax highlighting."));
    std::cout << '\n' << p.terminal.cor(texto("  1. Por que comandos em CAIXA ALTA e identificadores em snake_case?",
                                              "  1. Why UPPERCASE keywords and lowercase snake_case identifiers?"), "1;96") << '\n';
    p.terminal.paragrafo(texto(
        "Escrever palavras-chave da linguagem em MAIÚSCULAS (SELECT, FROM, WHERE, JOIN, GROUP BY) e nomes de tabelas/colunas em minúsculas com sublinhado (ovelhas, setor_id, data_criacao) cria contraste visual imediato entre a estrutura do SQL e o domínio dos dados. Além disso, o PostgreSQL converte automaticamente identificadores sem aspas para minúsculas — evitar CamelCase dispensa aspas duplas (\"setorId\") em toda consulta.",
        "Writing SQL keywords in UPPERCASE (SELECT, FROM, WHERE, JOIN, GROUP BY) and table/column names in lowercase snake_case (sheep, sector_id, created_at) creates instant visual contrast between language structure and domain data. Moreover, PostgreSQL folds unquoted identifiers to lowercase automatically — sticking to snake_case avoids quoting (\"sectorId\") everywhere."), 4);

    std::cout << '\n' << p.terminal.cor(texto("  2. Por que e como quebrar linhas?",
                                              "  2. Why and how to break lines?"), "1;96") << '\n';
    p.terminal.paragrafo(texto(
        "Coloque cada cláusula principal (WITH, SELECT, FROM, JOIN, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT) no início de uma nova linha. Em consultas com várias colunas ou condições, quebre uma por linha e alinhe AND/OR: assim fica trivial ler o fluxo de cima para baixo, comentar um filtro durante testes e revisar diffs no Git.",
        "Start each major clause (WITH, SELECT, FROM, JOIN, WHERE, GROUP BY, HAVING, ORDER BY, LIMIT) on its own line. For multi-column projections or compound filters, place one item per line and align AND/OR: it makes top-to-bottom reading, temporary commenting, and Git diffs effortless."), 4);

    std::cout << '\n' << p.terminal.cor(texto("  3. Apelidos claros, qualificação e ponto e vírgula",
                                              "  3. Clear aliases, qualification & semicolons"), "1;96") << '\n';
    p.terminal.paragrafo(texto(
        "Em consultas com JOIN, qualifique colunas com apelidos legíveis (o.nome, s.setor) para eliminar ambiguidade; prefira listar colunas explicitamente em vez de SELECT * em código definitivo; dê apelidos descritivos com AS (AS total_carga) e encerre instruções com ponto e vírgula (;).",
        "In JOIN queries, qualify columns with clear aliases (s.name, d.sector) to prevent ambiguity; list columns explicitly instead of SELECT * in production code; give expressions descriptive AS aliases (AS total_charge) and terminate statements with a semicolon (;)."), 4);

    std::cout << '\n' << p.terminal.cor(texto("  4. Clareza que também ajuda o planejador",
                                              "  4. Clarity that also helps the query planner"), "1;96") << '\n';
    p.terminal.paragrafo(texto(
        "Use CTEs (WITH) para dividir raciocínios em etapas nomeadas; prefira NOT EXISTS a NOT IN quando houver risco de NULL; use intervalos semi-abertos (>= início AND < próximo_dia) em datas/timestamps; e mantenha colunas indexadas limpas no WHERE (ex.: carga < 10 em vez de carga + 0 < 10).",
        "Use CTEs (WITH) to split logic into named steps; prefer NOT EXISTS over NOT IN when NULLs may exist; use half-open intervals (>= start AND < next_day) for timestamps; and keep indexed columns bare in WHERE (e.g., charge < 10 instead of charge + 0 < 10)."), 4);

    std::cout << '\n' << p.terminal.cor(texto("  Exemplo comparativo", "  Before & After Example"), "1;97") << '\n'
              << texto(
                     "  Difícil de ler:\n"
                     "    select o.nome,s.nome,o.carga from ovelhas o join setores s on s.id=o.setor_id where o.carga<10 and s.ativo=true order by o.carga,o.nome;\n\n"
                     "  Limpo e legível:\n"
                     "    SELECT o.nome AS ovelha,\n"
                     "           s.nome AS setor,\n"
                     "           o.carga\n"
                     "    FROM ovelhas AS o\n"
                     "    JOIN setores AS s\n"
                     "      ON s.id = o.setor_id\n"
                     "    WHERE o.carga < 10\n"
                     "      AND s.ativo IS TRUE\n"
                     "    ORDER BY o.carga ASC,\n"
                     "             o.nome ASC;\n",
                     "  Hard to scan:\n"
                     "    select s.name,d.name,s.charge from sheep s join sectors d on d.id=s.sector_id where s.charge<10 and d.active=true order by s.charge,s.name;\n\n"
                     "  Clean & readable:\n"
                     "    SELECT s.name AS sheep,\n"
                     "           d.name AS sector,\n"
                     "           s.charge\n"
                     "    FROM sheep AS s\n"
                     "    JOIN sectors AS d\n"
                     "      ON d.id = s.sector_id\n"
                     "    WHERE s.charge < 10\n"
                     "      AND d.active IS TRUE\n"
                     "    ORDER BY s.charge ASC,\n"
                     "             s.name ASC;\n")
              << '\n' << texto("  m lista as fichas do caderno.\n", "  m lists the notebook cards.\n");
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
        EscopoCatalogo escopoCatalogo(p.terminal, [&] { return laboratorio.catalogo(); },
                                      [&] { return laboratorio.stringsConformes(); });
        p.terminal.titulo(ficha.titulo);
        p.terminal.paragrafo(ficha.objetivo);
        std::cout << texto("  Envie SQL com ; no fim ou uma linha vazia. /dados inspeciona as tabelas.\n"
                           "  /dica dá uma pista. /modelo mostra a solução. /voltar retorna ao caderno.\n",
                           "  Finish SQL with ; or an empty line. /data inspects the tables.\n"
                           "  /hint offers a clue. /solution shows a solution. /back returns to the notebook.\n");
        while (const auto linha = lerInstrucaoSql(p.terminal, EnvioSql::pratica, true, {},
                                                  laboratorio.stringsConformes())) {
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

const FichaSql* buscarFichas(const Partida& p, std::span<const FichaSql> fichas, std::span<const FichaSql> praticas,
                             std::string_view bruto) {
    auto termo = minusculas(aparar(bruto));
    for (const std::string_view prefixo : {"busca ", "buscar ", "search ", "find "}) {
        if (termo.starts_with(prefixo)) {
            termo = aparar(std::string_view(termo).substr(prefixo.size()));
            break;
        }
    }
    if (termo.size() < 2) {
        return nullptr;
    }
    std::vector<std::pair<std::size_t, const FichaSql*>> achadas;
    const auto testar = [&](std::size_t indice, const FichaSql& f) {
        const auto t = minusculas(std::string(f.titulo));
        const auto id = minusculas(std::string(f.ideia));
        const auto ex = minusculas(std::string(f.exemplo));
        const auto ob = minusculas(std::string(f.objetivo));
        if (t.find(termo) != std::string::npos || id.find(termo) != std::string::npos
            || ex.find(termo) != std::string::npos || ob.find(termo) != std::string::npos) {
            achadas.emplace_back(indice, &f);
        }
    };
    for (std::size_t i = 0; i < fichas.size(); ++i) {
        testar(i + 1, fichas[i]);
    }
    for (std::size_t i = 0; i < praticas.size(); ++i) {
        testar(fichas.size() + i + 1, praticas[i]);
    }
    if (achadas.empty()) {
        std::cout << texto("  Nenhuma ficha encontrada para «", "  No card matched “") << limpo(termo)
                  << texto("». Digite m para listar todas.\n", "”. Type m to list every card.\n");
        return nullptr;
    }
    if (achadas.size() == 1) {
        abrirFicha(p, *achadas.front().second);
        return achadas.front().second;
    }
    p.terminal.titulo(texto("Fichas encontradas", "Matching cards"));
    for (const auto& [numero, ficha] : achadas) {
        std::cout << "  [" << numero << "] " << ficha->titulo << '\n';
    }
    std::cout << texto("  Digite o número da ficha desejada ou outro termo de busca.\n",
                       "  Enter a card number to open it, or try another search term.\n");
    return nullptr;
}
}

void guiaSql(Partida& p, std::string_view inicial) {
    if (p.semAjudas()) {
        avisarSemAjuda(p);
        return;
    }
    const auto fichas = fichasSql();
    const auto praticas = fichasDePraticaSql();
    const FichaSql* aberta = nullptr;
    const auto consultaInicial = minusculas(aparar(inicial));
    if (consultaInicial.empty()) {
        listarFichas(p, fichas, praticas);
    } else if (atende("b|boas|boas-praticas|boas praticas|estilo|style|best|practices|best-practices|conventions", consultaInicial)) {
        mostrarBoasPraticas(p);
    } else if (const auto ficha = escolher(fichas, praticas, consultaInicial)) {
        aberta = ficha;
        abrirFicha(p, *ficha);
    } else {
        aberta = buscarFichas(p, fichas, praticas, consultaInicial);
    }
    while (const auto linha = p.terminal.ler(texto("guia> ", "guide> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || atende("voltar|back", cmd)) {
            return;
        }
        if (atende("m|lista|list", cmd)) {
            listarFichas(p, fichas, praticas);
        } else if (atende("b|boas|boas-praticas|boas praticas|estilo|style|best|practices|best-practices|conventions", cmd)) {
            aberta = nullptr;
            mostrarBoasPraticas(p);
        } else if (aberta && atende("r|rodar|run", cmd)) {
            demonstrar(p, *aberta);
        } else if (aberta && aberta->pratica && atende("p|praticar|practice", cmd)) {
            praticar(p, *aberta);
        } else if (const auto ficha = escolher(fichas, praticas, cmd)) {
            aberta = ficha;
            abrirFicha(p, *ficha);
        } else if (cmd.size() >= 2) {
            aberta = buscarFichas(p, fichas, praticas, cmd);
        } else {
            std::cout << texto("  Digite o número de uma ficha, um termo de busca ou m para listar.\n",
                               "  Enter a card number, a search keyword, or m for the list.\n");
        }
    }
}
