#include "campanha/queries/conteudo.hpp"

namespace {
Missao avisosEmComum() {
    constexpr auto esquema = R"SQL(
CREATE TABLE avisos_a (codigo text NOT NULL);
CREATE TABLE avisos_b (codigo text NOT NULL);
CREATE TABLE avisos_fechados (codigo text NOT NULL);
)SQL";
    return desafio({
        "Duas escutas, uma chamada", "INTERSECT / EXCEPT", "Nuvem",
        "Nuvem põe duas folhas no mesmo prego. «Quero os avisos que chegaram pelos dois rádios e ainda estão abertos.»",
        "Operadores de conjunto comparam linhas inteiras de resultados compatíveis. INTERSECT encontra o que aparece nos dois. EXCEPT retira o que aparece no segundo resultado.",
        "Mostre uma coluna com os códigos ouvidos em avisos_a e avisos_b, excluindo os de avisos_fechados. Cada código deve aparecer uma vez. Ordene pelo código.",
        "avisos_a(codigo), avisos_b(codigo), avisos_fechados(codigo). Pode haver códigos repetidos.",
        "Calcule a interseção em uma CTE e use EXCEPT contra a lista de fechados.",
        R"SQL(WITH comuns AS (
    SELECT codigo FROM avisos_a
    INTERSECT
    SELECT codigo FROM avisos_b
)
SELECT codigo FROM comuns
EXCEPT
SELECT codigo FROM avisos_fechados
ORDER BY codigo;)SQL",
        {"INTERSECT", "EXCEPT"}
    }, std::string(esquema) + R"SQL(
INSERT INTO avisos_a VALUES ('RX-01'),('RX-02'),('RX-02'),('RX-03'),('RX-05');
INSERT INTO avisos_b VALUES ('RX-02'),('RX-02'),('RX-03'),('RX-04'),('RX-05');
INSERT INTO avisos_fechados VALUES ('RX-03'),('RX-04');
)SQL", std::string(esquema) + R"SQL(
INSERT INTO avisos_a VALUES ('AB-12'),('AB-13'),('ZZ-04'),('ZN-19'),('ZN-19');
INSERT INTO avisos_b VALUES ('AB-12'),('AB-20'),('AB-20'),('ZZ-04'),('ZN-19');
INSERT INTO avisos_fechados VALUES ('AB-12'),('ZN-19'),('AB-13');
)SQL");
}

Missao subtotais() {
    constexpr auto esquema = "CREATE TABLE relatorios (setor text, origem text, carga integer NOT NULL);";
    return desafio({
        "O subtotal que parecia um setor", "GROUPING SETS / GROUPING", "Íris",
        "Íris encontra duas células vazias na folha. «Uma é de origem desconhecida. A outra é uma soma. Como separo as duas?»",
        "GROUPING SETS pede mais de um nível de agregação. GROUPING identifica quais dimensões ficaram fora do grupo, mesmo se os dados já contiverem NULL. "
        "Exemplo: SELECT k, SUM(n), GROUPING(k) FROM (VALUES ('A',2),(NULL,4)) AS v(k,n) GROUP BY GROUPING SETS ((k),()) ORDER BY GROUPING(k), k;\n"
        "O NULL da origem soma 4 e tem máscara 0. O NULL do total soma 6 e tem máscara 1.",
        "Mostre setor, origem, soma da carga e GROUPING(setor, origem). Gere detalhes por setor e origem, subtotais por setor e um total geral. Ordene por GROUPING(setor), setor NULLS LAST, GROUPING(origem), origem NULLS LAST.",
        "relatorios(setor, origem, carga). Uma origem NULL pode ser um dado real.",
        "Use GROUP BY GROUPING SETS ((setor, origem), (setor), ()). A máscara é 0 no detalhe, 1 no subtotal e 3 no total.",
        R"SQL(SELECT setor, origem, SUM(carga), GROUPING(setor, origem) AS grupo
FROM relatorios
GROUP BY GROUPING SETS ((setor, origem), (setor), ())
ORDER BY GROUPING(setor), setor NULLS LAST, GROUPING(origem), origem NULLS LAST;)SQL",
        {"GROUPING SETS", "GROUPING"}
    }, std::string(esquema) + R"SQL(
INSERT INTO relatorios VALUES ('NORTE','RX',4),('NORTE','RX',5),('NORTE',NULL,3),
 ('SUL','TX',8),('SUL','ZZ',2),(NULL,'TX',1);
)SQL", std::string(esquema) + R"SQL(
INSERT INTO relatorios VALUES ('NORTE','AB',6),('NORTE',NULL,2),('SUL',NULL,3),
 ('SUL','AB',4),(NULL,'PQ',5),(NULL,NULL,7);
)SQL");
}

Missao variacao() {
    constexpr auto esquema = R"SQL(
CREATE TABLE pulsos (id integer PRIMARY KEY, setor text NOT NULL, hora integer NOT NULL, carga integer NOT NULL);
)SQL";
    return desafio({
        "O pulso de antes", "LAG / AVG / quadro ROWS", "Cobre",
        "«O salto no mostrador pode ser de uma ovelha só. Quero a diferença desde a última leitura e a média das três últimas.»",
        "LAG lê a linha anterior na mesma janela. A primeira devolve NULL. Um quadro ROWS conta linhas na ordem escolhida. "
        "Exemplo: SELECT n, LAG(n) OVER (ORDER BY n), SUM(n) OVER (ORDER BY n ROWS BETWEEN 1 PRECEDING AND CURRENT ROW) "
        "FROM (VALUES (2),(4),(8)) AS v(n) ORDER BY n;\nAs somas são 2, 6 e 12, porque a janela usa a linha atual e até uma anterior.",
        "Mostre id, diferença entre a carga atual e a anterior, e a média móvel de até três leituras, arredondada a duas casas. Calcule por setor, usando hora e, em empate, id como ordem crescente. A primeira diferença deve ser NULL. Ordene por setor, hora e id.",
        "pulsos(id, setor, hora, carga). Podem existir leituras na mesma hora.",
        "Use LAG(carga) com PARTITION BY setor e ORDER BY hora, id. Para AVG, acrescente ROWS BETWEEN 2 PRECEDING AND CURRENT ROW.",
        R"SQL(SELECT id,
       carga - LAG(carga) OVER (PARTITION BY setor ORDER BY hora, id) AS delta_carga,
       ROUND(AVG(carga) OVER (
           PARTITION BY setor ORDER BY hora, id
           ROWS BETWEEN 2 PRECEDING AND CURRENT ROW
       ), 2) AS media_movel
FROM pulsos
ORDER BY setor, hora, id;)SQL",
        {"LAG", "AVG", "ROWS BETWEEN"}
    }, std::string(esquema) + R"SQL(
INSERT INTO pulsos VALUES (2,'NORTE',101,16),(1,'NORTE',101,10),
 (3,'NORTE',102,20),(4,'NORTE',104,4),(5,'SUL',103,31),(6,'SUL',104,25);
)SQL", std::string(esquema) + R"SQL(
INSERT INTO pulsos VALUES (23,'SUL',10,7),(22,'NORTE',10,9),(24,'SUL',10,13),
 (21,'NORTE',10,12),(25,'NORTE',12,15),(26,'SUL',11,23),(27,'SUL',12,8);
)SQL");
}

Missao duplicatas() {
    constexpr auto esquema = R"SQL(
CREATE TABLE placas (id integer PRIMARY KEY, canal text NOT NULL, codigo text NOT NULL);
)SQL";
    return desafio({
        "Quem imprimiu a segunda placa?", "BTRIM / LOWER / HAVING / JOIN", "Íris",
        "Três placas caem no balcão. «Antes de apagar qualquer cópia, quero ver até a primeira que chegou.»",
        "Agrupar pela chave normalizada revela os códigos repetidos. Junte a contagem de volta às linhas originais para recuperar todas as placas de cada grupo.",
        "Mostre id, canal, código normalizado com LOWER e BTRIM e total do grupo. Inclua todas as placas com código repetido no mesmo canal, inclusive a primeira. Ignore códigos vazios após o trim. Ordene por canal, código normalizado e id.",
        "placas(id, canal, codigo). O mesmo código em canais diferentes forma grupos distintos.",
        "Normalize num WITH. Em outra CTE, use GROUP BY canal, codigo HAVING COUNT(*) > 1. Junte essa contagem de volta pela chave de duas colunas.",
        R"SQL(WITH normalizadas AS (
    SELECT id, canal, LOWER(BTRIM(codigo)) AS codigo FROM placas
    WHERE BTRIM(codigo) <> ''
), contagem AS (
    SELECT canal, codigo, COUNT(*) AS total
    FROM normalizadas GROUP BY canal, codigo HAVING COUNT(*) > 1
)
SELECT n.id, n.canal, n.codigo, c.total
FROM normalizadas n JOIN contagem c USING (canal, codigo)
ORDER BY n.canal, n.codigo, n.id;)SQL",
        {"LOWER", "HAVING"}
    }, std::string(esquema) + R"SQL(
INSERT INTO placas VALUES (1,'RX',' To-4 '),(2,'RX','to-4'),(3,'RX','TO-4'),
 (4,'TX','to-4'),(5,'RX','lo-2'),(6,'TX','  '),(7,'TX',''),(8,'RX','ZX-0');
)SQL", std::string(esquema) + R"SQL(
INSERT INTO placas VALUES (21,'KY','AX-1'),(22,'TX','ax-1'),(23,'TX',' Ax-1 '),
 (24,'KY',' lx-9 '),(25,'KY','LX-9'),(26,'TX','lx-9'),(27,'TX','LX-9'),(28,'KY','  ');
)SQL");
}
}

void consultasDeBolsoAnaliticas(MissoesQueries& missoes) {
    missoes[totalQueriesOriginais + 3] = avisosEmComum();
    missoes[totalQueriesOriginais + 4] = subtotais();
    missoes[totalQueriesOriginais + 5] = variacao();
    missoes[totalQueriesOriginais + 6] = duplicatas();
}
