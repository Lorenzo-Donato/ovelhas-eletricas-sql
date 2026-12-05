#include "campanha/conteudo.hpp"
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

Campanha montar() {
    Campanha catalogo{};
    importar(catalogo, 0, pastoBase(), pastoExtras);
    importar(catalogo, 1, estacaoBase(), estacaoExtras);
    importar(catalogo, 2, oficinaBase(), oficinaExtras);
    importar(catalogo, 3, arquivoBase(), arquivoExtras);
    importar(catalogo, 4, subsoloBase(), subsoloExtras);
    importar(catalogo, 5, farolBase(), farolExtras);
    return catalogo;
}

void adaptar(Missao& base, const Variante& v) {
    base.titulo = v.titulo;
    base.fala = v.fala;
    base.licao = v.licao;
    base.objetivo = v.objetivo;
    base.dica = v.dica;
    base.exemplo = v.exemplo;
    base.recompensa = "Uma nova linha entra na fita do Farol. Oito marca o sinal no caderno.";
    base.preencher.reset();
}
}

const Missao& licao(LicaoId id) {
    if (fazParteDeQueries(id.sala)) {
        static const auto queries = missoesQueries();
        if (idiomaAtual() == Idioma::portugues) {
            return queries.at(id.sala - totalSalas);
        }
        static const auto ingles = [] {
            auto catalogo = queries;
            const auto& traducoes = queriesEmIngles();
            for (int i = 0; i < totalQueries; ++i) {
                const auto& trecho = i < totalQueriesOriginais
                    ? traducoes[i] : bolsoEmIngles()[i - totalQueriesOriginais];
                traduzirMissao(catalogo[i], trecho, true);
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
            for (int grau = 0; grau < totalGraus; ++grau) {
                traduzirMissao(traducao[i][grau], distritoEn.textos[(i % salasPorDistrito) * totalGraus + grau],
                               false, distritoEn.aliases);
            }
        }
        return traducao;
    }();
    return ingles.at(id.sala).at(static_cast<int>(id.grau));
}

std::string_view nomeDoGrau(Grau grau) {
    static constexpr std::array nomes{"Vigília", "Eco", "Aurora"};
    static constexpr std::array nomesEn{"Vigil", "Echo", "Dawn"};
    return texto(nomes.at(static_cast<int>(grau)), nomesEn.at(static_cast<int>(grau)));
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
    if (fazParteDeQueries(sala)) {
        std::string rotulo = "Q";
        rotulo += std::to_string(sala - totalSalas + 1);
        return rotulo;
    }
    return std::string(1, static_cast<char>('A' + sala));
}
