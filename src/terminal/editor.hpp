#pragma once

#include "terminal/terminal.hpp"

struct Preencher;

struct EdicaoSql {
    std::string texto;
    bool rodar = false;
};

std::optional<EdicaoSql> editarEmLinhas(Terminal& terminal, std::string_view inicial,
                                      bool (*comandoDaSala)(std::string_view),
                                      bool stringsConformes = true);
std::optional<std::string> editarEmPrograma(Terminal& terminal, std::string_view inicial, std::string_view programa);
std::optional<std::string> preencher(Terminal& terminal, const Preencher& modelo);
