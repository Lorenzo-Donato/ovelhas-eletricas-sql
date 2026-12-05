#include "campanha/ingles/textos.hpp"

#include <algorithm>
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
}

void traduzirMissao(Missao& m, const TextoIngles& t, bool query) {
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
}
