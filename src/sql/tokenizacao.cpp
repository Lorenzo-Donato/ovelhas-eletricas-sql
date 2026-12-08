#include "sql/tokenizacao.hpp"
#include "nucleo/lexico.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {
using namespace lexico;

std::string maiusculas(std::string_view palavra) {
    std::string saida(palavra);
    std::ranges::transform(saida, saida.begin(), [](unsigned char v) { return static_cast<char>(std::toupper(v)); });
    return saida;
}
}

std::vector<std::string> palavras(std::string_view sql, bool stringsConformes) {
    std::vector<std::string> tokens;
    for (std::size_t i = 0; i < sql.size();) {
        const char c = sql[i];
        const auto atual = sql.substr(i);
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
        } else if (atual.starts_with("--")) {
            const auto fim = sql.find('\n', i + 2);
            i = fim == sql.npos ? sql.size() : fim + 1;
        } else if (atual.starts_with("/*")) {
            i = std::min(fimDoComentario(sql, i), sql.size());
        } else if (c == '\'' || c == '"') {
            tokens.emplace_back(1, c);
            i = std::min(fimDoTexto(sql, i, stringsConformes), sql.size());
        } else if (c == '$') {
            const auto marca = marcaDeCifrao(sql, i);
            i = marca.empty() ? i + 1 : std::min(fimDoCifrao(sql, i, marca), sql.size());
            tokens.emplace_back("$");
        } else if (caracterePalavra(c)) {
            const auto comeco = i++;
            while (i < sql.size() && caracterePalavra(sql[i])) {
                ++i;
            }
            tokens.push_back(maiusculas(sql.substr(comeco, i - comeco)));
        } else {
            tokens.emplace_back(1, c);
            ++i;
        }
    }
    return tokens;
}

EstadoSql estadoSql(std::string_view sql, bool stringsConformes) {
    const auto parenteses = saldoDeParenteses(sql, stringsConformes);
    if (!parenteses) {
        return EstadoSql::textoAberto;
    }
    if (*parenteses > 0) {
        return EstadoSql::incompleto;
    }
    const auto tokens = palavras(sql, stringsConformes);
    if (tokens.empty() || tokens.back() == ";") {
        return EstadoSql::completo;
    }
    static constexpr std::string_view continuam[] = {
        ",", "(", "=", "<", ">", "+", "-", "*", "/", ":", "||", "SELECT", "FROM", "WHERE", "AND", "OR", "NOT",
        "JOIN", "ON", "BY", "HAVING", "WITH", "RECURSIVE", "AS", "SET", "VALUES", "INTO", "UNION",
        "INTERSECT", "EXCEPT", "CASE", "WHEN", "THEN", "ELSE", "LEFT", "RIGHT", "INNER", "FULL",
        "CROSS", "OUTER", "LATERAL", "ORDER", "GROUP", "PARTITION", "IN", "IS", "BETWEEN", "LIKE",
        "ILIKE", "DISTINCT", "LIMIT", "OFFSET", "OVER", "USING", "TABLE", "UPDATE", "DELETE",
        "INSERT", "CREATE", "ALTER", "DROP", "GRANT", "REVOKE", "EXPLAIN", "RETURNING", "FILTER",
        "WINDOW", "FETCH", "REFERENCES", "CHECK", "INDEX", "VIEW", "TO", "ADD", "INCLUDE",
    };
    // "||" chega como dois tokens "|"; evitamos alocação temporária usando string_view.
    const std::string_view ultimo = tokens.back() == "|" ? std::string_view("||") : std::string_view(tokens.back());
    // "SELECT *" é completo, mas "SELECT 2 *" ou "WHERE carga *" continua na próxima linha.
    if (ultimo == "*" && tokens.size() >= 2 && (tokens[tokens.size() - 2] == "SELECT" || tokens[tokens.size() - 2] == ".")) {
        return EstadoSql::completo;
    }
    return std::ranges::find(continuam, ultimo) != std::end(continuam)
        ? EstadoSql::incompleto : EstadoSql::completo;
}

std::string esqueleto(std::string_view sql, bool stringsConformes) {
    static constexpr std::string_view mantidas[] = {
        "ADD", "AFTER", "ALL", "ALTER", "ALWAYS", "ANALYZE", "AND", "ANY", "ARRAY", "ARRAY_AGG", "AS", "ASC",
        "AT", "AUTHORIZATION", "AVG", "BEFORE", "BEGIN", "BETWEEN", "BIGINT", "BOOL_AND", "BOOL_OR", "BOOLEAN",
        "BTRIM", "BY", "BYPASSRLS", "CARDINALITY", "CASCADE", "CASE", "CAST", "CHECK", "COALESCE", "COLUMN",
        "COMMIT", "COMMITTED", "CONCAT_WS", "CONFLICT", "CONSTRAINT", "COUNT", "CREATE", "CROSS", "CUBE",
        "CURRENT", "CURRENT_DATE", "CURRENT_ROLE", "CURRENT_SCHEMA", "CURRENT_TIMESTAMP", "CURRENT_USER",
        "CYCLE", "DATE", "DATE_TRUNC", "DECLARE", "DEFAULT", "DEFINER", "DELETE", "DENSE_RANK", "DESC",
        "DISTINCT", "DO", "DROP", "EACH", "ELSE", "ENABLE", "END", "ESCAPE", "EXCEPT", "EXCEPTION", "EXCLUDED",
        "EXECUTE", "EXISTS", "EXPLAIN", "EXTRACT", "FALSE", "FETCH", "FILTER", "FIRST", "FOLLOWING",
        "FOR", "FOREIGN", "FORMAT", "FROM", "FULL", "FUNCTION", "GENERATE_SERIES", "GENERATED", "GRANT",
        "GREATEST", "GROUP", "GROUPING", "HAVING", "IDENTITY", "IF", "ILIKE", "IN", "INCLUDE", "INDEX", "INNER",
        "INSERT", "INT", "INTEGER", "INTERSECT", "INTERVAL", "INTO", "INVOKER", "IS", "ISOLATION", "JOIN",
        "JSONB", "KEY", "LAG", "LANGUAGE", "LAST", "LATERAL", "LEAD", "LEAST", "LEFT", "LENGTH", "LEVEL",
        "LIKE", "LIMIT", "LOCAL", "LOWER", "LPAD", "MAKE_INTERVAL", "MATERIALIZED", "MAX", "MD5", "MIN", "NEXT",
        "NOT", "NOTHING", "NOTICE", "NOW", "NULL", "NULLIF", "NULLS", "NUMERIC", "OFFSET", "ON", "ONLY", "OR",
        "ORDER", "OUTER", "OVER", "PARTITION", "PERFORM", "PLPGSQL", "POLICY", "PRECEDING", "PRIMARY", "PUBLIC",
        "QUERY", "RAISE", "RANGE", "RANK", "READ", "RECURSIVE", "REFERENCES", "REGEXP_MATCH", "REGEXP_MATCHES",
        "REGEXP_REPLACE", "RELEASE", "REPEAT", "REPEATABLE", "REPLACE", "RESET", "RESTRICT", "RETURN",
        "RETURNING", "RETURNS", "REVOKE", "RIGHT", "ROLE", "ROLLBACK", "ROLLUP", "ROUND", "ROW", "ROW_NUMBER",
        "ROW_TO_JSON", "ROWS", "SAVEPOINT", "SEARCH", "SECURITY", "SELECT", "SERIALIZABLE", "SESSION_USER",
        "SET", "SETOF", "SETS", "SHARE", "SMALLINT", "SPLIT_PART", "SQL", "STABLE", "STORED", "STRING_AGG",
        "SUBSTR", "SUBSTRING", "SUM", "TABLE", "TEMP", "TEMPORARY", "TEXT", "THEN", "TIES", "TIME", "TIMESTAMP",
        "TIMESTAMPTZ", "TO", "TRANSACTION", "TRIGGER", "TRIM", "TRUE", "TRUNCATE", "UNBOUNDED", "UNION",
        "UNIQUE", "UNLOGGED", "UNNEST", "UPDATE", "UPPER", "USING", "VALIDATE", "VALUES", "VIEW", "VOLATILE",
        "WHEN", "WHERE", "WINDOW", "WITH", "WITHOUT", "WRITE", "ZONE",
    };
    std::string saida;
    for (std::size_t i = 0; i < sql.size();) {
        const char c = sql[i];
        const auto atual = sql.substr(i);
        if (atual.starts_with("--")) {
            const auto fim = sql.find('\n', i);
            i = fim == sql.npos ? sql.size() : fim;
        } else if (atual.starts_with("/*")) {
            i = std::min(fimDoComentario(sql, i), sql.size());
        } else if (c == '\'' || c == '"') {
            i = std::min(fimDoTexto(sql, i, stringsConformes), sql.size());
            saida += c == '\'' ? "'___'" : "___";
        } else if (std::isdigit(static_cast<unsigned char>(c)) && (i == 0 || !caracterePalavra(sql[i - 1]))) {
            while (i < sql.size() && (std::isalnum(static_cast<unsigned char>(sql[i])) || sql[i] == '.')) {
                saida += sql[i++];
            }
        } else if (caracterePalavra(c) && c != '$') {
            const auto comeco = i;
            while (i < sql.size() && caracterePalavra(sql[i])) {
                ++i;
            }
            const auto palavra = sql.substr(comeco, i - comeco);
            const bool chave = std::ranges::find(mantidas, std::string_view(maiusculas(palavra))) != std::end(mantidas);
            saida += chave ? std::string(palavra) : std::string("___");
        } else {
            saida += c;
            ++i;
        }
    }
    return saida;
}

bool temTermo(const std::vector<std::string>& tokens, std::string_view termo) {
    const auto esperado = palavras(termo);
    return std::search(tokens.begin(), tokens.end(), esperado.begin(), esperado.end()) != tokens.end();
}

std::string_view rotuloDoTermo(std::string_view termo) {
    using Par = std::pair<std::string_view, std::string_view>;
    static constexpr Par rotulos[] = {{"LEFT", "LEFT JOIN"}, {"RIGHT", "RIGHT JOIN"}, {"FULL", "FULL JOIN"}};
    const auto it = std::ranges::find(rotulos, termo, &Par::first);
    return it == std::end(rotulos) ? termo : it->second;
}
