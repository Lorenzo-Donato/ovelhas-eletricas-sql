#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase estacaoBase() {
    return {
    Missao {
        "Duas placas para cada lugar", "INNER JOIN / chaves", "Faísca",
        "«Os crachás guardam número, as placas guardam nome. Como eu descubro quem pegou a linha da Antena?»",
        "JOIN combina linhas de duas tabelas. ON define como elas correspondem. setores.id identifica um setor. A coluna ovelhas.setor_id aponta para esse identificador. Um INNER JOIN mantém pares que correspondem.",
        "Mostre o nome de cada ovelha com setor cadastrado e o nome do setor correspondente. Use JOIN para ligar as duas tabelas.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Use o como alias de ovelhas e s como alias de setores. A correspondência é o.setor_id = s.id. Selecione o.nome e s.nome.",
        "SELECT o.nome, s.nome FROM ovelhas AS o\nJOIN setores AS s ON o.setor_id = s.id;",
        rebanho, outroRebanho, "",
        "As placas voltam a piscar em sincronia. Faísca nota que Duna sumiu do painel.",
        true, false, {"JOIN"}
    },
    Missao {
        "A ovelha fora da rota", "LEFT JOIN / COALESCE", "Duna",
        "Duna aparece de trás de uma pilastra. «No mapa eu desapareci. Posso continuar na lista enquanto meu setor está em branco?»",
        "LEFT JOIN preserva todas as linhas da tabela à esquerda. Quando falta uma correspondência à direita, as colunas da direita recebem NULL.",
        "Mostre o nome de todas as ovelhas e seu setor. Exiba 'sem setor' quando não houver correspondência. Use LEFT JOIN.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Ponha ovelhas à esquerda do JOIN e aplique COALESCE a s.nome na lista de colunas.",
        "SELECT o.nome, COALESCE(s.nome, 'sem setor')\nFROM ovelhas AS o LEFT JOIN setores AS s ON o.setor_id = s.id;",
        rebanho, outroRebanho, "",
        "A lâmpada de Duna pisca na margem do painel. Ela decide ajudar na contagem.",
        true, false, {"LEFT"}
    },
    Missao {
        "Onde o sino faz eco", "GROUP BY / COUNT / HAVING", "Faísca",
        "«Com duas vozes ou mais dá para ouvir o sino do outro lado. Onde nós temos gente suficiente?»",
        "GROUP BY reúne linhas com a mesma chave. COUNT(*) conta as linhas de cada grupo. HAVING filtra os grupos depois da agregação. WHERE pode filtrar as linhas antes de agrupá-las.",
        "Mostre o nome e a contagem de ovelhas dos setores que têm pelo menos duas. Use GROUP BY e HAVING; deixe de fora ovelhas sem setor.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Junte as tabelas, agrupe por s.id e s.nome e use HAVING COUNT(*) >= 2.",
        "SELECT s.nome, COUNT(*) AS total\nFROM setores AS s JOIN ovelhas AS o ON o.setor_id = s.id\nGROUP BY s.id, s.nome\nHAVING COUNT(*) >= 2;",
        rebanho, outroRebanho, "",
        "Faísca grava o eco de cada grupo. Ao ouvir os registros juntos, ela identifica um clique vindo da oficina.",
        true, false, {"GROUP BY", "HAVING", "COUNT"}
    }
    };
}
