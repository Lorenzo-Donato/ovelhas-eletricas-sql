#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"
#include "motor/conquistas.hpp"

#include <iostream>

std::string_view nomeDaDificuldade(Dificuldade dificuldade) {
    switch (dificuldade) {
        case Dificuldade::normal: return "Normal";
        case Dificuldade::dificil: return texto("Difícil", "Hard");
        case Dificuldade::pesadelo: return texto("Pesadelo", "Nightmare");
    }
    return {};
}

void avisarSemAjuda(const Partida& p) {
    if (p.dificuldadeDoDesafio) {
        std::cout << texto("  Indisponível neste grau do coliseu.\n", "  Unavailable at this colosseum grade.\n");
        return;
    }
    std::cout << (p.dificuldade() == Dificuldade::pesadelo
        ? texto("  Indisponível no modo Pesadelo.\n", "  Unavailable in Nightmare mode.\n")
        : texto("  Indisponível no modo difícil.\n", "  Unavailable in Hard mode.\n"));
}

namespace {
std::string_view nomeDaCena(Cena cena) {
    switch (cena) {
        case Cena::menu: return "menu";
        case Cena::mapa: return "mapa";
        case Cena::sala: return "sala";
        case Cena::chefe: return "chefe";
        case Cena::lobo: return "lobo";
        case Cena::coliseu: return "coliseu";
        case Cena::sair: return "sair";
    }
    return {};
}

void anunciarConquistas(const Partida& p) {
    const auto obtidas = conquistasObtidas(p.jornada);
    const auto novas = obtidas & ~p.conquistasAnunciadas;
    p.conquistasAnunciadas = obtidas;
    if (novas == 0) {
        return;
    }
    const auto lista = conquistas(p.jornada);
    for (std::size_t i = 0; i < lista.size(); ++i) {
        if (novas & (std::uint64_t{1} << i)) {
            p.terminal.pulso(mensagem("Conquista · ", "Achievement · ") + std::string(lista[i].nome));
            std::cout << "  " << lista[i].descricao << '\n';
        }
    }
}
}

void Partida::trocarJornada(Jornada nova) {
    jornada = std::move(nova);
    dificuldadeDoDesafio.reset();
    conquistasAnunciadas = conquistasObtidas(jornada);
}

void Partida::salvar(bool avisar) const {
    try {
        saves.atual().salvar(jornada);
        anunciarConquistas(*this);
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
        partida.terminal.evento("cena", nomeDaCena(cena));
        // Fora dos encontros, o visor volta à Oito e ao Farol.
        if (cena != Cena::chefe && cena != Cena::lobo && cena != Cena::coliseu) {
            partida.terminal.evento("retrato");
        }
        switch (cena) {
            case Cena::menu: cena = menu(partida); break;
            case Cena::mapa: cena = mapa(partida); break;
            case Cena::sala: cena = sala(partida); break;
            case Cena::chefe: cena = confronto(partida); break;
            case Cena::lobo: cena = cacada(partida); break;
            case Cena::coliseu: cena = coliseu(partida); break;
            case Cena::sair: break;
        }
    }
    std::cout << texto("\n  Oito deixa uma lâmpada acesa para a próxima vigília.\n", "\n  Oito leaves a light on for the next vigil.\n");
}
