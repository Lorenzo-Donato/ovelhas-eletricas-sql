#pragma once

#include "campanha/catalogo.hpp"

#include <deque>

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

// Um encontro (chefe ou lobo) é uma sequência de etapas sobre um banco montado a partir de
// `dados`; o marcador @ escolhe o conjunto (0 principal, 1 alternativo, 2+ procedural).
std::string montarEncontro(const Chefe& encontro, int etapa, unsigned perfil);
std::string localizarTrecho(std::string_view trecho, std::string_view (*traduzir)(std::string_view));
void localizarEncontro(Chefe& encontro, std::deque<std::string>& textos, std::string (*localizar)(std::string_view));

std::string_view nomeSqlChefe(std::string_view nome);
const Chefe& chefeDoDistrito(int indice);
Missao prepararEtapaChefe(int indice, int etapa, Abrigo abrigo = Abrigo::nenhum);
std::string dadosProceduraisChefe(int indice, int etapa, Abrigo abrigo, std::uint32_t semente);
