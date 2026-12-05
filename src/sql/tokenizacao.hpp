#pragma once

#include <string>
#include <string_view>
#include <vector>

std::vector<std::string> palavras(std::string_view sql);
bool temTermo(const std::vector<std::string>& tokens, std::string_view termo);

// A instrução claramente continua na próxima linha: parêntese, aspas, $$ ou comentário
// em aberto, ou termina numa vírgula, operador ou palavra que pede continuação
// (SELECT, FROM, WHERE, AND, JOIN...). Um ponto e vírgula final sempre encerra.
bool sqlIncompleto(std::string_view sql);

// O formato de uma solução sem entregar os nomes: palavras-chave, funções, números e
// pontuação ficam; tabelas, colunas, apelidos e textos viram ___.
std::string esqueleto(std::string_view sql);
