#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase pastoBase() {
    return {
    Missao {
        "O censo das 05h", "SELECT", "Oito",
        "Oito empurra você com o focinho. «Todo mundo dormiu na mesma hora. Leia as plaquinhas antes que elas apaguem.»",
        "Uma tabela organiza dados em linhas e colunas. Cada linha de ovelhas descreve um animal. SELECT escolhe as colunas. FROM indica de qual tabela elas vêm.",
        "Mostre o nome e a carga de todas as ovelhas, nessa ordem de colunas. A ordem das linhas é livre.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "Ponha uma vírgula entre nome e carga. Um ponto e vírgula pode encerrar o comando.",
        "SELECT nome, carga FROM ovelhas;",
        rebanho, outroRebanho, "",
        "Oito conta seis crachás. «Ainda estamos todos aqui.» O primeiro poste acende.",
        true, false, {},
        {},
        Preencher{{"SELECT ", " FROM ", ";"}, {"colunas", "tabela"}}
    },
    Missao {
        "Carga para atravessar", "WHERE / ORDER BY / LIMIT", "Oito",
        "«A ponte tem energia para duas viagens. Quero mandar as baterias mais carregadas primeiro.»",
        "WHERE mantém apenas linhas que satisfazem uma condição (como carga >= 80). ORDER BY define a sequência de saída; DESC ordena do maior para o menor, ASC é a ordem crescente padrão, e uma vírgula define o critério de desempate. LIMIT limita o número de linhas depois da ordenação.",
        "Mostre nome e carga das duas ovelhas com maior carga entre as que têm pelo menos 80. Ordene por carga decrescente e, em caso de empate, por nome crescente.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "Use carga >= 80. Separe os dois critérios de ordenação com uma vírgula. ASC é a ordem crescente padrão.",
        "SELECT nome, carga FROM ovelhas\nWHERE carga >= 80\nORDER BY carga DESC, nome ASC\nLIMIT 2;",
        rebanho, std::string(outroRebanho) + "UPDATE ovelhas SET carga = CASE WHEN id = 2 THEN 80 ELSE 79 END;", "",
        "Duna cruza a ponte. Um segundo par de pegadas aparece na fuligem.",
        true, true, {"WHERE", "ORDER BY", "LIMIT"}, {},
        Preencher{{"SELECT nome, carga FROM ovelhas\nWHERE ", "\nORDER BY ", "\nLIMIT ", ";"}, {"condição", "ordenação", "limite"}}
    },
    Missao {
        "O sonho sem nome", "NULL / IS NULL / COALESCE", "Nuvem",
        "«No meu crachá, o sonho está em branco. Isso quer dizer que eu parei de sonhar?»",
        "NULL representa um valor ausente ou desconhecido. Use IS NULL no filtro: sonho = NULL resulta em desconhecido e não passa em WHERE. COALESCE(sonho, 'sem registro') substitui NULL por um rótulo na saída sem alterar o dado guardado.",
        "Liste nome e o texto 'sem registro' para as ovelhas cujo sonho é NULL. Use IS NULL e mostre o rótulo com COALESCE.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "COALESCE(sonho, 'sem registro') pode ser a segunda coluna do SELECT. Use a coluna sonho original na condição WHERE.",
        "SELECT nome, COALESCE(sonho, 'sem registro') AS relato\nFROM ovelhas\nWHERE sonho IS NULL;",
        rebanho, std::string(outroRebanho) + "UPDATE ovelhas SET sonho = '' WHERE id = 7;", "",
        "Nuvem guarda a plaquinha virada para cima. «Então ainda posso contar o que vi.»",
        true, false, {"COALESCE", "IS NULL"}, {},
        Preencher{{"SELECT nome, ", "\nFROM ovelhas\nWHERE ", ";"}, {"expressão para o relato", "condição do filtro"}}
    }
    };
}
