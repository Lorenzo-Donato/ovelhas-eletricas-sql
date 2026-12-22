#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

#include <utility>

namespace {
// A sala A ainda não ensinou WHERE: o Eco tira repetições do resultado, sem filtrar linhas.
Missao setoresComVoz(Missao base) {
    return consultaExtra(std::move(base), {
        "Quem responde de cada setor", "Oito liga o rádio. «Não preciso de cada ovelha. Só quero saber de quais setores vem alguma voz.»",
        "DISTINCT logo depois de SELECT descarta as linhas repetidas do resultado. Cada combinação das colunas escolhidas aparece uma vez só. Um NULL também conta como um valor, então todas as ovelhas sem setor viram uma única linha NULL.\n\n"
        "Experimente esta consulta.\nSELECT DISTINCT cor FROM (VALUES ('azul'), ('azul'), (NULL), (NULL)) AS t(cor);\n"
        "O resultado tem duas linhas: 'azul' e NULL.",
        "Mostre cada setor_id do rebanho uma única vez, inclusive o setor ausente. A ordem fica a seu critério.",
        "Escreva DISTINCT logo depois de SELECT e peça só a coluna setor_id.",
        "SELECT DISTINCT setor_id FROM ovelhas;",
        "SELECT DISTINCT cor FROM (VALUES ('azul'), ('azul'), (NULL), (NULL)) AS t(cor);\n"
        "Devolve 'azul' e NULL: as repetições somem e os dois NULL viram uma linha.",
        "DISTINCT compara as linhas inteiras do resultado. Como só setor_id foi pedido, cada setor aparece uma vez, e as ovelhas sem setor se juntam numa linha NULL."
    }, {"DISTINCT"});
}

// A view entra aqui: o bilhete é derivado do id e só existe na consulta guardada.
Missao trem(Missao base) {
    constexpr auto bilhetes = R"SQL(
CREATE VIEW bilhetes_trem AS
SELECT nome, carga, 'T' || (id%3) || '-' || id AS bilhete FROM ovelhas;
)SQL";
    base.seed += bilhetes;
    // B Vigília sobrescreveu seedAlternativo para testar Conrad; aqui restauramos outroRebanho
    // com limites exatos (40, 94, 95) e empate em 94 na linha T1-% (id % 3 = 1).
    base.seedAlternativo = std::string(dados::outroRebanho)
        + "INSERT INTO ovelhas VALUES "
          "(10,'Lira',10,40,'brisa',true),(13,'Zoe',12,94,'vento',true),"
          "(16,'Cabo',10,95,'raio',true),(19,'Alva',12,94,'lua',true);"
        + bilhetes;
    base.dados = "bilhetes_trem(nome, carga, bilhete)";
    return consultaExtra(std::move(base), {
        "O trem do meio", "«Hoje só sai a linha T1. As baterias quase vazias ficam no posto, e as cheias demais vão no vagão de carga.»",
        "Uma view é uma consulta guardada com um nome. Você lê suas colunas com SELECT e põe o nome da view em FROM, como faria com uma tabela. "
        "Nesta missão, bilhetes_trem reúne nome, carga e bilhete. Use /dados bilhetes_trem para inspecioná-la.\n\n"
        "LIKE compara um texto com um padrão: % aceita qualquer sequência de caracteres e _ aceita exatamente um. BETWEEN inclui os dois limites, e AND exige que as duas condições sejam verdadeiras.\n\n"
        "Experimente esta consulta.\nSELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\n"
        "O resultado é verdadeiro, falso e verdadeiro.",
        "Na view bilhetes_trem, mostre nome e carga de quem tem bilhete da linha T1 (começa com 'T1-') e carga de 40 a 94 inclusive. Ordene da maior carga à menor e desempate pelo nome crescente.",
        "Combine bilhete LIKE 'T1-%' com carga BETWEEN 40 AND 94, depois ordene por carga DESC, nome.",
        "SELECT nome, carga FROM bilhetes_trem\nWHERE bilhete LIKE 'T1-%' AND carga BETWEEN 40 AND 94\nORDER BY carga DESC, nome;",
        "SELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\n"
        "Devolve true, false e true: o padrão exige o começo 'T1-', e BETWEEN aceita o próprio limite.",
        "FROM lê a view como uma tabela. WHERE mantém os bilhetes que começam com 'T1-' e as cargas entre 40 e 94, limites incluídos. ORDER BY põe a maior carga primeiro e desempata pelo nome."
    }, {"LIKE", "BETWEEN"}, true);
}

// A conta com uma data ausente também fica ausente; só IS NULL a encontra.
Missao revisaoQueNaoExiste(Missao base) {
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
        "DATE é uma data do calendário. Somar um inteiro a uma DATE avança esse número de dias, e AS dá um nome à coluna calculada. Mas qualquer conta com NULL dá NULL, e dia_revisao = NULL nunca é verdadeiro, nem para as linhas sem data. Para perguntar pela ausência, use IS NULL, que devolve true ou false.\n\n"
        "Experimente esta consulta.\nSELECT DATE '2142-05-18' + 3 AS retorno, NULL::date + 3 AS sem_data, NULL IS NULL AS ausente;\n"
        "O resultado tem retorno = 2142-05-21, sem_data = NULL e ausente = true.",
        "Na view agenda_revisoes, mostre nome, o dia da revisão seguinte (sete dias depois de dia_revisao) e, por último, um booleano que diga se a revisão nunca foi marcada. Inclua todas as linhas.",
        "Use dia_revisao + 7 e dia_revisao IS NULL como segunda e terceira expressões do SELECT.",
        "SELECT nome, dia_revisao + 7 AS proxima_revisao, dia_revisao IS NULL AS sem_agenda FROM agenda_revisoes;",
        "SELECT DATE '2142-05-18' + 3 AS retorno, NULL::date + 3 AS sem_data, NULL IS NULL AS ausente;\n"
        "Devolve 2142-05-21, NULL e true: a data ausente continua ausente depois da conta.",
        "SELECT soma sete dias a cada data. Nas linhas sem data a soma continua NULL, e IS NULL marca exatamente essas linhas com true."
    }, {"IS NULL"});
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
Missao duasFilas(Missao base) {
    base.seedAlternativo += "UPDATE ovelhas SET carga = 80 WHERE id = 2;";
    return consultaExtra(std::move(base), {
        "Duas filas para o primeiro trem", "«A Duna quer colar etiquetas nos crachás. Toda carga de 80 ou mais vai na fila prioritária.»",
        "CASE produz um valor para cada linha. WHEN testa a condição, THEN dá o valor se ela for verdadeira, ELSE cobre o restante e END fecha a expressão. WHERE elimina linhas. CASE no SELECT mantém as linhas e atribui um valor a cada uma.\n\n"
        "Execute SELECT CASE WHEN 9 >= 10 THEN 'alto' ELSE 'baixo' END AS faixa; O resultado é 'baixo'.",
        "Mostre nome, carga e uma etiqueta 'prioridade' para carga de pelo menos 80 ou 'rotina' nos demais casos.",
        "Use CASE WHEN carga >= 80 THEN ... ELSE ... END depois das duas primeiras colunas.",
        "SELECT nome, carga, CASE WHEN carga >= 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;"
    }, {"CASE"});
}
}

DistritoExtras pastoExtras(const DistritoBase& base) {
    return {
        setoresComVoz(base[0]),
        duasFilas(base[0]),
        trem(base[1]),
        assentoAMais(base[1]),
        revisaoQueNaoExiste(base[2]),
        sonhosEmBranco(base[2])
    };
}
