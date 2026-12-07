#pragma once

#include "jogo/sala_console.hpp"

#include <functional>
#include <optional>

// Um encontro é uma sequência de objetivos com checkpoint: chefes de distrito e lobos
// disfarçados usam o mesmo laço. Cada objetivo concluído incrementa `etapa` e é salvo;
// sair ou /reiniciar volta ao início do objetivo atual.
struct Encontro {
    int& etapa;
    int total;
    // Índice do encontro em andamento na jornada (dentroDeChefe ou dentroDeLobo).
    int& dentro;
    std::function<Missao(int etapa)> preparar;
    // Dados do Pesadelo para uma etapa de consulta; vazio usa o conjunto alternativo.
    std::function<std::string(int etapa)> procedural;
    // Chamado logo após validar um objetivo, com o laboratório ainda aberto.
    std::function<void(int etapa, BancadaSql&)> aoValidar = {};
    // O coliseu usa dados novos em toda consulta, não só no Pesadelo.
    bool sempreProcedural = false;
    // Quando presente, cada tentativa recusada gasta uma vida; sem vidas, a luta acaba.
    int* vidas = nullptr;
};

// Joga as etapas restantes. Devolve nullopt quando o último objetivo cai e a cena a
// seguir quando o jogador sai antes disso (ou o laboratório perde o sinal).
std::optional<Cena> percorrerEncontro(Partida& p, const Encontro& encontro);

// Lê o abrigo gravado no primeiro objetivo do Farol, que decide o resto do confronto.
Abrigo abrigoEscolhido(Laboratorio& lab);
