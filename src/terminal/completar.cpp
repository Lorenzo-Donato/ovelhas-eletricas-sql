#include "terminal/completar.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/lexico.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <vector>

namespace {
constexpr std::array atalhosPt{
    "/editor", "/editar", "/rodar", "/rascunho", "/dados", "/esquema", "/relacoes", "/dica", "/licao", "/conversar", "/modelo",
    "/preencher", "/checar", "/plano", "/painel", "/entrada", "/modo", "/expandir", "/mais",
    "/limpar", "/cena", "/reiniciar", "/voltar", "/menu", "/salvar", "/comandos", "/sair", "/guia",
    "/explicacao",
};
constexpr std::array atalhosEn{
    "/editor", "/edit", "/run", "/draft", "/data", "/schema", "/relations", "/hint", "/lesson", "/talk", "/solution",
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
    "COUNT", "SUM", "AVG", "MIN", "MAX", "CASE", "WHEN", "THEN", "ELSE", "END", "OVER", "PARTITION BY",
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

ContextoExtraido analisarPrefixo(std::string_view sql, bool stringsConformes) {
    ContextoExtraido ctx;
    std::vector<TokenContexto> tokens;
    int nivel = 0;

    for (std::size_t i = 0; i < sql.size();) {
        const auto resto = sql.substr(i);
        const char c = sql[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }
        if (resto.starts_with("--")) {
            const auto fim = sql.find('\n', i);
            if (fim == sql.npos) {
                ctx.dentroDeLiteralOuComentario = true;
                return ctx;
            }
            i = fim + 1;
            continue;
        }
        if (resto.starts_with("/*")) {
            const auto fim = lexico::fimDoComentario(sql, i);
            if (fim == sql.npos) {
                ctx.dentroDeLiteralOuComentario = true;
                return ctx;
            }
            i = fim;
            continue;
        }
        if (c == '\'' || c == '"') {
            const auto fim = lexico::fimDoTexto(sql, i, stringsConformes);
            if (fim == sql.npos) {
                ctx.dentroDeLiteralOuComentario = true;
                return ctx;
            }
            if (c == '"' && fim > i + 2) {
                const auto bruto = sql.substr(i + 1, fim - i - 2);
                tokens.push_back({std::string(bruto), maiusculasAscii(bruto), nivel});
            }
            i = fim;
            continue;
        }
        if (c == '$' && (i == 0 || !lexico::caracterePalavra(sql[i - 1]))) {
            const auto marca = lexico::marcaDeCifrao(sql, i);
            if (!marca.empty()) {
                const auto fim = lexico::fimDoCifrao(sql, i, marca);
                if (fim == sql.npos) {
                    ctx.dentroDeLiteralOuComentario = true;
                    return ctx;
                }
                i = fim;
                continue;
            }
        }
        if (c == '(') {
            tokens.push_back({"(", "(", nivel});
            ++nivel;
            ++i;
            continue;
        }
        if (c == ')') {
            nivel = std::max(0, nivel - 1);
            tokens.push_back({")", ")", nivel});
            ++i;
            continue;
        }
        if (c == ',' || c == ';' || c == '.') {
            std::string s(1, c);
            tokens.push_back({s, s, nivel});
            ++i;
            continue;
        }
        if (caractereIdentificador(c)) {
            auto fim = i + 1;
            while (fim < sql.size() && caractereIdentificador(sql[fim])) {
                ++fim;
            }
            const auto palavra = sql.substr(i, fim - i);
            tokens.push_back({std::string(palavra), maiusculasAscii(palavra), nivel});
            i = fim;
            continue;
        }
        ++i;
    }

    // Extrai CTEs: WITH [RECURSIVE] nome [(col1, col2)] AS ( SELECT ... ) [, nome2 ...]
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].maiusculo != "WITH") {
            continue;
        }
        const int base = tokens[i].nivel;
        std::size_t k = i + 1;
        if (k < tokens.size() && tokens[k].nivel == base && tokens[k].maiusculo == "RECURSIVE") {
            ++k;
        }
        while (k < tokens.size()) {
            if (tokens[k].nivel != base || !identificadorSimples(tokens[k].texto)
                || palavraDeClausula(tokens[k].maiusculo)) {
                break;
            }
            TabelaCatalogo cte{minusculas(tokens[k].texto), {}};
            ++k;
            bool colunasExplicitas = false;
            if (k < tokens.size() && tokens[k].nivel == base && tokens[k].texto == "(") {
                colunasExplicitas = true;
                ++k;
                while (k < tokens.size() && !(tokens[k].nivel == base && tokens[k].texto == ")")) {
                    if (tokens[k].nivel == base + 1 && identificadorSimples(tokens[k].texto)) {
                        cte.colunas.push_back(minusculas(tokens[k].texto));
                    }
                    ++k;
                }
                if (k < tokens.size() && tokens[k].texto == ")") {
                    ++k;
                }
            }
            if (k < tokens.size() && tokens[k].nivel == base && tokens[k].maiusculo == "AS") {
                ++k;
            } else {
                break;
            }
            if (k < tokens.size() && tokens[k].nivel == base && (tokens[k].maiusculo == "MATERIALIZED" || tokens[k].maiusculo == "NOT")) {
                while (k < tokens.size() && !(tokens[k].nivel == base && tokens[k].texto == "(")) {
                    ++k;
                }
            }
            if (k >= tokens.size() || tokens[k].nivel != base || tokens[k].texto != "(") {
                ctx.ctes.push_back(std::move(cte));
                break;
            }
            ++k;
            const std::size_t inicioCorpo = k;
            while (k < tokens.size() && !(tokens[k].nivel == base && tokens[k].texto == ")")) {
                ++k;
            }
            const std::size_t fimCorpo = k;
            if (!colunasExplicitas && inicioCorpo < fimCorpo && tokens[inicioCorpo].maiusculo == "SELECT") {
                std::size_t p = inicioCorpo + 1;
                if (p < fimCorpo && tokens[p].nivel == base + 1
                    && (tokens[p].maiusculo == "DISTINCT" || tokens[p].maiusculo == "ALL")) {
                    ++p;
                }
                std::vector<TokenContexto> item;
                const auto registrarItem = [&] {
                    if (item.empty()) {
                        return;
                    }
                    const auto& ultimo = item.back();
                    if (identificadorSimples(ultimo.texto) && !palavraDeClausula(ultimo.maiusculo)) {
                        cte.colunas.push_back(minusculas(ultimo.texto));
                    }
                    item.clear();
                };
                for (; p < fimCorpo; ++p) {
                    if (tokens[p].nivel == base + 1 && tokens[p].maiusculo == "FROM") {
                        break;
                    }
                    if (tokens[p].nivel == base + 1 && tokens[p].texto == ",") {
                        registrarItem();
                    } else if (tokens[p].nivel == base + 1) {
                        item.push_back(tokens[p]);
                    }
                }
                registrarItem();
            }
            ctx.ctes.push_back(std::move(cte));
            if (k < tokens.size() && tokens[k].texto == ")") {
                ++k;
            }
            if (k < tokens.size() && tokens[k].nivel == base && tokens[k].texto == ",") {
                ++k;
            } else {
                break;
            }
        }
    }

    // Extrai apelidos: FROM/JOIN/UPDATE/, tabela [AS] apelido
    bool emClausulaFrom = false;
    int nivelFrom = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto& tk = tokens[i];
        if (tk.texto == ";") {
            emClausulaFrom = false;
            continue;
        }
        const bool gatilhoDireto = tk.maiusculo == "FROM" || tk.maiusculo == "JOIN" || tk.maiusculo == "UPDATE";
        const bool gatilhoVirgula = emClausulaFrom && tk.nivel == nivelFrom && tk.texto == ",";
        if (tk.maiusculo == "FROM") {
            emClausulaFrom = true;
            nivelFrom = tk.nivel;
        } else if (emClausulaFrom && tk.nivel == nivelFrom
                   && (tk.maiusculo == "WHERE" || tk.maiusculo == "GROUP" || tk.maiusculo == "HAVING"
                       || tk.maiusculo == "ORDER" || tk.maiusculo == "LIMIT" || tk.maiusculo == "OFFSET"
                       || tk.maiusculo == "UNION" || tk.maiusculo == "INTERSECT" || tk.maiusculo == "EXCEPT"
                       || tk.maiusculo == "WINDOW" || tk.maiusculo == "RETURNING")) {
            emClausulaFrom = false;
        }
        if (!gatilhoDireto && !gatilhoVirgula) {
            continue;
        }
        std::size_t alvoIdx = i + 1;
        if (alvoIdx < tokens.size() && tokens[alvoIdx].maiusculo == "ONLY") {
            ++alvoIdx;
        }
        if (alvoIdx >= tokens.size() || !identificadorSimples(tokens[alvoIdx].texto)
            || palavraDeClausula(tokens[alvoIdx].maiusculo)) {
            continue;
        }
        const auto tabela = minusculas(tokens[alvoIdx].texto);
        std::size_t apIdx = alvoIdx + 1;
        if (apIdx < tokens.size() && tokens[apIdx].texto == "." && apIdx + 1 < tokens.size()) {
            // esquema.tabela [AS] apelido
            alvoIdx = apIdx + 1;
            if (!identificadorSimples(tokens[alvoIdx].texto)) {
                continue;
            }
            apIdx = alvoIdx + 1;
        }
        const auto nomeTabela = minusculas(tokens[alvoIdx].texto);
        (void)tabela;
        if (apIdx < tokens.size() && tokens[apIdx].maiusculo == "AS") {
            ++apIdx;
            if (apIdx < tokens.size() && identificadorSimples(tokens[apIdx].texto)) {
                ctx.apelidos.emplace_back(minusculas(tokens[apIdx].texto), nomeTabela);
            }
        } else if (apIdx < tokens.size() && tokens[apIdx].nivel == tokens[alvoIdx].nivel
                   && identificadorSimples(tokens[apIdx].texto)
                   && !palavraDeClausula(tokens[apIdx].maiusculo)) {
            ctx.apelidos.emplace_back(minusculas(tokens[apIdx].texto), nomeTabela);
        }
    }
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
