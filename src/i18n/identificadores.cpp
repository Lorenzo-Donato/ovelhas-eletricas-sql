#include "i18n/identificadores.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {
using Par = std::pair<std::string_view, std::string_view>;

// Ordenada pelo nome português para a busca binária. O teste de jornada confere a ordem
// e que nenhum nome inglês se repete.
constexpr Par dicionario[] = {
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

bool letra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || u >= 128;
}

const Par* procurar(std::string_view palavra) {
    const auto it = std::ranges::lower_bound(dicionario, palavra, {}, &Par::first);
    return it != std::end(dicionario) && it->first == palavra ? it : nullptr;
}

// Troca palavras inteiras do dicionário. $1 e afins não são identificadores.
std::string trocarPalavras(std::string_view texto) {
    std::string saida;
    saida.reserve(texto.size());
    for (std::size_t i = 0; i < texto.size();) {
        if (!letra(texto[i]) || (i > 0 && (letra(texto[i - 1]) || texto[i - 1] == '$'))) {
            saida += texto[i++];
            continue;
        }
        auto fim = i;
        while (fim < texto.size() && letra(texto[fim])) {
            ++fim;
        }
        const auto palavra = texto.substr(i, fim - i);
        const auto* par = procurar(palavra);
        saida += par ? par->second : palavra;
        i = fim;
    }
    return saida;
}

bool literalDeCodigo(std::string_view conteudo) {
    if (procurar(conteudo)) {
        return true;
    }
    return conteudo.find_first_of("()<>=|,") != conteudo.npos;
}
}

std::string sqlEmIngles(std::string_view sql) {
    std::string saida;
    saida.reserve(sql.size() + sql.size() / 8);
    std::size_t codigo = 0; // início do trecho de código ainda não copiado
    const auto copiarCodigo = [&](std::size_t ate) {
        saida += trocarPalavras(sql.substr(codigo, ate - codigo));
    };
    for (std::size_t i = 0; i < sql.size();) {
        const auto resto = sql.substr(i);
        if (resto.starts_with("--")) {
            copiarCodigo(i);
            const auto fim = std::min(sql.find('\n', i), sql.size());
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (resto.starts_with("/*")) {
            copiarCodigo(i);
            const auto achou = sql.find("*/", i + 2);
            const auto fim = achou == sql.npos ? sql.size() : achou + 2;
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '"') {
            // Apelidos entre aspas duplas são os critérios do /checar, traduzidos à parte.
            copiarCodigo(i);
            const auto achou = sql.find('"', i + 1);
            const auto fim = achou == sql.npos ? sql.size() : achou + 1;
            saida += sql.substr(i, fim - i);
            i = codigo = fim;
        } else if (sql[i] == '\'') {
            copiarCodigo(i);
            const bool escape = i > 0 && (sql[i - 1] == 'E' || sql[i - 1] == 'e') && (i < 2 || !letra(sql[i - 2]));
            auto fim = i + 1;
            while (fim < sql.size()) {
                if (escape && sql[fim] == '\\') {
                    fim += 2;
                } else if (sql[fim] == '\'' && fim + 1 < sql.size() && sql[fim + 1] == '\'') {
                    fim += 2;
                } else if (sql[fim] == '\'') {
                    break;
                } else {
                    ++fim;
                }
            }
            fim = std::min(fim, sql.size());
            const auto conteudo = sql.substr(i + 1, fim - i - 1);
            saida += '\'';
            saida += literalDeCodigo(conteudo) ? trocarPalavras(conteudo) : std::string(conteudo);
            if (fim < sql.size()) {
                saida += '\'';
            }
            i = codigo = std::min(fim + 1, sql.size());
        } else if (sql[i] == '$' && (i == 0 || !letra(sql[i - 1]))) {
            // Um corpo $tag$...$tag$ é código (PL/pgSQL): os delimitadores ficam, o resto é traduzido.
            const auto fimTag = sql.find('$', i + 1);
            const auto tag = fimTag == sql.npos ? std::string_view{} : sql.substr(i + 1, fimTag - i - 1);
            const bool ehTag = fimTag != sql.npos && std::ranges::all_of(tag, letra)
                && (tag.empty() || !std::isdigit(static_cast<unsigned char>(tag.front())));
            if (!ehTag) {
                ++i;
                continue;
            }
            copiarCodigo(i);
            const auto marca = sql.substr(i, fimTag - i + 1);
            const auto fecha = sql.find(marca, fimTag + 1);
            const auto corpoFim = fecha == sql.npos ? sql.size() : fecha;
            saida += marca;
            saida += sqlEmIngles(sql.substr(fimTag + 1, corpoFim - fimTag - 1));
            if (fecha != sql.npos) {
                saida += marca;
            }
            i = codigo = fecha == sql.npos ? sql.size() : fecha + marca.size();
        } else {
            ++i;
        }
    }
    copiarCodigo(sql.size());
    return saida;
}

std::string textoEmIngles(std::string_view texto) {
    // Valores citados ('sem registro', 'Log interno') ficam em português, como nos dados.
    // Um apóstrofo depois de letra ("sheep's") não abre citação.
    std::string saida;
    std::size_t comeco = 0;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] != '\'' || (i > 0 && letra(texto[i - 1]))) {
            continue;
        }
        auto fecha = texto.find('\'', i + 1);
        while (fecha != texto.npos && fecha + 1 < texto.size() && letra(texto[fecha + 1])) {
            fecha = texto.find('\'', fecha + 1);
        }
        if (fecha == texto.npos) {
            break;
        }
        saida += trocarPalavras(texto.substr(comeco, i - comeco));
        const auto conteudo = texto.substr(i + 1, fecha - i - 1);
        saida += '\'';
        saida += literalDeCodigo(conteudo) ? trocarPalavras(conteudo) : std::string(conteudo);
        saida += '\'';
        i = fecha;
        comeco = fecha + 1;
    }
    saida += trocarPalavras(texto.substr(std::min(comeco, texto.size())));
    return saida;
}

bool identificadorPortugues(std::string_view palavra) {
    return procurar(palavra) != nullptr;
}

std::string_view identificadorEmIngles(std::string_view palavra) {
    const auto* par = procurar(palavra);
    return par ? par->second : palavra;
}

std::string_view identificadorEmPortugues(std::string_view palavra) {
    const auto it = std::ranges::find(dicionario, palavra, &Par::second);
    return it == std::end(dicionario) ? std::string_view{} : it->first;
}
