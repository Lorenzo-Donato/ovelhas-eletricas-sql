#include "campanha/conteudo.hpp"

#include <utility>

namespace {
Missao retornoDaPatrulha(Missao base) {
    // A bancada simula prazos relativos ao começo de cada transação, inclusive o limite exato.
    constexpr auto prazos = R"SQL(
CREATE VIEW prazos_patrulha AS
SELECT id AS ovelha_id, CASE WHEN id%5<>0 THEN NOW() + make_interval(mins => (id%3-1)*10) END AS vence_em
FROM ovelhas;
)SQL";
    base.seed += prazos;
    base.seedAlternativo += prazos;
    base.dados = "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)\nprazos_patrulha(ovelha_id, vence_em)";
    return consultaExtra(std::move(base), {
        "A hora de voltar", "Faísca confere o relógio da patrulha. «Chame quem já tinha de voltar, inclusive quem vence agora.»",
        "Prazos_patrulha é uma view com o ID da ovelha e a data e hora em que ela deve voltar. Faça a primeira junção para obter o setor de cada ovelha cadastrada. A segunda liga cada uma ao seu prazo. Uma ovelha sem setor fica fora na primeira etapa.\n\n"
        "NOW() devolve o instante em que a transação começou, como TIMESTAMPTZ. Todas as chamadas na mesma transação usam o mesmo instante. Use <= para incluir quem vence agora. Um prazo NULL deixa a comparação desconhecida, e WHERE só mantém resultados verdadeiros.",
        "Mostre setor, nome e carga das ovelhas acordadas com setor cadastrado e prazo de retorno vencido ou vencendo agora. Use NOW() e ignore quem não tem prazo.",
        "Junte prazos_patrulha pelo ID da ovelha e filtre por p.vence_em <= NOW(). Um prazo NULL não passa nesse filtro.",
        "SELECT s.nome, o.nome, o.carga FROM ovelhas o JOIN setores s ON s.id=o.setor_id\n"
        "JOIN prazos_patrulha p ON p.ovelha_id=o.id WHERE o.acordada AND p.vence_em <= NOW();"
    }, {"JOIN", "NOW"});
}
}

DistritoExtras estacaoExtras(const DistritoBase& base) {
    return {
        retornoDaPatrulha(base[0]),
        consultaExtra(base[0], {
            "Companhia por setor", "Cada ovelha que cruza a galeria precisa de uma companheira do mesmo setor.",
            "Um self join usa a mesma tabela dos dois lados, com aliases diferentes. Num setor com IDs 4 e 9, comparar somente setor permite (4,4), (4,9), (9,4) e (9,9). Com a.id < b.id, só (4,9) passa. Assim somem tanto a própria ovelha quanto o par invertido.",
            "Mostre setor e os dois nomes de cada par do mesmo setor, com a ovelha de menor ID primeiro. Exclua quem não tem setor.",
            "Ligue ovelhas a e ovelhas b por setor_id e a.id < b.id. Ligue o setor para ler seu nome.",
            "SELECT s.nome, a.nome, b.nome FROM ovelhas a\nJOIN ovelhas b ON a.setor_id = b.setor_id AND a.id < b.id\nJOIN setores s ON s.id = a.setor_id;"
        }, {"JOIN"}),
        consultaExtra(base[1], {
            "Onde ninguém responde", "«O setor pode estar cheio e, ainda assim, ninguém atender ao rádio», diz Duna.",
            "Ponha o teste de ovelha acordada em ON para definir quais pares contam. Um setor com ovelhas adormecidas fica com uma linha sem par, assim como um setor vazio. WHERE testa a chave da ovelha com IS NULL para encontrar esses setores. Testar uma coluna que já aceita NULL poderia confundir uma linha real com uma linha sem par.",
            "Liste apenas o nome dos setores sem ovelhas acordadas. Inclua setores vazios.",
            "Ponha o.acordada dentro de ON e teste o.id IS NULL em WHERE.",
            "SELECT s.nome FROM setores s LEFT JOIN ovelhas o\nON o.setor_id = s.id AND o.acordada\nWHERE o.id IS NULL;"
        }, {"LEFT", "IS NULL"}),
        investigacaoReservada(),
        [&] {
            auto eco = base[2];
            // Inclui um setor com soma exata de 100 (60 + 40) para barrar HAVING SUM(carga) >= 100.
            eco.seedAlternativo += "INSERT INTO setores VALUES (25,'Muro');"
                                   "INSERT INTO ovelhas VALUES (9,'Cais',25,60,'mar',true),(10,'Bruma',25,40,'nevoa',true);";
            return consultaExtra(std::move(eco), {
                "O peso de cada silêncio", "«Contar vozes é um começo. Agora quero saber quanta carga elas conseguem dividir.»",
                "SUM soma a carga de cada grupo. AVG devolve a média. Use HAVING para filtrar pelo total do grupo e ROUND(valor, 2) para arredondar a média na saída. Por exemplo, SELECT ROUND(7::numeric / 3, 2); devolve 2.33.",
                "Para setores com carga total superior a 100, mostre setor, carga total e carga média arredondada a duas casas. Ignore ovelhas sem setor.",
                "Use SUM(o.carga) tanto na saída quanto em HAVING, e ROUND(AVG(o.carga), 2) na última coluna.",
                "SELECT s.nome, SUM(o.carga), ROUND(AVG(o.carga), 2)\nFROM setores s JOIN ovelhas o ON o.setor_id = s.id\nGROUP BY s.id, s.nome HAVING SUM(o.carga) > 100;"
            }, {"SUM", "AVG", "HAVING"});
        }(),
        investigacaoReservada()
    };
}
