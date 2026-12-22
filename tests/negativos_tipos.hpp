#pragma once

#include "campanha/catalogo.hpp"

#include <string_view>
#include <vector>

enum class MotivoRejeicao {
    erroSql,
    resultadoIncorreto,
    generalizacaoOculta,
    tecnicaAusente,
    estadoIncorreto,
};

struct SondaNegativa {
    std::string_view sqlPt;
    MotivoRejeicao motivo;
};

struct CasoMatriz {
    char sala;
    Grau grau;
    std::string_view alternativaPt;
    std::vector<SondaNegativa> invalidas;
};
