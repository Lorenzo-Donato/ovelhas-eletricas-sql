#pragma once

#include <span>
#include <string_view>

struct FichaSql {
    std::string_view titulo;
    std::string_view ideia;
    std::string_view exemplo;
};

std::span<const FichaSql> fichasSql();
