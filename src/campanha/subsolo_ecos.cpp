#include "campanha/conteudo.hpp"

DistritoExtras subsoloExtras(const DistritoBase& base) {
    return {
        estadoExtra(base[0], {
            "Dois riscos no giz", "«Quero conservar a ponte e poder voltar ao degrau logo antes do teste no sino.»",
            "SAVEPOINTs convivem na mesma transação. Voltar à marca mais recente mantém mudanças que vieram antes dela.",
            "Em uma transação, marque inicio, grave 45 na ponte, marque teste e simule 99 no sino. Volte a teste, grave 35 no sino e confirme.",
            "A volta ocorre depois de SAVEPOINT teste. Grave o 35 só depois de ROLLBACK TO teste.",
            "BEGIN;\nSAVEPOINT inicio;\nUPDATE painel SET carga=45 WHERE circuito='ponte';\nSAVEPOINT teste;\nUPDATE painel SET carga=99 WHERE circuito='sino';\nROLLBACK TO teste;\nUPDATE painel SET carga=35 WHERE circuito='sino';\nCOMMIT;"
        }, R"SQL(
SELECT (SELECT array_agg(carga ORDER BY circuito = 'sino') FROM painel)=ARRAY[45,35] AS "Confirme ponte em 45 e sino em 35";
)SQL", {"BEGIN", "SAVEPOINT", "ponte=45", "SAVEPOINT", "sino=99", "ROLLBACK", "sino=35", "COMMIT"},
        {"ROLLBACK TO"}),
        estadoExtra(base[0], {
            "A marca que desaparece", "Oito apaga o risco interno no giz. «O risco de fora ainda está lá. Podemos voltar mais um.»",
            "RELEASE SAVEPOINT descarta uma marca sem confirmar a transação. Imagine a sequência BEGIN → SAVEPOINT fora → alteração A → SAVEPOINT dentro → alteração B → RELEASE SAVEPOINT dentro. "
            "As alterações A e B continuam pendentes. ROLLBACK TO fora desfaz as duas. Depois você pode fazer outras alterações e confirmar apenas o que restou com COMMIT.",
            "Em uma transação, crie marco, grave 35 no sino, crie interno e teste 99 na ponte. Libere interno, volte a marco, grave só 50 na ponte e confirme. O sino volta a 10.",
            "Use RELEASE SAVEPOINT interno antes de ROLLBACK TO marco.",
            "BEGIN;\nSAVEPOINT marco;\nUPDATE painel SET carga=35 WHERE circuito='sino';\nSAVEPOINT interno;\nUPDATE painel SET carga=99 WHERE circuito='ponte';\nRELEASE SAVEPOINT interno;\nROLLBACK TO marco;\nUPDATE painel SET carga=50 WHERE circuito='ponte';\nCOMMIT;"
        }, R"SQL(
SELECT (SELECT array_agg(carga ORDER BY circuito = 'sino') FROM painel)=ARRAY[50,10] AS "Confirme ponte em 50 e sino de volta a 10";
)SQL", {"BEGIN", "SAVEPOINT", "sino=35", "SAVEPOINT", "ponte=99", "RELEASE", "ROLLBACK", "ponte=50", "COMMIT"},
        {"RELEASE SAVEPOINT", "ROLLBACK TO"}),
        [&] {
            auto eco = base[1];
            // Inclui setor com soma acordada exatamente 100 (barra > 100) e setor com 99 acordada + 20 dormindo (barra omitir WHERE acordada).
            eco.seedAlternativo += "INSERT INTO setores VALUES (25,'Muro'),(26,'Cais');"
                                   "INSERT INTO ovelhas VALUES (9,'Lira',25,60,'mar',true),(10,'Bruma',25,40,'nevoa',true),"
                                   "(11,'Zoe',26,99,'vento',true),(12,'Tino',26,20,'sono',false);";
            return consultaExtra(std::move(eco), {
                "Duas caixas de triagem", "Cobre separa o trabalho em duas fichas. Uma lista as ovelhas, a outra soma as cargas.",
                "Separe CTEs por vírgulas. Uma CTE posterior pode ler as anteriores.",
                "Use duas CTEs. A primeira separa ovelhas acordadas com setor. A segunda totaliza a carga por setor. Mostre nome e carga dos setores com total de pelo menos 100.",
                "Faça uma CTE patrulha e outra totais, depois use WHERE no total calculado.",
                "WITH patrulha AS (SELECT setor_id, carga FROM ovelhas WHERE acordada AND setor_id IS NOT NULL),\n totais AS (SELECT setor_id, SUM(carga) AS carga FROM patrulha GROUP BY setor_id)\nSELECT s.nome, t.carga FROM totais t JOIN setores s ON s.id=t.setor_id WHERE t.carga >= 100;"
            }, {"WITH", "SUM", "GROUP BY"});
        }(),
        investigacaoReservada(),
        consultaExtra(base[2], {
            "Uma posição para o empate", "Nuvem pegou a mesma carga de outra ovelha. «Então a gente devia dividir o mesmo lugar na chamada.»",
            "DENSE_RANK dá a mesma posição a linhas empatadas e segue sem lacunas. Os critérios dentro de OVER definem o que é empate.",
            "Mostre setor, nome da ovelha e sua posição por carga decrescente no setor. Cargas iguais devem dividir a posição. Ignore ovelhas sem setor.",
            "Use DENSE_RANK e ordene só pela carga dentro de OVER. Empates por nome quebrariam a posição compartilhada.",
            "SELECT s.nome, o.nome, DENSE_RANK() OVER (PARTITION BY s.id ORDER BY o.carga DESC)\nFROM ovelhas o JOIN setores s ON s.id=o.setor_id;"
        }, {"DENSE_RANK", "OVER", "PARTITION BY"}),
        investigacaoReservada()
    };
}
