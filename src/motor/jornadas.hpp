#pragma once

#include "motor/arquivo.hpp"

#include <memory>
#include <optional>
#include <string>
#include <vector>

struct ResumoJornada {
    int numero = 0;
    bool ativa = false;
    bool valida = false;
    int historia = 0;
    int sinais = 0;
    Dificuldade dificuldade = Dificuldade::normal;
    LicaoId selecao{};
    std::string ultimaSessao;
};

class Jornadas {
public:
    explicit Jornadas(const std::filesystem::path& caminho);
    const ArquivoDeJornada& atual() const;
    int numero() const { return numero_; }
    std::vector<int> listar() const;
    std::vector<ResumoJornada> resumos() const;
    std::filesystem::path pastaBase() const;
    std::optional<int> jornadaComVigiliaConcluida() const;
    const std::string& avisoRecuperacao() const { return avisoRecuperacao_; }

    void criar(const Jornada& inicial);
    Jornada abrir(int numero);

private:
    std::filesystem::path caminhoDe(int numero) const;
    void marcarAtiva(int numero);

    ArquivoDeJornada principal_;
    std::filesystem::path pasta_;
    int numero_ = 1;
    std::unique_ptr<ArquivoDeJornada> outra_;
    std::string avisoRecuperacao_;
};
