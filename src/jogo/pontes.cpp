#include "campanha/pontes.hpp"
#include "jogo/encontro.hpp"

Cena enfrentarHidra(Partida& p) {
    p.terminal.titulo(texto("Hidra Cartesiana", "Cartesian Hydra"));
    p.terminal.paragrafo(texto("A Hidra tomou os registros da Estação das Pontes. Confira os laudos, encontre as travessias sem aval e recupere a contagem do rebanho. Ao sair, o próximo confronto recomeça no primeiro objetivo.",
                              "The Hydra seized the Bridge Station records. Check inspections, find crossings without clearance, and recover the flock count. After leaving, your next fight starts at the first objective."));
    int etapa = 0;
    int dentro = 0;
    const Encontro encontro{
        etapa, etapasDaHidra, dentro, prepararEtapaHidra,
        [&](int) { return dadosProceduraisHidra(p.jornada.semente); },
    };
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    p.terminal.pulso(texto("Hidra Cartesiana vencida", "Cartesian Hydra defeated"));
    return Cena::mapa;
}
