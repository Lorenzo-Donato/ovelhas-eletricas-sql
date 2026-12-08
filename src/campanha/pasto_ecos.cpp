#include "campanha/conteudo.hpp"

#include <utility>

namespace {
// A sala A ainda não ensinou WHERE: o Eco tira repetições do resultado, sem filtrar linhas.
Missao setoresAcordados(Missao base) {
    return consultaExtra(std::move(base), {
        "Quem responde de cada setor", "Oito liga o rádio. «Não preciso de cada ovelha. Só quero saber de quais setores vem alguma voz.»",
        "DISTINCT logo depois de SELECT descarta as linhas repetidas do resultado. Cada combinação das colunas escolhidas aparece uma vez só, e um NULL também conta como um valor.",
        "Mostre cada setor_id do rebanho uma única vez, inclusive o setor ausente. A ordem fica a seu critério.",
        "Escreva SELECT DISTINCT setor_id FROM ovelhas;.",
        "SELECT DISTINCT setor_id FROM ovelhas;"
    }, {"DISTINCT"});
}

Missao bilhetesDaLinha(Missao base) {
    constexpr auto bilhetes = R"SQL(
CREATE VIEW bilhetes_trem AS
SELECT nome, carga, 'T' || (id%3) || '-' || id AS bilhete FROM ovelhas;
)SQL";
    base.seed += bilhetes;
    base.seedAlternativo += bilhetes;
    base.dados = "bilhetes_trem(nome, carga, bilhete)";
    return consultaExtra(std::move(base), {
        "O trem do meio", "«Hoje só sai a linha T1. As baterias quase vazias ficam no posto, e as cheias demais vão no vagão de carga.»",
        "LIKE compara um texto com um padrão: % aceita qualquer sequência de caracteres e _ aceita exatamente um. BETWEEN inclui os dois limites. AND exige que as duas condições sejam verdadeiras.",
        "Mostre nome e carga de quem tem bilhete da linha T1 (começa com 'T1-') e carga de 40 a 94 inclusive. Ordene da maior carga à menor e desempate pelo nome crescente.",
        "Combine bilhete LIKE 'T1-%' com carga BETWEEN 40 AND 94, depois ordene por carga DESC, nome.",
        "SELECT nome, carga FROM bilhetes_trem\nWHERE bilhete LIKE 'T1-%' AND carga BETWEEN 40 AND 94\nORDER BY carga DESC, nome;"
    }, {"LIKE", "BETWEEN"}, true);
}

// A conta com uma data ausente também fica ausente; só IS NULL a encontra.
Missao revisaoAusente(Missao base) {
    constexpr auto agenda = R"SQL(
CREATE VIEW agenda_revisoes AS
SELECT nome, carga, CASE WHEN id%4<>0 THEN DATE '2142-05-18' + (id%3-1) END AS dia_revisao
FROM ovelhas;
)SQL";
    base.seed += agenda;
    base.seedAlternativo += agenda;
    base.dados = "agenda_revisoes(nome, carga, dia_revisao)";
    return consultaExtra(std::move(base), {
        "A revisão que não existe", "Oito abre o calendário de revisões. «Cada uma volta uma semana depois. E quem nunca foi marcada?»",
        "Somar um inteiro a uma DATE avança esse número de dias. Mas qualquer conta com NULL dá NULL, e dia_revisao = NULL nunca é verdadeiro, nem para as linhas sem data. Para perguntar pela ausência, use IS NULL.",
        "Na agenda, mostre nome, o dia da revisão seguinte (sete dias depois de dia_revisao) e, por último, um booleano que diga se a revisão nunca foi marcada. Inclua todas as linhas.",
        "Use dia_revisao + 7 e dia_revisao IS NULL como segunda e terceira expressões do SELECT.",
        "SELECT nome, dia_revisao + 7 AS proxima_revisao, dia_revisao IS NULL AS sem_agenda FROM agenda_revisoes;"
    }, {"IS NULL"});
}

Missao sonhosEmBranco(Missao base) {
    base.seed += "UPDATE ovelhas SET sonho = '   ' WHERE id = 3;";
    base.seedAlternativo += "UPDATE ovelhas SET sonho = '' WHERE id = 2;";
    base.dados = "ovelhas(id, nome, setor_id, carga, sonho, acordada). Há sonhos NULL, vazios e preenchidos.";
    return consultaExtra(base, {
        "O espaço de um sonho", "«A fita tinha três espaços. Eu li como se fosse alguma coisa», diz Nuvem.",
        "BTRIM retira espaços das pontas. NULLIF(a, b) devolve NULL se os valores forem iguais. Aplique COALESCE depois.",
        "Mostre nome e sonho normalizado de todo o rebanho. Exiba 'sem registro' para NULL, texto vazio ou só espaços.",
        "A ordem das funções acompanha o tratamento: limpar, comparar com texto vazio e preencher.",
        "SELECT nome, COALESCE(NULLIF(BTRIM(sonho), ''), 'sem registro') FROM ovelhas;"
    }, {"COALESCE", "NULLIF", "BTRIM"});
}
}

DistritoExtras pastoExtras(const DistritoBase& base) {
    return {
        setoresAcordados(base[0]),
        consultaExtra(base[0], {
            "Duas filas para o primeiro trem", "«A Duna quer colar etiquetas nos crachás. Toda carga de 80 ou mais vai na fila prioritária.»",
            "CASE testa condições em ordem e devolve o primeiro valor aplicável. ELSE cobre os casos restantes.",
            "Mostre nome, carga e uma etiqueta 'prioridade' para carga de pelo menos 80 ou 'rotina' nos demais casos.",
            "Use CASE WHEN carga >= 80 THEN ... ELSE ... END depois das duas primeiras colunas.",
            "SELECT nome, carga, CASE WHEN carga >= 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;"
        }, {"CASE"}),
        bilhetesDaLinha(base[1]),
        consultaExtra(base[1], {
            "Um assento a mais", "«Se duas baterias empatarem na última vaga, as duas vão. A ponte aguenta.»",
            "FETCH FIRST com WITH TIES mantém todas as linhas empatadas no último lugar. O empate usa o ORDER BY da mesma etapa da consulta.",
            "Mostre nome e carga das duas maiores posições por carga e inclua empates na segunda posição. Ordene a saída por carga decrescente e depois nome crescente.",
            "Use uma subconsulta que ordena só por carga e aplica FETCH FIRST 2 ROWS WITH TIES. Desempate pelo nome do lado de fora.",
            "SELECT nome, carga FROM (\n  SELECT nome, carga FROM ovelhas ORDER BY carga DESC FETCH FIRST 2 ROWS WITH TIES\n) vagas ORDER BY carga DESC, nome;"
        }, {"ORDER BY", "FETCH FIRST", "WITH TIES"}, true),
        revisaoAusente(base[2]),
        sonhosEmBranco(base[2])
    };
}
