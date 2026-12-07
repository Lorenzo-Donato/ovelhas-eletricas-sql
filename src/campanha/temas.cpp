#include "campanha/conteudo.hpp"

#include <array>

// O tema aparece no cabeçalho de cada desafio. Eco e Aurora cobram uma técnica diferente
// da Vigília da mesma sala, então cada um declara o seu aqui, nas duas línguas.
namespace {
struct Tema {
    std::string_view pt;
    std::string_view en;
};

// Por sala: Eco e Aurora.
constexpr std::array<std::array<Tema, totalGraus - 1>, totalSalas> temas{{
    {{{"DATE / filtro de calendário", "DATE / calendar filter"}, {"SELECT / CASE", "SELECT / CASE"}}},
    {{{"WHERE / BETWEEN / AND", "WHERE / BETWEEN / AND"},
      {"ORDER BY / FETCH FIRST WITH TIES", "ORDER BY / FETCH FIRST WITH TIES"}}},
    {{{"IS NULL como coluna / COALESCE", "IS NULL as a column / COALESCE"},
      {"BTRIM / NULLIF / COALESCE", "BTRIM / NULLIF / COALESCE"}}},
    {{{"NOW() / prazo de retorno", "NOW() / return deadline"}, {"JOIN / autojunção", "JOIN / self join"}}},
    {{{"LEFT JOIN / lado preservado", "LEFT JOIN / preserved side"},
      {"LEFT JOIN / condição no ON / IS NULL", "LEFT JOIN / condition in ON / IS NULL"}}},
    {{{"GROUP BY / COUNT / FILTER", "GROUP BY / COUNT / FILTER"},
      {"GROUP BY / SUM / AVG / HAVING", "GROUP BY / SUM / AVG / HAVING"}}},
    {{{"DDL / IDENTITY / DEFAULT", "DDL / IDENTITY / DEFAULT"},
      {"DDL / IDENTITY / colunas geradas", "DDL / IDENTITY / generated columns"}}},
    {{{"DDL / UNIQUE composto / ON DELETE CASCADE", "DDL / composite UNIQUE / ON DELETE CASCADE"},
      {"DDL / NOT VALID / VALIDATE CONSTRAINT", "DDL / NOT VALID / VALIDATE CONSTRAINT"}}},
    {{{"DML / UPDATE ... FROM", "DML / UPDATE ... FROM"},
      {"DML / INSERT ... SELECT / NOT EXISTS", "DML / INSERT ... SELECT / NOT EXISTS"}}},
    {{{"ON CONFLICT / EXCLUDED / soma", "ON CONFLICT / EXCLUDED / accumulate"},
      {"ON CONFLICT / DO UPDATE ... WHERE", "ON CONFLICT / DO UPDATE ... WHERE"}}},
    {{{"DCL / privilégio por coluna", "DCL / column privileges"},
      {"DCL / views / privilégio mínimo", "DCL / views / least privilege"}}},
    {{{"TCL / ROLLBACK de vários comandos", "TCL / multi-statement ROLLBACK"},
      {"TCL / nível de isolamento", "TCL / transaction isolation"}}},
    {{{"TCL / vários SAVEPOINTs", "TCL / multiple SAVEPOINTs"}, {"TCL / RELEASE SAVEPOINT", "TCL / RELEASE SAVEPOINT"}}},
    {{{"CTE / várias etapas", "CTE / chained steps"}, {"CTE / comparação com a média", "CTE / comparing to the average"}}},
    {{{"Funções de janela / DENSE_RANK", "Window functions / DENSE_RANK"},
      {"Funções de janela / SUM acumulada / frames", "Window functions / running SUM / frames"}}},
    {{{"Índice composto / direções mistas", "Composite indexes / mixed sort directions"},
      {"Índice de cobertura / INCLUDE", "Covering index / INCLUDE"}}},
    {{{"Índice parcial por expressão / upper", "Partial expression index / upper"},
      {"Índice parcial composto por expressão", "Composite partial expression index"}}},
    {{{"CTE recursiva / menor caminho", "Recursive CTE / shortest paths"},
      {"WITH RECURSIVE / CYCLE / contagem de caminhos", "WITH RECURSIVE / CYCLE / path counting"}}},
}};
}

std::string_view temaProprio(LicaoId id, bool ingles) {
    if (id.grau == Grau::vigilia || fazParteDeExpansao(id.sala)) {
        return {};
    }
    const auto& t = temas.at(static_cast<std::size_t>(id.sala)).at(static_cast<std::size_t>(id.grau) - 1);
    return ingles ? t.en : t.pt;
}
