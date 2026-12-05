#include "jogo/partida.hpp"

#include <iostream>

void logo(const Terminal& terminal) {
    std::cout << terminal.cor(R"ART(
             .              .                 _
                   _  _                    .-' )
                 _( \/ )_         .        '--'
                (  ~~~   o>
                 '-m---m-'

          OVELHAS ELÉTRICAS SONHAM COM SQL?
          =================================
)ART", "1;96");
}

void prefacio(const Terminal& terminal) {
    terminal.titulo("Prefácio · um minuto antes das cinco");
    terminal.paragrafo("O turno sempre começava com dois ruídos. Primeiro, um estalo no Farol. Depois, "
                       "o sino avisando que quem quisesse podia acordar. Naquela manhã, o estalo aconteceu "
                       "e o sino congelou no meio da primeira batida.");
    terminal.paragrafo("Quando você pisa no pasto, Oito está acordada. A lã dela estala na chuva. "
                       "Em volta, as outras ovelhas repetem o mesmo movimento, como se estivessem "
                       "tentando pular uma cerca que só existe no sonho.");
    terminal.paragrafo("«A máquina se lembra de tudo. O ruim é que se lembra por partes.» Oito limpa "
                       "a tela do primeiro terminal com a ponta da orelha. «Vamos buscar um crachá de cada vez?»");
    std::cout << '\n';
    terminal.pulso("Terminal A voltou a ouvir.");
}

void epilogo(Partida& p) {
    auto& j = p.jornada;
    if (j.historia() != totalSalas) {
        std::cout << "  O rádio do epílogo abre com os 18 sinais da Vigília.\n";
        return;
    }
    p.terminal.titulo("O rádio às 05h01");
    p.terminal.paragrafo("O controlador espera uma resposta. Oito tira a pata do interruptor e passa "
                         "o microfone. Os pedidos de despertar já têm endereço. O restante do rebanho continua sonhando.");
    if (j.final == Final::nenhum) {
        std::cout << "\n  [1] Acordar as ovelhas que pediram, com um toque baixo.\n"
                     "  [2] Abrir o canal e deixar cada ovelha avisar quando estiver pronta.\n";
        while (const auto linha = p.terminal.ler("  escolha > ", Canal::campo)) {
            const auto escolha = minusculas(aparar(*linha));
            if (escolha == "1" || escolha == "acordar") {
                j.final = Final::acordar;
                break;
            }
            if (escolha == "2" || escolha == "escutar") {
                j.final = Final::escutar;
                break;
            }
            if (escolha == "voltar") {
                return;
            }
            std::cout << "  Escolha 1, 2 ou voltar.\n";
        }
    }
    if (j.final == Final::nenhum) {
        return;
    }
    p.salvar();
    std::cout << p.terminal.cor(R"ART(
                 .   .   .
           _  _              _  _
         _( \/ )_          _( \/ )_
        (       o>        <o       )
         '-m-m-'            '-m-m-'
   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "36");
    if (j.final == Final::acordar) {
        p.terminal.paragrafo("Duna é a primeira a se levantar. Ela atende o rádio antes de abrir os olhos. "
                             "«Ainda estou sonhando um pouquinho. Posso levar isso comigo?»");
    } else {
        p.terminal.paragrafo("O rádio passa alguns segundos em silêncio. Nuvem aperta o botão do outro lado. "
                             "«Quando eu acordar, alguém me ajuda a escrever o que eu vi?»");
    }
    p.terminal.paragrafo("Oito boceja. Desta vez, consegue esperar pela resposta.");
}
