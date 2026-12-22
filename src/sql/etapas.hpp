#pragma once

#include <string>
#include <string_view>

struct EtapasConsulta {
    std::string withPrefixo;
    std::string fromTrecho;
    std::string whereTrecho;
    std::string groupByTrecho;
    std::string havingTrecho;
    std::string orderByTrecho;
    std::string limitTrecho;

    bool valida() const { return !fromTrecho.empty(); }
    std::string sqlPreAgrupamento() const;
};

EtapasConsulta analisarEtapasSql(std::string_view sql);
