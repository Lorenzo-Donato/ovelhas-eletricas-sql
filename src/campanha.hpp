#pragma once

#include <optional>
#include <string_view>
#include <vector>

struct Preencher {
    std::vector<std::string_view> partes;
    std::vector<std::string_view> campos;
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
    std::string_view seed;
    std::string_view seedAlternativo;
    std::string_view verificacao;
    std::string_view recompensa;
    bool consulta = false;
    bool ordemImporta = false;
    std::vector<std::string_view> termos = {};
    std::vector<std::string_view> passos = {};
    std::optional<Preencher> preencher = std::nullopt;
    bool passosEmOrdem = false;
};

struct Distrito {
    std::string_view nome;
    std::string_view subtitulo;
    std::string_view arte;
    std::string_view interludio;
};

extern const std::vector<Missao> missoes;
extern const std::vector<Distrito> distritos;
