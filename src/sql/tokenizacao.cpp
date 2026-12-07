#include "sql/tokenizacao.hpp"
#include "sql/lexico.hpp"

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

std::vector<std::string> palavras(std::string_view sql) {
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
            i = std::min(fimDoTexto(sql, i), sql.size());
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

EstadoSql estadoSql(std::string_view sql) {
    int parenteses = 0;
    for (std::size_t i = 0; i < sql.size();) {
        const auto atual = sql.substr(i);
        const char c = sql[i];
        if (atual.starts_with("--")) {
            const auto fim = sql.find('\n', i);
            if (fim == sql.npos) {
                break; // um comentário de linha termina com a linha
            }
            i = fim + 1;
        } else if (atual.starts_with("/*")) {
            const auto fim = fimDoComentario(sql, i);
            if (fim == sql.npos) {
                return EstadoSql::textoAberto;
            }
            i = fim;
        } else if (c == '\'' || c == '"') {
            i = fimDoTexto(sql, i);
            if (i == sql.npos) {
                return EstadoSql::textoAberto;
            }
        } else if (c == '$' && (i == 0 || !caracterePalavra(sql[i - 1]))) {
            const auto marca = marcaDeCifrao(sql, i);
            if (marca.empty()) {
                ++i;
            } else if (i = fimDoCifrao(sql, i, marca); i == sql.npos) {
                return EstadoSql::textoAberto;
            }
        } else {
            parenteses += c == '(' ? 1 : c == ')' ? -1 : 0;
            ++i;
        }
    }
    if (parenteses > 0) {
        return EstadoSql::incompleto;
    }
    const auto tokens = palavras(sql);
    if (tokens.empty() || tokens.back() == ";") {
        return EstadoSql::completo;
    }
    static constexpr std::string_view continuam[] = {
        ",", "(", "=", "<", ">", "+", "-", "/", "||", "SELECT", "FROM", "WHERE", "AND", "OR", "NOT",
        "JOIN", "ON", "BY", "HAVING", "WITH", "RECURSIVE", "AS", "SET", "VALUES", "INTO", "UNION",
        "INTERSECT", "EXCEPT", "CASE", "WHEN", "THEN", "ELSE", "LEFT", "RIGHT", "INNER", "FULL",
        "CROSS", "OUTER", "LATERAL", "ORDER", "GROUP", "PARTITION", "IN", "IS", "BETWEEN", "LIKE",
        "ILIKE", "DISTINCT", "LIMIT", "OFFSET", "OVER", "USING", "TABLE", "UPDATE", "DELETE",
        "INSERT", "CREATE", "ALTER", "DROP", "GRANT", "REVOKE", "EXPLAIN", "RETURNING", "FILTER",
        "WINDOW", "FETCH", "REFERENCES", "CHECK", "INDEX", "VIEW", "TO", "ADD", "INCLUDE",
    };
    // "||" chega como dois tokens "|"; basta olhar o último.
    const auto& ultimo = tokens.back() == "|" ? std::string("||") : tokens.back();
    return std::ranges::find(continuam, std::string_view(ultimo)) != std::end(continuam)
        ? EstadoSql::incompleto : EstadoSql::completo;
}

std::string esqueleto(std::string_view sql) {
    static constexpr std::string_view mantidas[] = {
        "ADD", "AFTER", "ALL", "ALTER", "ALWAYS", "ANALYZE", "AND", "ANY", "ARRAY", "AS", "ASC", "AVG",
        "BEFORE", "BEGIN", "BETWEEN", "BIGINT", "BOOLEAN", "BTRIM", "BY", "CASCADE", "CASE", "CHECK",
        "COALESCE", "COMMIT", "CONFLICT", "CONSTRAINT", "COUNT", "CREATE", "CROSS", "CURRENT", "CYCLE",
        "DATE", "DEFAULT", "DELETE", "DENSE_RANK", "DESC", "DISTINCT", "DO", "DROP", "EACH", "ELSE", "END",
        "EXCEPT", "EXCLUDED", "EXECUTE", "EXISTS", "EXPLAIN", "FALSE", "FETCH", "FILTER", "FIRST", "FOLLOWING",
        "FOR", "FOREIGN", "FROM", "FULL", "FUNCTION", "GENERATED", "GRANT", "GREATEST", "GROUP", "HAVING",
        "IDENTITY", "IF", "IN", "INCLUDE", "INDEX", "INNER", "INSERT", "INT", "INTEGER", "INTERSECT", "INTERVAL",
        "INTO", "IS", "JOIN", "KEY", "LAG", "LAST", "LATERAL", "LEAD", "LEAST", "LEFT", "LENGTH", "LIKE",
        "ILIKE", "LIMIT", "LOWER", "MAX", "MIN", "NEXT", "NOT", "NOTHING", "NULL", "NULLIF", "NULLS",
        "NUMERIC", "OFFSET", "ON", "ONLY", "OR", "ORDER", "OUTER", "OVER", "PARTITION", "PRECEDING", "PRIMARY",
        "RANGE", "RANK", "RECURSIVE", "REFERENCES", "RELEASE", "RESET", "RETURNING", "REVOKE", "RIGHT", "ROLE",
        "ROLLBACK", "ROUND", "ROW", "ROWS", "ROW_NUMBER", "SAVEPOINT", "SEARCH", "SELECT", "SET", "SMALLINT",
        "STORED", "SUM", "TABLE", "TEXT", "THEN", "TIES", "TIMESTAMP", "TO", "TRIM", "TRUE", "UNBOUNDED",
        "UNION", "UNIQUE", "UPDATE", "UPPER", "USING", "VALIDATE", "VALUES", "VIEW", "WHEN", "WHERE",
        "WINDOW", "WITH", "WITHOUT", "ZONE",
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
            i = std::min(fimDoTexto(sql, i), sql.size());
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
