#pragma once

#include "nucleo/resposta.hpp"

std::string comparar(const Resultado& resultado, const Resultado& esperado, bool ordenado);
std::string resumoContraexemplo(const Resultado& resultado, const Resultado& esperado, bool ordenado);
int pontosDasLinhas(const Resultado& resultado, const Resultado& esperado, bool ordenado);
bool colunasETiposBatem(const Resultado& resultado, const Resultado& esperado);
bool linhasMulticonjuntoBatem(const Resultado& resultado, const Resultado& esperado);
bool ordemBate(const Resultado& resultado, const Resultado& esperado);
