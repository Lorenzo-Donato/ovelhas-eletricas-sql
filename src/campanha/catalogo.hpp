#pragma once

#include "campanha/modelo.hpp"

#include <array>
#include <cstdint>

constexpr int salasPorDistrito = 3;
constexpr int totalDistritos = 6;
constexpr int totalSalas = salasPorDistrito * totalDistritos;
constexpr int totalGraus = 3;
constexpr int totalQueriesOriginais = 8;
constexpr int totalQueriesDeBolso = 7;
constexpr int totalQueries = totalQueriesOriginais + totalQueriesDeBolso;
constexpr int totalCtfBandeiras = 6;
constexpr int totalCtfDefesa = 3;
constexpr int totalCtf = totalCtfBandeiras + totalCtfDefesa;
constexpr int inicioCtf = totalSalas + totalQueries;
constexpr int totalDesafios = totalSalas * totalGraus + totalQueries + totalCtf;

constexpr bool fazParteDeQueries(int sala) {
    return sala >= totalSalas && sala < inicioCtf;
}

constexpr bool fazParteDoCtf(int sala) {
    return sala >= inicioCtf && sala < inicioCtf + totalCtf;
}

// QUERIES e CTF são expansões de grau único: cada desafio tem só a Vigília.
constexpr bool fazParteDeExpansao(int sala) {
    return fazParteDeQueries(sala) || fazParteDoCtf(sala);
}

enum class Grau { vigilia, eco, aurora };
enum class VersaoProcedural { inicial = 1, ajustada = 2 };

struct LicaoId {
    int sala = 0;
    Grau grau = Grau::vigilia;
    bool operator==(const LicaoId&) const = default;
};

const Missao& licao(LicaoId id);
std::string dadosProcedurais(LicaoId id, std::uint32_t semente,
                            VersaoProcedural versao = VersaoProcedural::ajustada);
std::string_view nomeDoGrau(Grau grau);
// "QUERIES", "CTF" ou o nome do grau da campanha.
std::string_view nomeDaFaixa(LicaoId id);
std::string_view conversa(int sala);
std::string rotuloDaSala(int sala);
const Distrito& distrito(int indice);
extern const std::array<Distrito, totalDistritos> distritos;
