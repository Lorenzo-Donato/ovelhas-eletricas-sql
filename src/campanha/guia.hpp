#pragma once

#include "nucleo/modelo.hpp"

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

// Conjuntos de dados das fichas práticas, reaproveitados como cenários na bancada do Pasto Livre.
struct ConjuntoSql {
    std::string_view nome;
    std::string_view descricao;
    const DadosPraticaSql& dados;
};
std::span<const ConjuntoSql> conjuntosSql();

std::span<const FichaSql> fichasSql();
std::span<const FichaSql> fichasDePraticaSql();
