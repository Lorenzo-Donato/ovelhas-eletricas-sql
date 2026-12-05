#pragma once

#include "sql/resposta.hpp"
#include "terminal/terminal.hpp"

void tabela(const Terminal& terminal, const Resultado& resultado, bool explicar = true);
void mostrarTentativa(const Terminal& terminal, const Tentativa& tentativa);
