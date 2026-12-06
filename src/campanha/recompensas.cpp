#include "campanha/conteudo.hpp"

#include <array>

namespace {
struct Recompensa {
    std::string_view pt;
    std::string_view en;
};

// O fecho de cada Eco e Aurora, na ordem das salas: {Eco, Aurora}.
constexpr std::array<std::array<Recompensa, 2>, totalSalas> extras{{
    {{{"Oito tira as pilhas emprestadas. «Cinco a mais e ninguém afunda na ponte. Bom saber.»",
       "Oito unclips the borrowed batteries. “Five more and nobody sinks on the bridge. Good to know.”"},
      {"Duna cola a última etiqueta. A fila prioritária se forma sem empurrões.",
       "Duna sticks on the last label. The priority line forms without any shoving."}}},
    {{{"Três ovelhas do meio sobem no trem. As de bateria cheia acenam da janela.",
       "Three sheep from the middle board the train. The fully charged ones wave from the window."},
      {"As duas empatadas sobem juntas. A ponte range, mas aguenta, como Oito disse.",
       "Both tied sheep climb aboard together. The bridge creaks but holds, just as Oito said."}}},
    {{{"Nuvem lê a lista em voz alta. Quem perdeu o sonho ganha um 'sem registro' e um lugar na fila.",
       "Nuvem reads the list aloud. Whoever lost a dream gets a 'no record' and a place in line."},
      {"Os três espaços somem da fita. Nuvem ri baixinho. «Então era só silêncio.»",
       "The three spaces vanish from the tape. Nuvem laughs quietly. “So it was only silence.”"}}},
    {{{"Faísca pendura a lista da patrulha na galeria. Cada nome agora tem um destino.",
       "Faísca pins the patrol list in the gallery. Every name has a destination now."},
      {"Os pares atravessam a galeria lado a lado. Ninguém aparece duas vezes na lista.",
       "The pairs cross the gallery side by side. Nobody appears on the list twice."}}},
    {{{"A plataforma vazia volta ao painel de embarque. Duna pendura uma lanterna nela, só por garantia.",
       "The empty platform returns to the boarding board. Duna hangs a lantern there, just in case."},
      {"Duna marca os setores mudos no mapa. «É ali que o primeiro aviso precisa chegar.»",
       "Duna marks the silent sectors on the map. “That's where the first warning has to go.”"}}},
    {{{"Faísca põe as duas contagens lado a lado. Os zeros dos setores vazios também entram no caderno.",
       "Faísca sets the two counts side by side. The empty sectors' zeros go into the notebook too."},
      {"Faísca reparte as baterias entre os setores mais fortes. O sino ganha fôlego para mais uma batida.",
       "Faísca shares the batteries among the strongest sectors. The bell gets breath for one more strike."}}},
    {{{"Íris larga o lápis. As baias novas já nascem abertas, sem ninguém precisar lembrar.",
       "Íris puts down her pencil. New pens start open without anyone having to remember."},
      {"A placa de vagas muda sozinha quando uma ovelha entra. Íris finge que não está orgulhosa.",
       "The vacancy sign changes by itself when a sheep walks in. Íris pretends not to be proud."}}},
    {{{"Íris desmonta uma baia de teste. Os bilhetes dela saem junto, sem deixar papel solto.",
       "Íris takes down a test pen. Its notes go with it, leaving no loose paper behind."},
      {"As fichas antigas passam na revisão. A regra que valia só para as novas agora vale para todas.",
       "The old cards pass review. The rule that covered only new ones now covers them all."}}},
    {{{"O terminal da oficina para de piscar. Só as leituras reconhecidas entraram no inventário.",
       "The workshop terminal stops blinking. Only the readings it recognized made it into the inventory."},
      {"O inventário fecha com o turno. O simulado sai da lista, e o Farol continua no lugar.",
       "The inventory closes with the shift. The simulation leaves the list, and the Lighthouse stays put."}}},
    {{{"A antena sobe sete pontos, e o sino entra no ar pela primeira vez. Cobre ajusta o fone.",
       "The antenna climbs seven points, and the bell goes on the air for the first time. Cobre adjusts the headset."},
      {"A fita antiga tenta baixar o Farol e não consegue. Cobre guarda a fita na gaveta das curiosidades.",
       "The old tape tries to lower the Lighthouse and fails. Cobre files it in the drawer of curiosities."}}},
    {{{"O vigia conta os números das ocorrências sem ler uma palavra delas. Cobre tampa a tinta.",
       "The guard counts the incident numbers without reading a word of them. Cobre caps the ink."},
      {"O painel público acende na entrada do Arquivo. O livro continua trancado atrás do balcão.",
       "The public board lights up at the Archive door. The book stays locked behind the counter."}}},
    {{{"O pico simulado passa sem deixar marca. Só a ponte ficou com o ajuste real.",
       "The simulated spike passes without a trace. Only the bridge keeps the real adjustment."},
      {"Cobre assina a decisão com o painel inteiro à vista. Nenhum número mudou enquanto ela lia.",
       "Cobre signs off with the whole board in view. No number changed while she was reading."}}},
    {{{"O teste no sino some, e a ponte continua firme no 45. Oito sopra o pó de giz.",
       "The bell test vanishes, and the bridge stays steady at 45. Oito blows away the chalk dust."},
      {"Só o risco de fora sobrou no chão. A ponte acende em 50, e o resto volta ao que era.",
       "Only the outer mark is left on the floor. The bridge lights up at 50, and the rest goes back to how it was."}}},
    {{{"As duas caixas de triagem se esvaziam na mesa. Cobre só precisou olhar a segunda.",
       "Both sorting trays empty onto the desk. Cobre only had to look at the second one."},
      {"Cobre manda o aviso para os setores acima da média. As baterias começam a trocar de mão.",
       "Cobre sends the notice to the sectors above average. Batteries start changing hands."}}},
    {{{"Nuvem e a outra ovelha dividem o mesmo número na chamada. Nenhuma das duas reclama.",
       "Nuvem and the other sheep share the same number at roll call. Neither one complains."},
      {"A tomada mostra quanto já passou por ela. Cada ovelha sabe quanta energia encontrou ao chegar.",
       "The socket shows how much has already flowed through it. Each sheep knows how much charge was there when she arrived."}}},
    {{{"Íris compara os dois planos e anota as duas direções do índice no caderno.",
       "Íris compares the two plans and writes both index directions in her notebook."},
      {"Íris risca uma viagem do roteiro. O índice já traz o id que a consulta pedia.",
       "Íris crosses one trip off the route. The index already carries the id the query needed."}}},
    {{{"O filtro do rádio aceita a origem em maiúsculas. Íris deixa o índice cuidando só dos sinais lidos.",
       "The radio filter accepts the origin in capitals. Íris leaves the index watching only the read signals."},
      {"A fresta do setor sete se abre. Íris acha as pendências da antena sem varrer o setor inteiro.",
       "The sector seven slot opens. Íris finds the antenna's pending signals without sweeping the whole sector."}}},
    {{{"Oito liga primeiro para quem está a um salto. O Farol começa a ouvir respostas em ordem.",
       "Oito calls the one-hop points first. The Lighthouse starts hearing answers in order."},
      {"Oito conta os cabos que levaram a voz. Alguns pontos têm mais de um caminho de volta para casa.",
       "Oito counts the cables that carried the voice. Some points have more than one way home."}}},
}};

constexpr std::array<Recompensa, totalQueries> queries{{
    {"Oito confere a lista: cada bilhete fechado aparece só para quem o escreveu. O pasto pode conversar sem medo.",
     "Oito checks the list: each sealed note shows up only for its author. The pasture can talk without worry."},
    {"Cobre marca o ponto exato na fita. Na próxima volta, o carretel começa ali, sem repetir nem pular recado.",
     "Cobre marks the exact spot on the tape. Next time, the reel starts right there, without repeating or skipping a message."},
    {"O painel acende uma linha para cada caixa, até a vazia. Íris deixa o zero bem à vista.",
     "The board lights a row for every box, even the empty one. Íris leaves the zero in plain sight."},
    {"Nuvem encontra uma voz que fala de ponte e de carga. O rádio para de chiar por um instante.",
     "Nuvem finds a voice that talks about bridges and charge. The radio stops crackling for a moment."},
    {"Duna desenha as amizades nos dois sentidos. Um nome novo aparece a dois passos do Farol.",
     "Duna draws the friendships both ways. A new name appears two steps from the Lighthouse."},
    {"Nuvem apaga a marcação antiga. Fica só a revisão que chegou por último, mesmo com a hora empatada.",
     "Nuvem erases the old mark. Only the latest review remains, even with the tied timestamp."},
    {"Íris fecha a cota do turno. As duas passadas no mesmo cartão contaram uma vez só.",
     "Íris closes the shift's quota. The two passes on the same card counted once."},
    {"Oito lê o painel no rádio de uma vez só. Os totais batem, e ninguém foi contado duas vezes.",
     "Oito reads the board over the radio in one go. The totals match, and nobody was counted twice."},
    {"A etiqueta sai limpa da fuligem: duas letras, três números. Íris joga fora a poeira do scanner.",
     "The tag comes out of the soot clean: two letters, three digits. Íris throws away the scanner dust."},
    {"A régua de Duna mostra quatro e meio, não quatro. Ninguém fica no escuro.",
     "Duna's ruler shows four and a half, not four. Nobody is left in the dark."},
    {"As horas silenciosas aparecem na fita com um zero. Cobre circula cada uma a lápis.",
     "The silent hours show up on the tape as zeros. Cobre circles each one in pencil."},
    {"Nuvem tira do prego só os avisos que os dois rádios ouviram e que ainda estão abertos.",
     "Nuvem takes off the nail only the alerts both radios heard that are still open."},
    {"Íris escreve 'subtotal' numa célula e 'origem desconhecida' na outra. A folha finalmente faz sentido.",
     "Íris writes 'subtotal' in one cell and 'unknown origin' in the other. The sheet finally makes sense."},
    {"O salto no mostrador ganha contexto. Cobre vê a diferença e a média lado a lado.",
     "The jump on the dial gets context. Cobre sees the difference and the average side by side."},
    {"As três placas ficam lado a lado no balcão, a primeira à frente. Íris já sabe qual guardar.",
     "The three plates sit side by side on the counter, the first one in front. Íris knows which one to keep."},
}};
}

std::string_view recompensaPropria(LicaoId id, bool ingles) {
    const Recompensa* r = nullptr;
    if (fazParteDeQueries(id.sala)) {
        r = &queries.at(static_cast<std::size_t>(id.sala - totalSalas));
    } else if (id.grau != Grau::vigilia) {
        r = &extras.at(static_cast<std::size_t>(id.sala)).at(static_cast<std::size_t>(id.grau) - 1);
    }
    return r == nullptr ? std::string_view{} : ingles ? r->en : r->pt;
}
