#pragma once

#include <string>
#include <string_view>
#include <vector>

struct AlternativaSql {
    std::string titulo;
    std::string comparacao;
    std::string tradeOff;
};

struct ExplicacaoVitoria {
    std::string resumo;
    std::vector<std::string> operacoes;
    std::vector<std::string> destaques;
};

// Analisa o SQL enviado pelo jogador e o modelo de referência para listar
// abordagens equivalentes e seus respectivos trade-offs reais no PostgreSQL.
std::vector<AlternativaSql> analisarAlternativasSql(std::string_view sqlJogador,
                                                    std::string_view sqlModelo,
                                                    bool consulta,
                                                    bool stringsConformes = true);

// Gera uma explicação determinística e personalizada da solução enviada pelo jogador.
ExplicacaoVitoria explicarSolucaoJogador(std::string_view sqlJogador,
                                         std::string_view sqlModelo,
                                         bool consulta,
                                         bool stringsConformes = true);
