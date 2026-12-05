#include "campanha/catalogo.hpp"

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
    return falas.at(sala);
}
