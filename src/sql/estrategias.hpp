#pragma once

#include <string>
#include <string_view>
#include <vector>

struct AlternativaSql {
    std::string titulo;
    std::string comparacao;
    std::string tradeOff;
};

// Analisa o SQL enviado pelo jogador e o modelo de referência para listar
// abordagens equivalentes e seus respectivos trade-offs reais no PostgreSQL.
std::vector<AlternativaSql> analisarAlternativasSql(std::string_view sqlJogador,
                                                    std::string_view sqlModelo,
                                                    bool consulta,
                                                    bool stringsConformes = true);
