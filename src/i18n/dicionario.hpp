#pragma once

#include <iterator>
#include <string_view>
#include <utility>

namespace localizacao {
using Par = std::pair<std::string_view, std::string_view>;

// Ordenada pelo nome português para a busca binária. O teste de jornada confere a ordem
// e que nenhum nome inglês se repete.
inline constexpr Par dicionario[] = {
    {"abertura", "opening"},
    {"acordada", "awake"},
    {"agora", "as_of"},
    {"arestas", "edges"},
    {"assinatura", "signature"},
    {"autora_id", "author_id"},
    {"baia_codigo", "pen_code"},
    {"baias", "pens"},
    {"bilhetes", "notes"},
    {"bilhetes_baia", "notes_pen"},
    {"caminhos", "paths"},
    {"canais", "channels"},
    {"capacidade", "capacity"},
    {"carga", "charge"},
    {"carga_prevista", "expected_charge"},
    {"cartoes", "cards"},
    {"ciclo", "is_cycle"},
    {"circuito", "circuit"},
    {"codigo", "code"},
    {"colecao_foco", "focus_collection"},
    {"colecao_id", "collection_id"},
    {"colecoes", "collections"},
    {"comuns", "in_common"},
    {"contagem", "tally"},
    {"corte", "cutoff"},
    {"cota", "quota"},
    {"cursor_em", "cursor_at"},
    {"cursor_tipo", "cursor_kind"},
    {"de", "src"},
    {"destino", "destination"},
    {"destino_id", "destination_id"},
    {"emitido_em", "issued_at"},
    {"enlaces", "links"},
    {"estado", "state"},
    {"feitos", "done"},
    {"frequencia", "frequency"},
    {"guardados", "saved_count"},
    {"guardou", "saved"},
    {"hora", "tick"},
    {"inicio", "first_step"},
    {"instante", "instant"},
    {"interacoes", "interactions"},
    {"interesses", "interests"},
    {"interno", "inner_mark"},
    {"itens_colecao", "collection_items"},
    {"leitora_id", "reader_id"},
    {"leituras", "readings"},
    {"linha_do_tempo", "timeline"},
    {"marco", "milestone"},
    {"media", "average"},
    {"mensagem", "message"},
    {"negativos", "negatives"},
    {"nome", "name"},
    {"obtido", "obtained"},
    {"ocorrencias", "incidents"},
    {"ocorrencias_publicas", "public_incidents"},
    {"ocorreu_em", "happened_at"},
    {"ocup", "occ"},
    {"ocupadas", "occupied"},
    {"origem", "origin"},
    {"origem_id", "origin_id"},
    {"ovelha_id", "sheep_id"},
    {"ovelhas", "sheep"},
    {"painel", "panel"},
    {"para", "dst"},
    {"passos", "steps"},
    {"patrulha", "patrol"},
    {"placar", "scoreboard"},
    {"plantao", "shift"},
    {"ponto", "node"},
    {"positivos", "positives"},
    {"provar_baia", "test_pen"},
    {"proxima_em", "next_at"},
    {"proximo", "next_card"},
    {"publicada", "published"},
    {"publico", "is_public"},
    {"publicos", "public_count"},
    {"pulsos", "pulses"},
    {"pulsos_cobertura", "pulses_covering"},
    {"pulsos_direcoes", "pulses_directions"},
    {"pulsos_fresta", "pulses_gap"},
    {"pulsos_origem_lida", "pulses_origin_read"},
    {"pulsos_origem_pendente", "pulses_origin_pending"},
    {"pulsos_setor_hora", "pulses_sector_tick"},
    {"recado_id", "post_id"},
    {"recados", "posts"},
    {"registrar_teste", "log_test"},
    {"relato", "report"},
    {"reparos", "repairs"},
    {"repartiu_em", "shared_at"},
    {"revisoes", "reviews"},
    {"selo", "seal"},
    {"setor", "sector"},
    {"setor_id", "sector_id"},
    {"setores", "sectors"},
    {"sinal", "signal"},
    {"sonho", "dream"},
    {"tema", "topic"},
    {"temas", "topics"},
    {"teste", "trial"},
    {"teste_painel", "panel_test"},
    {"tipo", "kind"},
    {"titulo", "title"},
    {"totais", "totals"},
    {"trilha", "trail"},
    {"ultimas", "latest"},
    {"uso", "used"},
    {"vagas", "vacancies"},
    {"vagas_esperadas", "expected_vacancies"},
    {"verificador_id", "verifier_id"},
    {"vigia", "guard"},
    {"vinculos", "bonds"},
    {"voto", "vote"},
};

constexpr bool dicionarioValido() {
    const auto n = std::size(dicionario);
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0 && !(dicionario[i - 1].first < dicionario[i].first)) {
            return false; // fora de ordem ou repetido: a busca binária falharia
        }
        for (std::size_t j = 0; j < n; ++j) {
            if ((i != j && dicionario[i].second == dicionario[j].second)
                || dicionario[i].second == dicionario[j].first) {
                return false; // dois nomes ingleses iguais, ou um nome inglês que também é português
            }
        }
    }
    return true;
}
static_assert(dicionarioValido(), "O dicionário de identificadores precisa estar ordenado e sem colisões.");
}
