#include "jogo/sala_console.hpp"
#include "campanha/arte.hpp"
#include "campanha/guia.hpp"
#include "jogo/painel.hpp"
#include "jogo/comandos.hpp"
#include "i18n/idioma.hpp"

#include "sql/estrategias.hpp"
#include "sql/etapas.hpp"
#include "sql/tokenizacao.hpp"
#include "terminal/editor.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <iostream>
#include <utility>

namespace {
// Nomes seguidos de '(' na descrição da missão, como "ovelhas(id, nome)".
std::vector<std::string> tabelasCitadas(std::string_view dados) {
    std::vector<std::string> nomes;
    for (std::size_t i = 0; i < dados.size(); ++i) {
        if (dados[i] != '(') {
            continue;
        }
        auto inicio = i;
        while (inicio > 0 && (std::isalnum(static_cast<unsigned char>(dados[inicio - 1])) || dados[inicio - 1] == '_')) {
            --inicio;
        }
        if (inicio < i) {
            nomes.emplace_back(dados.substr(inicio, i - inicio));
        }
    }
    return nomes;
}

std::string_view tipoDaRelacao(char tipo) {
    switch (tipo) {
        case 'v': return "VIEW";
        case 'm': return texto("VIEW MATERIALIZADA", "MATERIALIZED VIEW");
        case 'p': return texto("TABELA PARTICIONADA", "PARTITIONED TABLE");
        default: return texto("TABELA", "TABLE");
    }
}

void rotularRelacao(const TabelaCatalogo& relacao) {
    std::cout << "  [" << tipoDaRelacao(relacao.tipo) << "] " << limpo(relacao.nome) << '\n';
}

void listarRelacoes(Partida& p, const std::vector<TabelaCatalogo>& relacoes) {
    if (relacoes.empty()) {
        p.terminal.paragrafo(texto("Nenhuma relação para consultar nesta bancada.", "No relations to query in this workbench."));
        return;
    }
    p.terminal.titulo(texto("Relações disponíveis", "Available relations"));
    for (const auto& relacao : relacoes) {
        rotularRelacao(relacao);
    }
    p.terminal.paragrafo(texto("Use /dados nome para ver a estrutura e uma amostra de uma relação.",
                              "Use /data name to see a relation's structure and a sample."), 2);
}

void exibirRelacao(Partida& p, Laboratorio& lab, const TabelaCatalogo& relacao, bool estrutura, bool amostra, std::size_t pagina = 1) {
    OpcoesGrade opcoes;
    opcoes.expandido = p.modoExpandido;
    std::cout << '\n';
    rotularRelacao(relacao);
    if (estrutura) {
        const auto [colunas, chaves] = lab.esquemaDaRelacao(relacao.nome);
        tabela(p.terminal, colunas, opcoes);
        if (!chaves.linhas.empty() || !chaves.erro.empty()) {
            tabela(p.terminal, chaves, opcoes);
        }
    }
    if (amostra) {
        const auto r = lab.amostra(relacao.nome, pagina);
        if (!r.comando.empty()) {
            std::cout << '\n' << limpo(r.comando) << '\n';
        }
        tabela(p.terminal, r, opcoes);
    }
}

std::pair<std::string_view, std::size_t> separarRelacaoEPagina(std::string_view argumento) {
    const auto espaco = argumento.find_first_of(" \t");
    if (espaco == argumento.npos) {
        return {argumento, 1};
    }
    const auto nome = argumento.substr(0, espaco);
    const auto resto = aparar(argumento.substr(espaco + 1));
    std::size_t pagina = 1;
    const auto conv = std::from_chars(resto.data(), resto.data() + resto.size(), pagina);
    if (conv.ec != std::errc{} || conv.ptr != resto.data() + resto.size() || pagina == 0) {
        return {argumento, 1};
    }
    return {nome, pagina};
}

void mostrarDados(Partida& p, BancadaSql& b, std::string_view argumento, bool amostrar) {
    auto& lab = b.laboratorio();
    const auto relacoes = lab.relacoes();
    const auto [alvo, pagina] = amostrar ? separarRelacaoEPagina(argumento) : std::pair{argumento, std::size_t{1}};
    const auto normalizado = minusculas(std::string(alvo));
    const bool tudo = normalizado == "tudo" || normalizado == "all";
    if (!alvo.empty() && !tudo) {
        auto relacao = std::ranges::find(relacoes, alvo, &TabelaCatalogo::nome);
        if (relacao == relacoes.end()) {
            relacao = std::ranges::find(relacoes, normalizado, &TabelaCatalogo::nome);
        }
        if (relacao != relacoes.end()) {
            exibirRelacao(p, lab, *relacao, pagina == 1, amostrar, pagina);
        } else {
            p.terminal.paragrafo(mensagem("Relação desconhecida nesta bancada: ", "Unknown relation in this workbench: ") + limpo(alvo));
            listarRelacoes(p, relacoes);
        }
        return;
    }
    if (amostrar && !b.missao().dados.empty()) {
        std::cout << '\n' << b.missao().dados << '\n';
    }
    listarRelacoes(p, relacoes);
    const auto citadas = tabelasCitadas(b.missao().dados);
    const bool citaRelacao = std::ranges::any_of(relacoes, [&](const auto& r) {
        return std::ranges::find(citadas, r.nome) != citadas.end();
    });
    for (const auto& relacao : relacoes) {
        if (!amostrar || tudo || !citaRelacao || std::ranges::find(citadas, relacao.nome) != citadas.end()) {
            exibirRelacao(p, lab, relacao, !amostrar, amostrar);
        }
    }
}

void imprimirEtapa(int& passo, std::string_view rotulo, std::string_view valor) {
    if (!valor.empty()) {
        std::cout << "  " << ++passo << ". " << rotulo << ": " << limpo(valor) << '\n';
    }
}

FluxoSala mostrarEtapas(Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
    const std::string sql = argumento.empty() ? b.rascunho().ultimoEnvio : std::string(argumento);
    if (sql.empty()) {
        p.terminal.paragrafo(texto("Envie uma consulta primeiro (ou digite /etapas SELECT ...) para inspecionar as etapas intermediárias.",
                                   "Run a query first (or type /steps SELECT ...) to inspect intermediate stages."));
        return FluxoSala::seguir;
    }
    const auto etapas = analisarEtapasSql(sql, b.laboratorio().stringsConformes());
    if (!etapas.valida()) {
        p.terminal.paragrafo(etapas.limitacao.empty()
            ? texto("Não foi possível decompor esta consulta com segurança.",
                    "Could not safely decompose this query.")
            : std::string_view(etapas.limitacao));
        return FluxoSala::seguir;
    }
    p.terminal.titulo(texto("Etapas lógicas da consulta", "Logical query stages"));
    int passo = 0;
    if (!etapas.withPrefixo.empty()) {
        std::cout << "  " << ++passo << ". "
                  << (etapas.cteRecursiva ? texto("WITH RECURSIVE (CTE recursiva)", "WITH RECURSIVE (recursive CTE)")
                                          : texto("WITH (CTEs preparatórias)", "WITH (preparatory CTEs)"))
                  << '\n';
    }
    imprimirEtapa(passo, "FROM / JOIN", etapas.fromTrecho);
    imprimirEtapa(passo, "WHERE", etapas.whereTrecho);
    if (!etapas.groupByTrecho.empty()) {
        imprimirEtapa(passo, "GROUP BY", etapas.groupByTrecho);
        p.terminal.paragrafo(texto("Granularidade: cada linha após o GROUP BY representa uma combinação única de (" + etapas.groupByTrecho + "). É exatamente essa a unidade pedida?",
                                   "Granularity: each row after GROUP BY represents one unique combination of (" + etapas.groupByTrecho + "). Is that the unit requested?"), 4);
    }
    imprimirEtapa(passo, "HAVING", etapas.havingTrecho);
    imprimirEtapa(passo, etapas.temJanela ? "SELECT + OVER" : "SELECT", etapas.selectTrecho);
    if (etapas.temDistinct) {
        std::cout << "  " << ++passo << ". "
                  << (etapas.distinctOnTrecho.empty()
                          ? std::string("DISTINCT")
                          : "DISTINCT ON (" + limpo(etapas.distinctOnTrecho) + ")")
                  << '\n';
    }
    if (!etapas.operacaoConjunto.empty()) {
        std::cout << "  " << ++passo << ". " << limpo(etapas.operacaoConjunto) << " ("
                  << etapas.ramosConjunto << texto(" ramos combinados)\n", " combined branches)\n");
        p.terminal.paragrafo(texto("Cada ramo SELECT é avaliado antes da operação de conjunto; a prévia pré-agrupamento é omitida em consultas compostas para não induzir uma leitura parcial.",
                                   "Each SELECT branch runs before the set operation; the pre-group preview is omitted for compound set queries to avoid misleading partial previews."), 4);
    }
    imprimirEtapa(passo, "ORDER BY", etapas.orderByTrecho);
    imprimirEtapa(passo, "LIMIT / FETCH", etapas.limitTrecho);
    imprimirEtapa(passo, "OFFSET", etapas.offsetTrecho);
    if (etapas.podePrever()) {
        const auto previa = b.laboratorio().previaConsulta(etapas.sqlPreAgrupamento());
        if (previa.erro.empty() && !previa.colunas.empty()) {
            std::cout << '\n' << p.terminal.cor(texto("Prévia intermediária (linhas após FROM/WHERE, antes de agrupar/projetar, até 6):",
                                                      "Intermediate preview (rows after FROM/WHERE, before grouping/projection, up to 6):"), "1;96") << '\n';
            OpcoesGrade opcoes;
            opcoes.expandido = p.modoExpandido;
            tabela(p.terminal, previa, opcoes);
        }
    }
    return FluxoSala::seguir;
}

bool bloquearDicaPorDificuldade(Partida& p, BancadaSql& b) {
    if (p.dificuldade() == Dificuldade::pesadelo
        || (p.dificuldadeDoDesafio && *p.dificuldadeDoDesafio != Dificuldade::normal)) {
        avisarSemAjuda(p);
        return true;
    }
    if (p.dificuldade() == Dificuldade::dificil && b.estatistica().dicas >= 1) {
        p.terminal.paragrafo(texto("No modo Difícil há apenas 1 dica conceitual por exercício. Use /dados, /esquema ou /guia para investigar.",
                                   "Hard mode allows only 1 conceptual hint per exercise. Use /data, /schema, or /guide to investigate."));
        return true;
    }
    return false;
}

using ComandoDaSala = Comando<FluxoSala, Partida&, BancadaSql&, std::string_view, std::string_view>;

FluxoSala seguir() {
    return FluxoSala::seguir;
}

void mostrarModelo(Partida& p, const Missao& m) {
    // Uma linha em branco separa o SQL da explicação, para que copiar o modelo não leve o texto junto.
    std::cout << '\n' << m.exemplo << "\n\n";
    p.terminal.paragrafo(m.explicacaoDoModelo.empty() ? m.dica : m.explicacaoDoModelo);
}

FluxoSala mostrarExplicacaoVitoria(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    if (b.estatistica().acertos == 0) {
        p.terminal.paragrafo(texto("Conclua o objetivo para liberar a explicação.", "Clear the objective to unlock its explanation."));
        return seguir();
    }
    const auto& m = b.missao();
    const bool conformes = b.laboratorio().stringsConformes();
    const auto& solucao = b.rascunho().solucaoAprovada;
    p.terminal.titulo(texto("Revisão do objetivo", "Objective review"));
    p.terminal.paragrafo(m.objetivo);
    if (!solucao.empty()) {
        p.terminal.titulo(texto("Como sua solução funcionou", "How your solution worked"));
        std::cout << '\n' << limpo(solucao, true) << '\n';
        const auto analise = explicarSolucaoJogador(solucao, m.exemplo, m.consulta, conformes);
        p.terminal.paragrafo(analise.resumo);
        for (const auto& op : analise.operacoes) {
            p.terminal.paragrafo("• " + op, 2);
        }
        for (const auto& dest : analise.destaques) {
            p.terminal.paragrafo("★ " + dest, 2);
        }
    } else {
        p.terminal.paragrafo(texto(
            "Esta missão foi concluída antes de o save registrar a solução aprovada. Resolva novamente para analisar o seu SQL aprovado.",
            "This mission was cleared before the save stored approved solutions. Solve it again to analyze your approved SQL."), 2);
    }
    p.terminal.titulo(texto("Modelo de referência", "Reference model"));
    mostrarModelo(p, m);
    const auto alternativas = analisarAlternativasSql(solucao, m.exemplo, m.consulta, conformes);
    if (!alternativas.empty()) {
        p.terminal.titulo(texto("Outras formas de resolver e trade-offs (heurístico)", "Alternative approaches & trade-offs (heuristic)"));
        p.terminal.paragrafo(texto(
            "Nota: o reconhecimento abaixo é heurístico (baseado em padrões sintáticos), não uma prova de equivalência semântica; confirme planos reais com EXPLAIN (ANALYZE, BUFFERS).",
            "Note: the notes below are heuristic (based on syntactic patterns), not a proof of semantic equivalence; verify real plans with EXPLAIN (ANALYZE, BUFFERS)."), 2);
        for (const auto& alt : alternativas) {
            std::cout << '\n' << p.terminal.cor("  • " + alt.titulo, "1;96") << '\n';
            p.terminal.paragrafo(alt.comparacao, 4);
            p.terminal.paragrafo(alt.tradeOff, 4);
        }
    }
    return seguir();
}

void mostrarDicaConceitual(Partida& p, const Missao& m) {
    const auto tokens = palavras(m.exemplo);
    constexpr std::pair<std::string_view, int> fichas[] = {
        {"AT TIME ZONE", 19}, {"GROUPING SETS", 8}, {"DATE_TRUNC", 6}, {"REGEXP_MATCHES", 4},
        {"NOT EXISTS", 17}, {"EXISTS", 17}, {"ILIKE", 15}, {"LIKE", 15}, {"FULL", 18},
        {"INTERSECT", 12}, {"EXCEPT", 13}, {"UNION ALL", 11}, {"UNION", 10}, {"USING", 22},
        {"WITH", 20}, {"DISTINCT", 14}, {"LEFT", 3}, {"HAVING", 1}, {"LAG", 9},
        {"ROUND", 5}, {"NULLIF", 5}, {"IS NULL", 2}
    };
    std::vector<int> relacionadas;
    for (const auto& [termo, ficha] : fichas) {
        if (temTermo(tokens, termo) && std::ranges::find(relacionadas, ficha) == relacionadas.end()) {
            relacionadas.push_back(ficha);
        }
    }
    if (!m.licao.empty()) {
        p.terminal.paragrafo(m.licao);
    } else if (relacionadas.empty()) {
        p.terminal.paragrafo(m.consulta
            ? texto("Defina o que cada linha da resposta representa. Depois decida quais linhas entram e quais colunas saem.",
                    "Decide what each output row represents. Then choose which rows belong and which columns to return.")
            : texto("Separe o estado inicial do estado pedido. Identifique quais registros devem mudar e use /checar para conferir.",
                    "Compare the initial state with the goal. Identify which records should change and use /check to verify."));
    }
    const auto baseFichas = fichasSql();
    const auto praticaFichas = fichasDePraticaSql();
    for (const int ficha : relacionadas) {
        std::string_view tituloFicha;
        const auto idx = static_cast<std::size_t>(ficha - 1);
        if (idx < baseFichas.size()) {
            tituloFicha = baseFichas[idx].titulo;
        } else if (idx - baseFichas.size() < praticaFichas.size()) {
            tituloFicha = praticaFichas[idx - baseFichas.size()].titulo;
        }
        std::string recado = mensagem("No Caderno SQL, abra /guia e escolha a ficha ",
                                      "In the SQL Notebook, open /guide and choose card ")
                           + std::to_string(ficha);
        if (!tituloFicha.empty()) {
            recado += " (" + std::string(tituloFicha) + ")";
        }
        recado += ".";
        p.terminal.paragrafo(recado);
    }
    if (p.dificuldade() == Dificuldade::dificil) {
        std::cout << texto("  Dica conceitual única usada neste exercício (modo Difícil).\n",
                           "  Single conceptual hint used for this exercise (Hard mode).\n");
    } else {
        std::cout << texto("  /dica de novo mostra uma estratégia.\n", "  /hint again shows a strategy.\n");
    }
}

FluxoSala dica(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    const auto& m = b.missao();
    ++b.estatistica().dicas;
    const int nivel = b.proximaDica();
    if (nivel == 1) {
        mostrarDicaConceitual(p, m);
    } else if (nivel == 2) {
        p.terminal.paragrafo(m.exemploDidatico.empty() ? m.dica : m.exemploDidatico);
        std::cout << texto("  /dica de novo reúne os dados e as técnicas relevantes.\n",
                           "  /hint again gathers the relevant data and techniques.\n");
    } else if (nivel == 3) {
        if (!m.exemploDidatico.empty()) {
            p.terminal.paragrafo(m.dica);
        }
        p.terminal.paragrafo(m.dados);
        if (!m.termos.empty()) {
            std::cout << texto("  Técnicas do objetivo", "  Techniques for this objective");
            for (const auto termo : m.termos) {
                std::cout << " · " << rotuloDoTermo(termo);
            }
            std::cout << '\n';
        }
        std::cout << texto("  /dica de novo mostra o formato da solução.\n", "  /hint again shows the shape of the solution.\n");
    } else if (nivel == 4) {
        std::cout << '\n' << p.terminal.cor(texto("Formato da solução", "Shape of the solution"), "1;97") << '\n'
                  << esqueleto(m.exemplo) << "\n\n";
        std::cout << p.terminal.cor(texto("  Troque cada ___ por um nome ou valor. /dica de novo ou /modelo mostra a solução inteira.",
                                          "  Replace each ___ with a name or value. /hint again or /solution shows the full answer."), "2") << '\n';
    } else {
        mostrarModelo(p, m);
    }
    p.salvar();
    return seguir();
}

FluxoSala editorInterno(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    auto& r = b.rascunho();
    if (auto resultado = editarEmLinhas(p.terminal, r.texto, reconheceComandoDaSala,
                                        b.laboratorio().stringsConformes())) {
        r.texto = std::move(resultado->texto);
        if (resultado->rodar) {
            return mostrarEnvio(p, b, b.rodarRascunho());
        }
        p.salvar();
        std::cout << texto("  Rascunho salvo. Use /rodar para executar.\n", "  Draft saved. Use /run to execute it.\n");
    }
    return seguir();
}

FluxoSala editorExterno(Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
    auto& r = b.rascunho();
    if (auto novo = editarEmPrograma(p.terminal, r.texto.empty() ? r.ultimoEnvio : r.texto, argumento)) {
        r.texto = std::move(*novo);
        p.salvar();
        std::cout << texto("  Rascunho salvo. Use /rodar para executar.\n", "  Draft saved. Use /run to execute it.\n");
    }
    return seguir();
}

FluxoSala reiniciar(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    b.reiniciar();
    p.salvar();
    std::cout << (p.semAjudas() ? texto("  Dados iniciais restaurados.\n", "  Initial data restored.\n")
        : texto("  Dados iniciais restaurados. O rascunho e as estatísticas foram mantidos.\n",
                "  Initial data restored. Draft and stats retained.\n"));
    mostrarPainelDaBancada(p, b);
    return seguir();
}

FluxoSala plano(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    if (const auto plano = b.plano()) {
        p.terminal.titulo(texto("Plano original", "Original plan"));
        tabela(p.terminal, plano->first);
        p.terminal.titulo(texto("Plano atual", "Current plan"));
        mostrarTentativa(p.terminal, plano->second);
        p.salvar();
    } else {
        std::cout << texto("  /plano está disponível nas salas de índices.\n", "  /plan is available in the index rooms.\n");
    }
    return seguir();
}

FluxoSala modo(Partida& p, BancadaSql&, std::string_view argumento, std::string_view) {
    const auto nome = minusculas(std::string(argumento));
    if (nome == "vi" || nome == "emacs") {
        p.terminal.modoVi(nome == "vi");
        std::cout << texto("  Edição de linha no modo ", "  Line editing set to ") << nome << ".\n";
    } else {
        std::cout << texto("  Use /modo vi ou /modo emacs.\n", "  Use /mode vi or /mode emacs.\n");
    }
    return seguir();
}

FluxoSala expandir(Partida& p, BancadaSql&, std::string_view argumento, std::string_view) {
    const auto arg = minusculas(std::string(argumento));
    if (arg.empty()) {
        p.modoExpandido = !p.modoExpandido;
    } else if (arg == "on" || arg == "sim" || arg == "1") {
        p.modoExpandido = true;
    } else if (arg == "off" || arg == "nao" || arg == "não" || arg == "0") {
        p.modoExpandido = false;
    } else {
        std::cout << texto("  Use /expandir para alternar entre grade e registros verticais.\n",
                           "  Use /expand to toggle between grid and vertical records.\n");
        return seguir();
    }
    std::cout << (p.modoExpandido
        ? texto("  Exibição vertical ativada (/expandir volta à grade).\n",
                "  Expanded vertical view enabled (/expand switches back to grid).\n")
        : texto("  Exibição em grade ativada.\n", "  Grid view enabled.\n"));
    return seguir();
}

FluxoSala maisLinhas(Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
    std::size_t pagina = 20;
    if (!argumento.empty()) {
        const auto fim = argumento.data() + argumento.size();
        const auto leitura = std::from_chars(argumento.data(), fim, pagina);
        if (leitura.ec != std::errc{} || leitura.ptr != fim || pagina == 0 || pagina > 100) {
            std::cout << texto("  Use /mais ou /mais 20 (até 100 linhas por página).\n",
                               "  Use /more or /more 20 (up to 100 rows per page).\n");
            return seguir();
        }
    }
    const auto* r = b.resultadoPaginado();
    if (!r) {
        std::cout << texto("  Nenhum resultado recente para paginar.\n",
                           "  No recent query result to page through.\n");
        return seguir();
    }
    const auto cursor = b.cursorPaginado();
    if (cursor >= r->linhas.size()) {
        std::cout << texto("  Fim do resultado (", "  End of result (") << r->total
                  << (r->total == 1 ? texto(" linha).\n", " row).\n") : texto(" linhas).\n", " rows).\n"));
        return seguir();
    }
    OpcoesGrade opcoes;
    opcoes.explicar = !p.semAjudas();
    opcoes.expandido = p.modoExpandido;
    opcoes.deslocamento = cursor;
    opcoes.limiteLinhas = pagina;
    opcoes.sugerirMais = true;
    tabela(p.terminal, *r, opcoes);
    b.avancarCursorPaginado(pagina);
    return seguir();
}

// Os nomes canônicos (o primeiro de cada entrada) também aparecem nas mensagens de ajuda.
// noDificil = false marca as ajudas que o Difícil e o Pesadelo desligam.
constexpr ComandoDaSala comandosDaSala[] = {
    {"/voltar|/mapa|/back|/map", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::mapa; }},
    {"/menu", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::menu; }},
    {"/sair|/quit", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::sair; }},
    {"/comandos|/ajuda|/help", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        ajudaDaSala(p, b.missao(), false);
        return seguir();
    }},
    {"/licao|/lição|/lesson", [](Partida& p, BancadaSql& b, std::string_view, std::string_view titulo) {
        apresentarSala(p, b, titulo);
        return seguir();
    }},
    {"/limpar|/clear", [](Partida& p, BancadaSql& b, std::string_view, std::string_view titulo) {
        p.terminal.limpar();
        const auto& m = b.missao();
        const auto cab = titulo.empty()
            ? rotuloDaSala(p.jornada.selecao.sala) + " / " + std::string(nomeDaFaixa(p.jornada.selecao)) + " · " + std::string(m.titulo)
            : std::string(titulo);
        p.terminal.titulo(cab);
        p.terminal.paragrafo(m.objetivo);
        if (!p.semAjudas() && !m.dados.empty()) {
            std::cout << m.dados << '\n';
        }
        return seguir();
    }},
    {"/cena|/scene", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        const int n = p.jornada.selecao.sala;
        const auto& local = distrito(fazParteDeExpansao(n) ? totalDistritos - 1 : n / salasPorDistrito);
        std::cout << '\n';
        p.terminal.animar(revelar(semMargens(local.arte)), 30, "36");
        if (!b.missao().fala.empty()) {
            std::cout << '\n' << p.terminal.cor(b.missao().personagem, "1;93") << '\n';
            p.terminal.paragrafo(b.missao().fala);
        }
        return seguir();
    }},
    {"/conversar|/talk", [](Partida& p, BancadaSql& b, std::string_view, std::string_view titulo) {
        if (titulo.empty()) {
            conversarComPersonagem(p);
        } else {
            p.terminal.paragrafo(b.missao().fala);
        }
        return seguir();
    }},
    {"/checar|/check", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        return mostrarChecagem(p, b.missao(), b.checar());
    }},
    {"/reiniciar|/reset", reiniciar},
    {"/modo|/mode", modo},
    {"/expandir|/expand|/x", expandir},
    {"/mais|/more", maisLinhas},
    {"/entrada|/input", [](Partida& p, BancadaSql&, std::string_view argumento, std::string_view) {
        const auto modo = minusculas(std::string(argumento));
        if (modo == "psql") {
            p.envioSql = EnvioSql::delimitado;
            std::cout << texto("  Entrada psql. Termine a instrução com ; para enviar.\n",
                               "  psql input. Finish the statement with ; to submit.\n");
        } else if (modo == "auto") {
            p.envioSql = EnvioSql::automatico;
            std::cout << texto("  Entrada automática. Enter pode enviar uma linha completa.\n",
                               "  Automatic input. Enter can submit a complete line.\n");
        } else {
            std::cout << texto("  Use /entrada psql ou /entrada auto.\n", "  Use /input psql or /input auto.\n");
        }
        return seguir();
    }},
    {"/salvar|/save", [](Partida& p, BancadaSql&, std::string_view, std::string_view) {
        p.salvar(true);
        return seguir();
    }},
    {"/guia|/guide", [](Partida& p, BancadaSql&, std::string_view argumento, std::string_view) {
        guiaSql(p, argumento);
        return seguir();
    }, true},
    {"/dica|/hint", [](Partida& p, BancadaSql& b, std::string_view arg, std::string_view tit) {
        return bloquearDicaPorDificuldade(p, b) ? seguir() : dica(p, b, arg, tit);
    }, true},
    {"/etapas|/steps|/passo", mostrarEtapas, false},
    {"/modelo|/solution", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        mostrarModelo(p, b.missao());
        return seguir();
    }, false},
    {"/explicacao|/explicação|/explanation", mostrarExplicacaoVitoria, false},
    {"/dados|/data", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        mostrarDados(p, b, argumento, true);
        return seguir();
    }, true},
    {"/esquema|/schema", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        mostrarDados(p, b, argumento, false);
        return seguir();
    }, true},
    {"/relacoes|/relações|/relations|/tabelas|/tables", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        if (argumento.empty()) {
            listarRelacoes(p, b.laboratorio().relacoes());
        } else {
            p.terminal.paragrafo(texto("Use /tabelas (ou /relacoes) para listar ou /esquema nome para inspecionar.",
                                      "Use /tables (or /relations) to list or /schema name to inspect."));
        }
        return seguir();
    }, true},
    {"/painel|/board", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        mostrarPainelDaBancada(p, b, nullptr, true);
        return seguir();
    }, false},
    {"/rascunho|/draft", [](Partida&, BancadaSql& b, std::string_view, std::string_view) {
        const auto& r = b.rascunho();
        std::cout << (r.texto.empty() ? mensagem("  O rascunho está vazio.", "  The draft is empty.") : limpo(r.texto, true)) << '\n';
        return seguir();
    }, false},
    {"/rodar|/run", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        const bool repetir = atende("de novo|again", minusculas(std::string(argumento)));
        if (!argumento.empty() && !repetir) {
            std::cout << texto("  Use /rodar ou /rodar de novo.\n", "  Use /run or /run again.\n");
            return seguir();
        }
        return mostrarEnvio(p, b, b.rodarRascunho(repetir));
    }, false},
    {"/editor", editorInterno, false},
    {"/editar|/edit", editorExterno, false},
    {"/preencher|/fill", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        if (!b.missao().preencher) {
            std::cout << texto("  /preencher está disponível nas primeiras lições.\n", "  /fill is available in the first lessons.\n");
        } else if (auto sql = preencher(p.terminal, *b.missao().preencher)) {
            return mostrarEnvio(p, b, b.enviar(std::move(*sql)));
        }
        return seguir();
    }, false},
    {"/plano|/plan", plano, false},
    // Atalho de teste: fica fora da ajuda e do autocompletar (docs/.segredos-do-pastor.md).
    {"/pastor", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        if (!atalhosDeTesteAtivos()) {
            p.terminal.paragrafo(texto("Comando indisponível nesta sala. Use /comandos.",
                                       "That command is unavailable here. Use /help."));
            return FluxoSala::seguir;
        }
        const auto arg = minusculas(aparar(argumento));
        if (arg == "resolver" || arg == "solve") {
            const auto envio = mostrarEnvio(p, b, b.enviar(std::string(b.missao().exemplo)));
            return envio != FluxoSala::seguir || b.missao().consulta
                ? envio : mostrarChecagem(p, b.missao(), b.checar());
        }
        return aplicarSegredo(p, argumento) ? FluxoSala::mapa : FluxoSala::seguir;
    }},
};

// Quem vem do mapa costuma digitar "ajuda" ou "voltar" sem a barra. Em vez de mandar
// isso ao PostgreSQL, lembramos que os comandos da sala começam com '/'.
bool pareceComandoSemBarra(std::string_view entrada) {
    if (entrada.find_first_of(" \t;") != entrada.npos) {
        return false;
    }
    std::string nome = "/";
    nome += minusculas(std::string(entrada));
    return procurar(comandosDaSala, nome) != nullptr
        || nome == "/e" || nome == "/q" || nome == "/?" || nome == "/m";
}
}

bool reconheceComandoDaSala(std::string_view entrada) {
    return procurar(comandosDaSala, entrada.substr(0, entrada.find_first_of(" \t"))) != nullptr;
}

FluxoSala acaoSala(Partida& p, BancadaSql& b, std::string entrada, std::string_view titulo) {
    if (entrada.empty()) {
        return FluxoSala::seguir;
    }
    if (!entrada.starts_with('/')) {
        if (pareceComandoSemBarra(entrada)) {
            std::cout << (p.semAjudas()
                ? texto("  Na sala, os comandos começam com /. Exemplos: /comandos, /voltar.\n",
                        "  Room commands start with /. For example: /help, /back.\n")
                : texto("  Na sala, os comandos começam com /. Exemplos: /comandos, /dica, /voltar.\n",
                        "  Room commands start with /. For example: /help, /hint, /back.\n"));
            return FluxoSala::seguir;
        }
        return mostrarEnvio(p, b, b.enviar(std::move(entrada)));
    }
    const auto corte = entrada.find_first_of(" \t");
    const auto digitado = minusculas(entrada.substr(0, corte));
    const auto argumento = corte == entrada.npos ? std::string{} : aparar(entrada.substr(corte + 1));
    const auto* comando = procurar(comandosDaSala, digitado);
    if (comando && p.semAjudas() && !comando->noDificil) {
        avisarSemAjuda(p);
        return FluxoSala::seguir;
    }
    if (!comando) {
        if (digitado == "/ir" || digitado == "/go" || digitado == "/proxima" || digitado == "/next") {
            std::cout << texto("  Para trocar de sala, use /voltar ao mapa e digite ir A 2 ou proxima.\n",
                               "  To switch rooms, use /back to return to the map and type go A 2 or next.\n");
        } else {
            std::cout << texto("  Comando indisponível nesta sala. Use /comandos para listar os controles.\n",
                               "  That command is unavailable here. Use /help to list room controls.\n");
        }
        return FluxoSala::seguir;
    }
    return comando->acao(p, b, argumento, titulo);
}
