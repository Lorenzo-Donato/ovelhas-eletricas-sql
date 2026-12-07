#pragma once

#include "campanha/catalogo.hpp"

#include <cstdint>
#include <string>

// O Lobo Elétrico: depois da sexta sala da Vigília, a cada dois desafios concluídos um
// lobo se disfarça de ovelha. O jogador o identifica com uma consulta (conferida em dois
// rebanhos gerados, para não valer decorar o id) e depois o isola com UPDATE.
constexpr int salasAntesDoLobo = 6;
constexpr int desafiosPorLobo = 2;
constexpr int variantesDoLobo = 7;

struct IncidenteLobo {
    std::string_view nome;     // "Lobo sem cadastro"
    std::string_view conceito; // o que a variante ensina
    Missao investigacao;
    Missao quarentena;
};

// O n-ésimo lobo da jornada (contando do zero). A variante gira a cada lobo; os rebanhos
// dependem do número e da semente, então reabrir o mesmo lobo reproduz os mesmos dados.
IncidenteLobo incidenteDoLobo(int numero, std::uint32_t semente);

// Um terceiro rebanho para o modo Pesadelo, com o lobo em outro lugar.
std::string rebanhoProceduralDoLobo(int numero, std::uint32_t semente);

// Usado pelos testes: o rebanho mostrado ao jogador e o id do lobo nele.
struct RebanhoDoLobo {
    std::string sql;
    int lobo = 0;
};
RebanhoDoLobo gerarRebanhoDoLobo(int variante, std::uint32_t chave);
