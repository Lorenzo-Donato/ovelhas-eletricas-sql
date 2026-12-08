#pragma once

#include "motor/arquivo.hpp"

#include <memory>
#include <optional>
#include <vector>

class Jornadas {
public:
    explicit Jornadas(const std::filesystem::path& caminho);
    const ArquivoDeJornada& atual() const;
    int numero() const { return numero_; }
    std::vector<int> listar() const;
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
