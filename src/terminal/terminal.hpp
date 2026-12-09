#pragma once

#include "nucleo/resposta.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

enum class Canal { mapa, sql, campo, editor };
using ProvedorCatalogo = std::function<std::vector<TabelaCatalogo>()>;
using ProvedorStringsConformes = std::function<bool()>;

class Terminal {
public:
    explicit Terminal(bool animar);
    ~Terminal();

    // Com 'cancelado', um Ctrl-C devolve uma linha vazia e marca *cancelado em vez de
    // simplesmente reabrir o prompt.
    std::optional<std::string> ler(std::string_view prompt, Canal canal = Canal::mapa,
                                  bool* cancelado = nullptr, bool completar = true);
    // Verdadeiro quando já há teclas esperando leitura, como no meio de uma colagem.
    bool entradaPendente() const;
    void lembrar(Canal canal, std::string_view linha);
    void esquecer();
    void modoVi(bool ativo);
    void definirCatalogo(ProvedorCatalogo catalogo, ProvedorStringsConformes stringsConformes = {});

    std::string cor(std::string_view texto, std::string_view estilo) const;
    void titulo(std::string_view texto) const;
    void paragrafo(std::string_view texto, std::size_t recuo = 0) const;
    void pulso(std::string_view texto) const;
    void limpar() const;
    // Desenha os quadros no mesmo lugar, um depois do outro. Sem animação (--sem-animacao,
    // OVE_ANIMACAO=0 ou saída que não é um terminal), mostra só o último quadro.
    void animar(std::span<const std::string> quadros, int intervaloMs, std::string_view estilo = {}) const;
    // Evento estruturado para a interface do celular (OSC 7770, invisível no terminal).
    // Só sai com OVE_EVENTOS=1, que o app Android define; no desktop não escreve nada.
    void evento(std::string_view chave, std::string_view valor = {}) const;
    bool interativo() const { return interativo_; }
    bool animado() const { return animar_; }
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
std::string limpo(std::string_view texto, bool multilinha = false);
std::size_t largura(std::string_view texto);
std::string cortar(std::string_view texto, std::size_t max);
