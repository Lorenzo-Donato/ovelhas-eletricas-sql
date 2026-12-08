#pragma once

#include "campanha/catalogo.hpp"

using MissoesQueries = std::array<Missao, totalQueries>;

struct Consulta {
    std::string_view titulo;
    std::string_view tema;
    std::string_view personagem;
    std::string_view fala;
    std::string_view explicacao;
    std::string_view objetivo;
    std::string_view dados;
    std::string_view dica;
    std::string_view solucao;
    std::vector<std::string_view> tecnicas;
    std::string_view exemploDidatico = {};
    std::string_view explicacaoDoModelo = {};
};

Missao desafio(Consulta consulta);
Missao desafio(Consulta consulta, std::string seed, std::string seedAlternativo);
MissoesQueries missoesQueries();
void consultasDeArquivo(MissoesQueries& missoes);
void consultasDeRede(MissoesQueries& missoes);
void consultasDeRevisao(MissoesQueries& missoes);
void consultasDeBolsoBasicas(MissoesQueries& missoes);
void consultasDeBolsoAnaliticas(MissoesQueries& missoes);
