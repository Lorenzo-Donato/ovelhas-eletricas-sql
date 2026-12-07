#pragma once

#include "motor/jornadas.hpp"
#include "i18n/idioma.hpp"
#include "terminal/terminal.hpp"

#include <string>

enum class Cena { menu, mapa, sala, chefe, lobo, sair };

struct Partida {
    std::string conexao;
    Terminal& terminal;
    Jornadas& saves;
    const PreferenciaIdioma& preferenciaIdioma;
    Jornada jornada;

    void salvar(bool avisar = false) const;
};

void jogar(Partida& partida);
Cena menu(Partida& partida);
Cena mapa(Partida& partida);
Cena mapaExpansao(Partida& partida);
bool abrirQueries(Partida& partida);
bool abrirCtf(Partida& partida);
Cena sala(Partida& partida);
Cena confronto(Partida& partida);
bool abrirChefe(Partida& partida, int distrito);
Cena cacada(Partida& partida);
bool abrirLobo(Partida& partida);
void anunciarLobo(const Partida& partida);

std::string_view nomeDaDificuldade(Dificuldade dificuldade);
void avisarSemAjuda(Dificuldade dificuldade);
void estatisticas(Partida& partida);
bool abrirRevisao(Partida& partida);
void guiaSql(Partida& partida);
void logo(const Terminal& terminal);
void prefacio(const Terminal& terminal);
void conversarComPersonagem(const Partida& partida);
void epilogo(Partida& partida);
