#include "campanha/conteudo.hpp"

DistritoExtras estacaoExtras(const DistritoBase& base) {
    return {
        consultaExtra(base[0], {
            "A patrulha identificada", "Faísca precisa identificar quem já acordou e tem destino de patrulha.",
            "Depois de ligar as tabelas com JOIN, WHERE decide quais dos pares entram no resultado.",
            "Mostre setor, nome e carga de cada ovelha acordada com setor cadastrado.",
            "Selecione s.nome, o.nome e o.carga. Filtre por o.acordada.",
            "SELECT s.nome, o.nome, o.carga FROM ovelhas o\nJOIN setores s ON s.id = o.setor_id WHERE o.acordada;"
        }, {"JOIN", "WHERE"}),
        consultaExtra(base[0], {
            "Companhia por setor", "Cada ovelha que cruza a galeria precisa de uma companheira do mesmo setor.",
            "Um self join usa a mesma tabela dos dois lados, com aliases diferentes. A comparação entre IDs evita formar o mesmo par duas vezes.",
            "Mostre setor e os dois nomes de cada par do mesmo setor, com a ovelha de menor ID primeiro. Exclua quem não tem setor.",
            "Ligue ovelhas a e ovelhas b por setor_id e a.id < b.id. Ligue o setor para ler seu nome.",
            "SELECT s.nome, a.nome, b.nome FROM ovelhas a\nJOIN ovelhas b ON a.setor_id = b.setor_id AND a.id < b.id\nJOIN setores s ON s.id = a.setor_id;"
        }, {"JOIN"}),
        consultaExtra(base[1], {
            "A plataforma vazia", "Duna quer que os setores vazios continuem no mapa de embarque.",
            "A tabela escolhida para o lado esquerdo determina o que o LEFT JOIN preserva.",
            "Mostre setor e ovelha para cada associação. Se um setor estiver vazio, mostre uma linha para ele com 'vazio' na segunda coluna.",
            "Comece por setores e use COALESCE no nome vindo de ovelhas.",
            "SELECT s.nome, COALESCE(o.nome, 'vazio') FROM setores s\nLEFT JOIN ovelhas o ON o.setor_id = s.id;"
        }, {"LEFT", "COALESCE"}),
        consultaExtra(base[1], {
            "Onde ninguém responde", "«O setor pode estar cheio e, ainda assim, ninguém atender ao rádio», diz Duna.",
            "Uma condição em ON limita o que conta como correspondência. Depois, IS NULL identifica os setores sem um único par.",
            "Liste apenas o nome dos setores sem ovelhas acordadas. Inclua setores vazios.",
            "Ponha o.acordada dentro de ON e teste o.id IS NULL em WHERE.",
            "SELECT s.nome FROM setores s LEFT JOIN ovelhas o\nON o.setor_id = s.id AND o.acordada\nWHERE o.id IS NULL;"
        }, {"LEFT", "IS NULL"}),
        consultaExtra(base[2], {
            "Uma contagem por frequência", "Faísca quer, lado a lado, a ocupação e quantas vozes podem atender.",
            "COUNT(coluna) ignora NULL. FILTER restringe as linhas que entram em uma agregação específica.",
            "Mostre setor, total de ovelhas e total de acordadas para todos os setores. Setores vazios devem aparecer com dois zeros.",
            "Use LEFT JOIN e COUNT(o.id), com FILTER (WHERE o.acordada) para a terceira coluna.",
            "SELECT s.nome, COUNT(o.id), COUNT(o.id) FILTER (WHERE o.acordada)\nFROM setores s LEFT JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome;"
        }, {"GROUP BY", "FILTER"}),
        consultaExtra(base[2], {
            "O peso de cada silêncio", "«Contar vozes é um começo. Agora quero saber quanta carga elas conseguem dividir.»",
            "Você pode usar AVG e SUM no mesmo grupo. HAVING filtra pelo total calculado no grupo.",
            "Para setores com carga total superior a 100, mostre setor, carga total e carga média arredondada a duas casas. Ignore ovelhas sem setor.",
            "Use SUM(o.carga) tanto na saída quanto em HAVING, e ROUND(AVG(o.carga), 2) na última coluna.",
            "SELECT s.nome, SUM(o.carga), ROUND(AVG(o.carga), 2)\nFROM setores s JOIN ovelhas o ON o.setor_id = s.id\nGROUP BY s.id, s.nome HAVING SUM(o.carga) > 100;"
        }, {"SUM", "AVG", "HAVING"})
    };
}
