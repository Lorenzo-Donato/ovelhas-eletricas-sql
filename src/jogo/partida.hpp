#pragma once

#include "motor/arquivo.hpp"
#include "terminal/terminal.hpp"

#include <string>

enum class Cena { menu, mapa, sala, sair };

struct Partida {
    std::string conexao;
    Terminal& terminal;
    const ArquivoDeJornada& arquivo;
    Jornada jornada;

    void salvar(bool avisar = false) const;
};

void jogar(Partida& partida);
Cena menu(Partida& partida);
Cena mapa(Partida& partida);
Cena sala(Partida& partida);

void estatisticas(Partida& partida);
void logo(const Terminal& terminal);
void prefacio(const Terminal& terminal);
void epilogo(Partida& partida);
