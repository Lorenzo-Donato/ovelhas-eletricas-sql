#pragma once

#include "campanha/modelo.hpp"

#include <span>
#include <string_view>

struct DadosPraticaSql {
    std::string_view esquema;
    std::string_view original;
    std::string_view alternativo;
};

struct PraticaSql {
    const DadosPraticaSql& dados;
    std::string_view exemplo;
    std::string_view solucao;
    std::string_view tecnica;
};

struct FichaSql {
    std::string_view titulo;
    std::string_view ideia;
    std::string_view exemplo;
    const PraticaSql* pratica = nullptr;
    std::string_view objetivo = {};
    std::string_view dica = {};

    Missao prepararMissao(bool exercicio = false) const;
};

std::span<const FichaSql> fichasSql();
std::span<const FichaSql> fichasDePraticaSql();
