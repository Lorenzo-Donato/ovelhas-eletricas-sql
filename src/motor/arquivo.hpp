#pragma once

#include "motor/jornada.hpp"

#include <filesystem>
#include <iosfwd>

class TravaDeArquivo {
public:
    explicit TravaDeArquivo(std::filesystem::path arquivo);
    ~TravaDeArquivo();
    TravaDeArquivo(const TravaDeArquivo&) = delete;
    TravaDeArquivo& operator=(const TravaDeArquivo&) = delete;

private:
#ifdef _WIN32
    void* trava_;
#else
    int trava_;
#endif
};

class ArquivoDeJornada {
public:
    explicit ArquivoDeJornada(std::filesystem::path caminho);

    Jornada carregar() const;
    bool existe() const;
    const std::filesystem::path& caminho() const { return caminho_; }
    void salvar(const Jornada& jornada) const;
    void apagar() const;
    std::filesystem::path isolar() const;

private:
    std::filesystem::path caminho_;
    TravaDeArquivo trava_;
};

Jornada lerJornada(std::istream& entrada);
void escreverJornada(std::ostream& saida, const Jornada& jornada);
