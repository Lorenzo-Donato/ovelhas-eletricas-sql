#include "sql/etapas.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/lexico.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <vector>

namespace {
struct TokenTopo {
    std::string upper;
    std::size_t inicio = 0;
    std::size_t fim = 0;
    bool palavra = false;
    bool pontoVirgula = false;
};

struct Varredura {
    std::vector<TokenTopo> tokens;
    bool temJanela = false;
    std::string erro;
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
    while (i < sql.size() && lexico::caracterePalavra(sql[i])) {
        ++i;
    }
    return i;
}

std::optional<std::size_t> pularIgnorado(std::string_view sql, std::size_t i, bool stringsConformes, bool& aberto) {
    const auto trecho = sql.substr(i);
    if (trecho.starts_with("--")) {
        const auto fim = sql.find('\n', i);
        return fim == sql.npos ? sql.size() : fim + 1;
    }
    if (trecho.starts_with("/*")) {
        const auto fim = lexico::fimDoComentario(sql, i);
        if (fim == sql.npos) {
            aberto = true;
            return sql.size();
        }
        return fim;
    }
    if (sql[i] == '\'' || sql[i] == '"') {
        const auto fim = lexico::fimDoTexto(sql, i, stringsConformes);
        if (fim == sql.npos) {
            aberto = true;
            return sql.size();
        }
        return fim;
    }
    if (sql[i] == '$' && (i == 0 || !lexico::caracterePalavra(sql[i - 1]))) {
        if (const auto marca = lexico::marcaDeCifrao(sql, i); !marca.empty()) {
            const auto fim = lexico::fimDoCifrao(sql, i, marca);
            if (fim == sql.npos) {
                aberto = true;
                return sql.size();
            }
            return fim;
        }
    }
    return std::nullopt;
}

Varredura varrerTopo(std::string_view sql, bool stringsConformes) {
    Varredura v;
    int nivel = 0;
    bool aberto = false;
    for (std::size_t i = 0; i < sql.size();) {
        if (const auto salto = pularIgnorado(sql, i, stringsConformes, aberto)) {
            if (aberto) {
                v.erro = mensagem("A consulta tem texto, identificador delimitado ou comentário em aberto; feche-o antes de usar /etapas.",
                                  "The query has an unclosed string, quoted identifier, or comment; close it before using /steps.");
                return v;
            }
            i = *salto;
            continue;
        }
        const char c = sql[i];
        if (c == '(' || c == ')') {
            nivel += c == '(' ? 1 : -1;
            if (nivel < 0) {
                v.erro = mensagem("Parênteses desbalanceados na consulta; revise antes de usar /etapas.",
                                  "Unbalanced parentheses in the query; fix them before using /steps.");
                return v;
            }
            ++i;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            const auto fim = avancarPalavra(sql, i);
            const auto up = maiuscula(sql.substr(i, fim - i));
            if (up == "OVER") {
                v.temJanela = true;
            }
            if (nivel == 0) {
                v.tokens.push_back({up, i, fim, true, false});
            }
            i = fim;
            continue;
        }
        if (nivel == 0 && c == ';') {
            v.tokens.push_back({";", i, i + 1, false, true});
        }
        ++i;
    }
    if (nivel != 0) {
        v.erro = mensagem("Parênteses desbalanceados na consulta; revise antes de usar /etapas.",
                          "Unbalanced parentheses in the query; fix them before using /steps.");
    }
    return v;
}

bool ehIsDistinctFrom(const std::vector<TokenTopo>& toks, std::size_t idx) {
    if (idx < 2 || toks[idx].upper != "FROM" || toks[idx - 1].upper != "DISTINCT") {
        return false;
    }
    if (toks[idx - 2].upper == "IS") {
        return true;
    }
    return idx >= 3 && toks[idx - 2].upper == "NOT" && toks[idx - 3].upper == "IS";
}

bool ehOperadorConjunto(std::string_view up) {
    return up == "UNION" || up == "INTERSECT" || up == "EXCEPT";
}

struct Marco {
    std::string chave;
    std::size_t inicio = 0;
    std::size_t fimChave = 0;
};

std::optional<Marco> interpretarMarco(const std::vector<TokenTopo>& toks, std::size_t& idx) {
    const auto& t = toks[idx];
    if (!t.palavra) {
        return std::nullopt;
    }
    static constexpr std::array<std::string_view, 7> simples{"SELECT", "FROM", "WHERE", "HAVING", "LIMIT", "OFFSET", "FETCH"};
    if (t.upper == "FROM" && ehIsDistinctFrom(toks, idx)) {
        return std::nullopt;
    }
    if (std::ranges::find(simples, t.upper) != simples.end()) {
        return Marco{t.upper, t.inicio, t.fim};
    }
    if ((t.upper == "GROUP" || t.upper == "ORDER") && idx + 1 < toks.size() && toks[idx + 1].upper == "BY") {
        const auto m = Marco{t.upper + " BY", t.inicio, toks[idx + 1].fim};
        ++idx;
        return m;
    }
    if (ehOperadorConjunto(t.upper)) {
        std::string op = t.upper;
        std::size_t fim = t.fim;
        if (idx + 1 < toks.size() && (toks[idx + 1].upper == "ALL" || toks[idx + 1].upper == "DISTINCT")) {
            op += ' ' + toks[idx + 1].upper;
            fim = toks[idx + 1].fim;
            ++idx;
        }
        return Marco{"SET:" + op, t.inicio, fim};
    }
    return std::nullopt;
}

void extrairDistinct(EtapasConsulta& out) {
    const auto s = out.selectTrecho;
    const auto up = maiuscula(s);
    if (!up.starts_with("DISTINCT")) {
        return;
    }
    if (s.size() > 8 && lexico::caracterePalavra(s[8])) {
        return;
    }
    out.temDistinct = true;
    auto resto = apararTrecho(std::string_view(s).substr(8));
    if (maiuscula(resto).starts_with("ON")) {
        const auto abre = resto.find('(');
        if (abre != resto.npos) {
            int n = 0;
            for (std::size_t j = abre; j < resto.size(); ++j) {
                n += resto[j] == '(' ? 1 : resto[j] == ')' ? -1 : 0;
                if (n == 0) {
                    out.distinctOnTrecho = apararTrecho(std::string_view(resto).substr(abre + 1, j - abre - 1));
                    out.selectTrecho = apararTrecho(std::string_view(resto).substr(j + 1));
                    return;
                }
            }
        }
    }
    out.selectTrecho = resto;
}

void atribuirClausula(EtapasConsulta& out, std::string_view chave, std::string trecho) {
    if (chave == "SELECT") {
        out.selectTrecho = std::move(trecho);
        extrairDistinct(out);
    } else if (chave == "FROM") out.fromTrecho = std::move(trecho);
    else if (chave == "WHERE") out.whereTrecho = std::move(trecho);
    else if (chave == "GROUP BY") out.groupByTrecho = std::move(trecho);
    else if (chave == "HAVING") out.havingTrecho = std::move(trecho);
    else if (chave == "ORDER BY") out.orderByTrecho = std::move(trecho);
    else if (chave == "LIMIT" || chave == "FETCH") out.limitTrecho = std::move(trecho);
    else if (chave == "OFFSET") out.offsetTrecho = std::move(trecho);
}

bool validarCabecalho(const std::vector<TokenTopo>& toks, EtapasConsulta& out) {
    if (toks.empty()) {
        out.limitacao = mensagem("Envie uma consulta SELECT primeiro (ou /etapas SELECT ...) para inspecionar o fluxo lógico.",
                                 "Run a SELECT query first (or /steps SELECT ...) to inspect its logical pipeline.");
        return false;
    }
    bool viuPontoVirgula = false;
    for (const auto& t : toks) {
        if (t.pontoVirgula) {
            viuPontoVirgula = true;
        } else if (viuPontoVirgula) {
            out.limitacao = mensagem("/etapas analisa uma única instrução SELECT por vez (há mais de um comando separado por ';').",
                                     "/steps analyzes a single SELECT statement at a time (multiple ';' statements found).");
            return false;
        }
    }
    const auto& prim = toks.front().upper;
    if (prim != "SELECT" && prim != "WITH") {
        out.limitacao = mensagem("/etapas decompõe consultas SELECT (ou WITH ... SELECT). Esta instrução começa com " + prim + " e não pode ser decomposta como fluxo de leitura.",
                                 "/steps decomposes SELECT (or WITH ... SELECT) queries. This statement starts with " + prim + " and cannot be broken down as a query pipeline.");
        return false;
    }
    if (prim == "WITH" && toks.size() > 1 && toks[1].upper == "RECURSIVE") {
        out.cteRecursiva = true;
    }
    return true;
}

std::vector<Marco> coletarMarcos(const std::vector<TokenTopo>& toks) {
    std::vector<Marco> marcos;
    int caseNivel = 0;
    for (std::size_t i = 0; i < toks.size(); ++i) {
        if (toks[i].upper == "CASE") {
            ++caseNivel;
            continue;
        }
        if (toks[i].upper == "END" && caseNivel > 0) {
            --caseNivel;
            continue;
        }
        if (caseNivel > 0) {
            continue;
        }
        if (const auto m = interpretarMarco(toks, i)) {
            marcos.push_back(*m);
        }
    }
    return marcos;
}
}

std::string EtapasConsulta::sqlPreAgrupamento() const {
    if (!podePrever()) {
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

EtapasConsulta analisarEtapasSql(std::string_view sql, bool stringsConformes) {
    EtapasConsulta out;
    const auto v = varrerTopo(sql, stringsConformes);
    if (!v.erro.empty()) {
        out.limitacao = v.erro;
        return out;
    }
    out.temJanela = v.temJanela;
    if (!validarCabecalho(v.tokens, out)) {
        return out;
    }
    const auto marcos = coletarMarcos(v.tokens);
    const auto primeiroSelect = std::ranges::find(marcos, std::string("SELECT"), &Marco::chave);
    if (primeiroSelect == marcos.end()) {
        out.limitacao = mensagem("Não foi encontrado um SELECT principal após WITH; /etapas só decompõe consultas de leitura.",
                                 "No main SELECT was found after WITH; /steps only decomposes read queries.");
        return out;
    }
    if (primeiroSelect->inicio > 0) {
        out.withPrefixo = apararTrecho(sql.substr(0, primeiroSelect->inicio));
    }
    bool emConjunto = false;
    const auto inicioIdx = static_cast<std::size_t>(primeiroSelect - marcos.begin());
    for (std::size_t k = inicioIdx; k < marcos.size(); ++k) {
        const auto& m = marcos[k];
        if (m.chave.starts_with("SET:")) {
            const auto op = m.chave.substr(4);
            if (out.operacaoConjunto.empty()) {
                out.operacaoConjunto = op;
            } else if (out.operacaoConjunto.find(op) == std::string::npos) {
                out.operacaoConjunto += " / " + op;
            }
            ++out.ramosConjunto;
            emConjunto = true;
            continue;
        }
        const auto fim = k + 1 < marcos.size() ? marcos[k + 1].inicio : sql.size();
        auto trecho = apararTrecho(sql.substr(m.fimChave, fim - m.fimChave));
        if (!emConjunto) {
            atribuirClausula(out, m.chave, std::move(trecho));
        } else if (m.chave == "ORDER BY" || m.chave == "LIMIT" || m.chave == "OFFSET" || m.chave == "FETCH") {
            atribuirClausula(out, m.chave, std::move(trecho));
        }
    }
    return out;
}
