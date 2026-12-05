#include "sql/linhas.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <iterator>

namespace {
int familia(unsigned int tipo) {
    switch (tipo) {
        case 19: case 25: case 1042: case 1043: return -1; // name, text, char, varchar
        case 20: case 21: case 23: case 1700: return -2; // bigint, smallint, integer, numeric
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
                if (ponto != numero.npos && numero.find_first_not_of('0', ponto + 1) == numero.npos) {
                    numero.resize(ponto);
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
        case 16: return "boolean";
        case 700: case 701: return "real / double precision";
        case 1082: return "date";
        case 1114: return "timestamp";
        case 1184: return "timestamptz";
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
    // As respostas guardam até 40 linhas; acima disso a comparação parcial enganaria.
    if (resultado.total > static_cast<int>(resultado.linhas.size()) || esperado.total > static_cast<int>(esperado.linhas.size())) {
        return {};
    }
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
