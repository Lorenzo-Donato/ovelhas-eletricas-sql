#include "campanha/arte.hpp"
#include "i18n/idioma.hpp"
#include "jogo/partida.hpp"
#include "sql/desempenho.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
std::string formatarMs(double ms) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(ms < 10.0 ? 2 : 1) << ms << " ms";
    return out.str();
}

std::string formatarBytes(std::int64_t bytes) {
    std::ostringstream out;
    if (bytes >= 1024 * 1024) {
        out << std::fixed << std::setprecision(2) << (static_cast<double>(bytes) / (1024.0 * 1024.0)) << " MiB";
    } else if (bytes >= 1024) {
        out << std::fixed << std::setprecision(1) << (static_cast<double>(bytes) / 1024.0) << " KiB";
    } else {
        out << bytes << " B";
    }
    return out.str();
}

std::string barraHp(int pctRestante) {
    const int cheios = std::clamp((pctRestante + 4) / 5, 0, 20);
    std::string barra = "[";
    for (int i = 0; i < 20; ++i) {
        barra += (i < cheios ? "#" : ".");
    }
    barra += "] " + std::to_string(std::clamp(pctRestante, 0, 100)) + "%";
    return barra;
}

void desenharHudInicial(Terminal& terminal, const BatalhaDevorador& batalha) {
    const auto& info = batalha.info();
    const auto& base = batalha.base();
    terminal.titulo(mensagem("O DEVORADOR DE MILISSEGUNDOS · Fase ", "THE MILLISECOND DEVOURER · Phase ")
                    + std::to_string(batalha.fase() + 1) + "/" + std::to_string(etapasDoDevorador)
                    + " · " + std::string(info.titulo));
    std::cout << "  " << terminal.cor(info.subtitulo, "1;95") << '\n';
    terminal.paragrafo(info.fala, 2);
    std::cout << '\n';
    terminal.paragrafo(info.contexto, 2);
    std::cout << '\n' << "  " << terminal.cor(texto("Consulta sob ataque:", "Query under attack:"), "1;96") << '\n'
              << "    " << info.consultaAlvo << "\n\n";
    terminal.paragrafo(info.objetivo, 2);
    std::cout << "\n  " << terminal.cor(texto("HP do inimigo: ", "Boss HP: "), "1;91") << barraHp(100) << '\n'
              << "  " << texto("Linha de base:  ", "Baseline:       ")
              << formatarMs(base.tempoMs) << " · " << base.blocosLidos
              << texto(" blocos (", " buffers (") << base.blocosCache << texto(" cache / ", " hit / ")
              << base.blocosDisco << texto(" disco)", " disk)");
    if (base.blocosModificados > 0) {
        std::cout << " · " << base.blocosModificados << texto(" mod.", " dirtied");
    }
    if (base.blocosEscritos > 0) {
        std::cout << " · " << base.blocosEscritos << texto(" escr.", " written");
    }
    std::cout << " · " << base.plano;
    if (info.focaEscrita) {
        std::cout << " · " << texto("índices: ", "indexes: ") << formatarBytes(batalha.bytesIndicesBase());
    }
    std::cout << "\n  " << terminal.cor(
        texto("Comandos: /atacar (/checar) · /plano · /indices · /esquema · /dados · /reset · /voltar",
              "Commands: /attack (/check) · /plan · /indexes · /schema · /data · /reset · /back"), "2");
    std::cout << '\n';
}

void desenharHudAvaliacao(Terminal& terminal, const BatalhaDevorador& batalha, const AvaliacaoDevorador& av) {
    const int dano = av.venceu ? 100
        : static_cast<int>(std::clamp(av.reducaoBlocos * 90.0, 0.0, 85.0));
    const int hp = 100 - dano;
    std::cout << '\n'
              << "  " << terminal.cor(av.venceu ? texto("IMPACTO CRITICO!", "CRITICAL HIT!")
                                                : texto("O DEVORADOR CONTRA-ATACA", "THE DEVOURER STRIKES BACK"),
                                      av.venceu ? "1;92" : "1;91") << '\n'
              << "  " << texto("HP do inimigo:     ", "Boss HP:           ") << barraHp(hp) << '\n'
              << "  " << texto("Tempo (mediana):   ", "Time (median):     ")
              << formatarMs(av.base.tempoMs) << " -> " << formatarMs(av.atual.tempoMs)
              << " (" << std::fixed << std::setprecision(1) << av.aceleracao << "x)\n"
              << "  " << texto("Blocos acessados:  ", "Buffers accessed:  ")
              << av.base.blocosLidos << " -> " << av.atual.blocosLidos
              << " (" << std::fixed << std::setprecision(1) << (av.reducaoBlocos * 100.0) << "%)\n"
              << "  " << texto("  Cache / disco:   ", "  Hit / disk read: ")
              << av.base.blocosCache << "/" << av.base.blocosDisco
              << " -> " << av.atual.blocosCache << "/" << av.atual.blocosDisco << '\n';
    if (av.base.blocosModificados > 0 || av.atual.blocosModificados > 0 || av.base.blocosEscritos > 0 || av.atual.blocosEscritos > 0) {
        std::cout << "  " << texto("Blocos mod./escr.: ", "Dirtied/written:   ")
                  << av.base.blocosModificados << "/" << av.base.blocosEscritos
                  << " -> " << av.atual.blocosModificados << "/" << av.atual.blocosEscritos << '\n';
    }
    std::cout << "  " << texto("Plano de execução: ", "Execution plan:    ")
              << av.base.plano << " -> " << av.atual.plano << '\n';
    if (batalha.info().focaEscrita) {
        std::cout << "  " << texto("Leitura crítica:   ", "Critical read:     ")
                  << av.leituraAtual.plano << " (" << av.leituraAtual.blocosLidos
                  << texto(" blocos: ", " buffers: ") << av.leituraAtual.blocosCache
                  << texto(" cache / ", " hit / ") << av.leituraAtual.blocosDisco
                  << texto(" disco)", " disk)") << '\n';
    }
    std::cout << "  " << texto("Integridade dados: ", "Data integrity:    ")
              << (av.integridadeOk && av.equivalenciaOk ? terminal.cor("100%", "1;92") : terminal.cor(texto("VIOLADA", "BROKEN"), "1;91"))
              << " · " << texto("Índices extras: ", "Extra indexes: ") << av.indicesUsuario
              << " (" << formatarBytes(av.bytesIndicesAtual) << ")\n";
    if (!av.venceu) {
        for (const auto& motivo : av.motivos) {
            std::cout << "  " << terminal.cor("• " + motivo, "1;93") << '\n';
        }
        terminal.paragrafo(texto("«Você ainda procura devagar demais, Pastor. O relógio não perdoa.»",
                                 "\"Still too slow, Shepherd. The clock shows no mercy.\""), 2);
    }
}
}

std::optional<Cena> abrirDevorador(Partida& p) {
    if (!p.jornada.devoradorLiberado()) {
        const int v = p.jornada.resolvidosNoDistrito(totalDistritos - 1, Grau::vigilia);
        const int e = p.jornada.resolvidosNoDistrito(totalDistritos - 1, Grau::eco);
        const int a = p.jornada.resolvidosNoDistrito(totalDistritos - 1, Grau::aurora);
        p.terminal.paragrafo(
            mensagem("O Devorador de Milissegundos é um chefe secreto do Farol. "
                     "Vença O Deus Astronauta e conclua os 3 graus (Vigília, Eco e Aurora) das salas P, Q e R para acordá-lo. "
                     "Progresso atual no Farol: ",
                     "The Millisecond Devourer is a secret Lighthouse boss. "
                     "Defeat The Astronaut God and clear all 3 tiers (Vigil, Echo, Dawn) of rooms P, Q, and R to wake it. "
                     "Current Lighthouse progress: ")
            + std::to_string(v + e + a) + "/9.");
        return std::nullopt;
    }

    p.terminal.titulo(texto("CHEFE SECRETO · O DEVORADOR DE MILISSEGUNDOS",
                            "SECRET BOSS · THE MILLISECOND DEVOURER"));
    p.terminal.animar(revelar(arteDoDevorador()), 45, "1;95");
    p.terminal.paragrafo(texto(
        "Os nove sinais do Farol acenderam juntos. Entre um pulso e outro do transmissor, "
        "uma entidade tecida de varreduras sequenciais abre a boca de engrenagens:\n"
        "«Enquanto você procura uma única ovelha, eu devoro milhares.»",
        "All nine Lighthouse signals lit at once. Between ticks of the transmitter, "
        "an entity woven from full table scans opens its clockwork jaws:\n"
        "\"While you look for a single sheep, I devour thousands.\""));

    const bool revanche = p.jornada.etapasDoDevoradorVencidas >= etapasDoDevorador;
    int faseAtual = revanche ? 0 : p.jornada.etapasDoDevoradorVencidas;
    bool corridaLimpa = (faseAtual == 0);

    if (revanche) {
        p.terminal.paragrafo(texto(
            "Você já derrotou O Devorador de Milissegundos antes. Esta revanche começa da Fase 1/4 — ótima chance para conquistar Otimização sem força bruta.",
            "You already defeated The Millisecond Devourer. This rematch starts from Phase 1/4 — a clean chance to earn Optimization without brute force."));
    }

    while (faseAtual < etapasDoDevorador) {
        std::unique_ptr<BatalhaDevorador> batalha;
        try {
            p.terminal.pulso(mensagem("Preparando tabela e medindo linha de base real (Fase ",
                                      "Seeding table and measuring live baseline (Phase ")
                             + std::to_string(faseAtual + 1) + "/" + std::to_string(etapasDoDevorador) + ")");
            batalha = std::make_unique<BatalhaDevorador>(p.conexao, faseAtual);
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
            return Cena::mapa;
        }

        desenharHudInicial(p.terminal, *batalha);
        if (!p.semAjudas()) {
            std::cout << "  " << p.terminal.cor(texto("Use /dica se quiser orientação nesta fase.",
                                                      "Use /hint if you want guidance for this phase."), "2") << '\n';
        }

        bool venceuFase = false;
        while (!venceuFase) {
            const auto entrada = p.terminal.ler(
                texto("devorador> ", "devourer> "), Canal::sql);
            if (!entrada) {
                return Cena::sair;
            }
            const auto linha = aparar(*entrada);
            if (linha.empty()) {
                continue;
            }
            const auto baixa = minusculas(linha);
            if (baixa == "/voltar" || baixa == "/back" || baixa == "/sair" || baixa == "/quit") {
                return Cena::mapa;
            }
            if (baixa == "/limpar" || baixa == "/clear") {
                p.terminal.limpar();
                desenharHudInicial(p.terminal, *batalha);
                continue;
            }
            if (baixa == "/reset") {
                break;
            }
            if (baixa == "/dica" || baixa == "/hint") {
                if (p.semAjudas()) {
                    avisarSemAjuda(p);
                } else {
                    p.terminal.paragrafo(batalha->info().dica, 2);
                }
                continue;
            }
            if (baixa == "/indices" || baixa == "/indexes") {
                try {
                    tabela(p.terminal, batalha->listarIndices());
                } catch (const std::exception& erro) {
                    std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
                }
                continue;
            }
            if (baixa == "/esquema" || baixa == "/schema") {
                try {
                    tabela(p.terminal, batalha->esquemaTabela());
                } catch (const std::exception& erro) {
                    std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
                }
                continue;
            }
            if (baixa == "/dados" || baixa == "/data") {
                try {
                    tabela(p.terminal, batalha->amostraTabela());
                } catch (const std::exception& erro) {
                    std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
                }
                continue;
            }
            if (baixa == "/plano" || baixa == "/plan") {
                try {
                    const auto plano = batalha->explicarAlvo();
                    if (!plano.erro.empty()) {
                        std::cout << "  " << p.terminal.cor(limpo(plano.erro), "1;91") << '\n';
                    } else {
                        tabela(p.terminal, plano);
                    }
                } catch (const std::exception& erro) {
                    std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
                }
                continue;
            }
            if (baixa == "/atacar" || baixa == "/attack" || baixa == "/checar" || baixa == "/check") {
                try {
                    p.terminal.pulso(batalha->info().focaEscrita
                        ? texto("Executando benchmark real de escrita (aquecimento + 3 rodadas em ROLLBACK + leitura crítica)",
                                "Running live write benchmark (warmup + 3 rolled-back runs + critical read)")
                        : texto("Executando benchmark real (aquecimento + 5 rodadas)",
                                "Running live benchmark (warmup + 5 runs)"));
                    const auto av = batalha->avaliar();
                    desenharHudAvaliacao(p.terminal, *batalha, av);
                    if (av.venceu) {
                        if (!av.semForcaBruta) {
                            corridaLimpa = false;
                        }
                        venceuFase = true;
                        ++faseAtual;
                        if (faseAtual > p.jornada.etapasDoDevoradorVencidas) {
                            p.jornada.etapasDoDevoradorVencidas = faseAtual;
                        }
                        if (faseAtual == etapasDoDevorador && corridaLimpa) {
                            p.jornada.devoradorSemForcaBruta = true;
                        }
                        p.salvar();
                        p.terminal.pulso(mensagem("Fase superada (", "Phase cleared (")
                                         + std::to_string(faseAtual) + "/" + std::to_string(etapasDoDevorador) + ")");
                    }
                } catch (const std::exception& erro) {
                    std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
                }
                continue;
            }

            try {
                const auto res = batalha->executarSql(linha);
                if (!res.erro.empty()) {
                    std::cout << "  " << p.terminal.cor(limpo(res.erro), "1;91") << '\n';
                } else if (!res.colunas.empty()) {
                    tabela(p.terminal, res);
                } else if (!res.comando.empty()) {
                    std::cout << "  " << p.terminal.cor(res.comando, "1;92") << '\n';
                }
            } catch (const std::exception& erro) {
                std::cout << "  " << p.terminal.cor(limpo(erro.what()), "1;91") << '\n';
            }
        }
    }

    p.terminal.animar(dissolver(arteDoDevorador()), 55, "1;92");
    p.terminal.pulso(texto("O Devorador de Milissegundos foi silenciado!", "The Millisecond Devourer has been silenced!"));
    p.terminal.paragrafo(texto(
        "As engrenagens param num último estalo preciso. O rebanho inteiro responde em frações de milissegundo — "
        "sem varreduras cegas, sem índices parasitas.",
        "The clockwork jaws halt with a crisp click. The entire flock answers in fractions of a millisecond — "
        "no blind scans, no parasitic indexes."));
    return Cena::mapa;
}
