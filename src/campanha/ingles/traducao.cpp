#include "campanha/ingles/textos.hpp"
#include "i18n/identificadores.hpp"

#include <algorithm>
#include <deque>
#include <string>
#include <utility>

namespace {
using Par = std::pair<std::string_view, std::string_view>;

std::string_view traduzirCampo(std::string_view nome) {
    constexpr Par traducoes[] = {
        {"colunas", "columns"}, {"tabela", "table"}, {"condição", "condition"},
        {"ordenação", "ordering"}, {"limite", "limit"},
        {"expressão para o relato", "expression for the report"},
        {"condição do filtro", "filter condition"}
    };
    const auto encontrado = std::ranges::find(traducoes, nome, &Par::first);
    return encontrado == std::end(traducoes) ? nome : encontrado->second;
}

void localizarEsquema(Missao& m, std::span<const AliasSql> aliasesExemplo) {
    // O catálogo inglês vive até o fim do programa; o deque mantém os textos no lugar.
    static std::deque<std::string> textos;
    const auto guardar = [](std::string s) -> std::string_view { return textos.emplace_back(std::move(s)); };
    m.seed = sqlEmIngles(m.seed);
    m.seedAlternativo = sqlEmIngles(m.seedAlternativo);
    m.exemplo = guardar(sqlEmIngles(m.exemplo, aliasesExemplo));
    m.verificacao = guardar(sqlEmIngles(m.verificacao));
    for (auto& termo : m.termos) {
        termo = guardar(sqlEmIngles(termo));
    }
    for (auto& passo : m.passos) {
        passo = guardar(passoEmIngles(passo));
    }
    if (m.preencher) {
        for (auto& parte : m.preencher->partes) {
            parte = guardar(sqlEmIngles(parte));
        }
        for (auto& campo : m.preencher->campos) {
            campo = guardar(textoEmIngles(campo));
        }
    }
    for (auto* campo : {&m.titulo, &m.tema, &m.fala, &m.licao, &m.objetivo, &m.dados, &m.dica, &m.recompensa}) {
        *campo = guardar(textoEmIngles(*campo));
    }
}
}

void traduzirMissao(Missao& m, const TextoIngles& t, bool query, std::span<const AliasSql> aliasesExemplo) {
    m.titulo = t.titulo;
    m.fala = t.fala;
    m.licao = t.licao;
    m.objetivo = t.objetivo;
    m.dica = t.dica;
    m.recompensa = t.recompensa.empty()
        ? (query ? "The query closes a page in the Lighthouse logbook."
                 : "A new line goes onto the Lighthouse tape. Oito marks the signal in her notebook.")
        : t.recompensa;
    if (!t.dados.empty()) {
        m.dados = t.dados;
    }
    if (!t.tema.empty()) {
        m.tema = t.tema;
    }
    if (m.preencher) {
        for (auto& campo : m.preencher->campos) {
            campo = traduzirCampo(campo);
        }
    }
    localizarEsquema(m, aliasesExemplo);
}
