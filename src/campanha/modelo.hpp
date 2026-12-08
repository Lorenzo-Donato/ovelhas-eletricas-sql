#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct Preencher {
    std::vector<std::string_view> partes;
    std::vector<std::string_view> campos;
};

enum class PainelPedagogico { nenhum, circuitos, baias };

enum class PerfilLaboratorio {
    consulta,
    manipulacao,
    modelagem,
    transacoes,
    seguranca,
    desempenho,
    ctf
};

struct Missao {
    std::string_view titulo;
    std::string_view tema;
    std::string_view personagem;
    std::string_view fala;
    std::string_view licao;
    std::string_view objetivo;
    std::string_view dados;
    std::string_view dica;
    std::string_view exemplo;
    std::string seed;
    std::string seedAlternativo;
    std::string_view verificacao;
    std::string_view recompensa;
    bool consulta = false;
    bool ordemImporta = false;
    std::vector<std::string_view> termos = {};
    std::vector<std::string_view> passos = {};
    std::optional<Preencher> preencher = std::nullopt;
    bool passosEmOrdem = false;
    // Gerador próprio de dados procedurais, para missões que trocam o banco inteiro (os
    // dossiês das investigações). Sem ele, o gerador comum acrescenta dados ao seed.
    std::string (*dadosProprios)(std::uint32_t semente) = nullptr;
    PainelPedagogico painel = PainelPedagogico::nenhum;
    std::optional<PerfilLaboratorio> perfil = std::nullopt;
    std::string_view exemploDidatico = {};
    std::string_view explicacaoDoModelo = {};
    bool naoConfiavel = false;
};

struct Distrito {
    std::string_view nome;
    std::string_view subtitulo;
    std::string_view arte;
    std::string_view interludio;
};
