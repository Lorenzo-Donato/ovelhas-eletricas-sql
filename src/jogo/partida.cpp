#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"

#include <iostream>

void Partida::salvar(bool avisar) const {
    try {
        saves.atual().salvar(jornada);
        if (avisar) {
            std::cout << mensagem("  Jornada salva. O mapa, os rascunhos e as tentativas ficam aqui para o próximo turno.\n", "  Journey saved. The map, drafts and attempts will be here for the next shift.\n");
        }
    } catch (const std::exception& erro) {
        std::cerr << mensagem("  Falha ao salvar. ", "  Could not save. ") << limpo(erro.what()) << '\n';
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
    std::cout << mensagem("\n  Oito deixa uma lâmpada acesa para a próxima vigília.\n", "\n  Oito leaves a light on for the next vigil.\n");
}
