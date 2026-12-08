#pragma once

// Peças léxicas do SQL do PostgreSQL usadas por quem precisa atravessar uma instrução
// sem confundir código com comentários ou textos: o tokenizador da validação, o detector
// de instrução incompleta e a tradução de identificadores para o inglês.

#include <algorithm>
#include <cctype>
#include <optional>
#include <string_view>

namespace lexico {
inline bool caracterePalavra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || c == '$' || u >= 128;
}

inline std::size_t fimDoComentario(std::string_view sql, std::size_t inicio) {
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

// Fim de um texto entre aspas que começa em 'inicio' (logo depois de fechar), ou npos se
// ele não fecha. Aspas dobradas ('') escapam a aspa; em E'...' (ou em '...' com
// standard_conforming_strings = off) a barra invertida também escapa.
inline std::size_t fimDoTexto(std::string_view sql, std::size_t inicio, bool stringsConformes = true) {
    const char aspa = sql[inicio];
    const bool prefixoEscape = aspa == '\'' && inicio > 0 && (sql[inicio - 1] == 'E' || sql[inicio - 1] == 'e')
                               && (inicio < 2 || !caracterePalavra(sql[inicio - 2]));
    const bool escape = aspa == '\'' && (!stringsConformes || prefixoEscape);
    auto i = inicio + 1;
    while (i < sql.size()) {
        const char ler = sql[i++];
        if (escape && ler == '\\' && i < sql.size()) {
            ++i;
        } else if (ler == aspa) {
            if (i < sql.size() && sql[i] == aspa) {
                ++i;
            } else {
                return i;
            }
        }
    }
    return sql.npos;
}

// A marca de um texto com cifrões ($$ ou $tag$) que começa em 'inicio', se houver.
inline std::string_view marcaDeCifrao(std::string_view sql, std::size_t inicio) {
    const auto fimTag = sql.find('$', inicio + 1);
    if (fimTag == sql.npos) {
        return {};
    }
    const auto meio = sql.substr(inicio + 1, fimTag - inicio - 1);
    if (!std::ranges::all_of(meio, caracterePalavra)
        || (!meio.empty() && std::isdigit(static_cast<unsigned char>(meio.front())))) {
        return {};
    }
    return sql.substr(inicio, fimTag - inicio + 1);
}

// Fim do texto com cifrões cuja marca começa em 'inicio', ou npos se ele não fecha.
inline std::size_t fimDoCifrao(std::string_view sql, std::size_t inicio, std::string_view marca) {
    const auto fim = sql.find(marca, inicio + marca.size());
    return fim == sql.npos ? sql.npos : fim + marca.size();
}

// Sem saldo enquanto estiver dentro de um literal ou comentário de bloco.
inline std::optional<int> saldoDeParenteses(std::string_view sql, bool stringsConformes = true) {
    int saldo = 0;
    for (std::size_t i = 0; i < sql.size();) {
        const auto atual = sql.substr(i);
        const char c = sql[i];
        if (atual.starts_with("--")) {
            const auto fim = sql.find('\n', i);
            i = fim == sql.npos ? sql.size() : fim + 1;
        } else if (atual.starts_with("/*")) {
            i = fimDoComentario(sql, i);
        } else if (c == '\'' || c == '"') {
            i = fimDoTexto(sql, i, stringsConformes);
        } else if (c == '$' && (i == 0 || !caracterePalavra(sql[i - 1]))) {
            const auto marca = marcaDeCifrao(sql, i);
            i = marca.empty() ? i + 1 : fimDoCifrao(sql, i, marca);
        } else {
            saldo += c == '(' ? 1 : c == ')' ? -1 : 0;
            ++i;
        }
        if (i == sql.npos) {
            return std::nullopt;
        }
    }
    return saldo;
}
}
