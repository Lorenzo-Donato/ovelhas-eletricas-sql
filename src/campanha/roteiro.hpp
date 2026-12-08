#pragma once

// Peças para escrever encontros (chefes e lobos) em português e inglês lado a lado.
// Uso interno do conteúdo da campanha.

#include "campanha/chefes.hpp"
#include "i18n/idioma.hpp"

namespace encontro {
struct Frase {
    std::string_view pt, en;
    std::string_view em(Idioma idioma) const { return idioma == Idioma::portugues ? pt : en; }
};

struct Roteiro {
    Idioma idioma;
    Frase nome;
    Frase entrada;

    Chefe confronto(Frase vitoria, std::string_view dados, std::vector<EtapaChefe> etapas) const {
        return {nome.em(idioma), entrada.em(idioma), vitoria.em(idioma), dados, std::move(etapas)};
    }

    Missao objetivo(Frase titulo, Frase fala, Frase pedido, std::string_view tabelas, Frase dica,
                    std::string_view sql, Frase recompensa, Frase tema = {}, Frase licao = {},
                    Frase exemploDidatico = {}, Frase explicacaoDoModelo = {}) const {
        Missao m{};
        m.personagem = nome.em(idioma);
        m.titulo = titulo.em(idioma);
        m.tema = tema.em(idioma);
        m.fala = fala.em(idioma);
        m.licao = licao.em(idioma);
        m.objetivo = pedido.em(idioma);
        m.dados = tabelas;
        m.dica = dica.em(idioma);
        m.exemplo = sql;
        m.recompensa = recompensa.em(idioma);
        m.exemploDidatico = exemploDidatico.em(idioma);
        m.explicacaoDoModelo = explicacaoDoModelo.em(idioma);
        return m;
    }
};

inline EtapaChefe consulta(Missao m, std::string_view destino = {}) {
    m.consulta = true;
    std::string efeito;
    if (!destino.empty()) {
        efeito = "CREATE TABLE " + std::string(destino) + " AS " + std::string(m.exemplo);
    }
    return {std::move(m), std::move(efeito)};
}

inline EtapaChefe alteracao(Missao m, Frase conferir, Idioma idioma, std::vector<std::string_view> passos,
                     std::string_view efeito = {}, bool emOrdem = false,
                     std::vector<std::string_view> termos = {}) {
    m.verificacao = conferir.em(idioma);
    m.passos = std::move(passos);
    m.passosEmOrdem = emOrdem;
    m.termos = std::move(termos);
    return {std::move(m), std::string(efeito)};
}

} // namespace encontro
