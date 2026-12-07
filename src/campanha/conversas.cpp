#include "campanha/catalogo.hpp"
#include "i18n/idioma.hpp"
#include "i18n/identificadores.hpp"

#include <string>

std::string_view conversa(int sala) {
    static constexpr std::array<std::string_view, totalSalas> falas{
        "Oito bate no crachá. «Se não conhece uma tabela, olha algumas linhas primeiro. Dá para usar /dados ou perguntar só por uma coluna.»",
        "Duna pisa na plataforma. «A ordem mudou depois de uma atualização. Aprendi a escrever um critério de desempate quando isso importa.»",
        "Nuvem vira a placa. «Uma lembrança que não chegou e uma lembrança vazia são coisas diferentes. A gente pode escolher como mostrar cada uma.»",
        "Faísca risca dois nomes. «Quando duas tabelas têm uma coluna nome, eu escrevo de qual delas quero ler.»",
        "Duna acena do canto. «Se eu começo a consulta pela lista que preciso preservar, fica mais fácil decidir de que lado fica o LEFT.»",
        "Faísca põe riscos no caderno. «Primeiro escolho quem entra na contagem. Depois escolho quais totais me interessam.»",
        "Íris guarda a trena. «Se toda ficha precisa ter medida, escrevo isso na tabela. Uma conta de capacidade sozinha ainda pode aceitar NULL.»",
        "Íris mostra a chave reserva. «Antes de pôr CASCADE, pergunto quem mais deve cair se essa linha sumir.»",
        "Íris para com a mão no disjuntor. «Antes de um UPDATE, faço um SELECT com o mesmo WHERE. Assim vejo exatamente as linhas que vou atingir.»",
        "Cobre limpa o rádio. «Numa atualização por conflito, escrevo de um lado a frequência que estava gravada e do outro a que acabou de chegar.»",
        "Cobre levanta a chave. «Se você entrar como vigia com SET ROLE, RESET ROLE devolve o seu papel. Dá para ver a diferença com os próprios olhos.»",
        "Cobre passa a fita. «Uma sala marcada como transação abortada pede ROLLBACK. Enquanto ela não fecha, os próximos comandos ficam esperando.»",
        "Oito aponta para o giz. «Se a volta não foi até onde você imaginava, faça um SELECT no meio da transação. Dá para conferir o que sobreviveu antes de confirmar.»",
        "Cobre abre duas gavetas. «Faço primeiro o SELECT de cada etapa. Depois dou nome a elas no WITH.»",
        "Nuvem põe todos os crachás na fila. «Na janela, cada ovelha ainda tem a sua linha. Eu olho a partição para entender quem entra no mesmo cálculo.»",
        "Íris encosta o ouvido na lente. «Olhe a linha do plano onde aparece o nome do índice. Em tabela pequena, o planejador pode preferir ler tudo.»",
        "Íris marca o estado da fita. «Um índice parcial só enxerga o seu recorte. Se a busca não diz de que lado da cerca está, a árvore não resolve sozinha.»",
        "Oito segura dois cabos. «Se a recursão não para, pergunta o que muda a cada volta. Um contador crescendo pode transformar o mesmo ponto em linhas diferentes.»"
    };
    static constexpr std::array<std::string_view, totalSalas> falasEn{
        "Oito taps the tag. “If you don't know a table, read a few rows first. Try /data or select a single column.”",
        "Duna steps onto the platform. “The order changed after an update. I learned to write down a tiebreaker when it matters.”",
        "Nuvem flips the sign. “A memory that never arrived and a blank memory are two different things.”",
        "Faísca crosses out two names. “Both tables have a name column. With sheep AS sh and sectors AS sec, sh.name gives me the sheep's name and sec.name gives me the sector's name.”",
        "Duna waves from the corner. “Start with the list you need to keep. That tells you what belongs to the left of LEFT JOIN.”",
        "Faísca makes tally marks. “First decide which sheep go into the count. Then decide which totals you want.”",
        "Íris puts away the tape measure. “If every card needs a measurement, say so in the table. A CHECK on capacity alone can allow NULL.”",
        "Íris shows you a spare key. “Before adding CASCADE, I ask what else should go if this row disappears.”",
        "Íris holds the breaker. “Before UPDATE, I run a SELECT with the same WHERE. That shows exactly which rows I'll reach.”",
        "Cobre cleans the radio. “In an upsert, I keep the recorded frequency and the one that just arrived separate.”",
        "Cobre holds up the key. “If you become vigia with SET ROLE, RESET ROLE gives you your role back. Try both views of the archive.”",
        "Cobre passes the tape. “An aborted transaction needs ROLLBACK. Later commands only work after you deal with it.”",
        "Oito points at the chalk mark. “Run a SELECT before COMMIT to see exactly what survived the trip back.”",
        "Cobre opens two drawers. “Run each SELECT by itself first. Once they work, give them names in WITH.”",
        "Nuvem lines up the tags. “Every sheep still has a row in a window. The partition tells you who shares the calculation.”",
        "Íris leans toward the lens. “Look for the index name in the plan. A small table can be cheaper to read all at once.”",
        "Íris marks the tape. “A partial index only sees its slice. The query needs to describe that slice, too.”",
        "Oito holds two wires. “If the recursion won't stop, ask what changes each time. A growing counter can make the same node look like a new row.”"
    };
    if (fazParteDeExpansao(sala)) {
        return licao({sala, Grau::vigilia}).dica;
    }
    if (idiomaAtual() == Idioma::portugues) {
        return falas.at(sala);
    }
    // As falas inglesas citam tabelas e colunas; elas usam os nomes do esquema em inglês.
    static const auto traduzidas = [] {
        std::array<std::string, totalSalas> lista;
        for (int i = 0; i < totalSalas; ++i) {
            lista[i] = textoEmIngles(falasEn[i]);
        }
        return lista;
    }();
    return traduzidas.at(sala);
}
