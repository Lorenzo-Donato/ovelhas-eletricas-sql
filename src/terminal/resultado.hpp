#pragma once

#include "nucleo/resposta.hpp"
#include "terminal/terminal.hpp"

#include <cstddef>

struct OpcoesGrade {
    bool explicar = true;
    bool expandido = false;
    std::size_t deslocamento = 0;
    std::size_t limiteLinhas = 12;
    bool sugerirMais = false;
};

void tabela(const Terminal& terminal, const Resultado& resultado, bool explicar = true);
void tabela(const Terminal& terminal, const Resultado& resultado, const OpcoesGrade& opcoes);
void mostrarTentativa(const Terminal& terminal, const Tentativa& tentativa, const OpcoesGrade& opcoes = {});
