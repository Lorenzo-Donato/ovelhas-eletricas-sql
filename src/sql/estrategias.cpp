#include "sql/estrategias.hpp"
#include "i18n/idioma.hpp"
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
    const auto tokJog = palavras(sqlJogador, stringsConformes);
    const auto tokMod = palavras(sqlModelo, stringsConformes);
    std::vector<AlternativaSql> out;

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
        "Você pode expressar ausência com NOT EXISTS (subconsulta correlacionada), LEFT JOIN ... WHERE b.chave IS NULL ou EXCEPT.",
        "You can express absence with NOT EXISTS (correlated subquery), LEFT JOIN ... WHERE b.key IS NULL, or EXCEPT.",
        "Trade-off: no PostgreSQL, NOT EXISTS e LEFT JOIN ... IS NULL costumam gerar o mesmo plano Anti Join e são seguros com NULL; NOT IN (SELECT ...) falha silenciosamente se a subconsulta devolver um único NULL; EXCEPT remove duplicatas automaticamente (custo extra de ordenação/hash).",
        "Trade-off: in PostgreSQL, NOT EXISTS and LEFT JOIN ... IS NULL typically produce the same Anti Join plan and are NULL-safe; NOT IN (SELECT ...) silently returns 0 rows if any NULL appears in the subquery; EXCEPT automatically deduplicates (extra sort/hash cost).");

    // 2. Semijunção (EXISTS vs IN vs JOIN + DISTINCT)
    adicionarSe(out, (temExists && !temNotExists) || (temJoin && contemQualquer(tokJog, tokMod, "DISTINCT")),
        "Semijunção · EXISTS / IN vs JOIN + DISTINCT",
        "Semi-join · EXISTS / IN vs JOIN + DISTINCT",
        "Quando você só precisa saber se existe correspondência na outra tabela (sem trazer colunas dela), EXISTS ou IN substituem JOIN + DISTINCT.",
        "When you only need to check whether a match exists in another table (without projecting its columns), EXISTS or IN can replace JOIN + DISTINCT.",
        "Trade-off: EXISTS e IN viram Semi Join e param na primeira correspondência sem multiplicar linhas; JOIN + DISTINCT gera todas as combinações intermediárias e só depois deduplica, gastando mais memória e CPU em relações 1:N.",
        "Trade-off: EXISTS and IN execute as a Semi Join and stop at the first match without multiplying rows; JOIN + DISTINCT builds every intermediate match before deduplicating, using more memory and CPU on 1:N relationships.");

    // 3. Top-N / Primeiro por grupo (ROW_NUMBER / RANK vs DISTINCT ON vs FETCH WITH TIES)
    adicionarSe(out, temOver || temDistinctOn || temFetch,
        "Classificação e Top-N · ROW_NUMBER/RANK vs DISTINCT ON vs FETCH WITH TIES",
        "Ranking & Top-N · ROW_NUMBER/RANK vs DISTINCT ON vs FETCH WITH TIES",
        "Para escolher o primeiro registro por grupo ou lidar com empates, dá para usar ROW_NUMBER()/RANK() OVER (...), DISTINCT ON (...) ou FETCH FIRST ... WITH TIES.",
        "To pick the top row per group or handle ties, you can use ROW_NUMBER()/RANK() OVER (...), DISTINCT ON (...), or FETCH FIRST ... WITH TIES.",
        "Trade-off: ROW_NUMBER()/RANK() são SQL padrão portável e permitem filtros flexíveis (top-3 por grupo); DISTINCT ON é exclusivo do PostgreSQL, muito conciso e rápido para top-1 quando há índice alinhado ao ORDER BY; FETCH WITH TIES preserva empates sem subconsulta.",
        "Trade-off: ROW_NUMBER()/RANK() are portable standard SQL and handle top-N per group; DISTINCT ON is PostgreSQL-specific, concise, and fast for top-1 with a matching index; FETCH WITH TIES preserves ties cleanly without a subquery.");

    // 4. CTE (WITH) vs Subconsulta derivada vs LATERAL
    adicionarSe(out, temWith,
        "Estrutura · CTE (WITH) vs Subconsulta derivada vs LATERAL",
        "Structure · CTE (WITH) vs Derived subquery vs LATERAL",
        "Etapas intermediárias podem ser escritas com WITH (CTE), subconsultas no FROM (...) AS sub ou JOIN LATERAL.",
        "Intermediate steps can be written with WITH (CTEs), derived subqueries in FROM (...) AS sub, or JOIN LATERAL.",
        "Trade-off: CTEs deixam a leitura linear (de cima para baixo) e evitam repetição; no PostgreSQL 12+, CTEs não recursivas usadas uma vez são inlinadas automaticamente pelo planejador (salvo com AS MATERIALIZED), mantendo o mesmo desempenho de uma subconsulta.",
        "Trade-off: CTEs read cleanly top-to-bottom and avoid duplication; since PostgreSQL 12, single-use non-recursive CTEs are automatically inlined by the planner (unless AS MATERIALIZED is specified), matching derived subquery performance.");

    // 5. GROUP BY / HAVING vs Janela OVER (PARTITION BY ...)
    adicionarSe(out, temGroupBy && !temOver,
        "Granularidade · GROUP BY + HAVING vs Funções de janela (OVER)",
        "Granularity · GROUP BY + HAVING vs Window functions (OVER)",
        "GROUP BY reduz o resultado a uma linha por grupo; se precisasse manter cada linha individual junto da média/total do grupo, usaria OVER (PARTITION BY ...).",
        "GROUP BY collapses rows to one per group; if you needed to keep every individual row alongside its group average/total, you would use OVER (PARTITION BY ...).",
        "Trade-off: GROUP BY é mais barato quando o objetivo já é resumido por grupo (permite HashAggregate); funções de janela preservam o grão original mas costumam exigir ordenação por partição.",
        "Trade-off: GROUP BY is cheaper when output is already grouped (enabling HashAggregate); window functions preserve row-level detail at the cost of sorting per partition.");

    // 6. UNION vs UNION ALL
    adicionarSe(out, temUnion,
        "Combinação de conjuntos · UNION vs UNION ALL",
        "Combining sets · UNION vs UNION ALL",
        "UNION une resultados eliminando duplicatas; UNION ALL apenas empilha todas as linhas.",
        "UNION combines result sets while removing duplicates; UNION ALL simply appends all rows.",
        "Trade-off: quando você já sabe que os conjuntos são disjuntos (ou quer preservar repetições), UNION ALL evita ordenação/hash de deduplicação e é significativamente mais rápido.",
        "Trade-off: when the inputs are known to be disjoint (or duplicates should be kept), UNION ALL avoids sort/hash deduplication and runs significantly faster.");

    // 7. Condicionais (COALESCE / FILTER vs CASE WHEN)
    adicionarSe(out, temCoalesce || temCase || temFilter,
        "Expressões condicionais · COALESCE / FILTER vs CASE WHEN",
        "Conditional expressions · COALESCE / FILTER vs CASE WHEN",
        "Valores padrão para NULL podem usar COALESCE(col, 0) ou CASE WHEN col IS NULL THEN 0 ELSE col END; contagens condicionais aceitam COUNT(*) FILTER (WHERE ...) ou SUM(CASE WHEN ... THEN 1 ELSE 0 END).",
        "NULL fallbacks can use COALESCE(col, 0) or CASE WHEN col IS NULL THEN 0 ELSE col END; conditional counts accept COUNT(*) FILTER (WHERE ...) or SUM(CASE WHEN ... THEN 1 ELSE 0 END).",
        "Trade-off: desempenho quase idêntico; COALESCE e FILTER (WHERE ...) são mais curtos e legíveis, enquanto CASE WHEN cobre lógicas com vários ramos arbitrários.",
        "Trade-off: nearly identical runtime performance; COALESCE and FILTER (WHERE ...) are shorter and clearer, whereas CASE WHEN handles arbitrary multi-branch logic.");

    // 8. Busca textual (ILIKE vs LOWER() com índice)
    adicionarSe(out, temIlike,
        "Busca de texto · ILIKE vs LOWER(col) = ... / expressão indexada",
        "Text matching · ILIKE vs LOWER(col) = ... / expression index",
        "Comparações sem diferenciar maiúsculas podem usar ILIKE ou LOWER(coluna) = LOWER('valor').",
        "Case-insensitive matching can use ILIKE or LOWER(column) = LOWER('value').",
        "Trade-off: ILIKE é direto para buscas ad-hoc, mas um B-tree comum não o acelera; LOWER(col) = ... aproveita diretamente um índice de expressão CREATE INDEX ON tabela (LOWER(col)) em tabelas grandes.",
        "Trade-off: ILIKE is convenient for ad-hoc queries, but a plain B-tree cannot accelerate it; LOWER(col) = ... directly leverages an expression index CREATE INDEX ON table (LOWER(col)) on large tables.");

    // 9. Upsert (ON CONFLICT vs MERGE)
    adicionarSe(out, temOnConflict,
        "Upsert · INSERT ... ON CONFLICT vs MERGE",
        "Upsert · INSERT ... ON CONFLICT vs MERGE",
        "No PostgreSQL 15+, sincronizações de carga podem usar INSERT ... ON CONFLICT DO UPDATE ou o comando padrão SQL MERGE.",
        "In PostgreSQL 15+, upsert workflows can use INSERT ... ON CONFLICT DO UPDATE or standard SQL MERGE.",
        "Trade-off: ON CONFLICT garante atomicidade contra corrida de inserção simultânea na mesma chave única; MERGE é mais expressivo quando há múltiplos ramos (INSERT, UPDATE e DELETE) na mesma instrução.",
        "Trade-off: ON CONFLICT guarantees atomic conflict handling under concurrent inserts on the same unique key; MERGE shines when combining multiple INSERT, UPDATE, and DELETE branches in one statement.");

    // 10. Índices
    adicionarSe(out, temCreateIndex,
        "Estratégia de índices · Composto vs Parcial (WHERE) vs Cobertura (INCLUDE)",
        "Indexing strategy · Composite vs Partial (WHERE) vs Covering (INCLUDE)",
        "A mesma consulta pode ser acelerada por um B-tree composto, um índice parcial para um subconjunto quente ou um índice de cobertura com INCLUDE.",
        "A query can be sped up with a composite B-tree, a partial index for a hot subset, or a covering index using INCLUDE.",
        "Trade-off: todo índice acelera leituras compatíveis, mas encarece INSERT/UPDATE/DELETE e ocupa espaço; índices parciais reduzem drasticamente o tamanho em disco, e INCLUDE habilita Index Only Scan sem inflar as chaves internas da árvore.",
        "Trade-off: every index speeds up matching reads while adding write overhead and disk footprint; partial indexes shrink index size dramatically, and INCLUDE enables Index Only Scans without bloating internal tree keys.");

    // Fallback didático para missões simples de consulta ou DDL/DML/TCL
    if (out.empty()) {
        if (consulta) {
            out.push_back({
                std::string(texto("Expressividade declarativa do SQL", "Declarative SQL expressiveness")),
                std::string(texto(
                    "Em SQL você descreve o resultado desejado, não o passo a passo mecânico: diferentes ordens de predicados no WHERE, apelidos de tabela/coluna ou CTEs equivalentes chegam ao mesmo conjunto.",
                    "In SQL you describe the desired result, not a mechanical loop: different predicate orders in WHERE, table/column aliases, or equivalent CTEs produce the same result set.")),
                std::string(texto(
                    "Trade-off: o otimizador do PostgreSQL costuma gerar planos iguais para filtros equivalentes — priorize clareza e evite funções sobre a coluna filtrada (ex.: col + 1 > 10 em vez de col > 9) para preservar o uso de índices.",
                    "Trade-off: PostgreSQL's planner usually generates identical plans for equivalent filters — favor readability and avoid wrapping filtered columns in functions (e.g., col + 1 > 10 instead of col > 9) so indexes remain usable.")),
            });
        } else {
            out.push_back({
                std::string(texto("Múltiplos roteiros para o mesmo estado", "Multiple scripts for the same state")),
                std::string(texto(
                    "Em missões de estrutura e estado (DDL/DML/TCL), você pode combinar instruções em etapas separadas ou num único bloco (ex.: restrições inline na coluna vs no final do CREATE TABLE, ou ALTER TABLE posterior).",
                    "In state/schema missions (DDL/DML/TCL), you can split steps or combine them (e.g., inline column constraints vs table-level constraints, or a follow-up ALTER TABLE).")),
                std::string(texto(
                    "Trade-off: restrições nomeadas e declaradas na criação deixam erros mais claros e evitam reescritas de tabela em produção; comandos separados facilitam inspecionar o estado passo a passo.",
                    "Trade-off: named constraints declared at creation produce clearer errors and avoid production table rewrites; separate statements make step-by-step inspection easier.")),
            });
        }
    }

    return out;
}
