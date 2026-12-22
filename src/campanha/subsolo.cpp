#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase subsoloBase() {
    return {
    Missao {
        "Marca na escada", "TCL / SAVEPOINT / ROLLBACK TO", "Oito",
        "«Se eu errar a ponte de novo, preciso voltar até o degrau anterior. A carga do sino já está certa.»",
        "SAVEPOINT marca um ponto dentro da transação. ROLLBACK TO SAVEPOINT desfaz as operações posteriores à marca e mantém a transação aberta para COMMIT.",
        "Numa única transação, mude o sino para 35. Marque um SAVEPOINT, teste 99 na ponte e volte à marca. Confirme a mudança do sino com COMMIT mantendo a ponte em 20. Rode /checar.",
        "painel(circuito, carga)\nO sino começa em 10 e a ponte em 20.",
        "Use BEGIN e ajuste o sino. Marque SAVEPOINT teste, faça o teste da ponte, volte com ROLLBACK TO teste e confirme com COMMIT.",
        "BEGIN;\nUPDATE painel SET carga = 35 WHERE circuito = 'sino';\nSAVEPOINT teste;\nUPDATE painel SET carga = 99 WHERE circuito = 'ponte';\nROLLBACK TO SAVEPOINT teste;\nCOMMIT;",
        painel, "", R"SQL(
SELECT EXISTS (SELECT FROM painel WHERE circuito='sino' AND carga=35) AS "Mantenha 35 no sino",
       EXISTS (SELECT FROM painel WHERE circuito='ponte' AND carga=20) AS "Preserve a ponte em 20",
       (SELECT count(*) FROM painel) = 2 AS "Preserve os dois circuitos";
)SQL",
        "Oito risca o degrau com giz. O caminho agora fica legível até de olhos fechados.",
        false, false, {"SAVEPOINT", "ROLLBACK TO"}, {"BEGIN", "sino=35", "SAVEPOINT", "ponte=99", "ROLLBACK", "COMMIT"}, std::nullopt, true,
        nullptr, PainelPedagogico::circuitos, std::nullopt,
        "Na sala L você praticou BEGIN, ROLLBACK e COMMIT sobre o painel inteiro. Aqui a ideia é a mesma, com um degrau intermediário: "
        "faça BEGIN, ajuste o sino para 35, marque um SAVEPOINT, simule 99 na ponte, volte à marca com ROLLBACK TO e confirme o bloco com COMMIT (use /editor se preferir enviar tudo junto e depois /checar).",
        "SAVEPOINT cria um ponto de retorno dentro da transação aberta: ROLLBACK TO desfaz somente o teste ponte=99, deixando sino=35 pronto para o COMMIT."
    },
    Missao {
        "A patrulha em duas etapas", "CTE / WITH", "Cobre",
        "«Separe quem está acordada. Depois me dê só os setores dessa patrulha e a soma das baterias.»",
        "CTE significa Common Table Expression, ou expressão de tabela comum. WITH nome AS (...) dá um nome a um resultado intermediário. O SELECT seguinte pode ler esse resultado em FROM, como se fosse uma tabela disponível só nesta instrução. Aqui, a primeira etapa monta a lista da patrulha; a segunda usa essa lista para somar a carga por setor. Dar um nome a cada etapa deixa explícito o que cada linha representa e permite conferir a patrulha antes de conferir a soma. A ficha 20 do Caderno SQL tem um exemplo executável.",
        "Use uma CTE para selecionar as ovelhas acordadas. Na consulta principal, mostre o nome dos setores que têm pelo menos uma delas e a soma de sua carga. Ignore ovelhas sem setor.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Na CTE, selecione setor_id e carga com WHERE acordada. Na consulta principal, use JOIN e SUM(carga).",
        "WITH patrulha AS (\n    SELECT setor_id, carga FROM ovelhas WHERE acordada\n)\nSELECT s.nome, SUM(p.carga)\nFROM patrulha p JOIN setores s ON s.id = p.setor_id\nGROUP BY s.id, s.nome;",
        rebanho, outroRebanho, "",
        "O rádio anuncia as reservas por setor. Há energia suficiente para reler a vigília inteira.",
        true, false, {"WITH", "SUM"}
    },
    Missao {
        "Fila sob a mesma lua", "Funções de janela / ROW_NUMBER / OVER", "Nuvem",
        "«Cada setor quer uma fila própria para recarregar. Pode numerar os crachás sem juntar ninguém numa linha só?»",
        "Uma função de janela calcula um valor para cada linha. OVER define a janela. PARTITION BY separa as filas, e ORDER BY dentro de OVER determina o lugar de cada linha em sua fila.",
        "Para cada ovelha com setor, mostre nome do setor, nome da ovelha e sua posição. Numere com ROW_NUMBER do maior para o menor em carga, desempatando pelo nome crescente. A ordem final das linhas é livre.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Use ROW_NUMBER() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.nome), depois de ligar ovelhas a setores.",
        "SELECT s.nome, o.nome,\n       ROW_NUMBER() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.nome)\nFROM ovelhas o JOIN setores s ON s.id = o.setor_id;",
        rebanho,
        // Inclui empates de carga no mesmo setor (94 em Bela/Alba com ordem de id inversa ao nome,
        // e 81 em Iris/Zara) para testar o desempate em O Vigília e DENSE_RANK vs RANK em O Eco.
        std::string(outroRebanho)
            + "INSERT INTO ovelhas VALUES (9,'Alba',12,94,'brisa',true),(10,'Zara',12,81,'arco',true);",
        "",
        "Nuvem ganha o primeiro lugar na fila de recarga. Ela troca sua vez com Lua e rasura as duas plaquinhas à mão.",
        true, false, {"ROW_NUMBER", "OVER", "PARTITION BY"}
    }
    };
}
