#pragma once

#include "motor/jornada.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

// Conquistas são derivadas do que a jornada já guarda (vitórias, estatísticas e coliseu),
// então não ocupam espaço no save e valem também para jornadas antigas.
struct Conquista {
    std::string_view nome;
    std::string_view descricao;
    int progresso = 0;
    int meta = 1;

    bool obtida() const { return progresso >= meta; }
};

// Na ordem de exibição, no idioma atual. A posição de cada uma é estável.
std::vector<Conquista> conquistas(const Jornada& jornada);
// Um bit por conquista obtida, na mesma ordem de conquistas().
std::uint64_t conquistasObtidas(const Jornada& jornada);
// Título do pastor pelo total de conquistas: Aprendiz, Vigia, Guia do rebanho,
// Sentinela dos sonhos e Luz do Farol.
std::string_view tituloDoPastor(const Jornada& jornada);
