#include "campanha/queries/conteudo.hpp"

namespace {
Missao etiquetas() {
    constexpr auto esquema = "CREATE TABLE leituras (id integer PRIMARY KEY, leitura_bruta text);";
    return desafio({
        "A etiqueta sob a fuligem", "BTRIM / UPPER / regexp_matches", "Íris",
        "Íris sopra a fuligem de um cabo. «A etiqueta tem duas letras e três números. O resto parece poeira do scanner.»",
        "Limpe e normalize o texto antes do teste. As âncoras ^ e $ delimitam a string inteira. Quantificadores controlam repetições: + exige um ou mais, {n} exige exatamente n ocorrências (ex.: [A-Z]{2} exige duas letras) e ? torna o item anterior opcional (0 ou 1 ocorrência). Parênteses capturam partes que regexp_matches devolve em um array. Sem correspondência, a função devolve zero linhas, então CROSS JOIN LATERAL descarta essa entrada.\n\n"
        "Execute SELECT parts[1], parts[2]::integer FROM regexp_matches('T-07', '^([A-Z])-([0-9]+)$') AS m(parts); O resultado é T e 7. A contagem de posições do array começa em 1.",
        "Mostre id, prefixo em maiúsculas e número inteiro das etiquetas válidas. Ignore espaços nas pontas. Depois de normalizar a caixa, aceite exatamente duas letras de A a Z, um hífen e três dígitos. Descarte NULL e formatos inválidos. Ordene pelo id.",
        "leituras(id, leitura_bruta). Exemplo de placa válida: 'rx-007'.",
        "Faça CROSS JOIN LATERAL com regexp_matches em UPPER(BTRIM(...)). As capturas chegam como um array: [1] é o prefixo e [2] é o número.",
        R"SQL(SELECT l.id, m.partes[1], m.partes[2]::integer
FROM leituras l
CROSS JOIN LATERAL regexp_matches(
    UPPER(BTRIM(l.leitura_bruta)), '^([A-Z]{2})-([0-9]{3})$'
) AS m(partes)
ORDER BY l.id;)SQL",
        {"REGEXP_MATCHES"}
    }, std::string(esquema) + R"SQL(
INSERT INTO leituras VALUES (1,' rx-007 '),(2,'AB-120'),(3,'xAB-123'),
 (4,'AB-12'),(5,'AB-123!'),(6,NULL),(7,'ZX-000'),(8,'A1-123');
)SQL", std::string(esquema) + R"SQL(
INSERT INTO leituras VALUES (21,' zz-090 '),(22,'RT-305'),(23,'RT--305'),
 (24,'AB-9876'),(25,'  '),(26,'qp-007'),(27,'ZX-12q');
)SQL");
}

Missao dividirCarga() {
    constexpr auto esquema = "CREATE TABLE leituras (id integer PRIMARY KEY, carga integer NOT NULL, horas integer NOT NULL);";
    return desafio({
        "A bateria que não aceita arredondamento", "numeric / ROUND / NULLIF", "Duna",
        "Duna marca nove unidades de carga em dois riscos da régua. «Se a conta der quatro, alguém vai ficar no escuro por meia hora.»",
        "No PostgreSQL, a divisão entre inteiros descarta a parte fracionária. Converta um operando para numeric antes de dividir. NULLIF pode tornar nulo um denominador zero.",
        "Mostre id e carga por hora, arredondada a duas casas decimais. Mantenha as linhas de horas iguais a zero com resultado NULL. Ordene por id.",
        "leituras(id, carga, horas).",
        "Use ROUND(carga::numeric / NULLIF(horas, 0), 2). O cast precisa ocorrer antes da divisão.",
        "SELECT id, ROUND(carga::numeric / NULLIF(horas, 0), 2)\nFROM leituras ORDER BY id;",
        {"ROUND", "NULLIF"}
    }, std::string(esquema) + "INSERT INTO leituras VALUES (1,9,2),(2,7,3),(3,10,0),(4,0,4),(5,1,8);",
       std::string(esquema) + "INSERT INTO leituras VALUES (10,5,4),(11,13,6),(12,0,0),(13,11,8),(14,1,9);");
}

Missao horasVazias() {
    constexpr auto esquema = R"SQL(
CREATE TABLE plantao (agora timestamp NOT NULL);
CREATE TABLE leituras (id integer PRIMARY KEY, emitido_em timestamp NOT NULL);
)SQL";
    return desafio({
        "A hora que ninguém ouviu", "DATE_TRUNC / INTERVAL / generate_series", "Cobre",
        "Cobre deixa três espaços na fita de marcação. «Se uma hora passou sem sinal, preciso enxergar o zero.»",
        "DATE_TRUNC encontra o começo da hora. GENERATE_SERIES(início, fim, passo) devolve as marcas alcançadas em sequência. Execute SELECT * FROM GENERATE_SERIES(2, 6, 2); para ver 2, 4 e 6. Com horários, o passo pode ser INTERVAL '1 hour'.\n\n"
        "Use as marcas como lado preservado de LEFT JOIN. Cada leitura conta só na faixa cuja marca é menor ou igual à hora da leitura e cujo fim é maior. Conte a coluna id da leitura para devolver zero na faixa sem par.",
        "Mostre início da hora e número de leituras para as três horas completas anteriores a plantao.agora. Exclua a hora em andamento. Inclua horas vazias e ordene da mais antiga à mais recente.",
        "plantao(agora), leituras(id, emitido_em).",
        "Trunque agora à hora. Gere três marcas e use LEFT JOIN em emitido_em >= marca AND emitido_em < marca + INTERVAL '1 hour'. Conte a coluna id.",
        R"SQL(WITH limite AS (
    SELECT DATE_TRUNC('hour', agora) AS fim FROM plantao
)
SELECT h.faixa_horaria, COUNT(l.id)
FROM limite
CROSS JOIN LATERAL GENERATE_SERIES(
    fim - INTERVAL '3 hours', fim - INTERVAL '1 hour', INTERVAL '1 hour'
) AS h(faixa_horaria)
LEFT JOIN leituras l ON l.emitido_em >= h.faixa_horaria
                    AND l.emitido_em < h.faixa_horaria + INTERVAL '1 hour'
GROUP BY h.faixa_horaria
ORDER BY h.faixa_horaria;)SQL",
        {"DATE_TRUNC", "GENERATE_SERIES", "LEFT JOIN"}
    }, std::string(esquema) + R"SQL(
INSERT INTO plantao VALUES ('2142-05-19 01:35');
INSERT INTO leituras VALUES (1,'2142-05-18 21:59:59'),(2,'2142-05-18 22:00:00'),
 (3,'2142-05-18 22:59:59'),(4,'2142-05-19 00:00:00'),(5,'2142-05-19 01:00:00');
)SQL", std::string(esquema) + R"SQL(
INSERT INTO plantao VALUES ('2142-06-02 12:04');
INSERT INTO leituras VALUES (21,'2142-06-02 09:00:00'),(22,'2142-06-02 10:00:00'),
 (23,'2142-06-02 10:35:00'),(24,'2142-06-02 12:00:00');
)SQL");
}
}

void consultasDeBolsoBasicas(MissoesQueries& missoes) {
    missoes[totalQueriesOriginais] = etiquetas();
    missoes[totalQueriesOriginais + 1] = dividirCarga();
    missoes[totalQueriesOriginais + 2] = horasVazias();
}
