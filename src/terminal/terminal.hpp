#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

enum class Canal { mapa, sql, campo, editor };

class Terminal {
public:
    explicit Terminal(bool animar);
    ~Terminal();

    // Com 'cancelado', um Ctrl-C devolve uma linha vazia e marca *cancelado em vez de
    // simplesmente reabrir o prompt.
    std::optional<std::string> ler(std::string_view prompt, Canal canal = Canal::mapa,
                                  bool* cancelado = nullptr, bool completar = true);
    void lembrar(Canal canal, std::string_view linha);
    void esquecer();
    void modoVi(bool ativo);

    std::string cor(std::string_view texto, std::string_view estilo) const;
    void titulo(std::string_view texto) const;
    void paragrafo(std::string_view texto, std::size_t recuo = 0) const;
    void pulso(std::string_view texto) const;
    bool interativo() const { return interativo_; }
    int colunas() const;

private:
    struct Edicao;
    std::unique_ptr<Edicao> edicao_;
    bool interativo_;
    bool cores_;
    bool animar_;
};

std::string aparar(std::string_view texto);
std::string minusculas(std::string texto);
std::string limpo(std::string_view texto);
std::size_t largura(std::string_view texto);
std::string cortar(std::string_view texto, std::size_t max);
