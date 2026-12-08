#include "jogo/partida.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <vector>

// Atalhos de teste do Pastor. Eles não aparecem na ajuda, no autocompletar nem no README:
// o guia fica em docs/.segredos-do-pastor.md. Cada atalho só prepara um save coerente com
// as regras de sempre (chefes vencidos, lobos já soltos), então o jogo continua válido.
namespace {
void resolverSalas(Jornada& j, int ate) {
    for (int sala = 0; sala < std::min(ate, totalSalas); ++sala) {
        if (!j.resolveu({sala, Grau::vigilia})) {
            j.stats({sala, Grau::vigilia}).conferir(true);
        }
    }
}

void vencerChefes(Jornada& j, int ate) {
    for (int d = 0; d < std::min(ate, totalDistritos); ++d) {
        j.etapasVencidas[static_cast<std::size_t>(d)] = etapasPorChefe[static_cast<std::size_t>(d)];
    }
    if (ate >= totalDistritos && j.abrigoDoFarol == Abrigo::nenhum) {
        j.abrigoDoFarol = Abrigo::crista;
    }
}

void dispensarLobosAte(Jornada& j, int salasConcluidas) {
    for (int lobo = j.lobosLegados; lobo < totalLobos && salasParaLobo(lobo) <= salasConcluidas; ++lobo) {
        auto& etapas = j.etapasDosLobos.at(lobo);
        // Só uma sequência inicial sem progresso pode ser dispensada como legado.
        if (lobo == j.lobosLegados && etapas == 0) {
            ++j.lobosLegados;
        } else {
            etapas = etapasPorLobo.at(lobo);
        }
    }
}

void limparEncontros(Jornada& j) {
    j.dentroDeSala = false;
    j.dentroDeChefe = -1;
    j.dentroDeLobo = -1;
}

void concluirVigilia(Jornada& j) {
    resolverSalas(j, totalSalas);
    vencerChefes(j, totalDistritos);
    dispensarLobosAte(j, totalSalas);
    limparEncontros(j);
}

void resolverGraus(Jornada& j, bool ecos, bool auroras) {
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (const auto grau : {Grau::eco, Grau::aurora}) {
            if ((grau == Grau::eco ? ecos : auroras) && !j.resolveu({sala, grau})) {
                j.stats({sala, grau}).conferir(true);
            }
        }
    }
}

void resolverExpansao(Jornada& j, int inicio, int total, int ate) {
    for (int i = 0; i < std::min(total, ate); ++i) {
        if (!j.resolveu({inicio + i, Grau::vigilia})) {
            j.stats({inicio + i, Grau::vigilia}).conferir(true);
        }
    }
}

std::optional<int> numero(std::string_view texto, int minimo, int maximo) {
    int n = 0;
    const auto fim = texto.data() + texto.size();
    const auto leitura = std::from_chars(texto.data(), fim, n);
    if (texto.empty() || leitura.ec != std::errc{} || leitura.ptr != fim || n < minimo || n > maximo) {
        return std::nullopt;
    }
    return n;
}

void capitulos(Jornada& j, int ate) {
    concluirVigilia(j);
    j.etapasDeGenesisVencidas = ate > 0 ? etapasDeGenesis : j.etapasDeGenesisVencidas;
    j.etapasDeCronosVencidas = ate > 1 ? etapasDeCronos : j.etapasDeCronosVencidas;
    j.etapasDeLeviataVencidas = ate > 2 ? etapasDeLeviata : j.etapasDeLeviataVencidas;
    j.etapasDeHorizonteVencidas = ate > 3 ? etapasDeHorizonte : j.etapasDeHorizonteVencidas;
    j.etapasDaApoteoseVencidas = ate > 4 ? etapasDaApoteose : j.etapasDaApoteoseVencidas;
}
}

bool atalhosDeTesteAtivos() {
    const auto* modo = std::getenv("OVE_QA");
    const auto* save = std::getenv("OVE_SAVE");
    return modo && std::string_view(modo) == "1" && save && *save;
}

bool aplicarSegredo(Partida& p, std::string_view argumento) {
    std::istringstream partes{minusculas(aparar(argumento))};
    std::string acao, a, b;
    partes >> acao >> a >> b;
    auto& j = p.jornada;
    bool ok = true;
    if (acao == "vigilia" || acao == "vigília" || acao == "vigil") {
        concluirVigilia(j);
    } else if (acao == "queries" || acao == "consultas") {
        const auto n = a.empty() ? std::optional{1} : numero(a, 1, totalQueries);
        ok = n.has_value();
        if (ok) {
            concluirVigilia(j);
            const int inicio = *n > totalQueriesOriginais ? totalQueriesOriginais : 0;
            resolverExpansao(j, totalSalas + inicio, totalQueries - inicio, *n - 1 - inicio);
            j.selecao = {totalSalas + *n - 1, Grau::vigilia};
        }
    } else if (acao == "ctf") {
        const auto n = a.empty() ? std::optional{1} : numero(a, 1, totalCtf);
        ok = n.has_value();
        if (ok) {
            concluirVigilia(j);
            j.selecao = {inicioCtf + *n - 1, Grau::vigilia};
        }
    } else if (acao == "sala" || acao == "room") {
        const bool letra = a.size() == 1 && a[0] >= 'a' && a[0] < 'a' + totalSalas;
        ok = letra && (b.empty() || numero(b, 1, 3));
        if (ok) {
            const int sala = a[0] - 'a';
            const int grau = b.empty() ? 0 : *numero(b, 1, 3) - 1;
            resolverSalas(j, sala);
            vencerChefes(j, sala / salasPorDistrito);
            dispensarLobosAte(j, sala);
            for (int g = 0; g < grau; ++g) {
                if (!j.resolveu({sala, static_cast<Grau>(g)})) {
                    j.stats({sala, static_cast<Grau>(g)}).conferir(true);
                }
            }
            limparEncontros(j);
            j.selecao = {sala, static_cast<Grau>(grau)};
        }
    } else if (acao == "chefe" || acao == "boss") {
        const auto n = numero(a, 1, totalDistritos);
        ok = n.has_value();
        if (ok) {
            resolverSalas(j, *n * salasPorDistrito);
            vencerChefes(j, *n - 1);
            dispensarLobosAte(j, *n * salasPorDistrito);
            j.etapasVencidas[static_cast<std::size_t>(*n - 1)] = 0;
            limparEncontros(j);
            j.selecao = {*n * salasPorDistrito - 1, Grau::vigilia};
        }
    } else if (acao == "lobo" || acao == "wolf") {
        const auto n = numero(a, 1, totalLobos);
        ok = n.has_value();
        if (ok) {
            const int salas = salasParaLobo(*n - 1);
            resolverSalas(j, salas);
            vencerChefes(j, salas / salasPorDistrito - (salas % salasPorDistrito == 0 ? 1 : 0));
            j.lobosLegados = std::min(j.lobosLegados, *n - 1);
            dispensarLobosAte(j, salas - 1);
            j.etapasDosLobos[static_cast<std::size_t>(*n - 1)] = 0;
            limparEncontros(j);
            j.selecao = {salas - 1, Grau::vigilia};
        }
    } else if (acao == "lobos" || acao == "wolves") {
        concluirVigilia(j);
        j.lobosLegados = 0;
        j.etapasDosLobos = etapasPorLobo;
    } else if (acao == "pontes" || acao == "bridges") {
        resolverSalas(j, 2 * salasPorDistrito);
        vencerChefes(j, 2);
        dispensarLobosAte(j, 2 * salasPorDistrito);
        limparEncontros(j);
    } else if (acao == "ecos" || acao == "echoes") {
        concluirVigilia(j);
        resolverGraus(j, true, false);
    } else if (acao == "auroras" || acao == "dawns") {
        concluirVigilia(j);
        resolverGraus(j, true, true);
    } else if (acao == "coliseu" || acao == "colosseum") {
        concluirVigilia(j);
        resolverGraus(j, true, true);
    } else if (acao == "genesis" || acao == "gênesis") {
        capitulos(j, 0);
    } else if (acao == "cronos") {
        capitulos(j, 1);
    } else if (acao == "leviata" || acao == "leviatã" || acao == "leviathan") {
        capitulos(j, 2);
    } else if (acao == "horizonte" || acao == "horizon") {
        capitulos(j, 3);
    } else if (acao == "apoteose" || acao == "apotheosis") {
        capitulos(j, 4);
    } else if (acao == "memorias" || acao == "memórias" || acao == "memories") {
        for (int d = 0; d < totalDistritos; ++d) {
            cenaDoDistrito(p, d);
        }
        return true;
    } else if (acao == "modo" || acao == "mode") {
        if (a == "normal") {
            j.dificuldade = Dificuldade::normal;
        } else if (a == "dificil" || a == "difícil" || a == "hard") {
            j.dificuldade = Dificuldade::dificil;
        } else if (a == "pesadelo" || a == "nightmare") {
            j.dificuldade = Dificuldade::pesadelo;
            if (j.semente == 0) {
                j.semente = 314159;
            }
        } else {
            ok = false;
        }
    } else if (acao == "tudo" || acao == "all") {
        capitulos(j, 5);
        resolverGraus(j, true, true);
        resolverExpansao(j, totalSalas, totalQueries, totalQueries);
        resolverExpansao(j, inicioCtf, totalCtf, totalCtf);
        j.lobosLegados = 0;
        j.etapasDosLobos = etapasPorLobo;
        j.coliseu.fill(grausDoColiseu);
        if (j.final == Final::nenhum) {
            j.final = Final::acordar;
        }
        j.selecao = {0, Grau::vigilia};
    } else {
        ok = false;
    }
    if (!ok) {
        std::cout << texto("  Código do Pastor não reconhecido.\n", "  Shepherd code not recognized.\n");
        return false;
    }
    p.salvar();
    p.terminal.pulso(texto("O Pastor ajusta o rebanho.", "The Shepherd adjusts the flock."));
    return true;
}
