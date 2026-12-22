#include "sql/etapas.hpp"
#include "nucleo/lexico.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <vector>

namespace {
struct Marco {
    std::string chave;
    std::size_t inicio = 0;
    std::size_t fimChave = 0;
};

std::string maiuscula(std::string_view s) {
    std::string r(s);
    std::ranges::transform(r, r.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return r;
}

std::string apararTrecho(std::string_view s) {
    while (!s.empty() && (std::isspace(static_cast<unsigned char>(s.front())) || s.front() == ';')) {
        s.remove_prefix(1);
    }
    while (!s.empty() && (std::isspace(static_cast<unsigned char>(s.back())) || s.back() == ';')) {
        s.remove_suffix(1);
    }
    return std::string(s);
}

std::size_t avancarPalavra(std::string_view sql, std::size_t i) {
    while (i < sql.size() && (std::isalnum(static_cast<unsigned char>(sql[i])) || sql[i] == '_')) {
        ++i;
    }
    return i;
}

std::size_t pularEspecial(std::string_view sql, std::size_t i) {
    const auto trecho = sql.substr(i);
    if (trecho.starts_with("--")) {
        const auto fim = sql.find('\n', i);
        return fim == sql.npos ? sql.size() : fim + 1;
    }
    if (trecho.starts_with("/*")) {
        const auto fim = lexico::fimDoComentario(sql, i);
        return fim == sql.npos ? sql.size() : fim;
    }
    if (sql[i] == '\'' || sql[i] == '"') {
        const auto fim = lexico::fimDoTexto(sql, i, true);
        return fim == sql.npos ? sql.size() : fim;
    }
    return i;
}

std::optional<Marco> lerClausula(std::string_view sql, std::size_t inicio, std::size_t fim) {
    static constexpr std::array<std::string_view, 6> simples{"SELECT", "FROM", "WHERE", "HAVING", "LIMIT", "FETCH"};
    const auto pal = maiuscula(sql.substr(inicio, fim - inicio));
    if (std::ranges::find(simples, pal) != simples.end()) {
        return Marco{pal, inicio, fim};
    }
    if (pal != "GROUP" && pal != "ORDER") {
        return std::nullopt;
    }
    auto p = fim;
    while (p < sql.size() && std::isspace(static_cast<unsigned char>(sql[p]))) {
        ++p;
    }
    const auto fimBy = avancarPalavra(sql, p);
    if (maiuscula(sql.substr(p, fimBy - p)) == "BY") {
        return Marco{pal + " BY", inicio, fimBy};
    }
    return std::nullopt;
}

std::vector<Marco> localizarClausulas(std::string_view sql) {
    std::vector<Marco> marcos;
    int nivel = 0;
    for (std::size_t i = 0; i < sql.size();) {
        if (const auto salto = pularEspecial(sql, i); salto > i) {
            i = salto;
            continue;
        }
        if (sql[i] == '(' || sql[i] == ')') {
            nivel += sql[i] == '(' ? 1 : -1;
            ++i;
            continue;
        }
        if (nivel == 0 && (std::isalpha(static_cast<unsigned char>(sql[i])) || sql[i] == '_')) {
            const auto fim = avancarPalavra(sql, i);
            if (const auto marco = lerClausula(sql, i, fim)) {
                marcos.push_back(*marco);
                i = marco->fimChave;
                continue;
            }
            i = fim;
            continue;
        }
        ++i;
    }
    return marcos;
}

void atribuirTrecho(EtapasConsulta& out, const std::string& chave, std::string trecho) {
    if (chave == "FROM") out.fromTrecho = std::move(trecho);
    else if (chave == "WHERE") out.whereTrecho = std::move(trecho);
    else if (chave == "GROUP BY") out.groupByTrecho = std::move(trecho);
    else if (chave == "HAVING") out.havingTrecho = std::move(trecho);
    else if (chave == "ORDER BY") out.orderByTrecho = std::move(trecho);
    else if (chave == "LIMIT" || chave == "FETCH") out.limitTrecho = std::move(trecho);
}
}

std::string EtapasConsulta::sqlPreAgrupamento() const {
    if (fromTrecho.empty()) {
        return {};
    }
    std::string sql;
    if (!withPrefixo.empty()) {
        sql += withPrefixo + ' ';
    }
    sql += "SELECT * FROM " + fromTrecho;
    if (!whereTrecho.empty()) {
        sql += " WHERE " + whereTrecho;
    }
    sql += " LIMIT 6;";
    return sql;
}

EtapasConsulta analisarEtapasSql(std::string_view sql) {
    EtapasConsulta out;
    const auto marcos = localizarClausulas(sql);
    for (std::size_t k = 0; k < marcos.size(); ++k) {
        if (marcos[k].chave == "SELECT" && out.withPrefixo.empty() && marcos[k].inicio > 0) {
            const auto antes = apararTrecho(sql.substr(0, marcos[k].inicio));
            if (maiuscula(std::string_view(antes).substr(0, 4)) == "WITH") {
                out.withPrefixo = antes;
            }
            continue;
        }
        const auto fim = k + 1 < marcos.size() ? marcos[k + 1].inicio : sql.size();
        atribuirTrecho(out, marcos[k].chave, apararTrecho(sql.substr(marcos[k].fimChave, fim - marcos[k].fimChave)));
    }
    return out;
}
