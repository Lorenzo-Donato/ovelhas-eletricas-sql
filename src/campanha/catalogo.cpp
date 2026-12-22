#include "campanha/conteudo.hpp"
#include "campanha/ctf.hpp"
#include "campanha/ingles/textos.hpp"
#include "campanha/queries/conteudo.hpp"
#include "i18n/idioma.hpp"

#include <utility>

namespace {
using Faixa = std::array<Missao, totalGraus>;
using Campanha = std::array<Faixa, totalSalas>;

void importar(Campanha& catalogo, int distrito, DistritoBase base,
              DistritoExtras (*extras)(const DistritoBase&)) {
    auto desafios = extras(base);
    for (int sala = 0; sala < salasPorDistrito; ++sala) {
        catalogo[distrito * salasPorDistrito + sala] = {
            std::move(base[sala]), std::move(desafios[sala * 2]), std::move(desafios[sala * 2 + 1])
        };
    }
}

void instalarCasosBilingues(Campanha& catalogo, Idioma idioma) {
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (auto grau : {Grau::faisca, Grau::pulso}) {
            catalogo[sala][static_cast<int>(grau)] = praticaDaSala(sala, grau, idioma);
        }
        if (const auto* caso = investigacao(sala, idioma)) {
            catalogo[sala][static_cast<int>(Grau::aurora)] = *caso;
        }
    }
}

Campanha montar() {
    Campanha catalogo{};
    importar(catalogo, 0, pastoBase(), pastoExtras);
    importar(catalogo, 1, estacaoBase(), estacaoExtras);
    importar(catalogo, 2, oficinaBase(), oficinaExtras);
    importar(catalogo, 3, arquivoBase(), arquivoExtras);
    importar(catalogo, 4, subsoloBase(), subsoloExtras);
    importar(catalogo, 5, farolBase(), farolExtras);
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 1; grau < grausOriginais; ++grau) {
            catalogo[sala][grau].recompensa = recompensaPropria({sala, static_cast<Grau>(grau)}, false);
            catalogo[sala][grau].tema = temaProprio({sala, static_cast<Grau>(grau)}, false);
        }
    }
    instalarCasosBilingues(catalogo, Idioma::portugues);
    return catalogo;
}

void adaptar(Missao& base, const Variante& v) {
    base.titulo = v.titulo;
    base.fala = v.fala;
    base.licao = v.licao;
    base.objetivo = v.objetivo;
    base.dica = v.dica;
    base.exemplo = v.exemplo;
    base.exemploDidatico = v.exemploDidatico;
    base.explicacaoDoModelo = v.explicacaoDoModelo;
    base.preencher.reset();
}
}

const Missao& licao(LicaoId id) {
    if (fazParteDoCtf(id.sala)) {
        return missaoCtf(id.sala - inicioCtf);
    }
    if (fazParteDeQueries(id.sala)) {
        static const auto queries = [] {
            auto missoes = missoesQueries();
            for (int i = 0; i < totalQueries; ++i) {
                missoes[i].recompensa = recompensaPropria({totalSalas + i, Grau::vigilia}, false);
            }
            return missoes;
        }();
        if (idiomaAtual() == Idioma::portugues) {
            return queries.at(id.sala - totalSalas);
        }
        static const auto ingles = [] {
            auto catalogo = queries;
            const auto& traducoes = queriesEmIngles();
            for (int i = 0; i < totalQueries; ++i) {
                const auto& trecho = i < totalQueriesOriginais
                    ? traducoes[i] : bolsoEmIngles()[i - totalQueriesOriginais];
                traduzirMissao(catalogo[i], trecho);
                catalogo[i].recompensa = recompensaPropria({totalSalas + i, Grau::vigilia}, true);
            }
            return catalogo;
        }();
        return ingles.at(id.sala - totalSalas);
    }
    static const auto catalogo = montar();
    if (idiomaAtual() == Idioma::portugues) {
        return catalogo.at(id.sala).at(static_cast<int>(id.grau));
    }
    static const auto ingles = [] {
        auto traducao = catalogo;
        static constexpr AliasSql aliasesRebanho[] = {{"o", "sh"}, {"s", "sec"}};
        struct DistritoLocalizado {
            const DistritoIngles& textos;
            std::span<const AliasSql> aliases = {};
        };
        const DistritoLocalizado distritosEn[] = {
            {pastoEmIngles()}, {estacaoEmIngles(), aliasesRebanho}, {oficinaEmIngles()},
            {arquivoEmIngles()}, {subsoloEmIngles(), aliasesRebanho}, {farolEmIngles()}
        };
        for (int i = 0; i < totalSalas; ++i) {
            const auto& distritoEn = distritosEn[i / salasPorDistrito];
            for (int grau = 0; grau < grausOriginais; ++grau) {
                traduzirMissao(traducao[i][grau], distritoEn.textos[(i % salasPorDistrito) * grausOriginais + grau],
                               distritoEn.aliases);
                if (const auto propria = recompensaPropria({i, static_cast<Grau>(grau)}, true); !propria.empty()) {
                    traducao[i][grau].recompensa = propria;
                }
                if (const auto tema = temaProprio({i, static_cast<Grau>(grau)}, true); !tema.empty()) {
                    traducao[i][grau].tema = tema;
                }
            }
        }
        instalarCasosBilingues(traducao, Idioma::ingles);
        return traducao;
    }();
    return ingles.at(id.sala).at(static_cast<int>(id.grau));
}

std::string_view nomeDoGrau(Grau grau) {
    static constexpr std::array nomes{"Vigília", "Eco", "Aurora", "Faísca", "Pulso"};
    static constexpr std::array nomesEn{"Vigil", "Echo", "Dawn", "Spark", "Pulse"};
    return texto(nomes.at(static_cast<int>(grau)), nomesEn.at(static_cast<int>(grau)));
}

std::string_view nomeDaFaixa(LicaoId id) {
    if (fazParteDeQueries(id.sala)) {
        return "QUERIES";
    }
    return fazParteDoCtf(id.sala) ? std::string_view("CTF") : nomeDoGrau(id.grau);
}

Missao consultaExtra(Missao base, const Variante& v, std::vector<std::string_view> termos,
                    bool ordenar) {
    adaptar(base, v);
    base.termos = std::move(termos);
    base.ordemImporta = ordenar;
    return base;
}

Missao estadoExtra(Missao base, const Variante& v, std::string_view verificacao,
                  std::vector<std::string_view> passos, std::vector<std::string_view> termos) {
    adaptar(base, v);
    base.verificacao = verificacao;
    base.passos = std::move(passos);
    base.termos = std::move(termos);
    return base;
}

std::string rotuloDaSala(int sala) {
    if (fazParteDoCtf(sala)) {
        return "C" + std::to_string(sala - inicioCtf + 1);
    }
    if (fazParteDeQueries(sala)) {
        std::string rotulo = "Q";
        rotulo += std::to_string(sala - totalSalas + 1);
        return rotulo;
    }
    return std::string(1, static_cast<char>('A' + sala));
}
