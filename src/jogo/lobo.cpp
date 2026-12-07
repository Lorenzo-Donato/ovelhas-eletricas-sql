#include "jogo/encontro.hpp"
#include "campanha/arte.hpp"
#include "campanha/lobos.hpp"

#include <iostream>

// Depois da sexta sala, a cada duas salas da Vigília um lobo se disfarça de ovelha.
// Ele é encontrado só com consultas e preso com uma correção no banco, num encontro
// curto com checkpoint, como os chefes. Enquanto houver um lobo solto, a próxima sala
// da história espera.
namespace {
void desmascarado(Partida& p, int lobo) {
    if (p.terminal.colunas() >= 45) {
        std::cout << '\n';
        p.terminal.animar(desmascarar(idDoLobo(lobo)), 220, "1;33");
        std::cout << '\n';
    }
    p.terminal.pulso(texto("Lobo desmascarado", "Wolf unmasked"));
    p.terminal.paragrafo(loboDoRebanho(lobo).vitoria);
    std::cout << "  " << p.jornada.lobosPegos() << '/' << totalLobos
              << texto(" lobos desmascarados\n", " wolves unmasked\n");
}
}

void anunciarLobo(const Partida& p) {
    p.terminal.pulso(texto("Infiltração detectada", "Infiltration detected"));
    p.terminal.paragrafo(texto("O contador do portão não fecha com o rebanho. Uma das ovelhas não é ovelha. Digite lobo no mapa para investigar com consultas; a próxima sala da história espera até ele ser preso.",
                              "The gate counter doesn't match the flock. One of the sheep is not a sheep. Type wolf on the map to investigate with queries; the next story room waits until it is caught."));
}

bool abrirLobo(Partida& p) {
    auto& j = p.jornada;
    const auto lobo = j.loboSolto();
    if (!lobo) {
        p.terminal.paragrafo(j.loboLiberado(0)
            ? texto("Nenhum lobo solto agora. O próximo aparece depois de mais duas salas da Vigília.",
                    "No wolf on the loose right now. The next one shows up after two more Vigil rooms.")
            : texto("O rebanho ainda é pequeno demais para um lobo se esconder. Conclua oito salas da Vigília.",
                    "The flock is still too small for a wolf to hide in. Clear eight Vigil rooms."));
        return false;
    }
    j.dentroDeSala = false;
    j.dentroDeChefe = -1;
    j.dentroDeLobo = *lobo;
    p.salvar();
    return true;
}

Cena cacada(Partida& p) {
    auto& j = p.jornada;
    const int lobo = j.dentroDeLobo;
    const auto& encontro = loboDoRebanho(lobo);
    if (p.terminal.colunas() >= 45) {
        std::cout << '\n';
        p.terminal.animar(revelar(semMargens(arteDoLobo())), 45, "1;33");
    }
    p.terminal.titulo(encontro.nome);
    std::cout << "  " << p.terminal.cor(mensagem("Lobo disfarçado · ", "Wolf in disguise · ") + std::to_string(lobo + 1) + '/'
                                            + std::to_string(totalLobos), "1;93") << '\n';
    p.terminal.paragrafo(encontro.entrada);
    p.terminal.paragrafo(texto("Primeiro descubra quem é com consultas; depois prenda o lobo mudando o banco e use /checar. Cada objetivo concluído vira um checkpoint.",
                              "First find out who it is with queries; then catch the wolf by changing the database and use /check. Each cleared objective is a checkpoint."));
    const Encontro caca{
        j.etapasDosLobos.at(lobo), etapasPorLobo.at(lobo), j.dentroDeLobo,
        [lobo](int e) { return prepararEtapaLobo(lobo, e); },
        [&j, lobo](int e) { return dadosProceduraisLobo(lobo, e, j.semente); },
    };
    if (const auto saida = percorrerEncontro(p, caca)) {
        return *saida;
    }
    p.salvar();
    desmascarado(p, lobo);
    if (j.loboSolto()) {
        anunciarLobo(p);
    }
    return Cena::mapa;
}
