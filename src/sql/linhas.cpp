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

// Quais linhas faltam e quais sobram, comparando como multiconjuntos.
std::string diferencas(const Resultado& resultado, const Resultado& esperado) {
    const auto veio = normalizar(resultado, false);
    const auto alvo = normalizar(esperado, false);
    std::vector<Linha> faltam, sobram;
    std::ranges::set_difference(alvo, veio, std::back_inserter(faltam));
    std::ranges::set_difference(veio, alvo, std::back_inserter(sobram));
    std::string texto;
    if (!faltam.empty()) {
        texto += mensagem("\n   Faltam linhas como:", "\n   Missing rows such as:") + amostra(faltam);
    }
    if (!sobram.empty()) {
        texto += mensagem("\n   Sobram linhas como:", "\n   Unexpected rows such as:") + amostra(sobram);
    }
    return texto;
}
}

std::string comparar(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return mensagem("Mostre ", "Show ") + std::to_string(esperado.colunas.size())
            + (esperado.colunas.size() == 1 ? mensagem(" coluna.", " column.") : mensagem(" colunas, na ordem do enunciado.", " columns in the requested order."))
            + mensagem(" Sua consulta trouxe ", " Your query returned ") + std::to_string(resultado.colunas.size()) + ".";
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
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
