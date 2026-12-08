#include "jogo/encontro.hpp"
#include "terminal/completar.hpp"

#include <algorithm>
#include <iostream>

namespace {
// Desconta uma vida por tentativa recusada. Devolve falso quando as vidas acabam.
bool gastarVidas(const Partida& p, const Encontro& e, std::uint32_t recusasAntes, const Estatistica& stats) {
    const auto recusas = stats.tentativas - stats.acertos;
    if (!e.vidas || recusas == recusasAntes) {
        return true;
    }
    *e.vidas = std::max(0, *e.vidas - static_cast<int>(recusas - recusasAntes));
    std::cout << "  " << p.terminal.cor(mensagem("Vidas: ", "Lives: ") + std::to_string(*e.vidas) + '/'
                                         + std::to_string(vidasNoColiseu), "1;91") << '\n';
    return *e.vidas > 0;
}

FluxoSala jogarEtapa(Partida& p, const Encontro& e, const Missao& missao, BancadaSql& b, const Estatistica& stats) {
    EscopoCatalogo escopoCatalogo(
        p.terminal, p.semAjudas() ? ProvedorCatalogo{} : ProvedorCatalogo{[&] { return b.laboratorio().catalogo(); }},
        [&] { return b.laboratorio().stringsConformes(); });
    const auto titulo = mensagem("Objetivo ", "Objective ") + std::to_string(e.etapa + 1) + '/'
        + std::to_string(e.total) + " · " + std::string(missao.titulo);
    apresentarSala(p, b, titulo);
    while (const auto entrada = lerInstrucaoSql(p.terminal, p.envioSql, !p.semAjudas(),
                                                b.laboratorio().statusTransacao(),
                                                b.laboratorio().stringsConformes())) {
        try {
            const auto recusasAntes = stats.tentativas - stats.acertos;
            const auto fluxo = acaoSala(p, b, aparar(*entrada), titulo);
            if (!gastarVidas(p, e, recusasAntes, stats)) {
                p.terminal.paragrafo(texto("A última vida se apaga. O chefe recolhe o tabuleiro e a luta recomeça do zero na próxima tentativa.",
                                          "Your last life goes out. The boss clears the board, and the fight starts over on your next try."));
                return FluxoSala::mapa;
            }
            if (fluxo == FluxoSala::venceu && e.aoValidar) {
                e.aoValidar(e.etapa, b);
            }
            if (fluxo != FluxoSala::seguir) {
                return fluxo;
            }
        } catch (const pg::EnvioInterrompido&) {
            throw;
        } catch (const std::exception& erro) {
            if (!b.laboratorio().conectado()) {
                throw;
            }
            std::cerr << "  " << limpo(erro.what()) << '\n';
        }
    }
    return FluxoSala::sair;
}
}

std::optional<Cena> percorrerEncontro(Partida& p, const Encontro& e) {
    try {
        while (e.etapa < e.total) {
            const auto missao = e.preparar(e.etapa);
            Rascunho rascunho;
            Estatistica stats;
            const auto dadosProcedurais = missao.consulta && (e.sempreProcedural || p.dificuldade() == Dificuldade::pesadelo)
                ? e.procedural(e.etapa) : std::string{};
            BancadaSql bancada(p.conexao, missao, rascunho, stats, !p.semAjudas(), dadosProcedurais);
            switch (jogarEtapa(p, e, missao, bancada, stats)) {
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
        std::cerr << "  " << limpo(erro.what()) << '\n';
        e.dentro = -1;
        p.salvar();
        return Cena::mapa;
    }
    return std::nullopt;
}
