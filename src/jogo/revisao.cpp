#include "jogo/partida.hpp"

#include <charconv>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
std::string formatarData(DiaDeRevisao dia) {
    using namespace std::chrono;
    const year_month_day data{sys_days{days{dia}}};
    std::ostringstream saida;
    saida << std::setfill('0') << std::setw(4) << static_cast<int>(data.year()) << '-'
          << std::setw(2) << static_cast<unsigned>(data.month()) << '-'
          << std::setw(2) << static_cast<unsigned>(data.day());
    return saida.str();
}
}

bool abrirRevisao(Partida& p) {
    const auto lista = p.jornada.revisoes();
    p.terminal.titulo(texto("Revisão espaçada", "Spaced review"));
    if (lista.empty()) {
        std::cout << texto("  Nenhum desafio agendado para revisão.\n", "  No challenges scheduled for review.\n");
        return false;
    }
    const auto hoje = diaAtual();
    std::size_t prontas = 0;
    for (const auto id : lista) {
        const auto dia = p.jornada.stats(id).revisarEm;
        if (dia <= hoje) {
            std::cout << "  [" << ++prontas << "] ";
        } else {
            std::cout << "      ";
        }
        std::cout << rotuloDaSala(id.sala) << " · "
                  << (fazParteDeQueries(id.sala) ? std::string_view("QUERIES") : nomeDoGrau(id.grau))
                  << " · " << licao(id).titulo << " · "
                  << (dia <= hoje ? std::string(texto("disponível", "due")) : formatarData(dia)) << '\n';
    }
    if (prontas == 0) {
        std::cout << texto("  Nenhuma revisão disponível hoje.\n", "  No reviews due today.\n");
        return false;
    }
    while (const auto linha = p.terminal.ler(texto("  Número da revisão ou Enter para voltar > ",
                                                  "  Review number or Enter to go back > "), Canal::campo)) {
        const auto entrada = aparar(*linha);
        if (entrada.empty()) {
            return false;
        }
        std::size_t numero = 0;
        const auto fim = entrada.data() + entrada.size();
        const auto leitura = std::from_chars(entrada.data(), fim, numero);
        if (leitura.ec == std::errc{} && leitura.ptr == fim && numero > 0 && numero <= prontas) {
            p.jornada.selecao = lista.at(numero - 1);
            p.jornada.dentroDeChefe = -1;
            p.jornada.dentroDeSala = true;
            p.salvar();
            return true;
        }
        std::cout << texto("  Escolha o número de uma revisão disponível.\n", "  Choose the number of a due review.\n");
    }
    return false;
}
