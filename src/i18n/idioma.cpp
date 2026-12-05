#include "i18n/idioma.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace {
Idioma atual = Idioma::portugues;
}

Idioma idiomaAtual() {
    return atual;
}

void mudarIdioma(Idioma idioma) {
    atual = idioma;
}

std::optional<Idioma> interpretarIdioma(std::string_view codigo) {
    if (codigo == "pt" || codigo == "pt-BR" || codigo == "pt-br" || codigo == "portugues" || codigo == "português") {
        return Idioma::portugues;
    }
    if (codigo == "en" || codigo == "en-US" || codigo == "en-us" || codigo == "english" || codigo == "ingles" || codigo == "inglês") {
        return Idioma::ingles;
    }
    return std::nullopt;
}

std::string_view texto(std::string_view pt, std::string_view en) {
    return atual == Idioma::ingles ? en : pt;
}

PreferenciaIdioma::PreferenciaIdioma(std::filesystem::path caminhoSave)
    : caminho_(std::move(caminhoSave)) {
    caminho_ += ".idioma";
}

Idioma PreferenciaIdioma::carregar() const {
    std::ifstream arquivo(caminho_);
    std::string codigo;
    return arquivo >> codigo ? interpretarIdioma(codigo).value_or(Idioma::portugues) : Idioma::portugues;
}

void PreferenciaIdioma::salvar(Idioma idioma) const {
    auto temporario = caminho_;
    temporario += ".tmp";
    std::ofstream arquivo(temporario, std::ios::trunc);
    arquivo << (idioma == Idioma::ingles ? "en" : "pt") << '\n';
    arquivo.close();
    if (!arquivo) {
        throw std::runtime_error(std::string(texto("Não foi possível guardar o idioma.", "Could not save the language preference.")));
    }
    std::filesystem::rename(temporario, caminho_);
}
