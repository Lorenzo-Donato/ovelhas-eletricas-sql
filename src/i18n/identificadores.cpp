#include "i18n/identificadores.hpp"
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
            const auto achou = sql.find("*/", i + 2);
            const auto fim = achou == sql.npos ? sql.size() : achou + 2;
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '"') {
            // Apelidos entre aspas duplas são os critérios do /checar, traduzidos à parte.
            copiarCodigo(i);
            const auto achou = sql.find('"', i + 1);
            const auto fim = achou == sql.npos ? sql.size() : achou + 1;
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '\'') {
            copiarCodigo(i);
            const bool escape = i > 0 && (sql[i - 1] == 'E' || sql[i - 1] == 'e') && (i < 2 || !letra(sql[i - 2]));
            auto fim = i + 1;
            while (fim < sql.size()) {
                if (escape && sql[fim] == '\\') {
                    fim += 2;
                } else if (sql[fim] == '\'' && fim + 1 < sql.size() && sql[fim + 1] == '\'') {
                    fim += 2;
                } else if (sql[fim] == '\'') {
                    break;
                } else {
                    ++fim;
                }
            }
            fim = std::min(fim, sql.size());
            const auto conteudo = sql.substr(i + 1, fim - i - 1);
            saida += '\'';
            saida += literalEmIngles(conteudo);
            if (fim < sql.size()) {
                saida += '\'';
            }
            i = codigo = std::min(fim + 1, sql.size());
        } else if (sql[i] == '$' && (i == 0 || !letra(sql[i - 1]))) {
            // Um corpo $tag$...$tag$ é código (PL/pgSQL): os delimitadores ficam, o resto é traduzido.
            const auto fimTag = sql.find('$', i + 1);
            const auto tag = fimTag == sql.npos ? std::string_view{} : sql.substr(i + 1, fimTag - i - 1);
            const bool ehTag = fimTag != sql.npos && std::ranges::all_of(tag, letra)
                && (tag.empty() || !std::isdigit(static_cast<unsigned char>(tag.front())));
            if (!ehTag) {
                ++i;
                continue;
            }
            copiarCodigo(i);
            const auto marca = sql.substr(i, fimTag - i + 1);
            const auto fecha = sql.find(marca, fimTag + 1);
            const auto corpoFim = fecha == sql.npos ? sql.size() : fecha;
            saida += marca;
            saida += sqlEmIngles(sql.substr(fimTag + 1, corpoFim - fimTag - 1));
            if (fecha != sql.npos) {
                saida += marca;
            }
            i = codigo = fecha == sql.npos ? sql.size() : fecha + marca.size();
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
