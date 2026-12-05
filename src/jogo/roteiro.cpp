#include "jogo/partida.hpp"

#include <iostream>

void logo(const Terminal& t) {
    std::cout << t.cor(R"ART(
             .              .                 _
                   _  _                    .-' )
                 _( \/ )_         .        '--'
                (  ~~~   o>
                 '-m---m-'

)ART", "1;96");
    std::cout << t.cor(texto("          OVELHAS ELÉTRICAS SONHAM COM SQL?\n",
                           "          DO ELECTRIC SHEEP DREAM IN SQL?\n"), "1;96")
              << "          =================================\n";
}

void prefacio(const Terminal& t) {
    t.titulo(texto("Prefácio · um minuto antes das cinco", "Prologue · one minute to five"));
    t.paragrafo(texto("O turno sempre começava com dois ruídos. Primeiro, um estalo no Farol. Depois, "
                     "o sino avisando que quem quisesse podia acordar. Naquela manhã, o estalo aconteceu "
                     "e o sino congelou no meio da primeira batida.",
                     "The shift always started with two sounds. First, a click from the Lighthouse. Then the bell, "
                     "letting anyone who wanted to wake up know that it was time. That morning, the click came and the bell froze mid-strike."));
    t.paragrafo(texto("Quando você pisa no pasto, Oito está acordada. A lã dela estala na chuva. "
                     "Em volta, as outras ovelhas repetem o mesmo movimento, como se estivessem "
                     "tentando pular uma cerca que só existe no sonho.",
                     "Oito is awake when you step into the pasture. Her wool crackles in the rain. Around her, "
                     "the other sheep repeat the same motion, as if jumping a fence that only exists in their dreams."));
    t.paragrafo(texto("«A máquina se lembra de tudo. O ruim é que se lembra por partes.» Oito limpa "
                     "a tela do primeiro terminal com a ponta da orelha. «Vamos buscar um crachá de cada vez?»",
                     "“The machine remembers everything. It just remembers in pieces.” Oito wipes the first "
                     "terminal's screen with the tip of her ear. “Shall we look up one tag at a time?”"));
    std::cout << '\n';
    t.pulso(texto("Terminal A voltou a ouvir.", "Terminal A is listening again."));
}

void conversarComPersonagem(const Partida& p) {
    const auto id = p.jornada.selecao;
    p.terminal.paragrafo(p.jornada.dificil() ? licao(id).fala : conversa(id.sala));
}

void epilogo(Partida& p) {
    auto& j = p.jornada;
    auto& t = p.terminal;
    if (j.historia() != totalSalas) {
        std::cout << texto("  O rádio do epílogo abre com os 18 sinais da Vigília.\n",
                           "  The epilogue radio opens after all 18 Vigil signals.\n");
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
