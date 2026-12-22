#include "jogo/partida.hpp"
#include "campanha/arte.hpp"

#include <algorithm>
#include <array>
#include <iostream>

void logo(const Terminal& t) {
    std::cout << '\n';
    t.animar(saltoDaOvelha(), 120, "1;96");
    std::cout << '\n' << t.cor(texto("          OVELHAS ELÉTRICAS SONHAM COM SQL?\n",
                                   "          DO ELECTRIC SHEEP DREAM IN SQL?\n"), "1;96")
              << "          =================================\n";
}

namespace {

enum class Virada { segue, volta, pula };

Virada lerVirada(const std::optional<std::string>& linha) {
    static constexpr std::array<std::string_view, 4> volta{"<", "a", "voltar", "back"};
    static constexpr std::array<std::string_view, 3> pula{"pular", "skip", "q"};
    const auto cmd = linha ? minusculas(aparar(*linha)) : std::string("pular");
    if (std::ranges::find(volta, cmd) != volta.end()) {
        return Virada::volta;
    }
    return std::ranges::find(pula, cmd) != pula.end() ? Virada::pula : Virada::segue;
}

void imprimirPaginas(Terminal& t, std::span<const std::string_view> paginas) {
    for (std::size_t i = 0; i < paginas.size(); ++i) {
        t.paragrafo(paginas[i]);
        if (i + 1 < paginas.size()) {
            std::cout << '\n';
        }
    }
}

std::string marcaDaPagina(std::size_t atual, std::size_t total) {
    return "‹ " + std::to_string(atual + 1) + '/' + std::to_string(total) + " › ";
}

}  // namespace

void paginar(Terminal& t, std::span<const std::string_view> paginas) {
    if (!t.interativo() || !t.animado() || paginas.size() < 2) {
        imprimirPaginas(t, paginas);
        return;
    }
    std::size_t atual = 0;
    for (bool mostrar = true;;) {
        if (mostrar) {
            std::cout << '\n';
            t.paragrafo(paginas[atual]);
        }
        const auto marca = marcaDaPagina(atual, paginas.size());
        const auto dica = atual + 1 < paginas.size()
            ? texto("Enter ou > segue · < volta · pular", "Enter or > next · < back · skip")
            : texto("Enter fecha · < volta", "Enter closes · < back");
        std::cout << t.cor("  " + std::string(dica), "2") << '\n';
        const auto virada = lerVirada(t.ler("  " + marca, Canal::campo));
        mostrar = true;
        if (virada == Virada::volta) {
            mostrar = atual > 0;
            atual -= atual > 0 ? 1 : 0;
        } else if (virada == Virada::pula) {
            imprimirPaginas(t, paginas.subspan(atual + 1));
            return;
        } else if (++atual == paginas.size()) {
            return;
        }
    }
}

void prefacio(Terminal& t) {
    t.titulo(texto("Prefácio · um minuto antes das cinco", "Prologue · one minute to five"));
    const std::array<std::string_view, 3> paginas{texto("O turno sempre começava com dois ruídos. Primeiro, um estalo no Farol. Depois, "
                     "o sino avisando que quem quisesse podia acordar. Naquela manhã, o estalo aconteceu "
                     "e o sino congelou no meio da primeira batida.",
                     "The shift always started with two sounds. First, a click from the Lighthouse. Then the bell, "
                     "letting anyone who wanted to wake up know that it was time. That morning, the click came and the bell froze mid-strike."),
        texto("Quando você pisa no pasto, Oito está acordada. A lã dela estala na chuva. "
                     "Em volta, as outras ovelhas repetem o mesmo movimento, como se estivessem "
                     "tentando pular uma cerca que só existe no sonho.",
                     "Oito is awake when you step into the pasture. Her wool crackles in the rain. Around her, "
                     "the other sheep repeat the same motion, as if jumping a fence that only exists in their dreams."),
        texto("«A máquina se lembra de tudo. O ruim é que se lembra por partes.» Oito limpa "
                     "a tela do primeiro terminal com a ponta da orelha. «Vamos buscar um crachá de cada vez?»",
                     "“The machine remembers everything. It just remembers in pieces.” Oito wipes the first "
                     "terminal's screen with the tip of her ear. “Shall we look up one tag at a time?”")};
    paginar(t, paginas);
    std::cout << '\n';
    t.pulso(texto("Terminal A voltou a ouvir.", "Terminal A is listening again."));
}

void conversarComPersonagem(const Partida& p) {
    const auto id = p.jornada.selecao;
    p.terminal.paragrafo(p.semAjudas() || id.grau != Grau::vigilia ? licao(id).fala : conversa(id.sala));
    if (!fazParteDeExpansao(id.sala)) {
        const int d = id.sala / salasPorDistrito;
        if (p.jornada.concluiuContrato(d)) {
            if (const auto reacao = reacaoSegredoDistrito(d); !reacao.empty()) {
                p.terminal.paragrafo(reacao);
            }
        }
    }
}

void epilogo(Partida& p) {
    auto& j = p.jornada;
    auto& t = p.terminal;
    if (!j.concluiuVigilia()) {
        std::cout << texto("  O rádio do epílogo abre quando o chefe do Farol cair.\n",
                           "  The epilogue radio opens after the Lighthouse boss falls.\n");
        return;
    }
    t.titulo(texto("O rádio às 05h01", "The radio at 05:01"));
    t.paragrafo(texto("O controlador espera uma resposta. Oito tira a pata do interruptor e passa "
                     "o microfone. Os pedidos de despertar já têm endereço. O restante do rebanho continua sonhando.",
                     "The controller waits for an answer. Oito takes her hoof off the switch and passes you "
                     "the microphone. The wake-up requests have addresses now. The rest of the flock keeps dreaming."));
    if (j.final == Final::nenhum) {
        std::cout << texto("\n  [1] Acordar as ovelhas que pediram, com um toque baixo.\n"
                           "  [2] Abrir o canal e deixar cada ovelha avisar quando estiver pronta.\n",
                           "\n  [1] Wake the sheep who asked, with one soft ring.\n"
                           "  [2] Open the channel and let each sheep call when she's ready.\n");
        while (const auto linha = t.ler(texto("  escolha > ", "  choose > "), Canal::campo)) {
            const auto escolha = minusculas(aparar(*linha));
            if (escolha == "1" || escolha == "acordar" || escolha == "wake") {
                j.final = Final::acordar;
                break;
            }
            if (escolha == "2" || escolha == "escutar" || escolha == "listen") {
                j.final = Final::escutar;
                break;
            }
            if (escolha == "voltar" || escolha == "back") {
                return;
            }
            std::cout << texto("  Escolha 1, 2 ou voltar.\n", "  Choose 1, 2 or back.\n");
        }
    }
    if (j.final == Final::nenhum) {
        return;
    }
    p.salvar();
    std::cout << t.cor(R"ART(
                 .   .   .
           _  _              _  _
         _( \/ )_          _( \/ )_
        (       o>        <o       )
         '-m-m-'            '-m-m-'
   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "36");
    if (j.final == Final::acordar) {
        t.paragrafo(texto("Duna é a primeira a se levantar. Ela atende o rádio antes de abrir os olhos. "
                         "«Ainda estou sonhando um pouquinho. Posso levar isso comigo?»",
                         "Duna is the first to get up. She answers the radio before opening her eyes. "
                         "“I'm still dreaming a little. Can I take it with me?”"));
    } else {
        t.paragrafo(texto("O rádio passa alguns segundos em silêncio. Nuvem aperta o botão do outro lado. "
                         "«Quando eu acordar, alguém me ajuda a escrever o que eu vi?»",
                         "The radio is quiet for a few seconds. Nuvem presses the button on the other end. "
                         "“When I wake up, can someone help me write down what I saw?”"));
    }
    t.paragrafo(texto("Oito boceja. Desta vez, consegue esperar pela resposta.",
                      "Oito yawns. This time she can wait for an answer."));
}
