#include "i18n/identificadores.hpp"
#include "sql/lexico.hpp"
#include "i18n/dicionario.hpp"
#include "i18n/valores.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {
using namespace localizacao;

bool letra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || u >= 128;
}

const Par* procurar(std::string_view palavra) {
    const auto it = std::ranges::lower_bound(dicionario, palavra, {}, &Par::first);
    return it != std::end(dicionario) && it->first == palavra ? it : nullptr;
}

// Troca palavras inteiras do dicionário. $1 e afins não são identificadores.
std::string trocarPalavras(std::string_view texto, bool valores = false, std::span<const AliasSql> aliases = {}) {
    std::string saida;
    saida.reserve(texto.size());
    for (std::size_t i = 0; i < texto.size();) {
        if (!letra(texto[i]) || (i > 0 && (letra(texto[i - 1]) || texto[i - 1] == '$'))) {
            saida += texto[i++];
            continue;
        }
        auto fim = i;
        while (fim < texto.size() && letra(texto[fim])) {
            ++fim;
        }
        const auto palavra = texto.substr(i, fim - i);
        const auto alias = std::ranges::find(aliases, palavra, &AliasSql::first);
        const auto* par = procurar(palavra);
        if (alias != aliases.end()) {
            saida += alias->second;
        } else {
            saida += par ? par->second : valores ? valorEmIngles(palavra) : palavra;
        }
        i = fim;
    }
    return saida;
}

void copiarLiteral(std::string& saida, std::string_view valor) {
    for (char c : valor) {
        if (c == '\'') {
            saida += '\'';
        }
        saida += c;
    }
}

std::string partesDoValor(std::string_view conteudo, char separador) {
    std::string resultado;
    auto inicio = std::size_t{0};
    for (auto fim = conteudo.find(separador); fim != conteudo.npos; fim = conteudo.find(separador, inicio)) {
        resultado += valorEmIngles(conteudo.substr(inicio, fim - inicio));
        resultado += separador;
        inicio = fim + 1;
    }
    resultado += valorEmIngles(conteudo.substr(inicio));
    return resultado;
}

std::string literalEmIngles(std::string_view conteudo) {
    if (const auto traduzido = valorEmIngles(conteudo); traduzido != conteudo) {
        std::string escapado;
        copiarLiteral(escapado, traduzido);
        return escapado;
    }
    if (const auto* nome = procurar(conteudo)) {
        return std::string(nome->second);
    }
    if (conteudo.find_first_of("()<>=|,") != conteudo.npos || conteudo.find("::") != conteudo.npos) {
        // Expressões de catálogo podem incluir aspas SQL dobradas, por exemplo
        // (estado = ''pendente''::text) no texto devolvido por pg_get_expr.
        std::string resultado;
        std::size_t inicio = 0;
        while (true) {
            const auto abre = conteudo.find("''", inicio);
            const auto fecha = abre == conteudo.npos ? conteudo.npos : conteudo.find("''", abre + 2);
            if (fecha == conteudo.npos) {
                resultado += trocarPalavras(conteudo.substr(inicio));
                return resultado;
            }
            resultado += trocarPalavras(conteudo.substr(inicio, abre - inicio));
            resultado += "''";
            copiarLiteral(resultado, valorEmIngles(conteudo.substr(abre + 2, fecha - abre - 2)));
            resultado += "''";
            inicio = fecha + 2;
        }
    }
    return partesDoValor(conteudo, '/');
}

}

std::string sqlEmIngles(std::string_view sql, std::span<const AliasSql> aliases) {
    std::string saida;
    saida.reserve(sql.size() + sql.size() / 8);
    std::size_t codigo = 0; // início do trecho de código ainda não copiado
    const auto copiarCodigo = [&](std::size_t ate) {
        saida += trocarPalavras(sql.substr(codigo, ate - codigo), false, aliases);
    };
    for (std::size_t i = 0; i < sql.size();) {
        const auto resto = sql.substr(i);
        if (resto.starts_with("--")) {
            copiarCodigo(i);
            const auto fim = std::min(sql.find('\n', i), sql.size());
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (resto.starts_with("/*")) {
            copiarCodigo(i);
            const auto fim = std::min(lexico::fimDoComentario(sql, i), sql.size());
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '"') {
            // Apelidos entre aspas duplas são os critérios do /checar, traduzidos à parte.
            copiarCodigo(i);
            const auto fim = std::min(lexico::fimDoTexto(sql, i), sql.size());
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '\'') {
            copiarCodigo(i);
            const auto fecha = lexico::fimDoTexto(sql, i);
            const auto fimConteudo = fecha == sql.npos ? sql.size() : fecha - 1;
            saida += '\'';
            saida += literalEmIngles(sql.substr(i + 1, fimConteudo - i - 1));
            if (fecha != sql.npos) {
                saida += '\'';
            }
            i = codigo = fecha == sql.npos ? sql.size() : fecha;
        } else if (sql[i] == '$' && (i == 0 || !letra(sql[i - 1]))) {
            // Um corpo $tag$...$tag$ é código (PL/pgSQL): os delimitadores ficam, o resto é traduzido.
            const auto marca = lexico::marcaDeCifrao(sql, i);
            if (marca.empty()) {
                ++i;
                continue;
            }
            copiarCodigo(i);
            const auto inicioCorpo = i + marca.size();
            const auto fecha = lexico::fimDoCifrao(sql, i, marca);
            const auto corpoFim = fecha == sql.npos ? sql.size() : fecha - marca.size();
            saida += marca;
            saida += sqlEmIngles(sql.substr(inicioCorpo, corpoFim - inicioCorpo));
            if (fecha != sql.npos) {
                saida += marca;
            }
            i = codigo = fecha == sql.npos ? sql.size() : fecha;
        } else {
            ++i;
        }
    }
    copiarCodigo(sql.size());
    return saida;
}

std::string textoEmIngles(std::string_view texto) {
    // Um apóstrofo depois de letra ("sheep's") não abre citação.
    std::string saida;
    std::size_t comeco = 0;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] != '\'' || (i > 0 && letra(texto[i - 1]))) {
            continue;
        }
        auto fecha = texto.find('\'', i + 1);
        while (fecha != texto.npos && fecha + 1 < texto.size() && letra(texto[fecha + 1])) {
            fecha = texto.find('\'', fecha + 1);
        }
        if (fecha == texto.npos) {
            break;
        }
        saida += trocarPalavras(texto.substr(comeco, i - comeco), true);
        const auto conteudo = texto.substr(i + 1, fecha - i - 1);
        saida += '\'';
        if (const auto traduzido = valorEmIngles(conteudo); traduzido != conteudo) {
            saida += traduzido;
        } else {
            saida += literalEmIngles(conteudo);
        }
        saida += '\'';
        i = fecha;
        comeco = fecha + 1;
    }
    saida += trocarPalavras(texto.substr(std::min(comeco, texto.size())), true);
    return saida;
}

bool identificadorPortugues(std::string_view palavra) {
    return procurar(palavra) != nullptr;
}

std::string_view identificadorEmIngles(std::string_view palavra) {
    const auto* par = procurar(palavra);
    return par ? par->second : palavra;
}

std::string_view identificadorEmPortugues(std::string_view palavra) {
    const auto it = std::ranges::find(dicionario, palavra, &Par::second);
    return it == std::end(dicionario) ? std::string_view{} : it->first;
}

std::string passoEmIngles(std::string_view passo) {
    return passo.find('=') == passo.npos ? std::string(passo) : partesDoValor(passo, '=');
}

std::string trocarNomes(std::string_view texto, std::span<const AliasSql> pares) {
    std::string saida;
    saida.reserve(texto.size() + texto.size() / 8);
    for (std::size_t i = 0; i < texto.size();) {
        if (!letra(texto[i])) {
            saida += texto[i++];
            continue;
        }
        auto fim = i;
        while (fim < texto.size() && letra(texto[fim])) {
            ++fim;
        }
        const auto palavra = texto.substr(i, fim - i);
        const auto par = std::ranges::find(pares, palavra, &AliasSql::first);
        saida += par == pares.end() ? palavra : par->second;
        i = fim;
    }
    return saida;
}
