#pragma once

#include <string>
#include <string_view>

// Nomes do esquema (tabelas, colunas, views, índices, funções e apelidos das soluções)
// traduzidos para o modo inglês. Valores dos dados e papéis do banco não mudam.

// Reescreve um trecho SQL: troca identificadores fora de comentários e aspas duplas,
// inclusive dentro de corpos $$...$$. Em aspas simples, só troca quando o literal é código
// (um identificador sozinho ou uma expressão como '(capacidade > 0)'), nunca texto da história.
std::string sqlEmIngles(std::string_view sql);

// Troca identificadores citados em um texto corrido em inglês, palavra por palavra.
std::string textoEmIngles(std::string_view texto);

// O identificador existe no esquema português e tem outro nome em inglês.
bool identificadorPortugues(std::string_view palavra);

// O nome inglês de um identificador, ou o próprio nome se ele não muda.
std::string_view identificadorEmIngles(std::string_view palavra);

// O nome português de um identificador inglês do esquema, ou vazio se não houver.
std::string_view identificadorEmPortugues(std::string_view palavra);
