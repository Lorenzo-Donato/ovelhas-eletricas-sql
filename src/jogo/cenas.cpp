#include "jogo/partida.hpp"
#include "campanha/catalogo.hpp"
#include "i18n/idioma.hpp"

#include <charconv>
#include <iostream>
#include <string>
#include <vector>

// Seis cenas, uma depois da derrota do chefe de cada distrito. Elas contam,
// em quadros de ASCII e conversa, como o fio do sino atravessa todo o mundo das ovelhas.
// Nenhuma cena pede entrada: o jogo segue e elas podem ser revistas com "memorias".
namespace {
using Quadros = std::vector<std::string>;

// Um cabo sob o chão com um pulso de luz que corre da esquerda para a direita.
Quadros cabo() {
    Quadros q;
    constexpr int largura = 36;
    for (int i = 0; i < largura; i += 3) {
        std::string linha(largura, '=');
        linha[static_cast<std::size_t>(i)] = '*';
        q.push_back("   .  .  .  .  .  .  .  .  .  .  .\n   " + linha + "\n   ' sino                   Farol '");
    }
    return q;
}

// Um trem atravessa a ponte sobre a água.
Quadros ponte() {
    Quadros q;
    for (int i = 0; i < 24; i += 3) {
        const std::string recuo(static_cast<std::size_t>(i), ' ');
        q.push_back("   " + std::string(34, ' ') + "\n   " + recuo + "[o]=[o]=[o]>" + std::string(static_cast<std::size_t>(24 - i), ' ')
                    + "\n   __/\\__/\\__/\\__/\\__/\\__/\\__/\\__/\\__\n   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    }
    return q;
}

// Faíscas de solda que alternam de lado.
Quadros solda() {
    return {
        "     \\ | /\n    -- * --   ___\n     / | \\   |   |\n  ===========|___|====",
        "      .  .\n     .  *  .  ___\n    '  .  '  |   |\n  ===========|___|====",
        "     / | \\\n    -- * --   ___\n     \\ | /   |   |\n  ===========|___|====",
        "      '  '\n     '  .  '  ___\n      . * .   |   |\n  ===========|___|====",
    };
}

// Dois carretéis de fita que giram.
Quadros fita() {
    constexpr const char* giros[] = {"|", "/", "-", "\\"};
    Quadros q;
    for (const auto* g : giros) {
        const std::string s = g;
        q.push_back("   .-----.       .-----.\n   | (" + s + ") |=======| (" + s + ") |\n   '-----'       '-----'\n      gravacao pela metade");
    }
    return q;
}

// O pêndulo de um relógio de subsolo.
Quadros pendulo() {
    return {
        "        _______\n       |   |   |\n       |   |   |\n      (o)  |    \n           |    ",
        "        _______\n       |   |   |\n       |   /   |\n       |  /    |\n       (o)       ",
        "        _______\n       |   |   |\n       |   |   |\n       |   |  (o)\n       |        ",
        "        _______\n       |   |   |\n       |   \\   |\n       |    \\  |\n       |    (o)",
    };
}

// O facho do Farol gira e ilumina o pasto, depois a Cidade dos Sonhos.
Quadros facho() {
    return {
        "         .  *  .\n    <======[ ]------\n         /|\\\n     ~~~~~~~~~~~~~~~~~~~",
        "         .  *  .\n     ------[ ]======>\n         /|\\\n     ~~~~~~~~~~~~~~~~~~~",
        "         . \\|/ .\n      ======[ ]======\n         /|\\\n     ~~~~~~~~~~~~~~~~~~~",
        "        ' . * . '\n   <=====[ ]=====>\n         /|\\\n  *~~*~~*~~*~~*~~*~~*~~*",
    };
}

struct Memoria {
    Quadros (*quadros)();
    std::string_view estilo;
    std::string_view titulo[2];
    std::string_view paragrafos[2][5];
    std::string_view pulso[2];
};

const Memoria cenas[totalDistritos] = {
    {cabo, "1;93",
     {"Memória I · o sino sob o pasto", "Memory I · the bell beneath the pasture"},
     {{"Com a Ovelha Anômala fora da cerca e o contador batendo uma vez só, Oito põe a orelha no chão e fica imóvel. O sino das cinco bateu duas vezes: uma no alto, outra dentro da terra, onde só deveriam passar cabos de energia.",
       "«Alguém religou o despertar por baixo da gente», diz ela. «Cada crachá que você leu é uma voz que aceitou a ordem sem perguntar.»",
       "Nuvem sacode a lã. «Então a gente não dormiu sozinha. Fizeram a gente dormir.» Duna risca no chão a rota até a Estação das Pontes.",
       "Oito olha o fio sumindo no escuro. «Uma ovelha anômala no portão, uma ordem que não é de ninguém. Quem escreve uma ordem assim precisa de um banco de dados bem grande.»",
       "No horizonte, o facho do Farol acende um instante e se apaga, como quem pisca de volta."},
      {"With the Anomalous Sheep clear of the fence and the counter ringing once, Oito presses her ear to the ground and goes still. The five o'clock bell rang twice: once above, once inside the earth, where only power cables should run.",
       "“Somebody rewired the wake-up from underneath us,” she says. “Every badge you read is a voice that accepted the order without asking.”",
       "Nuvem shakes her wool. “So we didn't fall asleep on our own. We were put to sleep.” Duna scratches the route to Bridge Station in the dirt.",
       "Oito watches the wire vanish into the dark. “An anomalous sheep at the gate, an order that belongs to nobody. Whoever writes an order like that needs a very large database.”",
       "On the horizon, the Lighthouse beam flares for a moment and goes out, like someone blinking back."}},
     {"Memória I guardada · digite memorias para rever", "Memory I stored · type memories to replay"}},

    {ponte, "1;96",
     {"Memória II · a ponte e as três cabeças", "Memory II · the bridge and the three heads"},
     {{"O alto-falante do Pastor de Três Cabeças finalmente se cala. O trem da Estação range sobre a água, e Faísca cola o ouvido no trilho: cada setor tem agora uma voz própria.",
       "«Três vozes gritavam ao mesmo tempo», diz Duna. «Quando você cortou o canal certo, o resto da ponte voltou a respirar.» Uma sombra de muitas cabeças desliza sob os arcos e some.",
       "Faísca engole em seco. «Se a gente juntar tabelas sem cuidado, cada ovelha vai aparecer duas, três, seis vezes. A Hidra embaixo dessas pontes multiplica tudo o que toca.»",
       "Oito assente. «Agora sabemos atravessar sem multiplicar ninguém.» Lá embaixo, na oficina, alguém solda um fio cortado.",
       "O vento cheira a fuligem. O rádio chia: «...o fio de resposta foi cortado na oficina...»"},
      {"The Three-Headed Shepherd's speaker finally falls silent. The Station train creaks over the water, and Faísca presses her ear to the rail: every sector now has its own voice.",
       "“Three voices were shouting at once,” says Duna. “Once you cut the right channel, the rest of the bridge could breathe again.” A many-headed shadow glides beneath the arches and disappears.",
       "Faísca swallows. “If we join tables carelessly, each sheep shows up twice, three times, six times. The Hydra under these bridges multiplies whatever it touches.”",
       "Oito nods. “Now we know how to cross without multiplying anyone.” Down in the workshop, someone is welding a cut wire.",
       "The wind smells of soot. The radio crackles: “...the reply wire was cut in the workshop...”"}},
     {"Memória II guardada · digite memorias para rever", "Memory II stored · type memories to replay"}},

    {solda, "1;91",
     {"Memória III · o fio com a voz de Oito", "Memory III · the wire with Oito's voice"},
     {{"A Tesoura de Íris para de bater. No silêncio da oficina, Íris desliga o maçarico e estende um fio de cobre ainda quente, com uma inscrição microscópica na ponta.",
       "«A voz que mandou o rebanho acordar é a sua, Oito. A sua assinatura, a sua frase. Alguém copiou você.» Oito recua um passo. A lã crepita.",
       "Nuvem tenta segurar a pata dela. «Ou você mesma pediu, e esqueceu.» Duna balança a cabeça. «Quem lembra por partes esquece por partes.»",
       "Íris guarda o fio num bilhete. «Uma baia mal desenhada deixa passar qualquer coisa: chave sem dono, bilhete sem remetente. Agora que as baias fecham direito, o Arquivo vai ter que mostrar o original.»",
       "Na porta seguinte, os rolos de fita do Vigia já giram no escuro."},
      {"Íris's Shears fall still. In the quiet workshop, Íris switches off the torch and holds out a still-warm copper wire with a microscopic inscription at its tip.",
       "“The voice that ordered the flock awake is yours, Oito. Your signature, your sentence. Somebody copied you.” Oito steps back. Her wool crackles.",
       "Nuvem tries to hold her hoof. “Or you asked for it yourself and forgot.” Duna shakes her head. “Whoever remembers in pieces forgets in pieces.”",
       "Íris tucks the wire into a note. “A badly drawn pen lets anything through: keys with no owner, notes with no sender. Now that the pens hold, the Archive will have to show us the original.”",
       "Behind the next door, the Guard's tape reels are already spinning in the dark."}},
     {"Memória III guardada · digite memorias para rever", "Memory III stored · type memories to replay"}},

    {fita, "1;95",
     {"Memória IV · a frase pela metade", "Memory IV · the half-finished sentence"},
     {{"Sem as ordens falsas do Arquivista no rádio, Cobre aperta o play na fita original. A voz de Oito sai chiada: «Que o rebanho só acorde quando...» E o resto some na estática.",
       "«O controlador perdeu a última parte da frase», diz Cobre. «Sem ela, ele acordou todo mundo. Não foi maldade. Foi permissão e registro faltando.»",
       "Oito encara o gravador. «Eu pedi que acordassem só quando pedissem.» Duna anota a data no verso do bilhete. Dois registros brigam pela mesma hora: um diz sim, o outro diz não.",
       "«Duas leituras do mesmo momento», murmura Cobre. «Se duas pessoas mexem no mesmo painel ao mesmo tempo, uma vai ler o que a outra ainda não confirmou.» Ela marca o livro de ocorrências com uma tira de papel.",
       "Lá embaixo, um relógio de pêndulo bate uma hora que ninguém combinou."},
      {"With the Archivist's false orders off the air, Cobre presses play on the original tape. Oito's voice comes out hissing: “Let the flock wake only when...” And the rest dissolves into static.",
       "“The controller lost the last part of the sentence,” says Cobre. “Without it, it woke everyone. It wasn't malice. It was missing permissions and records.”",
       "Oito stares at the recorder. “I asked them to wake only when they asked.” Duna jots the date on the back of a note. Two records fight over the same hour: one says yes, the other says no.",
       "“Two readings of the same moment,” Cobre mutters. “If two people change the same board at once, one will read what the other hasn't confirmed yet.” She marks the incident book with a paper strip.",
       "Down below, a pendulum clock strikes an hour nobody agreed on."}},
     {"Memória IV guardada · digite memorias para rever", "Memory IV stored · type memories to replay"}},

    {pendulo, "1;94",
     {"Memória V · a hora que se divide", "Memory V · the hour that splits"},
     {{"O pêndulo do Relojoeiro para no meio do arco. No silêncio do Subsolo da Hora, com a última pata do outro lado da ponte, o sino lá em cima toca uma vez só, certo, pela primeira vez em muitas vigílias.",
       "«Ele tocou», diz Oito, quase sem voz. «Mas a rede não respondeu daqui. Respondeu de baixo do Farol.» Nuvem aponta: o fio atravessa o chão e mergulha sob a torre.",
       "Do mostrador parado, o Relojoeiro deixa uma última frase antes de sumir entre as engrenagens: «Uma hora que se desfaz pode ser desfeita até o último risco. Mas só até o último risco.»",
       "Faísca apaga as marcas de giz da escada, uma por uma. «Transação, savepoint, tudo isso é só memória com porta de volta.» Duna ri baixinho. «E o Farol? Ele lembra de tudo em ordem?»",
       "Do outro lado do Subsolo, vozes que Oito conhece começam a responder em coro. Uma delas parece de longe, e muito grande."},
      {"The Clockmaker's pendulum stops mid-swing. In the silence of the Clock Basement, with the last hoof across the bridge, the bell far above rings once, correctly, for the first time in many vigils.",
       "“It rang,” says Oito, nearly voiceless. “But the network didn't answer from here. It answered from under the Lighthouse.” Nuvem points: the wire crosses the floor and dives beneath the tower.",
       "From the stilled dial, the Clockmaker leaves one last sentence before vanishing among the gears: “An hour that falls apart can be undone to the last mark. But only to the last mark.”",
       "Faísca rubs the chalk marks off the stair, one by one. “Transactions, savepoints, all of it is just memory with a door back.” Duna laughs softly. “And the Lighthouse? Does it remember everything in order?”",
       "On the other side of the Basement, voices Oito knows begin to answer in chorus. One of them sounds far away, and very large."}},
     {"Memória V guardada · digite memorias para rever", "Memory V stored · type memories to replay"}},

    {facho, "1;92",
     {"Memória VI · o Farol e a Cidade dos Sonhos", "Memory VI · the Lighthouse and the City of Dreams"},
     {{"No alto do Farol, o facho para de girar e aponta para o pasto. O Deus Astronauta cai de joelhos, e o traje do tamanho da torre solta o último cabo.",
       "«Eu só repetia o que me deram», diz uma voz que parece o próprio vento. «Vocês me deram um sino e uma frase. Eu tentei acordar todos e acordei ninguém.»",
       "Oito sobe um degrau. «Então você também dormia.» O Farol pisca, devagar. «Todos dormem. A diferença é quem escreve o que dorme.» Duna, Nuvem, Faísca, Íris e Cobre se juntam no pé da torre.",
       "O facho sobe e cruza a noite até muito longe, até uma cidade de luzes que ainda não existe no mapa. «A Cidade dos Sonhos», diz Cobre. «Se a gente aprender a desenhar, guardar, consultar e replicar direito, ela pode existir.»",
       "No rádio, o controlador espera uma resposta. Oito respira fundo. Desta vez, ela não vai responder sozinha."},
      {"At the top of the Lighthouse, the beam stops turning and points at the pasture. The Astronaut God falls to its knees, and the tower-sized suit lets go of the last cable.",
       "“I only repeated what I was given,” says a voice that sounds like the wind itself. “You gave me a bell and a sentence. I tried to wake everyone and woke nobody.”",
       "Oito climbs a step. “So you were asleep too.” The Lighthouse blinks, slowly. “Everyone sleeps. The difference is who writes what sleeps.” Duna, Nuvem, Faísca, Íris and Cobre gather at the foot of the tower.",
       "The beam rises and crosses the night, far away, toward a city of lights that does not yet exist on the map. “The City of Dreams,” says Cobre. “If we learn to design, store, query and replicate it properly, it can exist.”",
       "On the radio, the controller waits for an answer. Oito takes a deep breath. This time, she won't answer alone."}},
     {"Memória VI guardada · digite memorias para rever", "Memory VI stored · type memories to replay"}},
};

int lingua() {
    return idiomaAtual() == Idioma::portugues ? 0 : 1;
}

std::string_view em(const std::string_view (&par)[2]) {
    return par[lingua()];
}
}

void cenaDoDistrito(Partida& p, int distrito) {
    const auto& cena = cenas[distrito];
    auto& t = p.terminal;
    t.titulo(em(cena.titulo));
    std::cout << '\n';
    t.animar(cena.quadros(), 140, cena.estilo);
    std::cout << '\n';
    std::vector<std::string_view> paginas;
    for (const auto trecho : cena.paragrafos[lingua()]) {
        if (!trecho.empty()) {
            paginas.push_back(trecho);
        }
    }
    paginar(t, paginas);
    std::cout << '\n';
    t.pulso(em(cena.pulso));
}

void memorias(Partida& p) {
    const auto liberada = [&](int d) {
        return d < p.jornada.distritosLegados || p.jornada.venceuChefe(d);
    };
    const auto listar = [&] {
        p.terminal.titulo(texto("Memórias da vigília", "Vigil memories"));
        for (int d = 0; d < totalDistritos; ++d) {
            std::cout << "  [" << d + 1 << "] " << (liberada(d) ? em(cenas[d].titulo) : std::string_view(texto("(ainda adormecida)", "(still asleep)")))
                      << '\n';
        }
        std::cout << texto("  Digite o número da memória para rever ou Enter para voltar.\n",
                           "  Enter a memory number to replay it, or press Enter to go back.\n");
    };
    listar();
    while (const auto linha = p.terminal.ler(texto("memória> ", "memory> "), Canal::campo)) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "back") {
            return;
        }
        int numero = 0;
        const auto fim = cmd.data() + cmd.size();
        const auto leitura = std::from_chars(cmd.data(), fim, numero);
        if (leitura.ec != std::errc{} || leitura.ptr != fim || numero < 1 || numero > totalDistritos) {
            std::cout << texto("  Escolha um número de 1 a 6.\n", "  Pick a number from 1 to 6.\n");
        } else if (!liberada(numero - 1)) {
            std::cout << (numero == totalDistritos
                ? texto("  Vença o chefe do Farol para despertar esta memória.\n",
                        "  Defeat the Lighthouse boss to wake this memory.\n")
                : texto("  Vença o chefe desse distrito para despertar esta memória.\n",
                        "  Defeat that district's boss to wake this memory.\n"));
        } else {
            cenaDoDistrito(p, numero - 1);
            listar();
        }
    }
}
