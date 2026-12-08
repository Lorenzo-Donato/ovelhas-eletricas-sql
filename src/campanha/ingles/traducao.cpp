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
        {"condição do filtro", "filter condition"},
        {"tabela da direita", "right table"}, {"condição de junção", "join condition"},
        {"expressão para o setor", "expression for the sector"},
        {"colunas do agrupamento", "grouping columns"}, {"condição do grupo", "group condition"}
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
            parte = guardar(sqlEmIngles(parte, aliasesExemplo));
        }
        for (auto& campo : m.preencher->campos) {
            campo = guardar(textoEmIngles(campo));
        }
    }
    for (auto* campo : {&m.titulo, &m.tema, &m.fala, &m.licao, &m.objetivo, &m.dados, &m.dica,
                        &m.recompensa, &m.exemploDidatico, &m.explicacaoDoModelo}) {
        *campo = guardar(textoEmIngles(*campo));
    }
}
}

void traduzirMissao(Missao& m, const TextoIngles& t, std::span<const AliasSql> aliasesExemplo) {
    m.titulo = t.titulo;
    m.fala = t.fala;
    m.licao = t.licao;
    m.objetivo = t.objetivo;
    m.dica = t.dica;
    m.exemploDidatico = t.exemploDidatico;
    m.explicacaoDoModelo = t.explicacaoDoModelo;
    // Eco, Aurora e QUERIES recebem o fecho próprio depois (recompensaPropria).
    m.recompensa = t.recompensa;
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
