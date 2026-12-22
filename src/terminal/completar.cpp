#include "terminal/completar.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/lexico.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <vector>

namespace {
constexpr std::array atalhosPt{
    "/editor", "/editar", "/rodar", "/rascunho", "/dados", "/esquema", "/relacoes", "/tabelas", "/etapas", "/dica", "/licao", "/conversar", "/modelo",
    "/preencher", "/checar", "/plano", "/painel", "/entrada", "/modo", "/expandir", "/mais",
    "/limpar", "/cena", "/reiniciar", "/voltar", "/menu", "/salvar", "/comandos", "/sair", "/guia",
    "/explicacao",
};
constexpr std::array atalhosEn{
    "/editor", "/edit", "/run", "/draft", "/data", "/schema", "/relations", "/tables", "/steps", "/hint", "/lesson", "/talk", "/solution",
    "/fill", "/check", "/plan", "/board", "/input", "/mode", "/expand", "/more",
    "/clear", "/scene", "/reset", "/back", "/menu", "/save", "/help", "/quit", "/guide",
    "/explanation",
};
constexpr std::array atalhosEditorPt{
    "/rodar", "/guardar", "/limpar", "/cancelar",
};
constexpr std::array atalhosEditorEn{
    "/run", "/keep", "/clear", "/cancel",
};
// Importante: manter "SELECT" como único termo iniciado por "SEL" preserva o completamento único "SEL\t" -> "SELECT ".
constexpr std::array termosSql{
    "SELECT", "FROM", "WHERE", "JOIN", "LEFT JOIN", "RIGHT JOIN", "FULL OUTER JOIN", "CROSS JOIN", "INNER JOIN",
    "ON", "USING", "ORDER BY", "GROUP BY", "HAVING", "LIMIT", "OFFSET", "WITH", "RECURSIVE", "DISTINCT",
    "UNION", "INTERSECT", "EXCEPT", "EXISTS", "NOT EXISTS", "BETWEEN", "ILIKE", "COALESCE", "NULLIF",
    "COUNT", "SUM", "AVG", "MIN", "MAX", "LENGTH", "ROUND", "SUBSTRING", "CASE", "WHEN", "THEN", "ELSE", "END", "OVER", "PARTITION BY",
    "ROW_NUMBER", "RANK", "DENSE_RANK", "LAG", "LEAD", "FILTER", "CREATE", "ALTER", "DROP",
    "TABLE", "INDEX", "VIEW", "FUNCTION", "TRIGGER", "POLICY", "INSERT", "INTO", "VALUES",
    "UPDATE", "SET", "DELETE", "RETURNING", "ON CONFLICT", "PRIMARY KEY", "FOREIGN KEY",
    "REFERENCES", "UNIQUE", "CHECK", "NOT NULL", "DEFAULT", "EXPLAIN", "BEGIN", "COMMIT", "ROLLBACK",
    "SAVEPOINT", "GRANT", "REVOKE",
};

constexpr std::array palavrasReservadasDeClausula{
    "WHERE", "JOIN", "INNER", "LEFT", "RIGHT", "FULL", "CROSS", "NATURAL", "ON", "USING",
    "GROUP", "ORDER", "HAVING", "LIMIT", "OFFSET", "UNION", "INTERSECT", "EXCEPT",
    "SET", "VALUES", "RETURNING", "WINDOW", "FOR", "AS", "FROM", "INTO", "SELECT",
};

bool caractereIdentificador(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_';
}

bool identificadorSimples(std::string_view s) {
    if (s.empty()) {
        return false;
    }
    const auto primeiro = static_cast<unsigned char>(s.front());
    if (!(std::isalpha(primeiro) || s.front() == '_')) {
        return false;
    }
    return std::ranges::all_of(s, caractereIdentificador);
}

bool palavraDeClausula(std::string_view maiusculo) {
    return std::ranges::find(palavrasReservadasDeClausula, maiusculo) != palavrasReservadasDeClausula.end();
}

std::string maiusculasAscii(std::string_view texto) {
    std::string saida(texto);
    for (char& c : saida) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return saida;
}

bool prefereMinusculas(std::string_view palavra) {
    bool temMinuscula = false;
    for (const unsigned char c : palavra) {
        if (c >= 'A' && c <= 'Z') {
            return false;
        }
        if (c >= 'a' && c <= 'z') {
            temMinuscula = true;
        }
    }
    return temMinuscula;
}

struct TokenContexto {
    std::string texto;
    std::string maiusculo;
    int nivel = 0;
};

struct ContextoExtraido {
    bool dentroDeLiteralOuComentario = false;
    std::vector<TabelaCatalogo> ctes;
    std::vector<std::pair<std::string, std::string>> apelidos;
};

enum class Salto { nenhum, pulou, aberto };

// Pula espaço, comentário e literal a partir de i. Um identificador entre aspas duplas vira token.
// Devolve 'aberto' quando o prefixo termina dentro de um comentário ou literal.
Salto pularNaoCodigo(std::string_view sql, std::size_t& i, bool stringsConformes, int nivel,
                     std::vector<TokenContexto>& tokens) {
    const auto resto = sql.substr(i);
    const char c = sql[i];
    if (std::isspace(static_cast<unsigned char>(c))) {
        ++i;
        return Salto::pulou;
    }
    std::size_t fim = sql.npos;
    if (resto.starts_with("--")) {
        fim = sql.find('\n', i);
        fim = fim == sql.npos ? fim : fim + 1;
    } else if (resto.starts_with("/*")) {
        fim = lexico::fimDoComentario(sql, i);
    } else if (c == '\'' || c == '"') {
        fim = lexico::fimDoTexto(sql, i, stringsConformes);
        if (fim != sql.npos && c == '"' && fim > i + 2) {
            const auto bruto = sql.substr(i + 1, fim - i - 2);
            tokens.push_back({std::string(bruto), maiusculasAscii(bruto), nivel});
        }
    } else if (c == '$' && (i == 0 || !lexico::caracterePalavra(sql[i - 1]))) {
        const auto marca = lexico::marcaDeCifrao(sql, i);
        if (marca.empty()) {
            return Salto::nenhum;
        }
        fim = lexico::fimDoCifrao(sql, i, marca);
    } else {
        return Salto::nenhum;
    }
    if (fim == sql.npos) {
        return Salto::aberto;
    }
    i = fim;
    return Salto::pulou;
}

// Lê parênteses, separadores e palavras. Devolve false para qualquer outro caractere.
bool lerSimbolo(std::string_view sql, std::size_t& i, int& nivel, std::vector<TokenContexto>& tokens) {
    const char c = sql[i];
    if (c == '(') {
        tokens.push_back({"(", "(", nivel++});
    } else if (c == ')') {
        nivel = std::max(0, nivel - 1);
        tokens.push_back({")", ")", nivel});
    } else if (c == ',' || c == ';' || c == '.') {
        const std::string s(1, c);
        tokens.push_back({s, s, nivel});
    } else if (caractereIdentificador(c)) {
        auto fim = i + 1;
        while (fim < sql.size() && caractereIdentificador(sql[fim])) {
            ++fim;
        }
        const auto palavra = sql.substr(i, fim - i);
        tokens.push_back({std::string(palavra), maiusculasAscii(palavra), nivel});
        i = fim;
        return true;
    } else {
        return false;
    }
    ++i;
    return true;
}

std::optional<std::vector<TokenContexto>> tokenizarPrefixo(std::string_view sql, bool stringsConformes) {
    std::vector<TokenContexto> tokens;
    int nivel = 0;
    for (std::size_t i = 0; i < sql.size();) {
        const auto salto = pularNaoCodigo(sql, i, stringsConformes, nivel, tokens);
        if (salto == Salto::aberto) {
            return std::nullopt;
        }
        if (salto == Salto::nenhum && !lerSimbolo(sql, i, nivel, tokens)) {
            ++i;
        }
    }
    return tokens;
}

// Percorre os tokens de uma lista WITH, sempre comparando no nível de parênteses da lista.
struct LeitorDeTokens {
    const std::vector<TokenContexto>& t;
    std::size_t k;
    int base;

    bool fim() const { return k >= t.size(); }
    bool simbolo(std::string_view texto) const { return !fim() && t[k].nivel == base && t[k].texto == texto; }
    bool palavra(std::string_view maiusculo) const { return !fim() && t[k].nivel == base && t[k].maiusculo == maiusculo; }
};

void lerColunasExplicitas(LeitorDeTokens& l, TabelaCatalogo& cte) {
    ++l.k;
    while (!l.fim() && !l.simbolo(")")) {
        if (l.t[l.k].nivel == l.base + 1 && identificadorSimples(l.t[l.k].texto)) {
            cte.colunas.push_back(minusculas(l.t[l.k].texto));
        }
        ++l.k;
    }
    if (!l.fim()) {
        ++l.k;
    }
}

// Sem colunas explícitas, a CTE herda o último identificador de cada item do SELECT.
void colunasDoSelect(const std::vector<TokenContexto>& t, std::size_t inicio, std::size_t fim, int base,
                     TabelaCatalogo& cte) {
    if (inicio >= fim || t[inicio].maiusculo != "SELECT") {
        return;
    }
    std::size_t p = inicio + 1;
    if (p < fim && t[p].nivel == base + 1 && (t[p].maiusculo == "DISTINCT" || t[p].maiusculo == "ALL")) {
        ++p;
    }
    const TokenContexto* ultimo = nullptr;
    const auto registrar = [&] {
        if (ultimo && identificadorSimples(ultimo->texto) && !palavraDeClausula(ultimo->maiusculo)) {
            cte.colunas.push_back(minusculas(ultimo->texto));
        }
        ultimo = nullptr;
    };
    for (; p < fim; ++p) {
        if (t[p].nivel != base + 1) {
            continue;
        }
        if (t[p].maiusculo == "FROM") {
            break;
        }
        if (t[p].texto == ",") {
            registrar();
        } else {
            ultimo = &t[p];
        }
    }
    registrar();
}

// Depois do AS: pula [NOT] MATERIALIZED e diz se o corpo "(" começa aqui.
bool chegarAoCorpo(LeitorDeTokens& l) {
    if (l.palavra("MATERIALIZED") || l.palavra("NOT")) {
        while (!l.fim() && !l.simbolo("(")) {
            ++l.k;
        }
    }
    return l.simbolo("(");
}

// Lê "nome [(colunas)] AS [[NOT] MATERIALIZED] (corpo)". Devolve true se outra CTE vier depois.
bool lerUmaCte(LeitorDeTokens& l, ContextoExtraido& ctx) {
    if (l.fim() || l.t[l.k].nivel != l.base || !identificadorSimples(l.t[l.k].texto)
        || palavraDeClausula(l.t[l.k].maiusculo)) {
        return false;
    }
    TabelaCatalogo cte{minusculas(l.t[l.k].texto), {}};
    ++l.k;
    const bool colunasExplicitas = l.simbolo("(");
    if (colunasExplicitas) {
        lerColunasExplicitas(l, cte);
    }
    if (!l.palavra("AS")) {
        return false;
    }
    ++l.k;
    if (!chegarAoCorpo(l)) {
        ctx.ctes.push_back(std::move(cte));
        return false;
    }
    const std::size_t inicioCorpo = ++l.k;
    while (!l.fim() && !l.simbolo(")")) {
        ++l.k;
    }
    if (!colunasExplicitas) {
        colunasDoSelect(l.t, inicioCorpo, l.k, l.base, cte);
    }
    ctx.ctes.push_back(std::move(cte));
    if (!l.fim()) {
        ++l.k;
    }
    if (!l.simbolo(",")) {
        return false;
    }
    ++l.k;
    return true;
}

// WITH [RECURSIVE] nome [(col1, col2)] AS ( SELECT ... ) [, nome2 ...]
void extrairCtes(const std::vector<TokenContexto>& tokens, ContextoExtraido& ctx) {
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].maiusculo != "WITH") {
            continue;
        }
        LeitorDeTokens leitor{tokens, i + 1, tokens[i].nivel};
        if (leitor.palavra("RECURSIVE")) {
            ++leitor.k;
        }
        while (lerUmaCte(leitor, ctx)) {
        }
    }
}

bool encerraFrom(std::string_view maiusculo) {
    constexpr std::array fim{"WHERE", "GROUP", "HAVING", "ORDER", "LIMIT", "OFFSET",
                             "UNION", "INTERSECT", "EXCEPT", "WINDOW", "RETURNING"};
    return std::ranges::find(fim, maiusculo) != fim.end();
}

void lerApelido(const std::vector<TokenContexto>& t, std::size_t ap, int nivelDaTabela, const std::string& tabela,
                ContextoExtraido& ctx) {
    if (ap < t.size() && t[ap].maiusculo == "AS") {
        ++ap;
        if (ap < t.size() && identificadorSimples(t[ap].texto)) {
            ctx.apelidos.emplace_back(minusculas(t[ap].texto), tabela);
        }
    } else if (ap < t.size() && t[ap].nivel == nivelDaTabela && identificadorSimples(t[ap].texto)
               && !palavraDeClausula(t[ap].maiusculo)) {
        ctx.apelidos.emplace_back(minusculas(t[ap].texto), tabela);
    }
}

// Lê "[ONLY] [esquema.]tabela [AS] apelido" a partir de alvo.
void registrarApelido(const std::vector<TokenContexto>& t, std::size_t alvo, ContextoExtraido& ctx) {
    if (alvo < t.size() && t[alvo].maiusculo == "ONLY") {
        ++alvo;
    }
    if (alvo >= t.size() || !identificadorSimples(t[alvo].texto) || palavraDeClausula(t[alvo].maiusculo)) {
        return;
    }
    std::size_t ap = alvo + 1;
    if (ap < t.size() && t[ap].texto == "." && ap + 1 < t.size()) {
        alvo = ap + 1;
        if (!identificadorSimples(t[alvo].texto)) {
            return;
        }
        ap = alvo + 1;
    }
    lerApelido(t, ap, t[alvo].nivel, minusculas(t[alvo].texto), ctx);
}

// FROM/JOIN/UPDATE/, tabela [AS] apelido
void extrairApelidos(const std::vector<TokenContexto>& tokens, ContextoExtraido& ctx) {
    bool emClausulaFrom = false;
    int nivelFrom = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto& tk = tokens[i];
        if (tk.texto == ";") {
            emClausulaFrom = false;
            continue;
        }
        const bool gatilho = tk.maiusculo == "FROM" || tk.maiusculo == "JOIN" || tk.maiusculo == "UPDATE"
            || (emClausulaFrom && tk.nivel == nivelFrom && tk.texto == ",");
        if (tk.maiusculo == "FROM") {
            emClausulaFrom = true;
            nivelFrom = tk.nivel;
        } else if (emClausulaFrom && tk.nivel == nivelFrom && encerraFrom(tk.maiusculo)) {
            emClausulaFrom = false;
        }
        if (gatilho) {
            registrarApelido(tokens, i + 1, ctx);
        }
    }
}

ContextoExtraido analisarPrefixo(std::string_view sql, bool stringsConformes) {
    ContextoExtraido ctx;
    const auto tokens = tokenizarPrefixo(sql, stringsConformes);
    if (!tokens) {
        ctx.dentroDeLiteralOuComentario = true;
        return ctx;
    }
    extrairCtes(*tokens, ctx);
    extrairApelidos(*tokens, ctx);
    return ctx;
}

class AcumuladorComplemento {
public:
    explicit AcumuladorComplemento(std::string_view palavra)
        : palavra_(palavra), chave_(minusculas(std::string(palavra))), usarMinusculas_(prefereMinusculas(palavra)) {}

    void oferecer(std::string_view candidato, bool termoMaiusculo = false) {
        const auto candidatoMinusculo = minusculas(std::string(candidato));
        if (!candidatoMinusculo.starts_with(chave_)) {
            return;
        }
        if (std::ranges::find(vistos_, candidatoMinusculo) != vistos_.end()) {
            return;
        }
        vistos_.push_back(candidatoMinusculo);

        const std::string ajustado = (termoMaiusculo && usarMinusculas_) ? candidatoMinusculo : std::string(candidato);
        const std::string_view sufixo = std::string_view(ajustado).substr(palavra_.size());
        if (coincidencias_++ == 0) {
            resultado_ = sufixo;
        } else {
            const auto fim = std::mismatch(
                resultado_.begin(), resultado_.end(), sufixo.begin(), sufixo.end(),
                [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
            resultado_.erase(fim.first, resultado_.end());
        }
    }

    std::string finalizar() const {
        if (coincidencias_ == 0) {
            return {};
        }
        return coincidencias_ == 1 ? resultado_ + ' ' : resultado_;
    }

private:
    std::string_view palavra_;
    std::string chave_;
    bool usarMinusculas_ = false;
    std::vector<std::string> vistos_;
    std::string resultado_;
    unsigned int coincidencias_ = 0;
};

std::string completarAtalho(std::string_view linhaAparadaEsquerda, Canal canal, std::span<const TabelaCatalogo> catalogo) {
    const auto espaco = linhaAparadaEsquerda.find_first_of(" \t\n\r");
    if (espaco == linhaAparadaEsquerda.npos) {
        AcumuladorComplemento acumulador(linhaAparadaEsquerda);
        if (canal == Canal::editor) {
            for (const auto item : (idiomaAtual() == Idioma::ingles ? atalhosEditorEn : atalhosEditorPt)) {
                acumulador.oferecer(item);
            }
        } else {
            for (const auto item : (idiomaAtual() == Idioma::ingles ? atalhosEn : atalhosPt)) {
                acumulador.oferecer(item);
            }
        }
        return acumulador.finalizar();
    }
    if (canal == Canal::editor) {
        return {};
    }
    const auto cmd = minusculas(std::string(linhaAparadaEsquerda.substr(0, espaco)));
    auto resto = linhaAparadaEsquerda.substr(espaco);
    const auto iniArg = resto.find_first_not_of(" \t");
    if (iniArg == resto.npos) {
        resto = {};
    } else {
        resto.remove_prefix(iniArg);
    }
    if (resto.find_first_of(" \t\n\r") != resto.npos || resto.empty()) {
        return {};
    }
    AcumuladorComplemento acumulador(resto);
    if (cmd == "/modo" || cmd == "/mode") {
        acumulador.oferecer("vi");
        acumulador.oferecer("emacs");
    } else if (cmd == "/entrada" || cmd == "/input") {
        acumulador.oferecer("psql");
        acumulador.oferecer("auto");
    } else if (cmd == "/dados" || cmd == "/data") {
        acumulador.oferecer(idiomaAtual() == Idioma::ingles ? "all" : "tudo");
    }
    if (cmd == "/dados" || cmd == "/data" || cmd == "/esquema" || cmd == "/schema") {
        for (const auto& relacao : catalogo) {
            acumulador.oferecer(relacao.nome);
        }
    }
    return acumulador.finalizar();
}
}

std::string complemento(std::string_view prefixo, Canal canal, std::span<const TabelaCatalogo> catalogo,
                        bool stringsConformes) {
    const auto primeiroVisivel = prefixo.find_first_not_of(" \t\n\r");
    if (primeiroVisivel == prefixo.npos) {
        return {};
    }
    const auto desdeInicio = prefixo.substr(primeiroVisivel);
    if (desdeInicio.starts_with('/')) {
        return completarAtalho(desdeInicio, canal, catalogo);
    }

    const auto contexto = analisarPrefixo(prefixo, stringsConformes);
    if (contexto.dentroDeLiteralOuComentario) {
        return {};
    }

    std::size_t iniPalavra = prefixo.size();
    while (iniPalavra > 0 && caractereIdentificador(prefixo[iniPalavra - 1])) {
        --iniPalavra;
    }
    const auto palavra = prefixo.substr(iniPalavra);

    // Qualificado: apelido.coluna ou tabela.coluna
    if (iniPalavra > 0 && prefixo[iniPalavra - 1] == '.') {
        const std::size_t fimQual = iniPalavra - 1;
        std::size_t iniQual = fimQual;
        while (iniQual > 0 && caractereIdentificador(prefixo[iniQual - 1])) {
            --iniQual;
        }
        const auto qualBruto = prefixo.substr(iniQual, fimQual - iniQual);
        if (!identificadorSimples(qualBruto)) {
            return {};
        }
        auto alvo = minusculas(std::string(qualBruto));
        for (auto it = contexto.apelidos.rbegin(); it != contexto.apelidos.rend(); ++it) {
            if (it->first == alvo) {
                alvo = it->second;
                break;
            }
        }
        AcumuladorComplemento acumulador(palavra);
        const auto oferecerColunas = [&](std::span<const TabelaCatalogo> fontes) {
            for (const auto& tabela : fontes) {
                if (minusculas(tabela.nome) == alvo) {
                    for (const auto& col : tabela.colunas) {
                        acumulador.oferecer(col);
                    }
                }
            }
        };
        oferecerColunas(catalogo);
        oferecerColunas(contexto.ctes);
        return acumulador.finalizar();
    }

    if (palavra.empty() || std::isdigit(static_cast<unsigned char>(palavra.front()))) {
        return {};
    }

    AcumuladorComplemento acumulador(palavra);
    for (const auto termo : termosSql) {
        acumulador.oferecer(termo, true);
    }
    for (const auto& cte : contexto.ctes) {
        acumulador.oferecer(cte.nome);
    }
    for (const auto& tabela : catalogo) {
        acumulador.oferecer(tabela.nome);
    }
    for (const auto& cte : contexto.ctes) {
        for (const auto& col : cte.colunas) {
            acumulador.oferecer(col);
        }
    }
    for (const auto& tabela : catalogo) {
        for (const auto& col : tabela.colunas) {
            acumulador.oferecer(col);
        }
    }
    return acumulador.finalizar();
}
