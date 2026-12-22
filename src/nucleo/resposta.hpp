#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

using Celula = std::optional<std::string>;
using Linha = std::vector<Celula>;

struct TabelaCatalogo {
    std::string nome;
    std::vector<std::string> colunas;
    char tipo = 'r'; // pg_class.relkind
    std::vector<std::string> chavesPrimarias = {};
    std::vector<std::pair<std::string, std::string>> chavesEstrangeiras = {}; // coluna -> tabela referenciada
};

struct Resultado {
    std::string comando;
    std::string erro;
    std::string codigo;
    int posicaoErro = 0;
    double duracaoMs = 0.0;
    std::string sqlOriginal;
    std::vector<std::string> colunas;
    std::vector<unsigned int> tipos;
    std::vector<Linha> linhas;
    std::vector<std::string> avisos;
    std::string sugestao; // "Você quis dizer ...?" para tabelas e colunas desconhecidas
    int total = 0;
    bool excedeuLimite = false;
};

struct Medidor {
    int valor = 0;
    std::string criterio;
};

struct CriterioAvaliacao {
    std::string nome;
    bool ok = false;
};

struct Tentativa {
    std::vector<Resultado> resultados;
    std::vector<std::string> pendencias;
    // Avisos sobre o estado da bancada, como uma tabela derrubada. Não são dicas: aparecem
    // em qualquer dificuldade.
    std::vector<std::string> alertas;
    bool venceu = false;
    std::optional<Medidor> medidor;
    std::vector<CriterioAvaliacao> criterios;
};
