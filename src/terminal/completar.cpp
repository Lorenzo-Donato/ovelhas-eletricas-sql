#include "terminal/completar.hpp"
#include "terminal/terminal.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <array>

namespace {
constexpr std::array atalhosPt{
    "/editor", "/editar", "/rodar", "/rascunho", "/dados", "/dica", "/licao", "/conversar", "/modelo",
    "/preencher", "/checar", "/plano", "/reiniciar", "/voltar", "/salvar", "/comandos", "/sair", "/guia",
};
constexpr std::array atalhosEn{
    "/editor", "/edit", "/run", "/draft", "/data", "/hint", "/lesson", "/talk", "/solution",
    "/fill", "/check", "/plan", "/reset", "/back", "/save", "/help", "/quit", "/guide",
};
constexpr std::array termosSql{
    "SELECT", "FROM", "WHERE", "JOIN", "ORDER BY", "GROUP BY", "HAVING", "LIMIT", "WITH",
    "CREATE", "ALTER", "INSERT", "UPDATE", "DELETE", "EXPLAIN", "BEGIN", "COMMIT", "ROLLBACK"
};
}

std::string complemento(std::string_view prefixo) {
    const auto espaco = prefixo.find_last_of(" \t\n");
    const auto palavra = prefixo.substr(espaco == prefixo.npos ? 0 : espaco + 1);
    if (palavra.empty()) {
        return {};
    }
    const auto chave = minusculas(std::string(palavra));
    std::string resultado;
    unsigned int coincidencias = 0;
    const auto comparar = [&](std::string_view candidato) {
        if (!minusculas(std::string(candidato)).starts_with(chave)) {
            return;
        }
        const auto sufixo = candidato.substr(palavra.size());
        if (coincidencias++ == 0) {
            resultado = sufixo;
        } else {
            const auto fim = std::mismatch(resultado.begin(), resultado.end(), sufixo.begin(), sufixo.end());
            resultado.erase(fim.first, resultado.end());
        }
    };
    if (palavra.starts_with('/')) {
        std::ranges::for_each(idiomaAtual() == Idioma::ingles ? atalhosEn : atalhosPt, comparar);
    } else {
        std::ranges::for_each(termosSql, comparar);
    }
    if (coincidencias == 1) {
        resultado += ' ';
    }
    return resultado;
}
