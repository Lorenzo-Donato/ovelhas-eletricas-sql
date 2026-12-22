#pragma once

#include <string>
#include <string_view>

struct EtapasConsulta {
    std::string withPrefixo;
    bool cteRecursiva = false;
    std::string selectTrecho;
    bool temDistinct = false;
    std::string distinctOnTrecho;
    bool temJanela = false;
    std::string fromTrecho;
    std::string whereTrecho;
    std::string groupByTrecho;
    std::string havingTrecho;
    std::string orderByTrecho;
    std::string limitTrecho;
    std::string offsetTrecho;
    std::string operacaoConjunto;
    int ramosConjunto = 1;
    std::string limitacao;

    bool valida() const { return limitacao.empty() && !selectTrecho.empty(); }
    bool podePrever() const { return valida() && !fromTrecho.empty() && operacaoConjunto.empty(); }
    std::string sqlPreAgrupamento() const;
};

EtapasConsulta analisarEtapasSql(std::string_view sql, bool stringsConformes = true);
