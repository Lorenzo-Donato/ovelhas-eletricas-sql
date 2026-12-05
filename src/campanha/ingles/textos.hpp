#pragma once

#include "campanha/conteudo.hpp"

struct TextoIngles {
    std::string_view titulo;
    std::string_view fala;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view recompensa = {};
    std::string_view dados = {};
    std::string_view tema = {};
};

using DistritoIngles = std::array<TextoIngles, salasPorDistrito * totalGraus>;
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
void traduzirMissao(Missao& missao, const TextoIngles& texto, bool query);
// Troca os nomes de tabelas e colunas do SQL e dos textos pela versão inglesa do esquema.
void localizarEsquema(Missao& missao);
