#include "sql/linhas.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <iterator>

namespace {
// OIDs canônicos de tipos embutidos do pg_catalog (pg_type.dat).
constexpr unsigned int oidBool = 16;
constexpr unsigned int oidName = 19;
constexpr unsigned int oidInt8 = 20;
constexpr unsigned int oidInt2 = 21;
constexpr unsigned int oidInt4 = 23;
constexpr unsigned int oidText = 25;
constexpr unsigned int oidFloat4 = 700;
constexpr unsigned int oidFloat8 = 701;
constexpr unsigned int oidBpchar = 1042;
constexpr unsigned int oidVarchar = 1043;
constexpr unsigned int oidDate = 1082;
constexpr unsigned int oidTimestamp = 1114;
constexpr unsigned int oidTimestamptz = 1184;
constexpr unsigned int oidNumeric = 1700;

int familia(unsigned int tipo) {
    switch (tipo) {
        case oidName: case oidText: case oidBpchar: case oidVarchar: return -1;
        case oidInt8: case oidInt2: case oidInt4: case oidNumeric: return -2;
        default: return static_cast<int>(tipo);
    }
}

std::vector<Linha> normalizar(const Resultado& resultado, bool ordenado) {
    auto linhas = resultado.linhas;
    for (auto& linha : linhas) {
        for (std::size_t i = 0; i < linha.size(); ++i) {
            if (familia(resultado.tipos[i]) == -2 && linha[i]) {
                auto& numero = *linha[i];
                const auto ponto = numero.find('.');
                if (ponto != numero.npos) {
                    const auto ultimo = numero.find_last_not_of('0');
                    numero.resize(ultimo == ponto ? ponto : ultimo + 1);
                }
            }
        }
    }
    if (!ordenado) {
        std::sort(linhas.begin(), linhas.end());
    }
    return linhas;
}

}

namespace {
std::string nomeDoTipo(unsigned int tipo) {
    switch (familia(tipo)) {
        case -1: return "text";
        case -2: return mensagem("número inteiro ou numeric", "integer or numeric");
        case static_cast<int>(oidBool): return "boolean";
        case static_cast<int>(oidFloat4): case static_cast<int>(oidFloat8): return "real / double precision";
        case static_cast<int>(oidDate): return "date";
        case static_cast<int>(oidTimestamp): return "timestamp";
        case static_cast<int>(oidTimestamptz): return "timestamptz";
        default: return mensagem("tipo ", "type ") + std::to_string(tipo);
    }
}

std::string mostrarLinha(const Linha& linha) {
    std::string texto = "(";
    for (std::size_t i = 0; i < linha.size(); ++i) {
        if (i > 0) {
            texto += ", ";
        }
        auto celula = linha[i] ? *linha[i] : std::string("NULL");
        if (celula.size() > 24) {
            celula = celula.substr(0, 21) + "...";
        }
        for (auto& c : celula) {
            if (static_cast<unsigned char>(c) < 32) {
                c = ' ';
            }
        }
        texto += celula;
    }
    return texto + ")";
}

// Algumas linhas de exemplo, uma por linha da mensagem.
std::string amostra(const std::vector<Linha>& linhas) {
    std::string texto;
    for (std::size_t i = 0; i < std::min<std::size_t>(linhas.size(), 3); ++i) {
        texto += "\n     " + mostrarLinha(linhas[i]);
    }
    if (linhas.size() > 3) {
        texto += "\n     " + mensagem("... e mais ", "... and ") + std::to_string(linhas.size() - 3);
    }
    return texto;
}

// Verifica se permutar as colunas de 'resultado' faz as linhas coincidirem com 'esperado'
// (sinal clássico de SELECT col2, col1 em vez de SELECT col1, col2).
bool colunasTrocadas(const Resultado& resultado, const Resultado& esperado) {
    const std::size_t ncols = resultado.colunas.size();
    if (ncols < 2 || ncols > 6 || ncols != esperado.colunas.size()
        || resultado.linhas.empty() || resultado.linhas.size() != esperado.linhas.size()) {
        return false;
    }
    std::vector<std::size_t> perm(ncols);
    for (std::size_t i = 0; i < ncols; ++i) {
        perm[i] = i;
    }
    const auto alvo = normalizar(esperado, false);
    while (std::next_permutation(perm.begin(), perm.end())) {
        bool tiposOk = true;
        for (std::size_t i = 0; i < ncols; ++i) {
            if (familia(resultado.tipos[perm[i]]) != familia(esperado.tipos[i])) {
                tiposOk = false;
                break;
            }
        }
        if (!tiposOk) {
            continue;
        }
        Resultado permutado;
        permutado.colunas.resize(ncols);
        permutado.tipos.resize(ncols);
        for (std::size_t i = 0; i < ncols; ++i) {
            permutado.colunas[i] = resultado.colunas[perm[i]];
            permutado.tipos[i] = resultado.tipos[perm[i]];
        }
        permutado.linhas.reserve(resultado.linhas.size());
        for (const auto& linha : resultado.linhas) {
            Linha nova(ncols);
            for (std::size_t i = 0; i < ncols; ++i) {
                nova[i] = linha[perm[i]];
            }
            permutado.linhas.push_back(std::move(nova));
        }
        permutado.total = resultado.total;
        if (normalizar(permutado, false) == alvo) {
            return true;
        }
    }
    return false;
}

std::string hipoteseDivergenciaValores(const Linha& veio, const Linha& alvo) {
    const auto n = std::min(veio.size(), alvo.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (veio[i] == alvo[i]) {
            continue;
        }
        if (!veio[i] || !alvo[i]) {
            return mensagem(
                "\n   Hipótese: uma coluna divergiu em NULL — verifique COALESCE, IS NULL ou se o tipo de JOIN preserva linhas sem par.",
                "\n   Hypothesis: a column diverged on NULL — check COALESCE, IS NULL, or whether the JOIN preserves unmatched rows.");
        }
        const auto& a = *veio[i];
        const auto& b = *alvo[i];
        const auto pA = a.find('.');
        const auto pB = b.find('.');
        if ((pA == a.npos) != (pB == b.npos) && a.substr(0, pA) == b.substr(0, pB)) {
            return mensagem(
                "\n   Hipótese: o valor inteiro bate, mas a parte decimal divergiu — confira divisão decimal (100.0 ou ::numeric) e ROUND.",
                "\n   Hypothesis: the integer part matches, but decimals diverged — check decimal division (100.0 or ::numeric) and ROUND.");
        }
    }
    return {};
}

// Quais linhas faltam e quais sobram, comparando como multiconjuntos, com diagnóstico de proximidade.
std::string diferencas(const Resultado& resultado, const Resultado& esperado) {
    const auto veio = normalizar(resultado, false);
    const auto alvo = normalizar(esperado, false);
    std::vector<Linha> faltam, sobram;
    std::ranges::set_difference(alvo, veio, std::back_inserter(faltam));
    std::ranges::set_difference(veio, alvo, std::back_inserter(sobram));

    std::string texto;
    if (veio.size() > alvo.size()) {
        auto veioUnico = veio;
        veioUnico.erase(std::unique(veioUnico.begin(), veioUnico.end()), veioUnico.end());
        auto alvoUnico = alvo;
        alvoUnico.erase(std::unique(alvoUnico.begin(), alvoUnico.end()), alvoUnico.end());
        if (veioUnico == alvoUnico) {
            texto += mensagem(
                "\n   Diagnóstico: os valores distintos já batem, mas há linhas duplicadas — verifique se faltou DISTINCT, GROUP BY ou uma condição no JOIN.",
                "\n   Diagnosis: the distinct values already match, but there are duplicate rows — check if you need DISTINCT, GROUP BY, or a tighter JOIN condition.");
        }
    }
    if (sobram.empty() && !faltam.empty() && !veio.empty()) {
        texto += mensagem("\n   Diagnóstico: todas as ", "\n   Diagnosis: all ")
            + std::to_string(veio.size())
            + mensagem(" linhas retornadas estão corretas, mas o filtro está restritivo demais (faltam ",
                       " returned rows are correct, but your filter is too restrictive (missing ")
            + std::to_string(faltam.size()) + ").";
    } else if (faltam.empty() && !sobram.empty() && !alvo.empty()) {
        texto += mensagem("\n   Diagnóstico: todas as ", "\n   Diagnosis: all ")
            + std::to_string(alvo.size())
            + mensagem(" linhas esperadas já estão presentes, mas sobram ",
                       " expected rows are present, but there are ")
            + std::to_string(sobram.size())
            + mensagem(" extras — refine o WHERE, HAVING ou LIMIT.",
                       " extra rows — refine WHERE, HAVING, or LIMIT.");
    } else if (!faltam.empty() && !sobram.empty() && veio.size() == alvo.size()) {
        texto += mensagem("\n   Diagnóstico: a quantidade de linhas bate (", "\n   Diagnosis: the row count matches (")
            + std::to_string(veio.size())
            + mensagem("), mas os valores divergem.", "), but the values diverge.");
        texto += hipoteseDivergenciaValores(sobram.front(), faltam.front());
    }
    if (!faltam.empty()) {
        texto += mensagem("\n   Faltam linhas como:", "\n   Missing rows such as:") + amostra(faltam);
    }
    if (!sobram.empty()) {
        texto += mensagem("\n   Sobram linhas como:", "\n   Unexpected rows such as:") + amostra(sobram);
    }
    return texto;
}
}

std::string resumoContraexemplo(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (!colunasETiposBatem(resultado, esperado)) {
        return {};
    }
    const auto veio = normalizar(resultado, false);
    const auto alvo = normalizar(esperado, false);
    if (ordenado && veio == alvo) {
        const auto vOrd = normalizar(resultado, true);
        const auto aOrd = normalizar(esperado, true);
        const auto [a, b] = std::ranges::mismatch(vOrd, aOrd);
        if (a != vOrd.end() && b != aOrd.end()) {
            return mensagem("Exemplo concreto: em outro conjunto a ordem divergiu na posição ",
                            "Concrete example: on another dataset the order diverged at position ")
                + std::to_string(static_cast<std::size_t>(a - vOrd.begin()) + 1)
                + mensagem(" — veio ", " — got ") + mostrarLinha(*a)
                + mensagem(" em vez de ", " instead of ") + mostrarLinha(*b)
                + mensagem(". Revise ORDER BY e empates.", ". Review ORDER BY and tie-breakers.");
        }
        return {};
    }
    std::vector<Linha> faltam, sobram;
    std::ranges::set_difference(alvo, veio, std::back_inserter(faltam));
    std::ranges::set_difference(veio, alvo, std::back_inserter(sobram));
    if (veio.size() > alvo.size()) {
        auto vU = veio;
        vU.erase(std::unique(vU.begin(), vU.end()), vU.end());
        auto aU = alvo;
        aU.erase(std::unique(aU.begin(), aU.end()), aU.end());
        if (vU == aU) {
            return mensagem("Exemplo concreto: em outro conjunto houve linhas duplicadas como ",
                            "Concrete example: on another dataset duplicate rows appeared such as ")
                + (sobram.empty() ? std::string{} : mostrarLinha(sobram.front()))
                + mensagem(". Verifique DISTINCT, GROUP BY ou a condição do JOIN.",
                           ". Check DISTINCT, GROUP BY, or the JOIN condition.");
        }
    }
    if (!faltam.empty() && sobram.empty()) {
        return mensagem("Exemplo concreto: em outro conjunto faltou uma linha como ",
                        "Concrete example: on another dataset a row like ")
            + mostrarLinha(faltam.front())
            + mensagem(". Revise limites inclusivos (>= / <= / BETWEEN), NULL ou filtros.",
                       " was missing. Check inclusive boundaries (>= / <= / BETWEEN), NULL, or filters.");
    }
    if (faltam.empty() && !sobram.empty()) {
        return mensagem("Exemplo concreto: em outro conjunto sua consulta incluiu ",
                        "Concrete example: on another dataset your query included ")
            + mostrarLinha(sobram.front())
            + mensagem(", que não deveria entrar. Revise filtros, NULL ou parênteses em AND/OR.",
                       ", which should not match. Check filters, NULL, or AND/OR parentheses.");
    }
    if (!faltam.empty() && !sobram.empty()) {
        return mensagem("Exemplo concreto: em outro conjunto veio ",
                        "Concrete example: on another dataset your query returned ")
            + mostrarLinha(sobram.front())
            + mensagem(" quando o esperado era ", " when ")
            + mostrarLinha(faltam.front())
            + mensagem(".", " was expected.")
            + hipoteseDivergenciaValores(sobram.front(), faltam.front());
    }
    return {};
}

std::string comparar(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return mensagem("Mostre ", "Show ") + std::to_string(esperado.colunas.size())
            + (esperado.colunas.size() == 1 ? mensagem(" coluna.", " column.") : mensagem(" colunas, na ordem do enunciado.", " columns in the requested order."))
            + mensagem(" Sua consulta trouxe ", " Your query returned ") + std::to_string(resultado.colunas.size()) + ".";
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
            if (colunasTrocadas(resultado, esperado)) {
                return mensagem("Os dados estão certos, mas a ordem das colunas no SELECT está trocada. Reordene as colunas conforme o enunciado.",
                                "The values match, but the column order in SELECT is swapped. Reorder the columns to match the prompt.");
            }
            return mensagem("O tipo da coluna ", "Column ") + std::to_string(i + 1)
                + mensagem(" não corresponde ao que a missão pede: veio ", " has the wrong type: got ")
                + nomeDoTipo(resultado.tipos[i]) + mensagem(", esperado ", ", expected ") + nomeDoTipo(esperado.tipos[i]) + ".";
        }
    }
    if (resultado.total != esperado.total) {
        return std::string(resultado.total == 1 ? mensagem("Veio 1 linha", "Got 1 row") : mensagem("Vieram ", "Got ") + std::to_string(resultado.total) + mensagem(" linhas", " rows"))
             + mensagem(". Neste conjunto, o Farol esperava ", ". For this dataset, the Lighthouse expected ") + std::to_string(esperado.total) + "."
             + diferencas(resultado, esperado);
    }
    if (normalizar(resultado, ordenado) == normalizar(esperado, ordenado)) {
        return {};
    }
    if (colunasTrocadas(resultado, esperado)) {
        return mensagem("Os dados estão certos, mas a ordem das colunas no SELECT está trocada. Reordene as colunas conforme o enunciado.",
                        "The values match, but the column order in SELECT is swapped. Reorder the columns to match the prompt.");
    }
    if (ordenado && normalizar(resultado, false) == normalizar(esperado, false)) {
        const auto veio = normalizar(resultado, true);
        const auto alvo = normalizar(esperado, true);
        const auto [a, b] = std::ranges::mismatch(veio, alvo);
        const auto posicao = static_cast<std::size_t>(a - veio.begin());
        return mensagem("As linhas estão certas, mas a ordem não. Confira o ORDER BY e os critérios de desempate.",
                        "The rows match, but the order doesn't. Check ORDER BY and the tie breakers.")
             + mensagem("\n   Na posição ", "\n   At position ") + std::to_string(posicao + 1)
             + mensagem(" veio ", " you have ") + mostrarLinha(*a) + mensagem("; o esperado era ", "; expected ") + mostrarLinha(*b) + ".";
    }
    return mensagem("Confira os valores, as colunas e as condições pedidas pela missão.", "Check the values, columns and filters requested by the mission.")
         + diferencas(resultado, esperado);
}


int pontosDasLinhas(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return 0;
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
            return 5;
        }
    }

    const auto linhas = normalizar(resultado, false);
    const auto alvo = normalizar(esperado, false);
    std::vector<Linha> iguais;
    std::set_intersection(linhas.begin(), linhas.end(), alvo.begin(), alvo.end(),
                          std::back_inserter(iguais));
    const auto maior = std::max({1, resultado.total, esperado.total});
    const int conteudo = static_cast<int>(25 * iguais.size() / static_cast<std::size_t>(maior));
    const int quantidade = resultado.total == esperado.total ? 10 : 0;
    const int ordem = !ordenado || normalizar(resultado, true) == normalizar(esperado, true) ? 5 : 0;
    return 10 + conteudo + quantidade + ordem;
}

bool colunasETiposBatem(const Resultado& resultado, const Resultado& esperado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return false;
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
            return false;
        }
    }
    return true;
}

bool linhasMulticonjuntoBatem(const Resultado& resultado, const Resultado& esperado) {
    return colunasETiposBatem(resultado, esperado)
        && resultado.total == esperado.total
        && normalizar(resultado, false) == normalizar(esperado, false);
}

bool ordemBate(const Resultado& resultado, const Resultado& esperado) {
    return colunasETiposBatem(resultado, esperado)
        && resultado.total == esperado.total
        && normalizar(resultado, true) == normalizar(esperado, true);
}
