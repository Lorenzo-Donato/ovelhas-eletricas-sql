#include "jogo/partida.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <array>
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

enum class Efeito { invalido, aplicado, semSalvar };

struct Argumentos {
    Partida& p;
    Jornada& j;
    std::string a;
    std::string b;
};

Efeito segredoVigilia(Argumentos& x) {
    concluirVigilia(x.j);
    return Efeito::aplicado;
}

Efeito segredoQueries(Argumentos& x) {
    const auto n = x.a.empty() ? std::optional{1} : numero(x.a, 1, totalQueries);
    if (!n) {
        return Efeito::invalido;
    }
    concluirVigilia(x.j);
    const int inicio = *n > totalQueriesOriginais ? totalQueriesOriginais : 0;
    resolverExpansao(x.j, totalSalas + inicio, totalQueries - inicio, *n - 1 - inicio);
    x.j.selecao = {totalSalas + *n - 1, Grau::vigilia};
    return Efeito::aplicado;
}

Efeito segredoCtf(Argumentos& x) {
    const auto n = x.a.empty() ? std::optional{1} : numero(x.a, 1, totalCtf);
    if (!n) {
        return Efeito::invalido;
    }
    concluirVigilia(x.j);
    x.j.selecao = {inicioCtf + *n - 1, Grau::vigilia};
    return Efeito::aplicado;
}

Efeito segredoSala(Argumentos& x) {
    const bool letra = x.a.size() == 1 && x.a[0] >= 'a' && x.a[0] < 'a' + totalSalas;
    const auto nivel = x.b.empty() ? std::optional{numeroDoGrau(Grau::vigilia)} : numero(x.b, 1, totalGraus);
    if (!letra || !nivel) {
        return Efeito::invalido;
    }
    auto& j = x.j;
    const int sala = x.a[0] - 'a';
    const int grau = *nivel - 1;
    resolverSalas(j, sala);
    vencerChefes(j, sala / salasPorDistrito);
    dispensarLobosAte(j, sala);
    for (int g = 0; g < grau; ++g) {
        if (!j.resolveu({sala, ordemDosGraus[g]})) {
            j.stats({sala, ordemDosGraus[g]}).conferir(true);
        }
    }
    limparEncontros(j);
    j.selecao = {sala, ordemDosGraus[grau]};
    return Efeito::aplicado;
}

Efeito segredoChefe(Argumentos& x) {
    const auto n = numero(x.a, 1, totalDistritos);
    if (!n) {
        return Efeito::invalido;
    }
    auto& j = x.j;
    resolverSalas(j, *n * salasPorDistrito);
    vencerChefes(j, *n - 1);
    dispensarLobosAte(j, *n * salasPorDistrito);
    j.etapasVencidas[static_cast<std::size_t>(*n - 1)] = 0;
    limparEncontros(j);
    j.selecao = {*n * salasPorDistrito - 1, Grau::vigilia};
    return Efeito::aplicado;
}

Efeito segredoLobo(Argumentos& x) {
    const auto n = numero(x.a, 1, totalLobos);
    if (!n) {
        return Efeito::invalido;
    }
    auto& j = x.j;
    const int salas = salasParaLobo(*n - 1);
    resolverSalas(j, salas);
    vencerChefes(j, salas / salasPorDistrito - (salas % salasPorDistrito == 0 ? 1 : 0));
    j.lobosLegados = std::min(j.lobosLegados, *n - 1);
    dispensarLobosAte(j, salas - 1);
    j.etapasDosLobos[static_cast<std::size_t>(*n - 1)] = 0;
    limparEncontros(j);
    j.selecao = {salas - 1, Grau::vigilia};
    return Efeito::aplicado;
}

Efeito segredoLobos(Argumentos& x) {
    concluirVigilia(x.j);
    x.j.lobosLegados = 0;
    x.j.etapasDosLobos = etapasPorLobo;
    return Efeito::aplicado;
}

Efeito segredoPontes(Argumentos& x) {
    resolverSalas(x.j, 2 * salasPorDistrito);
    vencerChefes(x.j, 2);
    dispensarLobosAte(x.j, 2 * salasPorDistrito);
    limparEncontros(x.j);
    return Efeito::aplicado;
}

Efeito segredoEcos(Argumentos& x) {
    concluirVigilia(x.j);
    resolverGraus(x.j, true, false);
    return Efeito::aplicado;
}

// Auroras e coliseu preparam o mesmo save: o coliseu abre com a Vigília e cobra os graus.
Efeito segredoAuroras(Argumentos& x) {
    concluirVigilia(x.j);
    resolverGraus(x.j, true, true);
    return Efeito::aplicado;
}

template <int ate>
Efeito segredoCapitulo(Argumentos& x) {
    capitulos(x.j, ate);
    return Efeito::aplicado;
}

Efeito segredoMemorias(Argumentos& x) {
    for (int d = 0; d < totalDistritos; ++d) {
        cenaDoDistrito(x.p, d);
    }
    return Efeito::semSalvar;
}

Efeito segredoModo(Argumentos& x) {
    auto& j = x.j;
    if (x.a == "normal") {
        j.dificuldade = Dificuldade::normal;
    } else if (x.a == "dificil" || x.a == "difícil" || x.a == "hard") {
        j.dificuldade = Dificuldade::dificil;
    } else if (x.a == "pesadelo" || x.a == "nightmare") {
        j.dificuldade = Dificuldade::pesadelo;
        j.semente = j.semente == 0 ? 314159 : j.semente;
    } else {
        return Efeito::invalido;
    }
    return Efeito::aplicado;
}

Efeito segredoTudo(Argumentos& x) {
    auto& j = x.j;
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
    return Efeito::aplicado;
}

struct Segredo {
    std::string_view nomes;  // sinônimos separados por |
    Efeito (*aplicar)(Argumentos&);
};

constexpr std::array segredos{
    Segredo{"vigilia|vigília|vigil", segredoVigilia},
    Segredo{"queries|consultas", segredoQueries},
    Segredo{"ctf", segredoCtf},
    Segredo{"sala|room", segredoSala},
    Segredo{"chefe|boss", segredoChefe},
    Segredo{"lobo|wolf", segredoLobo},
    Segredo{"lobos|wolves", segredoLobos},
    Segredo{"pontes|bridges", segredoPontes},
    Segredo{"ecos|echoes", segredoEcos},
    Segredo{"auroras|dawns|coliseu|colosseum", segredoAuroras},
    Segredo{"genesis|gênesis", segredoCapitulo<0>},
    Segredo{"cronos", segredoCapitulo<1>},
    Segredo{"leviata|leviatã|leviathan", segredoCapitulo<2>},
    Segredo{"horizonte|horizon", segredoCapitulo<3>},
    Segredo{"apoteose|apotheosis", segredoCapitulo<4>},
    Segredo{"memorias|memórias|memories", segredoMemorias},
    Segredo{"modo|mode", segredoModo},
    Segredo{"tudo|all", segredoTudo},
};

const Segredo* procurarSegredo(std::string_view acao) {
    for (const auto& s : segredos) {
        for (std::string_view resto = s.nomes; !resto.empty();) {
            const auto barra = std::min(resto.find('|'), resto.size());
            if (resto.substr(0, barra) == acao) {
                return &s;
            }
            resto.remove_prefix(std::min(barra + 1, resto.size()));
        }
    }
    return nullptr;
}
}

bool atalhosDeTesteAtivos() {
    const auto* modo = std::getenv("OVE_QA");
    const auto* save = std::getenv("OVE_SAVE");
    return modo && std::string_view(modo) == "1" && save && *save;
}

bool aplicarSegredo(Partida& p, std::string_view argumento) {
    std::istringstream partes{minusculas(aparar(argumento))};
    std::string acao;
    Argumentos x{p, p.jornada, {}, {}};
    partes >> acao >> x.a >> x.b;
    const auto* segredo = procurarSegredo(acao);
    const auto efeito = segredo ? segredo->aplicar(x) : Efeito::invalido;
    if (efeito == Efeito::invalido) {
        std::cout << texto("  Código do Pastor não reconhecido.\n", "  Shepherd code not recognized.\n");
        return false;
    }
    if (efeito == Efeito::aplicado) {
        p.salvar();
        p.terminal.pulso(texto("O Pastor ajusta o rebanho.", "The Shepherd adjusts the flock."));
    }
    return true;
}
