#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"

#include <iostream>

std::string_view nomeDaDificuldade(Dificuldade dificuldade) {
    switch (dificuldade) {
        case Dificuldade::normal: return "Normal";
        case Dificuldade::dificil: return texto("Difícil", "Hard");
        case Dificuldade::pesadelo: return texto("Pesadelo", "Nightmare");
    }
    return {};
}

void avisarSemAjuda(Dificuldade dificuldade) {
    std::cout << (dificuldade == Dificuldade::pesadelo
        ? texto("  Indisponível no modo Pesadelo.\n", "  Unavailable in Nightmare mode.\n")
        : texto("  Indisponível no modo difícil.\n", "  Unavailable in Hard mode.\n"));
}

void Partida::salvar(bool avisar) const {
    try {
        saves.atual().salvar(jornada);
        if (avisar) {
            std::cout << (jornada.dentroDeChefe >= 0
                ? texto("  Jornada salva. A luta retoma no início do objetivo atual.\n",
                        "  Journey saved. The fight resumes at the start of the current objective.\n")
                : texto("  Jornada salva. O mapa, os rascunhos e as tentativas ficam aqui para o próximo turno.\n",
                        "  Journey saved. The map, drafts and attempts will be here for the next shift.\n"));
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  Falha ao salvar. ", "  Could not save. ") << limpo(erro.what()) << '\n';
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
            case Cena::chefe: cena = confronto(partida); break;
            case Cena::lobo: cena = cacadaAoLobo(partida); break;
            case Cena::sair: break;
        }
    }
    std::cout << texto("\n  Oito deixa uma lâmpada acesa para a próxima vigília.\n", "\n  Oito leaves a light on for the next vigil.\n");
}
