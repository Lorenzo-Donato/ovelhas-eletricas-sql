#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <string>

enum class Idioma { portugues, ingles };

Idioma idiomaAtual();
void mudarIdioma(Idioma idioma);
std::optional<Idioma> interpretarIdioma(std::string_view codigo);
std::string_view texto(std::string_view pt, std::string_view en);
inline std::string mensagem(std::string_view pt, std::string_view en) {
    return std::string(texto(pt, en));
}

class PreferenciaIdioma {
public:
    explicit PreferenciaIdioma(std::filesystem::path caminhoSave);
    Idioma carregar() const;
    void salvar(Idioma idioma) const;

private:
    std::filesystem::path caminho_;
};
