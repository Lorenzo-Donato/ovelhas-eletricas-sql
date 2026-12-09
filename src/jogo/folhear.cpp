#include "jogo/partida.hpp"

#include <algorithm>
#include <array>
#include <iostream>

// Cenas longas viram páginas: uma por vez, com ‹ › para ir e voltar, em vez de um bloco
// que rola para fora da tela. Sem terminal interativo ou com --sem-animacao, o texto sai
// inteiro, como antes, para scripts, testes e leitores de tela.
namespace {

enum class Gesto { avanca, volta, pula };

Gesto lerGesto(std::string_view cmd) {
    static constexpr std::array<std::string_view, 5> volta{"a", "<", "‹", "voltar", "back"};
    static constexpr std::array<std::string_view, 4> pula{"p", "s", "pular", "skip"};
    if (std::ranges::find(volta, cmd) != volta.end()) {
        return Gesto::volta;
    }
    if (std::ranges::find(pula, cmd) != pula.end()) {
        return Gesto::pula;
    }
    return Gesto::avanca;
}

void rodape(Terminal& t, std::size_t atual, std::size_t total) {
    const bool ultima = atual + 1 == total;
    const std::string marcador = std::string(atual > 0 ? "‹ " : "  ") + std::to_string(atual + 1) + "/"
                                 + std::to_string(total) + (ultima ? "  " : " ›");
    const auto dica = ultima ? texto("Enter fecha · a volta", "Enter closes · a goes back")
                             : texto("Enter ou d avança · a volta · p pula", "Enter or d next · a back · s skips");
    std::cout << '\n' << "  " << t.cor(marcador, "1;96") << "  " << t.cor(dica, "2") << '\n';
}

void imprimirTudo(Terminal& t, std::span<const std::string_view> folhas) {
    for (const auto pagina : folhas) {
        t.paragrafo(pagina);
        std::cout << '\n';
    }
}

}  // namespace

void folhear(Terminal& t, std::string_view titulo, std::span<const std::string_view> paginas) {
    std::vector<std::string_view> folhas;
    std::ranges::copy_if(paginas, std::back_inserter(folhas), [](std::string_view p) { return !p.empty(); });
    if (!t.interativo() || !t.animado() || folhas.size() <= 1) {
        imprimirTudo(t, folhas);
        return;
    }
    std::size_t atual = 0;
    for (bool primeira = true;; primeira = false) {
        if (!primeira) {
            t.limpar();
            t.titulo(titulo);
            std::cout << '\n';
        }
        t.paragrafo(folhas[atual]);
        rodape(t, atual, folhas.size());
        const auto linha = t.ler(texto("cena> ", "scene> "), Canal::campo, nullptr, false);
        if (!linha) {
            return;
        }
        const auto gesto = lerGesto(minusculas(aparar(*linha)));
        if (gesto == Gesto::pula || (gesto == Gesto::avanca && atual + 1 == folhas.size())) {
            return;
        }
        atual = gesto == Gesto::volta ? (atual == 0 ? 0 : atual - 1) : atual + 1;
    }
}
