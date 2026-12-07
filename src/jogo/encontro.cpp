#include "jogo/encontro.hpp"

#include <iostream>

namespace {
FluxoSala jogarEtapa(Partida& p, const Encontro& e, const Missao& missao, BancadaSql& b) {
    const auto titulo = mensagem("Objetivo ", "Objective ") + std::to_string(e.etapa + 1) + '/'
        + std::to_string(e.total) + " · " + std::string(missao.titulo);
    apresentarSala(p, b, titulo);
    while (const auto entrada = lerInstrucaoSql(p.terminal, EnvioSql::automatico, !p.jornada.dificil(),
                                                b.laboratorio().statusTransacao())) {
        try {
            const auto fluxo = acaoSala(p, b, aparar(*entrada), titulo);
            if (fluxo == FluxoSala::venceu && e.aoValidar) {
                e.aoValidar(e.etapa, b);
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

std::optional<Cena> percorrerEncontro(Partida& p, const Encontro& e) {
    auto& j = p.jornada;
    try {
        while (e.etapa < e.total) {
            const auto missao = e.preparar(e.etapa);
            Rascunho rascunho;
            Estatistica stats;
            const auto dadosProcedurais = missao.consulta && j.dificuldade == Dificuldade::pesadelo
                ? e.procedural(e.etapa) : std::string{};
            BancadaSql bancada(p.conexao, missao, rascunho, stats, !j.dificil(), dadosProcedurais);
            switch (jogarEtapa(p, e, missao, bancada)) {
                case FluxoSala::venceu:
                    ++e.etapa;
                    if (e.etapa == e.total) {
                        e.dentro = -1;
                    }
                    p.salvar();
                    p.terminal.pulso(texto("Objetivo validado", "Objective cleared"));
                    p.terminal.paragrafo(missao.recompensa);
                    break;
                case FluxoSala::mapa:
                    e.dentro = -1;
                    p.salvar();
                    return Cena::mapa;
                case FluxoSala::menu: p.salvar(); return Cena::menu;
                case FluxoSala::sair: p.salvar(); return Cena::sair;
                case FluxoSala::seguir: break;
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << texto("  O laboratório perdeu o sinal. ", "  The lab lost its signal. ") << limpo(erro.what()) << '\n';
        e.dentro = -1;
        p.salvar();
        return Cena::mapa;
    }
    return std::nullopt;
}
