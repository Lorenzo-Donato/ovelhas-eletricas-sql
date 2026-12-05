#include "jogo/partida.hpp"

#include <iostream>

void Partida::salvar(bool avisar) const {
    try {
        saves.atual().salvar(jornada);
        if (avisar) {
            std::cout << "  Jornada salva. O mapa, os rascunhos e as tentativas ficam aqui para o próximo turno.\n";
        }
    } catch (const std::exception& erro) {
        std::cerr << "  Falha ao salvar. " << limpo(erro.what()) << '\n';
    }
}

void jogar(Partida& partida) {
    logo(partida.terminal);
    auto cena = Cena::menu;
    while (cena != Cena::sair) {
        switch (cena) {
            case Cena::menu: cena = menu(partida); break;
            case Cena::mapa: cena = mapa(partida); break;
            case Cena::sala: cena = sala(partida); break;
            case Cena::sair: break;
        }
    }
    std::cout << "\n  Oito deixa uma lâmpada acesa para a próxima vigília.\n";
}
