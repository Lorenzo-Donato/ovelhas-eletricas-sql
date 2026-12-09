#include "jogo/encontro.hpp"
#include "campanha/arte.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
std::string_view retrato(int indice) {
    return semMargens(arteDoChefe(indice));
}

bool avisarLoboAntesDoChefe(const Partida& p, int indice) {
    if (!p.jornada.loboBloqueiaChefe(indice)) {
        return false;
    }
    p.terminal.paragrafo(texto("Oito fecha a passagem. «Não vamos deixar o rebanho sozinho com um lobo.» Digite lobo no mapa antes de enfrentar o chefe.",
                              "Oito closes the gate. “We can't leave the flock alone with a wolf.” Type wolf on the map before facing the boss."));
    return true;
}

void encerrarConfronto(Partida& p, int indice, bool abriuFinal) {
    if (p.terminal.animado() && p.terminal.colunas() >= 45) {
        std::cout << '\n';
        const auto arte = retrato(indice);
        p.terminal.animar(dissolver(arte), 80, "35");
        // O último quadro do dissolver é vazio: volta o cursor para não deixar um buraco na tela.
        std::cout << "\033[" << std::ranges::count(arte, '\n') + 1 << "A\r\033[J" << std::flush;
    }
    p.terminal.pulso(texto("Chefe vencido", "Boss defeated"));
    p.terminal.paragrafo(chefeDoDistrito(indice).vitoria);
    // A memória do distrito acontece depois da luta: o chefe sai do visor.
    p.terminal.evento("retrato");
    cenaDoDistrito(p, indice);
    if (abriuFinal) {
        std::cout << '\n';
        p.terminal.animar(varreduraDoFarol(), 160, "93");
        epilogo(p);
        p.terminal.pulso(texto("Ovelhas Elétricas QUERIES liberado", "Electric Sheep QUERIES unlocked"));
        p.terminal.paragrafo(texto("Cobre encontra uma segunda fita do Farol. Digite queries no mapa para abrir o Arquivo de Ecos.",
                                  "Cobre finds a second Lighthouse tape. Type queries on the map to open the Echo Archive."));
        p.terminal.pulso(texto("Coliseu dos sonhos liberado", "Dream colosseum unlocked"));
        p.terminal.paragrafo(texto("Os chefes querem revanche. Digite coliseu no mapa. Os Ecos e as Auroras de cada distrito liberam os graus II e III.",
                                  "The bosses want a rematch. Type colosseum on the map. Each district's Echoes and Dawns unlock grades II and III."));
    } else if (indice < totalDistritos - 1) {
        p.terminal.titulo(texto("Entre distritos", "Between districts"));
        p.terminal.paragrafo(distrito(indice).interludio);
    }
}

}

Abrigo abrigoEscolhido(Laboratorio& lab) {
    const auto r = lab.amostra(std::string(nomeSqlChefe("shelter_control")));
    if (r.linhas.size() == 1 && r.linhas.front().size() == 2) {
        const auto& plano = r.linhas.front()[1];
        if (plano == Celula{nomeSqlChefe("ridge")}) {
            return Abrigo::crista;
        }
        if (plano == Celula{nomeSqlChefe("tunnel")}) {
            return Abrigo::tunel;
        }
    }
    throw std::runtime_error(mensagem("Não foi possível registrar o abrigo. Confira controle_abrigo e use /checar.",
                                       "Could not record the shelter. Check shelter_control and use /check."));
}

bool abrirChefe(Partida& p, int indice) {
    auto& j = p.jornada;
    if (!j.chefeLiberado(indice)) {
        p.terminal.paragrafo(texto("Conclua as três salas da Vigília deste distrito para encontrar o chefe.",
                                  "Clear this district's three Vigil rooms to reach its boss."));
        return false;
    }
    if (j.venceuChefe(indice)) {
        p.terminal.paragrafo(texto("Você já venceu o chefe deste distrito.", "You have already defeated this district's boss."));
        return false;
    }
    if (avisarLoboAntesDoChefe(p, indice)) {
        return false;
    }
    j.dentroDeSala = false;
    j.dentroDeChefe = indice;
    j.selecao = {(indice + 1) * salasPorDistrito - 1, Grau::vigilia};
    p.salvar();
    return true;
}

Cena confronto(Partida& p) {
    auto& j = p.jornada;
    const int indice = j.dentroDeChefe;
    if (avisarLoboAntesDoChefe(p, indice)) {
        j.dentroDeChefe = -1;
        p.salvar();
        return Cena::mapa;
    }
    auto& etapa = j.etapasVencidas.at(indice);
    const auto& chefe = chefeDoDistrito(indice);
    const bool jaTinhaFinal = j.concluiuVigilia();
    p.terminal.evento("retrato", spriteDoChefe(indice));
    if (p.terminal.colunas() >= 45) {
        std::cout << '\n';
        p.terminal.animar(revelar(retrato(indice)), 45, "1;35");
    }
    p.terminal.titulo(chefe.nome);
    std::cout << "  " << p.terminal.cor(mensagem("Chefe do distrito · ", "District boss · ") + std::string(distrito(indice).nome), "1;95")
              << '\n';
    p.terminal.paragrafo(chefe.entrada);
    p.terminal.paragrafo(texto("Cada objetivo concluído vira um checkpoint. Ao sair ou usar /reiniciar, você volta ao início do objetivo atual.",
                              "Each cleared objective is a checkpoint. Leaving or using /reset restarts the current objective."));

    const Encontro encontro{
        etapa, etapasPorChefe.at(indice), j.dentroDeChefe,
        [&](int e) { return prepararEtapaChefe(indice, e, j.abrigoDoFarol); },
        [&](int e) { return dadosProceduraisChefe(indice, e, j.abrigoDoFarol, j.semente); },
        [&](int e, BancadaSql& b) {
            // O primeiro objetivo do Farol escolhe o abrigo, que muda os objetivos seguintes.
            if (indice == totalDistritos - 1 && e == 0) {
                j.abrigoDoFarol = abrigoEscolhido(b.laboratorio());
            }
        },
    };
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    j.irParaProxima();
    p.salvar();
    encerrarConfronto(p, indice, !jaTinhaFinal && j.concluiuVigilia());
    return Cena::mapa;
}
