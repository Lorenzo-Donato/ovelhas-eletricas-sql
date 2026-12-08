#pragma once

#include "nucleo/modelo.hpp"
#include "nucleo/resposta.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

inline constexpr std::size_t limiteArquivoDesafioCustom = 128 * 1024;

struct DesafioCustom {
    std::string id;
    std::string titulo;
    std::string objetivo;
    std::string seed;
    std::string solucao;
    std::string dica;
    bool ordemImporta = false;
};

struct ValidacaoDesafioCustom {
    bool valido = false;
    std::string erro;
    Resultado previa;
};

// Gera um identificador seguro de arquivo [a-z0-9_-] a partir do título.
std::string slugDesafioCustom(std::string_view titulo);

// Converte um desafio não oficial em Missao jogável no Laboratorio seguro (consulta somente leitura).
Missao missaoDeDesafioCustom(const DesafioCustom& desafio);

// Valida no PostgreSQL real (bancada isolada) se o seed compila e a solução executa sem erro.
ValidacaoDesafioCustom validarDesafioCustom(std::string_view conexao, const DesafioCustom& desafio);

// Serialização determinística no formato ovelhas-custom-1.
std::string serializarDesafioCustom(const DesafioCustom& desafio);
DesafioCustom desserializarDesafioCustom(std::string_view conteudo, std::string_view idFallback = {});

// Persistência local em <pastaBase>/desafios-custom/<id>.ovdesafio.
std::filesystem::path pastaDesafiosCustom(const std::filesystem::path& pastaBase);
std::filesystem::path salvarDesafioCustom(const std::filesystem::path& pastaBase, DesafioCustom& desafio);
std::vector<DesafioCustom> carregarDesafiosCustom(const std::filesystem::path& pastaBase);
bool removerDesafioCustom(const std::filesystem::path& pastaBase, std::string_view id);
