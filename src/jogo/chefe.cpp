#include "jogo/sala_console.hpp"
#include "campanha/arte.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
Abrigo lerAbrigo(Laboratorio& lab) {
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

std::string_view retrato(int indice) {
    return semMargens(arteDoChefe(indice));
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
    if (abriuFinal) {
        std::cout << '\n';
        p.terminal.animar(varreduraDoFarol(), 160, "93");
        epilogo(p);
        p.terminal.pulso(texto("Ovelhas Elétricas QUERIES liberado", "Electric Sheep QUERIES unlocked"));
        p.terminal.paragrafo(texto("Cobre encontra uma segunda fita do Farol. Digite queries no mapa para abrir o Arquivo de Ecos.",
                                  "Cobre finds a second Lighthouse tape. Type queries on the map to open the Echo Archive."));
    } else if (indice < totalDistritos - 1) {
        p.terminal.titulo(texto("Entre distritos", "Between districts"));
        p.terminal.paragrafo(distrito(indice).interludio);
    }
}

FluxoSala jogarEtapa(Partida& p, int indice, int etapa, const Missao& missao, BancadaSql& b) {
    const auto titulo = mensagem("Objetivo ", "Objective ") + std::to_string(etapa + 1) + '/'
        + std::to_string(etapasPorChefe[indice]) + " · " + std::string(missao.titulo);
    apresentarSala(p, b, titulo);
    while (const auto entrada = lerInstrucaoSql(p.terminal, EnvioSql::automatico, !p.jornada.dificil(),
                                                b.laboratorio().statusTransacao())) {
        try {
            const auto fluxo = acaoSala(p, b, aparar(*entrada), titulo);
            if (fluxo == FluxoSala::venceu && indice == totalDistritos - 1 && etapa == 0) {
                p.jornada.abrigoDoFarol = lerAbrigo(b.laboratorio());
            }
            if (fluxo != FluxoSala::seguir) {
                return fluxo;
            }
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
        }
    }
    return FluxoSala::sair;
}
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
    j.dentroDeSala = false;
    j.dentroDeChefe = indice;
    j.selecao = {(indice + 1) * salasPorDistrito - 1, Grau::vigilia};
    p.salvar();
    return true;
}

Cena confronto(Partida& p) {
    auto& j = p.jornada;
    const int indice = j.dentroDeChefe;
    auto& etapa = j.etapasVencidas.at(indice);
    const auto& chefe = chefeDoDistrito(indice);
    const bool jaTinhaFinal = j.concluiuVigilia();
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

    try {
        while (!j.venceuChefe(indice)) {
            const auto missao = prepararEtapaChefe(indice, etapa, j.abrigoDoFarol);
            Rascunho rascunho;
            Estatistica stats;
            const auto dadosProcedurais = missao.consulta && j.dificuldade == Dificuldade::pesadelo
                ? dadosProceduraisChefe(indice, etapa, j.abrigoDoFarol, j.semente) : std::string{};
            BancadaSql bancada(p.conexao, missao, rascunho, stats, !j.dificil(), dadosProcedurais);
            switch (jogarEtapa(p, indice, etapa, missao, bancada)) {
                case FluxoSala::venceu:
                    ++etapa;
                    if (j.venceuChefe(indice)) {
                        j.dentroDeChefe = -1;
                        j.irParaProxima();
                    }
                    p.salvar();
                    p.terminal.pulso(texto("Objetivo validado", "Objective cleared"));
                    p.terminal.paragrafo(missao.recompensa);
                    break;
                case FluxoSala::mapa:
                    j.dentroDeChefe = -1;
                    p.salvar();
                    return Cena::mapa;
                case FluxoSala::menu: p.salvar(); return Cena::menu;
                case FluxoSala::sair: p.salvar(); return Cena::sair;
                case FluxoSala::seguir: break;
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  O laboratório perdeu o sinal. ", "  The lab lost its signal. ") << limpo(erro.what()) << '\n';
        j.dentroDeChefe = -1;
        p.salvar();
        return Cena::mapa;
    }
    encerrarConfronto(p, indice, !jaTinhaFinal && j.concluiuVigilia());
    return Cena::mapa;
}
