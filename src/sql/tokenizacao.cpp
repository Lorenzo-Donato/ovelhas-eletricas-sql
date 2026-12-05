#include "sql/tokenizacao.hpp"

#include <algorithm>
#include <cctype>

namespace {
bool caracterePalavra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || c == '$' || u >= 128;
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
            i += 2;
            int nivel = 1;
            while (i < sql.size() && nivel > 0) {
                if (sql.substr(i).starts_with("/*")) {
                    ++nivel;
                    i += 2;
                } else if (sql.substr(i).starts_with("*/")) {
                    --nivel;
                    i += 2;
                } else {
                    ++i;
                }
            }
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

bool temTermo(const std::vector<std::string>& tokens, std::string_view termo) {
    const auto esperado = palavras(termo);
    return std::search(tokens.begin(), tokens.end(), esperado.begin(), esperado.end()) != tokens.end();
}
