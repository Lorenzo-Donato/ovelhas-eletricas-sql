#pragma once

#include "campanha/modelo.hpp"

#include <array>

constexpr int salasPorDistrito = 3;
constexpr int totalDistritos = 6;
constexpr int totalSalas = salasPorDistrito * totalDistritos;
constexpr int totalGraus = 3;
constexpr int totalQueries = 8;
constexpr int totalDesafios = totalSalas * totalGraus + totalQueries;

constexpr bool fazParteDeQueries(int sala) {
    return sala >= totalSalas && sala < totalSalas + totalQueries;
}

enum class Grau { vigilia, eco, aurora };

struct LicaoId {
    int sala = 0;
    Grau grau = Grau::vigilia;
    bool operator==(const LicaoId&) const = default;
};

const Missao& licao(LicaoId id);
std::string_view nomeDoGrau(Grau grau);
std::string_view conversa(int sala);
std::string rotuloDaSala(int sala);
const Distrito& distrito(int indice);
extern const std::array<Distrito, totalDistritos> distritos;
