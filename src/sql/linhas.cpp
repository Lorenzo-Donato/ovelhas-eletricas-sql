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

std::string comparar(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return mensagem("Mostre ", "Show ") + std::to_string(esperado.colunas.size())
            + (esperado.colunas.size() == 1 ? mensagem(" coluna.", " column.") : mensagem(" colunas, na ordem do enunciado.", " columns in the requested order."));
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
            return mensagem("O tipo da coluna ", "Column ") + std::to_string(i + 1) + mensagem(" não corresponde ao que a missão pede.", " has a different type than the mission expects.");
        }
    }
    if (resultado.total != esperado.total) {
        return std::string(resultado.total == 1 ? mensagem("Veio 1 linha", "Got 1 row") : mensagem("Vieram ", "Got ") + std::to_string(resultado.total) + mensagem(" linhas", " rows"))
             + mensagem(". Neste conjunto, o Farol esperava ", ". For this dataset, the Lighthouse expected ") + std::to_string(esperado.total) + ".";
    }
    if (normalizar(resultado, ordenado) == normalizar(esperado, ordenado)) {
        return {};
    }
    if (ordenado && normalizar(resultado, false) == normalizar(esperado, false)) {
        return mensagem("As linhas estão certas. Confira a ordem e os critérios de desempate.", "The rows match. Check the sort order and tie breakers.");
    }
    return mensagem("Confira os valores, as colunas e as condições pedidas pela missão.", "Check the values, columns and filters requested by the mission.");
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
