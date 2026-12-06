#include "sql/tokenizacao.hpp"

#include <algorithm>
#include <cctype>

namespace {
bool caracterePalavra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || c == '$' || u >= 128;
}

std::size_t fimDoComentario(std::string_view sql, std::size_t inicio) {
    auto i = inicio + 2;
    int nivel = 1;
    while (i < sql.size()) {
        const auto trecho = sql.substr(i);
        if (trecho.starts_with("/*")) {
            ++nivel;
            i += 2;
        } else if (trecho.starts_with("*/")) {
            i += 2;
            if (--nivel == 0) {
                return i;
            }
        } else {
            ++i;
        }
    }
    return sql.npos;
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
            const bool escape = c == '\'' && i > 0 && (sql[i-1] == 'E' || sql[i-1] == 'e')
                                && (i < 2 || !caracterePalavra(sql[i-2]));
            tokens.emplace_back(1, c);
            ++i;
            while (i < sql.size()) {
                const char ler = sql[i++];
                if (escape && ler == '\\' && i < sql.size()) {
                    ++i;
                } else if (ler == c) {
                    if (i < sql.size() && sql[i] == c) {
                        ++i;
                    } else {
                        break;
                    }
                }
            }
        } else if (c == '$') {
            const auto fimTag = sql.find('$', i + 1);
            const auto meio = fimTag == sql.npos ? std::string_view{} : sql.substr(i + 1, fimTag - i - 1);
            if (fimTag != sql.npos && std::ranges::all_of(meio, caracterePalavra)
                && (meio.empty() || !std::isdigit(static_cast<unsigned char>(meio.front())))) {
                const auto marca = sql.substr(i, fimTag - i + 1);
                const auto fim = sql.find(marca, fimTag + 1);
                i = fim == sql.npos ? sql.size() : fim + marca.size();
            } else {
                ++i;
            }
            tokens.emplace_back("$");
        } else if (caracterePalavra(c)) {
            const auto comeco = i++;
            while (i < sql.size() && caracterePalavra(sql[i])) {
                ++i;
            }
            std::string token(sql.substr(comeco, i - comeco));
            std::ranges::transform(token, token.begin(), [](unsigned char v) {
                return static_cast<char>(std::toupper(v));
            });
            tokens.push_back(std::move(token));
        } else {
            tokens.emplace_back(1, c);
            ++i;
        }
    }
    return tokens;
}

bool sqlIncompleto(std::string_view sql) {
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
                return true;
            }
            i = fim;
        } else if (c == '\'' || c == '"') {
            const bool escape = c == '\'' && i > 0 && (sql[i - 1] == 'E' || sql[i - 1] == 'e')
                                && (i < 2 || !caracterePalavra(sql[i - 2]));
            ++i;
            bool fechou = false;
            while (i < sql.size()) {
                const char ler = sql[i++];
                if (escape && ler == '\\' && i < sql.size()) {
                    ++i;
                } else if (ler == c) {
                    if (i < sql.size() && sql[i] == c) {
                        ++i;
                    } else {
                        fechou = true;
                        break;
                    }
                }
            }
            if (!fechou) {
                return true;
            }
        } else if (c == '$' && (i == 0 || !caracterePalavra(sql[i - 1]))) {
            const auto fimTag = sql.find('$', i + 1);
            const auto meio = fimTag == sql.npos ? std::string_view{} : sql.substr(i + 1, fimTag - i - 1);
            if (fimTag != sql.npos && std::ranges::all_of(meio, caracterePalavra)
                && (meio.empty() || !std::isdigit(static_cast<unsigned char>(meio.front())))) {
                const auto marca = sql.substr(i, fimTag - i + 1);
                const auto fim = sql.find(marca, fimTag + 1);
                if (fim == sql.npos) {
                    return true;
                }
                i = fim + marca.size();
            } else {
                ++i;
            }
        } else {
            parenteses += c == '(' ? 1 : c == ')' ? -1 : 0;
            ++i;
        }
    }
    if (parenteses > 0) {
        return true;
    }
    const auto tokens = palavras(sql);
    if (tokens.empty() || tokens.back() == ";") {
        return false;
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
    return std::ranges::find(continuam, std::string_view(ultimo)) != std::end(continuam);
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
            ++i;
            while (i < sql.size()) {
                if (sql[i] == c && i + 1 < sql.size() && sql[i + 1] == c) {
                    i += 2;
                } else if (sql[i++] == c) {
                    break;
                }
            }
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
            std::string maiuscula(palavra);
            std::ranges::transform(maiuscula, maiuscula.begin(), [](unsigned char v) { return static_cast<char>(std::toupper(v)); });
            const bool chave = std::ranges::find(mantidas, std::string_view(maiuscula)) != std::end(mantidas);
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
