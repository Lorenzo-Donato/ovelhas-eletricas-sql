#pragma once

#include "campanha/conteudo.hpp"
#include "i18n/identificadores.hpp"

struct TextoIngles {
    std::string_view titulo;
    std::string_view fala;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view recompensa = {};
    std::string_view dados = {};
    std::string_view tema = {};
    std::string_view exemploDidatico = {};
    std::string_view explicacaoDoModelo = {};
};

using DistritoIngles = std::array<TextoIngles, salasPorDistrito * grausOriginais>;
using QueriesIngles = std::array<TextoIngles, totalQueriesOriginais>;
using BolsoIngles = std::array<TextoIngles, totalQueriesDeBolso>;

const DistritoIngles& pastoEmIngles();
const DistritoIngles& estacaoEmIngles();
const DistritoIngles& oficinaEmIngles();
const DistritoIngles& arquivoEmIngles();
const DistritoIngles& subsoloEmIngles();
const DistritoIngles& farolEmIngles();
const QueriesIngles& queriesEmIngles();
const BolsoIngles& bolsoEmIngles();
void traduzirMissao(Missao& missao, const TextoIngles& texto,
                    std::span<const AliasSql> aliasesExemplo = {});
