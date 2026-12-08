#include "campanha/conteudo.hpp"

#include <utility>

namespace {
// A sala A ainda não ensinou WHERE: o Eco tira repetições do resultado, sem filtrar linhas.
Missao setoresAcordados(Missao base) {
    auto missao = consultaExtra(std::move(base), {
        "Quem responde de cada setor", "Oito liga o rádio. «Não preciso de cada ovelha. Só quero saber de quais setores vem alguma voz.»",
        "DISTINCT logo depois de SELECT descarta as linhas repetidas do resultado. Cada combinação das colunas escolhidas aparece uma vez só. Um NULL também conta como um valor: várias linhas sem setor viram uma linha só, com NULL.\n\n"
        "Experimente esta consulta.\nSELECT DISTINCT x FROM (VALUES (1), (1), (NULL), (NULL)) AS t(x);\n"
        "O resultado tem duas linhas: 1 e NULL.",
        "Mostre cada setor_id do rebanho uma única vez, inclusive o setor ausente. A ordem fica a seu critério.",
        "Ponha DISTINCT logo depois de SELECT e escolha só a coluna setor_id.",
        "SELECT DISTINCT setor_id FROM ovelhas;"
    }, {"DISTINCT"});
    missao.exemploDidatico = "SELECT DISTINCT x FROM (VALUES (1), (1), (NULL), (NULL)) AS t(x);\n"
                             "Quatro linhas de entrada, duas de saída: 1 e NULL.";
    missao.explicacaoDoModelo = "SELECT setor_id devolveria uma linha por ovelha, com setores repetidos. DISTINCT junta as linhas iguais, "
                                "inclusive as que têm setor NULL, e sobra uma linha por setor que tem alguma voz no rádio.";
    return missao;
}

Missao bilhetesDaLinha(Missao base) {
    constexpr auto bilhetes = R"SQL(
CREATE VIEW bilhetes_trem AS
SELECT nome, carga, 'T' || (id%3) || '-' || id AS bilhete FROM ovelhas;
)SQL";
    base.seed += bilhetes;
    base.seedAlternativo += bilhetes;
    base.dados = "bilhetes_trem(nome, carga, bilhete)";
    auto missao = consultaExtra(std::move(base), {
        "O trem do meio", "«Hoje só sai a linha T1. As baterias quase vazias ficam no posto, e as cheias demais vão no vagão de carga.»",
        "Uma view é uma consulta guardada com um nome: você a lê com SELECT e põe o nome dela em FROM, como numa tabela. Use /dados bilhetes_trem para inspecioná-la.\n\n"
        "LIKE compara um texto com um padrão: % aceita qualquer sequência de caracteres e _ aceita exatamente um. BETWEEN inclui os dois limites, e AND exige que as duas condições sejam verdadeiras.\n\n"
        "Experimente esta consulta.\nSELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\n"
        "O resultado é verdadeiro, falso e verdadeiro.",
        "Mostre nome e carga de quem tem bilhete da linha T1 (começa com 'T1-') e carga de 40 a 94 inclusive. Ordene da maior carga à menor e desempate pelo nome crescente.",
        "Combine bilhete LIKE 'T1-%' com carga BETWEEN 40 AND 94, depois ordene por carga DESC, nome.",
        "SELECT nome, carga FROM bilhetes_trem\nWHERE bilhete LIKE 'T1-%' AND carga BETWEEN 40 AND 94\nORDER BY carga DESC, nome;"
    }, {"LIKE", "BETWEEN"}, true);
    missao.exemploDidatico = "SELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\n"
                             "Devolve verdadeiro, falso e verdadeiro: o % aceita o resto do bilhete, e BETWEEN inclui o limite.";
    missao.explicacaoDoModelo = "FROM lê a view de bilhetes. WHERE mantém só os bilhetes que começam com 'T1-' e as cargas de 40 a 94. "
                                "ORDER BY carga DESC, nome põe as baterias mais cheias primeiro e desempata pelo nome.";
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
    auto missao = consultaExtra(std::move(base), {
        "A revisão que não existe", "Oito abre o calendário de revisões. «Cada uma volta uma semana depois. E quem nunca foi marcada?»",
        "agenda_revisoes é uma view: leia com SELECT e ponha o nome dela em FROM. Use /dados agenda_revisoes para inspecioná-la.\n\n"
        "Somar um inteiro a uma DATE avança esse número de dias. Mas qualquer conta com NULL dá NULL, e dia_revisao = NULL nunca é verdadeiro, nem para as linhas sem data. Para perguntar pela ausência, use IS NULL, que sempre devolve true ou false.\n\n"
        "Experimente esta consulta.\nSELECT DATE '2142-05-18' + 7, CAST(NULL AS date) + 7, NULL = NULL, NULL IS NULL;\n"
        "O resultado é 2142-05-25, NULL, NULL e verdadeiro.",
        "Na agenda, mostre nome, o dia da revisão seguinte (sete dias depois de dia_revisao) e, por último, um booleano que diga se a revisão nunca foi marcada. Inclua todas as linhas.",
        "Use dia_revisao + 7 e dia_revisao IS NULL como segunda e terceira expressões do SELECT.",
        "SELECT nome, dia_revisao + 7 AS proxima_revisao, dia_revisao IS NULL AS sem_agenda FROM agenda_revisoes;"
    }, {"IS NULL"});
    missao.exemploDidatico = "SELECT DATE '2142-05-18' + 7, CAST(NULL AS date) + 7, NULL = NULL, NULL IS NULL;\n"
                             "Devolve 2142-05-25, NULL, NULL e verdadeiro: só IS NULL responde sobre a ausência.";
    missao.explicacaoDoModelo = "dia_revisao + 7 avança a data uma semana, e as linhas sem data continuam sem data. "
                                "dia_revisao IS NULL vira uma coluna booleana que marca quem nunca foi agendado; = NULL daria NULL em todas as linhas.";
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
        setoresAcordados(base[0]),
        consultaExtra(base[0], {
            "Duas filas para o primeiro trem", "«A Duna quer colar etiquetas nos crachás. Toda carga de 80 ou mais vai na fila prioritária.»",
            "CASE produz um valor para cada linha. WHEN testa a condição, THEN dá o valor se ela for verdadeira, ELSE cobre o restante e END fecha a expressão. WHERE elimina linhas. CASE no SELECT mantém as linhas e atribui um valor a cada uma.\n\n"
            "Execute SELECT CASE WHEN 9 >= 10 THEN 'alto' ELSE 'baixo' END AS faixa; O resultado é 'baixo'.",
            "Mostre nome, carga e uma etiqueta 'prioridade' para carga de pelo menos 80 ou 'rotina' nos demais casos.",
            "Use CASE WHEN carga >= 80 THEN ... ELSE ... END depois das duas primeiras colunas.",
            "SELECT nome, carga, CASE WHEN carga >= 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;"
        }, {"CASE"}),
        bilhetesDaLinha(base[1]),
        assentoAMais(base[1]),
        revisaoAusente(base[2]),
        sonhosEmBranco(base[2])
    };
}
