#include "campanha/conteudo.hpp"

#include <utility>

namespace {
Missao revisaoDoDia(Missao base) {
    constexpr auto agenda = R"SQL(
CREATE VIEW agenda_revisoes AS
SELECT nome, carga, CASE WHEN id%4<>0 THEN DATE '2142-05-18' + (id%3-1) END AS dia_revisao
FROM ovelhas;
)SQL";
    base.seed += agenda;
    base.seedAlternativo += agenda;
    base.dados = "agenda_revisoes(nome, carga, dia_revisao)";
    // A sala A ainda não ensinou WHERE: o Eco calcula datas no SELECT, sem filtrar linhas.
    auto missao = consultaExtra(std::move(base), {
        "A próxima revisão", "Oito abre o calendário de revisões. «Cada uma volta uma semana depois. Quero ver a data seguinte ao lado da pilha emprestada.»",
        "Uma view é uma consulta guardada com um nome. Você lê suas colunas com SELECT e põe o nome da view em FROM, como faria com uma tabela. "
        "Nesta missão, agenda_revisoes reúne nome, carga e dia_revisao. Use /dados agenda_revisoes para inspecioná-la.\n\n"
        "O SELECT calcula expressões para a saída sem mudar os dados. AS dá um nome à coluna calculada. DATE é uma data do calendário. Somar um inteiro a uma DATE avança esse número de dias. Uma data NULL continua NULL.\n\n"
        "Experimente esta consulta.\nSELECT 20 + 2 AS teste, DATE '2142-05-18' + 3 AS retorno;\n"
        "O resultado tem teste = 22 e retorno = 2142-05-21.",
        "Consulte a view agenda_revisoes. Para cada linha, mostre nome, a carga somada a 5 e a data que fica sete dias depois de dia_revisao, nessa ordem.",
        "Comece pelo nome da view em FROM. No SELECT, mantenha nome e some os números pedidos a carga e dia_revisao. Você pode nomear os resultados com AS.",
        "SELECT nome, carga + 5 AS carga_prevista, dia_revisao + 7 AS proxima_revisao FROM agenda_revisoes;"
    }, {});
    missao.exemploDidatico = "SELECT 20 + 2 AS teste, DATE '2142-05-18' + 3 AS retorno;\n"
                             "Um cálculo produz 22. O outro produz 2142-05-21.";
    missao.explicacaoDoModelo = "FROM escolhe a agenda com a data de revisão. SELECT devolve nome, soma 5 à carga e soma sete dias à data. "
                                "AS dá nomes às duas colunas calculadas. O resultado conserva uma linha por registro da agenda.";
    return missao;
}

Missao assentoAMais(Missao base) {
    auto missao = consultaExtra(std::move(base), {
        "Um assento a mais", "«Se duas baterias empatarem na última vaga, as duas vão. A ponte aguenta.»",
        "FETCH FIRST 1 ROW WITH TIES mantém todas as linhas empatadas com a primeira segundo o ORDER BY da mesma consulta. Se as cargas forem 9, 9 e 7, ordenar só por carga decrescente mantém as duas de carga 9. Se incluir o nome no ORDER BY interno, nomes diferentes quebram esse empate.\n\n"
        "Uma subconsulta no FROM (tabela derivada) fica entre parênteses e exige um alias, como FROM (SELECT ...) AS vagas. A consulta de fora ordena as vagas escolhidas sem mudar quais linhas passaram no corte.\n\n"
        "Experimente esta consulta independente:\n"
        "SELECT nome, carga FROM (\n"
        "  SELECT nome, carga FROM (VALUES ('Lume', 9), ('Duna', 9), ('Nuvem', 7)) AS t(nome, carga)\n"
        "  ORDER BY carga DESC FETCH FIRST 1 ROW WITH TIES\n"
        ") AS vagas ORDER BY carga DESC, nome;\n"
        "A consulta interna seleciona os dois empates de carga 9 (Lume e Duna) e a consulta externa ordena por nome (Duna, Lume).",
        "Mostre nome e carga das duas maiores posições por carga e inclua empates na segunda posição. Ordene a saída por carga decrescente e depois nome crescente.",
        "Use uma subconsulta que ordena só por carga e aplica FETCH FIRST 2 ROWS WITH TIES. Desempate pelo nome do lado de fora.",
        "SELECT nome, carga FROM (\n  SELECT nome, carga FROM ovelhas ORDER BY carga DESC FETCH FIRST 2 ROWS WITH TIES\n) vagas ORDER BY carga DESC, nome;"
    }, {"ORDER BY", "FETCH FIRST", "WITH TIES"}, true);
    missao.exemploDidatico =
        "SELECT nome, carga FROM (\n"
        "  SELECT nome, carga FROM (VALUES ('Lume', 9), ('Duna', 9), ('Nuvem', 7)) AS t(nome, carga)\n"
        "  ORDER BY carga DESC FETCH FIRST 1 ROW WITH TIES\n"
        ") AS vagas ORDER BY carga DESC, nome;\n"
        "Devolve Duna (9) e Lume (9): a tabela derivada preserva o empate na carga e a consulta externa desempata pelo nome.";
    missao.explicacaoDoModelo =
        "A tabela derivada interna ordena apenas por carga DESC e usa FETCH FIRST 2 ROWS WITH TIES para manter todos os empates da segunda posição. "
        "A consulta externa lê esse conjunto nomeado (vagas) e ordena por carga DESC, nome sem alterar quem passou no corte.";
    return missao;
}

Missao sonhosEmBranco(Missao base) {
    base.seed += "UPDATE ovelhas SET sonho = '   ' WHERE id = 3;";
    base.seedAlternativo += "UPDATE ovelhas SET sonho = '' WHERE id = 2;";
    base.dados = "ovelhas(id, nome, setor_id, carga, sonho, acordada). Há sonhos NULL, vazios e preenchidos.";
    return consultaExtra(base, {
        "O espaço de um sonho", "«A fita tinha três espaços. Eu li como se fosse alguma coisa», diz Nuvem.",
        "Leia a expressão de dentro para fora. BTRIM retira espaços das pontas, então '   ' vira ''. A string vazia é um valor presente. NULLIF('', '') devolve NULL, que representa ausência. COALESCE troca essa ausência pelo texto escolhido.\n\n"
        "Execute SELECT COALESCE(NULLIF(BTRIM('   '), ''), 'sem leitura'); e compare com a mesma expressão para '  chuva  '. Os resultados são 'sem leitura' e 'chuva'.",
        "Mostre nome e sonho normalizado de todo o rebanho. Exiba 'sem registro' para NULL, texto vazio ou só espaços.",
        "A ordem das funções acompanha o tratamento: limpar, comparar com texto vazio e preencher.",
        "SELECT nome, COALESCE(NULLIF(BTRIM(sonho), ''), 'sem registro') FROM ovelhas;"
    }, {"COALESCE", "NULLIF", "BTRIM"});
}
}

DistritoExtras pastoExtras(const DistritoBase& base) {
    return {
        revisaoDoDia(base[0]),
        consultaExtra(base[0], {
            "Duas filas para o primeiro trem", "«A Duna quer colar etiquetas nos crachás. Toda carga de 80 ou mais vai na fila prioritária.»",
            "CASE produz um valor para cada linha. WHEN testa a condição, THEN dá o valor se ela for verdadeira, ELSE cobre o restante e END fecha a expressão. WHERE elimina linhas. CASE no SELECT mantém as linhas e atribui um valor a cada uma.\n\n"
            "Execute SELECT CASE WHEN 9 >= 10 THEN 'alto' ELSE 'baixo' END AS faixa; O resultado é 'baixo'.",
            "Mostre nome, carga e uma etiqueta 'prioridade' para carga de pelo menos 80 ou 'rotina' nos demais casos.",
            "Use CASE WHEN carga >= 80 THEN ... ELSE ... END depois das duas primeiras colunas.",
            "SELECT nome, carga, CASE WHEN carga >= 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;"
        }, {"CASE"}),
        consultaExtra(base[1], {
            "O trem do meio", "«As baterias quase vazias ficam no posto. As cheias já têm assento. Quero três do meio.»",
            "acordada é uma coluna booleana. WHERE acordada mantém as linhas em que ela é TRUE. FALSE e NULL ficam de fora. BETWEEN inclui os dois limites, e AND exige que as duas condições sejam verdadeiras.\n\n"
            "Execute SELECT true AND 10 BETWEEN 10 AND 20, false AND 10 BETWEEN 10 AND 20; O resultado é verdadeiro na primeira coluna e falso na segunda.",
            "Entre as ovelhas acordadas com carga de 40 a 94 inclusive, mostre nome e carga de até três. Ordene da menor carga à maior e desempate pelo nome crescente.",
            "Combine acordada com carga BETWEEN 40 AND 94, depois ordene por carga, nome.",
            "SELECT nome, carga FROM ovelhas\nWHERE acordada AND carga BETWEEN 40 AND 94\nORDER BY carga, nome LIMIT 3;"
        }, {"BETWEEN", "ORDER BY", "LIMIT"}, true),
        assentoAMais(base[1]),
        consultaExtra(base[2], {
            "Uma etiqueta para a ausência", "Nuvem quer uma linha para cada crachá, mesmo quando a lembrança sumiu.",
            "Uma condição também pode aparecer como coluna. IS NULL produz true ou false para cada linha.",
            "Mostre nome, o sonho ou 'sem registro' e, por último, um booleano que diga se o sonho original está ausente.",
            "Use COALESCE(sonho, 'sem registro') e sonho IS NULL em colunas diferentes.",
            "SELECT nome, COALESCE(sonho, 'sem registro'), sonho IS NULL FROM ovelhas;"
        }, {"COALESCE", "IS NULL"}),
        sonhosEmBranco(base[2])
    };
}
