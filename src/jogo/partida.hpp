#pragma once

#include "motor/jornadas.hpp"
#include "i18n/idioma.hpp"
#include "terminal/terminal.hpp"

#include <cstdint>
#include <optional>
#include <string>

enum class Cena { menu, mapa, sala, chefe, lobo, coliseu, sair };
enum class EnvioSql { automatico, delimitado, pratica };

struct Partida {
    std::string conexao;
    Terminal& terminal;
    Jornadas& saves;
    const PreferenciaIdioma& preferenciaIdioma;
    Jornada jornada;
    // Nível de ajuda do desafio em curso, quando não é o da jornada (um grau do coliseu).
    std::optional<Dificuldade> dificuldadeDoDesafio = std::nullopt;
    // Conquistas já mostradas nesta sessão: salvar() anuncia só as novas.
    mutable std::uint64_t conquistasAnunciadas = 0;
    EnvioSql envioSql = EnvioSql::automatico;
    bool modoExpandido = false;
    bool ofereceuBoasVindas = false;

    Dificuldade dificuldade() const { return dificuldadeDoDesafio.value_or(jornada.dificuldade); }
    bool semAjudas() const { return dificuldade() != Dificuldade::normal; }
    void trocarJornada(Jornada nova);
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
void avisarSemAjuda(const Partida& partida);
void estatisticas(Partida& partida);
void listarConquistas(const Partida& partida);
// ★ por grau vencido no coliseu, ☆ pelos que faltam.
std::string estrelasDoColiseu(int vencido);
Cena coliseu(Partida& partida);
Cena enfrentarHidra(Partida& partida);
std::optional<Cena> abrirGenesis(Partida& partida);
std::optional<Cena> abrirCronos(Partida& partida);
std::optional<Cena> abrirLeviata(Partida& partida);
std::optional<Cena> abrirHorizonte(Partida& partida);
std::optional<Cena> abrirApoteose(Partida& partida);
std::optional<Cena> abrirDevorador(Partida& partida);
std::optional<Cena> abrirPastoLivre(Partida& partida);
// Hub do pós-jogo (src/jogo/trilhas.cpp): uma tabela de modos no lugar do rodapé longo do mapa.
std::optional<Cena> abrirTrilhas(Partida& partida);
void rodapeDasTrilhas(const Partida& partida);
bool pontesLiberadas(const Jornada& jornada);
bool abrirRevisao(Partida& partida);
void guiaSql(Partida& partida, std::string_view inicial = {});
void logo(const Terminal& terminal);
void prefacio(Terminal& terminal);
void primeirosPassos(Partida& partida, int perfil = 0);
void oferecerBoasVindasIniciais(Partida& partida);
void explorarPasto(Partida& partida);
void diarioDeSegredos(const Partida& partida);
std::string_view reacaoSegredoDistrito(int distrito);
// Cenas longas em páginas: ‹ 1/3 › com Enter ou > para seguir, < para voltar e pular para o fim.
// Sem terminal interativo ou com --sem-animacao, imprime tudo de uma vez, como antes.
void paginar(Terminal& terminal, std::span<const std::string_view> paginas);
void conversarComPersonagem(const Partida& partida);
void epilogo(Partida& partida);
// Cena de fim de distrito (a cada três salas da Vigília) e a lista para revê-las.
void cenaDoDistrito(Partida& partida, int distrito);
void memorias(Partida& partida);
// Atalhos de teste (docs/.segredos-do-pastor.md). Fora da ajuda e do autocompletar.
bool atalhosDeTesteAtivos();
bool aplicarSegredo(Partida& partida, std::string_view argumento);
