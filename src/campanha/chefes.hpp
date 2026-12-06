#pragma once

#include "campanha/catalogo.hpp"

struct EtapaChefe {
    Missao missao;
    std::string efeito;
};

struct Chefe {
    std::string_view nome;
    std::string_view entrada;
    std::string_view vitoria;
    std::string_view dados;
    std::vector<EtapaChefe> etapas;
};

inline constexpr std::array etapasPorChefe{2, 3, 3, 3, 4, 5};
static_assert(etapasPorChefe.size() == totalDistritos);

enum class Abrigo { nenhum, crista, tunel };

std::string_view nomeSqlChefe(std::string_view nome);
const Chefe& chefeDoDistrito(int indice);
Missao prepararEtapaChefe(int indice, int etapa, Abrigo abrigo = Abrigo::nenhum);
std::string dadosProceduraisChefe(int indice, int etapa, Abrigo abrigo, std::uint32_t semente);
