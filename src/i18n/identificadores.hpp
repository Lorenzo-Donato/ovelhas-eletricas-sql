#pragma once

#include <span>
#include <string>
#include <string_view>
#include <utility>

// Localiza identificadores e valores fictícios nos trechos SQL das lições.
using AliasSql = std::pair<std::string_view, std::string_view>;
std::string sqlEmIngles(std::string_view sql, std::span<const AliasSql> aliases = {});

// Localiza nomes e valores citados em um enunciado ou critério em inglês.
std::string textoEmIngles(std::string_view texto);

// Localiza rótulos de passos de transação como sino=99.
std::string passoEmIngles(std::string_view passo);

bool identificadorPortugues(std::string_view palavra);
std::string_view identificadorEmIngles(std::string_view palavra);
std::string_view identificadorEmPortugues(std::string_view palavra);
