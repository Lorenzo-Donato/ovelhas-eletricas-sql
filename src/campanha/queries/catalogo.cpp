#include "campanha/queries/conteudo.hpp"
#include "campanha/queries/dados.hpp"

#include <utility>

Missao desafio(Consulta c) {
    return desafio(std::move(c),
                   std::string(queriesDados::esquema) + std::string(queriesDados::original),
                   std::string(queriesDados::esquema) + std::string(queriesDados::eco));
}

Missao desafio(Consulta c, std::string seed, std::string seedAlternativo) {
    Missao m{c.titulo, c.tema, c.personagem, c.fala, c.explicacao, c.objetivo, c.dados, c.dica,
             c.solucao, std::move(seed), std::move(seedAlternativo), "",
             "", true, true, std::move(c.tecnicas)};
    m.exemploDidatico = c.exemploDidatico;
    m.explicacaoDoModelo = c.explicacaoDoModelo;
    return m;
}

MissoesQueries missoesQueries() {
    MissoesQueries missoes{};
    consultasDeArquivo(missoes);
    consultasDeRede(missoes);
    consultasDeRevisao(missoes);
    consultasDeBolsoBasicas(missoes);
    consultasDeBolsoAnaliticas(missoes);
    return missoes;
}
