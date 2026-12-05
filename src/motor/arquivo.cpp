#include "motor/arquivo.hpp"
#include "i18n/idioma.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

ArquivoDeJornada::ArquivoDeJornada(std::filesystem::path caminho)
    : caminho_(std::move(caminho)), trava_(caminho_) {}

bool ArquivoDeJornada::existe() const {
    return std::filesystem::exists(caminho_);
}

Jornada ArquivoDeJornada::carregar() const {
    if (!existe()) {
        return {};
    }
    constexpr std::uintmax_t limiteArquivo = 64 * 1024 * 1024;
    if (std::filesystem::file_size(caminho_) > limiteArquivo) {
        throw std::runtime_error(mensagem("O arquivo de progresso ultrapassa 64 MiB.", "The save file is larger than 64 MiB."));
    }
    std::ifstream entrada(caminho_, std::ios::binary);
    if (!entrada) {
        throw std::runtime_error(mensagem("Não foi possível abrir o progresso em ", "Could not open the save at ") + caminho_.string());
    }
    return lerJornada(entrada);
}

void ArquivoDeJornada::salvar(const Jornada& jornada) const {
    auto temporario = caminho_;
    temporario += ".tmp";
    {
        std::ofstream saida(temporario, std::ios::binary | std::ios::trunc);
        escreverJornada(saida, jornada);
        saida.close();
        if (!saida) {
            throw std::runtime_error(mensagem("Não foi possível gravar ", "Could not write to ") + caminho_.string());
        }
    }
    std::filesystem::rename(temporario, caminho_);
}

// Move um save ilegível para o lado, sem apagar nada, e devolve o novo caminho.
std::filesystem::path ArquivoDeJornada::isolar() const {
    for (int n = 1; n < 1000; ++n) {
        auto destino = caminho_;
        destino += ".invalido";
        if (n > 1) {
            destino += '-';
            destino += std::to_string(n);
        }
        if (!std::filesystem::exists(destino)) {
            std::filesystem::rename(caminho_, destino);
            return destino;
        }
    }
    throw std::runtime_error(mensagem("Não há um nome livre para guardar o save inválido.", "There is no free name to keep the invalid save."));
}

void ArquivoDeJornada::apagar() const {
    auto temporario = caminho_;
    temporario += ".tmp";
    std::filesystem::remove(temporario);
    std::filesystem::remove(caminho_);
}
