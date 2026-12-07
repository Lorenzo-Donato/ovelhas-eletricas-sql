#pragma once

#include "campanha/catalogo.hpp"

using DistritoBase = std::array<Missao, salasPorDistrito>;
using DistritoExtras = std::array<Missao, salasPorDistrito * (totalGraus - 1)>;

DistritoBase pastoBase();
DistritoBase estacaoBase();
DistritoBase oficinaBase();
DistritoBase arquivoBase();
DistritoBase subsoloBase();
DistritoBase farolBase();

DistritoExtras pastoExtras(const DistritoBase& base);
DistritoExtras estacaoExtras(const DistritoBase& base);
DistritoExtras oficinaExtras(const DistritoBase& base);
DistritoExtras arquivoExtras(const DistritoBase& base);
DistritoExtras subsoloExtras(const DistritoBase& base);
DistritoExtras farolExtras(const DistritoBase& base);

// As Auroras de E, F, N e O são os casos do blecaute (investigacoes.cpp), bilíngues e
// com dados próprios. licao() os entrega no lugar da vaga reservada no distrito.
const Missao* investigacao(LicaoId id);
inline Missao investigacaoReservada() { return {}; }
std::string dadosInvestigacao(std::uint32_t perfil);

struct Variante {
    std::string_view titulo;
    std::string_view fala;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dica;
    std::string_view exemplo;
};

Missao consultaExtra(Missao base, const Variante& variante,
                    std::vector<std::string_view> termos, bool ordenar = false);
Missao estadoExtra(Missao base, const Variante& variante, std::string_view verificacao,
                   std::vector<std::string_view> passos,
                   std::vector<std::string_view> termos = {});

// O fecho próprio de um Eco, de uma Aurora ou de um caso de QUERIES. Vazio na Vigília,
// que traz o seu na própria missão.
std::string_view recompensaPropria(LicaoId id, bool ingles);
// Tema do cabeçalho de um Eco ou Aurora; vazio para a Vigília e para as expansões.
std::string_view temaProprio(LicaoId id, bool ingles);
