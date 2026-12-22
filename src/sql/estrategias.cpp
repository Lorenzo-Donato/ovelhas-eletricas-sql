#include "sql/estrategias.hpp"
#include "i18n/idioma.hpp"
#include "sql/etapas.hpp"
#include "sql/tokenizacao.hpp"

#include <algorithm>
#include <string_view>

namespace {
bool contemQualquer(const std::vector<std::string>& a, const std::vector<std::string>& b, std::string_view termo) {
    return temTermo(a, termo) || temTermo(b, termo);
}

void adicionarSe(std::vector<AlternativaSql>& out, bool condicao,
                 std::string_view tituloPt, std::string_view tituloEn,
                 std::string_view compPt, std::string_view compEn,
                 std::string_view tradePt, std::string_view tradeEn) {
    if (!condicao || out.size() >= 3) {
        return;
    }
    out.push_back({
        std::string(texto(tituloPt, tituloEn)),
        std::string(texto(compPt, compEn)),
        std::string(texto(tradePt, tradeEn)),
    });
}
}

std::vector<AlternativaSql> analisarAlternativasSql(std::string_view sqlJogador,
                                                    std::string_view sqlModelo,
                                                    bool consulta,
                                                    bool stringsConformes) {
    (void)consulta;
    const auto tokJog = palavras(sqlJogador, stringsConformes);
    const auto tokMod = palavras(sqlModelo, stringsConformes);
    std::vector<AlternativaSql> out;

    // Sem tokens identificáveis na entrada nem no modelo, não atribuímos estratégia artificialmente.
    if (tokJog.empty() && tokMod.empty()) {
        return out;
    }

    const bool temLeftJoin = contemQualquer(tokJog, tokMod, "LEFT JOIN")
        || contemQualquer(tokJog, tokMod, "LEFT OUTER JOIN");
    const bool temIsNull = contemQualquer(tokJog, tokMod, "IS NULL");
    const bool temNotExists = contemQualquer(tokJog, tokMod, "NOT EXISTS");
    const bool temNotIn = contemQualquer(tokJog, tokMod, "NOT IN");
    const bool temExists = contemQualquer(tokJog, tokMod, "EXISTS");
    const bool temJoin = contemQualquer(tokJog, tokMod, "JOIN");
    const bool temWith = contemQualquer(tokJog, tokMod, "WITH");
    const bool temOver = contemQualquer(tokJog, tokMod, "OVER");
    const bool temDistinctOn = contemQualquer(tokJog, tokMod, "DISTINCT ON");
    const bool temFetch = contemQualquer(tokJog, tokMod, "FETCH");
    const bool temGroupBy = contemQualquer(tokJog, tokMod, "GROUP BY");
    const bool temUnion = contemQualquer(tokJog, tokMod, "UNION");
    const bool temExcept = contemQualquer(tokJog, tokMod, "EXCEPT");
    const bool temCoalesce = contemQualquer(tokJog, tokMod, "COALESCE")
        || contemQualquer(tokJog, tokMod, "NULLIF");
    const bool temCase = contemQualquer(tokJog, tokMod, "CASE");
    const bool temFilter = contemQualquer(tokJog, tokMod, "FILTER");
    const bool temIlike = contemQualquer(tokJog, tokMod, "ILIKE")
        || contemQualquer(tokJog, tokMod, "LIKE");
    const bool temOnConflict = contemQualquer(tokJog, tokMod, "ON CONFLICT");
    const bool temCreateIndex = contemQualquer(tokJog, tokMod, "CREATE INDEX");

    // 1. Anti-junção (LEFT JOIN ... IS NULL vs NOT EXISTS vs NOT IN)
    adicionarSe(out, (temLeftJoin && temIsNull) || temNotExists || temNotIn || temExcept,
        "Anti-junção · NOT EXISTS vs LEFT JOIN ... IS NULL vs NOT IN",
        "Anti-join · NOT EXISTS vs LEFT JOIN ... IS NULL vs NOT IN",
        "Ausência de correspondência costuma ser expressa com NOT EXISTS, LEFT JOIN ... WHERE b.chave IS NULL ou EXCEPT (dependendo de duplicatas e colunas retornadas).",
        "Missing matches are often expressed with NOT EXISTS, LEFT JOIN ... WHERE b.key IS NULL, or EXCEPT (depending on duplicates and projected columns).",
        "Trade-off: no PostgreSQL, NOT EXISTS e LEFT JOIN ... IS NULL costumam gerar planos semelhantes de Anti Join e lidam com NULL de forma previsível; NOT IN (SELECT ...) pode retornar 0 linhas se a subconsulta produzir NULL; EXCEPT remove duplicatas, o que pode acrescentar ordenação ou hash. Confirme o plano real com EXPLAIN (ANALYZE, BUFFERS).",
        "Trade-off: in PostgreSQL, NOT EXISTS and LEFT JOIN ... IS NULL often yield similar Anti Join plans and handle NULL predictably; NOT IN (SELECT ...) can return 0 rows if the subquery yields NULL; EXCEPT removes duplicates, which can add sort or hash work. Verify the actual plan with EXPLAIN (ANALYZE, BUFFERS).");

    // 2. Semijunção (EXISTS vs IN vs JOIN + DISTINCT)
    adicionarSe(out, (temExists && !temNotExists) || (temJoin && contemQualquer(tokJog, tokMod, "DISTINCT")),
        "Semijunção · EXISTS / IN vs JOIN + DISTINCT",
        "Semi-join · EXISTS / IN vs JOIN + DISTINCT",
        "Quando o objetivo é apenas verificar existência na outra tabela (sem projetar colunas dela), EXISTS ou IN costumam ser alternativas diretas a JOIN + DISTINCT.",
        "When you only need to check for a match in another table (without projecting its columns), EXISTS or IN are often direct alternatives to JOIN + DISTINCT.",
        "Trade-off: em muitos cenários o planejador pode transformar EXISTS e IN em Semi Join, evitando multiplicar linhas intermediárias; JOIN + DISTINCT tende a deduplicar depois da junção, podendo custar mais memória e CPU em relações 1:N, conforme cardinalidade e índices.",
        "Trade-off: in many cases the planner can turn EXISTS and IN into a Semi Join without multiplying intermediate rows; JOIN + DISTINCT tends to deduplicate after joining, which may use more memory and CPU on 1:N relationships depending on cardinality and indexes.");

    // 3. Top-N / Primeiro por grupo (ROW_NUMBER / RANK vs DISTINCT ON vs FETCH WITH TIES)
    adicionarSe(out, temOver || temDistinctOn || temFetch,
        "Classificação e Top-N · ROW_NUMBER/RANK vs DISTINCT ON vs FETCH WITH TIES",
        "Ranking & Top-N · ROW_NUMBER/RANK vs DISTINCT ON vs FETCH WITH TIES",
        "Seleção do primeiro item por grupo ou tratamento de empates pode usar ROW_NUMBER()/RANK() OVER (...), DISTINCT ON (...) ou FETCH FIRST ... WITH TIES.",
        "Picking the first row per group or handling ties can use ROW_NUMBER()/RANK() OVER (...), DISTINCT ON (...), or FETCH FIRST ... WITH TIES.",
        "Trade-off: ROW_NUMBER()/RANK() seguem SQL padrão e facilitam top-N por grupo; DISTINCT ON é específico do PostgreSQL e costuma ser conciso para top-1 (especialmente quando há índice alinhado ao ORDER BY); FETCH WITH TIES preserva empates sem subconsulta extra. O custo real depende dos índices e do volume de dados.",
        "Trade-off: ROW_NUMBER()/RANK() follow standard SQL and support top-N per group; DISTINCT ON is PostgreSQL-specific and concise for top-1 (especially when an index aligns with ORDER BY); FETCH WITH TIES preserves ties without an extra subquery. Actual cost depends on indexes and data volume.");

    // 4. CTE (WITH) vs Subconsulta derivada vs LATERAL
    adicionarSe(out, temWith,
        "Estrutura · CTE (WITH) vs Subconsulta derivada vs LATERAL",
        "Structure · CTE (WITH) vs Derived subquery vs LATERAL",
        "Etapas intermediárias podem ser organizadas com WITH (CTE), subconsultas no FROM (...) AS sub ou JOIN LATERAL.",
        "Intermediate steps can be organized with WITH (CTEs), derived subqueries in FROM (...) AS sub, or JOIN LATERAL.",
        "Trade-off: CTEs costumam melhorar a leitura sequencial e reduzir repetição; no PostgreSQL 12+, CTEs não recursivas, sem efeitos colaterais e referenciadas uma vez tendem a ser inlinadas pelo planejador (salvo com AS MATERIALIZED), mas o plano final sempre depende da consulta completa e das estatísticas.",
        "Trade-off: CTEs often improve top-to-bottom readability and reduce repetition; since PostgreSQL 12, side-effect-free single-reference non-recursive CTEs are typically eligible for planner inlining (unless AS MATERIALIZED is specified), though the final plan always depends on the full query and statistics.");

    // 5. GROUP BY / HAVING vs Janela OVER (PARTITION BY ...)
    adicionarSe(out, temGroupBy && !temOver,
        "Granularidade · GROUP BY + HAVING vs Funções de janela (OVER)",
        "Granularity · GROUP BY + HAVING vs Window functions (OVER)",
        "GROUP BY resume o resultado para uma linha por grupo; quando é preciso manter cada linha original ao lado de métricas do grupo, entram funções de janela OVER (PARTITION BY ...).",
        "GROUP BY reduces output to one row per group; when you need to keep individual rows alongside group metrics, window functions OVER (PARTITION BY ...) apply.",
        "Trade-off: GROUP BY costuma reduzir o volume de linhas mais cedo e pode usar HashAggregate ou GroupAggregate; funções de janela preservam o detalhe por linha, frequentemente exigindo ordenação por partição (salvo quando um índice já fornece a ordem).",
        "Trade-off: GROUP BY often reduces row counts earlier and can use HashAggregate or GroupAggregate; window functions preserve row-level detail and frequently require sorting per partition unless an index already provides the order.");

    // 6. UNION vs UNION ALL
    adicionarSe(out, temUnion,
        "Combinação de conjuntos · UNION vs UNION ALL",
        "Combining sets · UNION vs UNION ALL",
        "UNION combina resultados removendo duplicatas; UNION ALL apenas concatena as linhas.",
        "UNION combines result sets while removing duplicates; UNION ALL simply concatenates rows.",
        "Trade-off: quando a lógica já garante ausência de duplicatas (ou repetições devem ser preservadas), UNION ALL evita a etapa extra de deduplicação (ordenação ou hash), o que tende a reduzir custo de CPU e memória em conjuntos maiores.",
        "Trade-off: when the logic already guarantees disjoint sets (or duplicates should be kept), UNION ALL avoids the extra deduplication step (sort or hash), which tends to cut CPU and memory work on larger inputs.");

    // 7. Condicionais (COALESCE / FILTER vs CASE WHEN)
    adicionarSe(out, temCoalesce || temCase || temFilter,
        "Expressões condicionais · COALESCE / FILTER vs CASE WHEN",
        "Conditional expressions · COALESCE / FILTER vs CASE WHEN",
        "Substituições de NULL podem usar COALESCE(col, 0) ou CASE WHEN col IS NULL THEN 0 ELSE col END; agregações condicionais aceitam COUNT(*) FILTER (WHERE ...) ou expressões com CASE WHEN.",
        "NULL fallbacks can use COALESCE(col, 0) or CASE WHEN col IS NULL THEN 0 ELSE col END; conditional aggregates accept COUNT(*) FILTER (WHERE ...) or CASE WHEN expressions.",
        "Trade-off: em geral a diferença costuma ser principalmente de legibilidade — COALESCE e FILTER (WHERE ...) são mais enxutos para casos diretos, enquanto CASE WHEN expressa múltiplos ramos arbitrários.",
        "Trade-off: the difference is usually primarily readability — COALESCE and FILTER (WHERE ...) are concise for direct cases, whereas CASE WHEN expresses arbitrary multi-branch logic.");

    // 8. Busca textual (ILIKE vs LOWER() com índice)
    adicionarSe(out, temIlike,
        "Busca de texto · ILIKE vs LOWER(col) = ... / expressão indexada",
        "Text matching · ILIKE vs LOWER(col) = ... / expression index",
        "Comparações sem diferenciar maiúsculas podem usar ILIKE, LOWER(coluna) = LOWER('valor') ou recursos específicos como extensões de trigramas.",
        "Case-insensitive matching can use ILIKE, LOWER(column) = LOWER('value'), or specialized indexes such as trigram extensions.",
        "Trade-off: ILIKE é prático em buscas pontuais, mas um índice B-tree padrão na coluna não costuma atendê-lo; para igualdade sem caixa em tabelas grandes, LOWER(col) = ... pode aproveitar um índice de expressão CREATE INDEX ON tabela (LOWER(col)), conforme seletividade.",
        "Trade-off: ILIKE is handy for ad-hoc searches, but a plain B-tree index on the column generally cannot serve it; for case-insensitive equality on large tables, LOWER(col) = ... can leverage an expression index CREATE INDEX ON table (LOWER(col)), depending on selectivity.");

    // 9. Upsert (ON CONFLICT vs MERGE)
    adicionarSe(out, temOnConflict,
        "Upsert · INSERT ... ON CONFLICT vs MERGE",
        "Upsert · INSERT ... ON CONFLICT vs MERGE",
        "No PostgreSQL 15+, sincronizações podem usar INSERT ... ON CONFLICT DO UPDATE ou o comando SQL padrão MERGE.",
        "In PostgreSQL 15+, upserts can use INSERT ... ON CONFLICT DO UPDATE or standard SQL MERGE.",
        "Trade-off: ON CONFLICT lida com conflitos em índice/restrição única de forma integrada sob inserções concorrentes; MERGE é mais expressivo quando vários ramos (INSERT, UPDATE e DELETE) precisam coexistir na mesma instrução, mas exige atenção extra sob alta concorrência.",
        "Trade-off: ON CONFLICT handles unique-index conflicts directly under concurrent inserts; MERGE is expressive when INSERT, UPDATE, and DELETE branches coexist in one statement, though it requires extra care under high concurrency.");

    // 10. Índices
    adicionarSe(out, temCreateIndex,
        "Estratégia de índices · Composto vs Parcial (WHERE) vs Cobertura (INCLUDE)",
        "Indexing strategy · Composite vs Partial (WHERE) vs Covering (INCLUDE)",
        "Dependendo do filtro e das colunas projetadas, a consulta pode se beneficiar de um B-tree composto, um índice parcial (WHERE) ou um índice de cobertura (INCLUDE).",
        "Depending on filters and projected columns, a query may benefit from a composite B-tree, a partial index (WHERE), or a covering index (INCLUDE).",
        "Trade-off: índices podem acelerar leituras compatíveis, mas acrescentam custo em INSERT/UPDATE/DELETE e ocupam disco; índices parciais tendem a reduzir tamanho quando o predicado é seletivo, e INCLUDE pode viabilizar Index Only Scan quando o visibility map está atualizado.",
        "Trade-off: indexes can speed up matching reads at the cost of write overhead and storage; partial indexes tend to shrink footprint when the predicate is selective, and INCLUDE can enable Index Only Scans when the visibility map is up to date.");

    // Não atribuímos estratégia artificial quando nenhum padrão conhecido foi reconhecido com confiança.
    return out;
}

namespace {
bool temAlgum(const std::vector<std::string>& toks, std::initializer_list<std::string_view> termos) {
    return std::ranges::any_of(termos, [&](auto t) { return temTermo(toks, t); });
}

void explicarBaseConsulta(ExplicacaoVitoria& out, const EtapasConsulta& etapas,
                          const std::vector<std::string>& tokJog) {
    if (!etapas.withPrefixo.empty()) {
        out.operacoes.push_back(mensagem(
            etapas.cteRecursiva ? "CTE recursiva (WITH RECURSIVE): expande os resultados rodada a rodada até esgotar novos caminhos."
                                : "CTE (WITH): isola uma etapa intermediária nomeada antes da consulta principal.",
            etapas.cteRecursiva ? "Recursive CTE (WITH RECURSIVE): expands results round by round until no new paths remain."
                                : "CTE (WITH): isolates a named intermediate step before the main query."));
    }
    if (!etapas.fromTrecho.empty()) {
        const bool left = temAlgum(tokJog, {"LEFT JOIN", "LEFT OUTER JOIN"});
        const bool join = temTermo(tokJog, "JOIN");
        out.operacoes.push_back(mensagem(
            left ? "Fonte e junção (LEFT JOIN): preserva todas as linhas da tabela à esquerda mesmo sem correspondência à direita."
                 : join ? "Fonte e junção (JOIN): cruza registros relacionados pelas chaves indicadas em ON/USING."
                        : "Fonte (FROM): lê os registros diretamente de " + etapas.fromTrecho + ".",
            left ? "Source and join (LEFT JOIN): keeps every row from the left table even without a right-side match."
                 : join ? "Source and join (JOIN): matches related records via the keys in ON/USING."
                        : "Source (FROM): reads records directly from " + etapas.fromTrecho + "."));
    }
    if (!etapas.whereTrecho.empty()) {
        out.operacoes.push_back(mensagem(
            "Filtro (WHERE): seleciona linha a linha o subconjunto que satisfaz " + etapas.whereTrecho + ".",
            "Filter (WHERE): selects row by row the subset matching " + etapas.whereTrecho + "."));
    }
    if (!etapas.groupByTrecho.empty()) {
        out.operacoes.push_back(mensagem(
            "Agrupamento (GROUP BY): consolida os dados na granularidade (" + etapas.groupByTrecho + ")"
                + (etapas.havingTrecho.empty() ? "." : " e filtra os grupos com HAVING " + etapas.havingTrecho + "."),
            "Grouping (GROUP BY): aggregates rows at granularity (" + etapas.groupByTrecho + ")"
                + (etapas.havingTrecho.empty() ? "." : " and filters groups with HAVING " + etapas.havingTrecho + ".")));
    }
}

void explicarPosConsulta(ExplicacaoVitoria& out, const EtapasConsulta& etapas) {
    if (etapas.temJanela) {
        out.operacoes.push_back(mensagem(
            "Janela (OVER): calcula métricas ou classificações sem colapsar as linhas individuais.",
            "Window (OVER): computes metrics or rankings without collapsing individual rows."));
    }
    if (etapas.temDistinct) {
        out.operacoes.push_back(mensagem(
            "Deduplicação (DISTINCT): remove repetições mantendo cada combinação única na saída.",
            "Deduplication (DISTINCT): removes duplicates while keeping each unique output combination."));
    }
    if (!etapas.operacaoConjunto.empty()) {
        out.operacoes.push_back(mensagem(
            "Operação de conjunto (" + etapas.operacaoConjunto + "): combina " + std::to_string(etapas.ramosConjunto) + " ramos SELECT.",
            "Set operation (" + etapas.operacaoConjunto + "): combines " + std::to_string(etapas.ramosConjunto) + " SELECT branches."));
    }
    if (!etapas.orderByTrecho.empty()) {
        out.operacoes.push_back(mensagem(
            "Ordenação (ORDER BY): define a sequência final por " + etapas.orderByTrecho
                + (etapas.limitTrecho.empty() ? "." : " com recorte " + etapas.limitTrecho + "."),
            "Ordering (ORDER BY): establishes the final order by " + etapas.orderByTrecho
                + (etapas.limitTrecho.empty() ? "." : " with limit " + etapas.limitTrecho + ".")));
    }
}

void explicarOperacoesConsulta(ExplicacaoVitoria& out, const EtapasConsulta& etapas,
                               const std::vector<std::string>& tokJog) {
    explicarBaseConsulta(out, etapas, tokJog);
    explicarPosConsulta(out, etapas);
}

void explicarOperacoesScript(ExplicacaoVitoria& out, const std::vector<std::string>& tokJog) {
    if (temTermo(tokJog, "BEGIN")) {
        out.operacoes.push_back(mensagem(
            "Transação (BEGIN / COMMIT / ROLLBACK): agrupou alterações de forma atômica, isolando testes antes de confirmar.",
            "Transaction (BEGIN / COMMIT / ROLLBACK): grouped changes atomically, isolating tests before committing."));
    }
    if (temTermo(tokJog, "CREATE INDEX")) {
        out.operacoes.push_back(mensagem(
            "Índice (CREATE INDEX): estruturou o acesso para o planejador sem alterar os dados da tabela.",
            "Index (CREATE INDEX): structured planner access paths without altering table data."));
    }
    if (temTermo(tokJog, "ON CONFLICT")) {
        out.operacoes.push_back(mensagem(
            "Upsert (ON CONFLICT): tratou colisões de chave única na própria instrução INSERT.",
            "Upsert (ON CONFLICT): handled unique-key collisions inside the INSERT statement itself."));
    }
    if (temTermo(tokJog, "GRANT") || temTermo(tokJog, "REVOKE")) {
        out.operacoes.push_back(mensagem(
            "Permissões (GRANT / REVOKE): ajustou exatamente os privilégios exigidos pelo princípio do menor privilégio.",
            "Privileges (GRANT / REVOKE): applied only the permissions required by least privilege."));
    }
    if (temTermo(tokJog, "INSERT") || temTermo(tokJog, "UPDATE") || temTermo(tokJog, "DELETE")) {
        out.operacoes.push_back(mensagem(
            "Manipulação (DML): modificou o estado alvo preservando os demais registros intactos.",
            "Manipulation (DML): modified the target state while keeping all other records intact."));
    }
}

void adicionarDestaques(ExplicacaoVitoria& out, const std::vector<std::string>& tokJog,
                        const std::vector<std::string>& tokMod) {
    if (temAlgum(tokJog, {"IS NULL", "IS NOT NULL", "COALESCE", "IS DISTINCT FROM"})) {
        out.destaques.push_back(mensagem(
            "Tratamento de NULL: sua solução lidou explicitamente com valores ausentes sem depender de igualdade com NULL.",
            "NULL handling: your solution explicitly handled missing values without relying on = NULL."));
    }
    if (temAlgum(tokJog, {"EXISTS", "IN"}) && temTermo(tokMod, "JOIN") && !temTermo(tokJog, "JOIN")) {
        out.destaques.push_back(mensagem(
            "Estratégia alternativa válida: você usou subconsulta (EXISTS/IN) no lugar de JOIN explícito — abordagem legítima e aceita pela validação.",
            "Valid alternative strategy: you used a subquery (EXISTS/IN) instead of an explicit JOIN—a valid approach accepted by validation."));
    }
    if (temTermo(tokMod, "BETWEEN") && !temTermo(tokJog, "BETWEEN") && temAlgum(tokJog, {">=", "<="})) {
        out.destaques.push_back(mensagem(
            "Equivalência de intervalo: usar >= e <= explícitos equivale exatamente a BETWEEN (ambos inclusivos).",
            "Range equivalence: explicit >= and <= comparisons are exactly equivalent to BETWEEN (both inclusive)."));
    }
    if (temTermo(tokJog, "FILTER") && temTermo(tokMod, "CASE") && !temTermo(tokJog, "CASE")) {
        out.destaques.push_back(mensagem(
            "Sintaxe idiomática do PostgreSQL: FILTER (WHERE ...) substitui CASE dentro de agregações com ótima legibilidade.",
            "Idiomatic PostgreSQL syntax: FILTER (WHERE ...) cleanly replaces CASE inside aggregates."));
    }
}
}

ExplicacaoVitoria explicarSolucaoJogador(std::string_view sqlJogador,
                                         std::string_view sqlModelo,
                                         bool consulta,
                                         bool stringsConformes) {
    ExplicacaoVitoria out;
    const auto tokJog = palavras(sqlJogador, stringsConformes);
    const auto tokMod = palavras(sqlModelo, stringsConformes);
    const bool mesmaForma = !sqlJogador.empty() && esqueleto(sqlJogador, stringsConformes) == esqueleto(sqlModelo, stringsConformes);
    out.resumo = mesmaForma
        ? mensagem("Sua solução produziu o resultado exato nos conjuntos de validação seguindo uma estrutura próxima ao modelo de referência.",
                   "Your solution matched the exact expected output across validation datasets using a structure close to the reference model.")
        : mensagem("Excelente! Você encontrou uma estratégia alternativa válida e equivalente à referência em todos os conjuntos testados.",
                   "Well done! You solved this with a valid alternative strategy equivalent to the reference across all tested datasets.");
    if (consulta) {
        const auto etapas = analisarEtapasSql(sqlJogador, stringsConformes);
        if (etapas.valida()) {
            explicarOperacoesConsulta(out, etapas, tokJog);
        }
    } else {
        explicarOperacoesScript(out, tokJog);
    }
    adicionarDestaques(out, tokJog, tokMod);
    return out;
}
