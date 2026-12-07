#include "campanha/queries/conteudo.hpp"

void consultasDeRevisao(MissoesQueries& m) {
    m[5] = desafio({
        "A revisão que vale agora", "Última revisão por cartão / janela / NULLS LAST", "Nuvem",
        "Nuvem encontrou duas marcações para o mesmo cartão. «A revisão certa é a que veio por último, mesmo quando a hora registrada empatou.»",
        "Rankeie as revisões de cada cartão dentro da coleção. Só a mais recente decide o próximo horário. Um LEFT JOIN preserva cartões nunca vistos. Faça o desempate pelo id antes de filtrar o horário de vencimento.",
        "Na colecao_foco da leitora, mostre id, título e proxima_em dos cartões públicos disponíveis agora. Ignore revisões posteriores a agora. A última revisão por cartão é a de ocorreu_em mais recente, com maior id em caso de empate. Inclua cartões sem revisão ou com proxima_em NULL. Ordene por proxima_em ASC NULLS LAST e id ASC.",
        "plantao(leitora_id, agora, colecao_foco), itens_colecao(colecao_id, recado_id), recados(id, titulo, publico), revisoes(id, ovelha_id, colecao_id, recado_id, ocorreu_em, proxima_em).",
        "Use ROW_NUMBER com partição por cartão na coleção foco e ordenação decrescente por ocorreu_em, id. Ponha rn = 1 dentro do LEFT JOIN.",
        R"SQL(WITH ultimas AS (
    SELECT v.recado_id, v.proxima_em,
           ROW_NUMBER() OVER (PARTITION BY v.recado_id ORDER BY v.ocorreu_em DESC, v.id DESC) AS rn
    FROM revisoes v CROSS JOIN plantao p
    WHERE v.ovelha_id = p.leitora_id AND v.colecao_id = p.colecao_foco AND v.ocorreu_em <= p.agora
)
SELECT r.id, r.titulo, u.proxima_em
FROM plantao p JOIN itens_colecao i ON i.colecao_id = p.colecao_foco
JOIN recados r ON r.id = i.recado_id LEFT JOIN ultimas u ON u.recado_id = r.id AND u.rn = 1
WHERE r.publico AND (u.proxima_em IS NULL OR u.proxima_em <= p.agora)
ORDER BY u.proxima_em ASC NULLS LAST, r.id;)SQL",
        {"ROW_NUMBER", "LEFT JOIN", "NULLS LAST"}
    });
    m[6] = desafio({
        "Quanto cabe no turno de hoje", "Cota diária / COUNT DISTINCT / GREATEST", "Íris",
        "Íris risca dois traços para o mesmo cartão e apaga um. «Duas passadas no mesmo assunto contam como uma só para a cota.»",
        "A contagem diária exige um intervalo e a chave correta de deduplicação. A cota pertence à coleção. Agrupe o uso antes da junção e aplique GREATEST para que o saldo nunca fique negativo.",
        "Para cada coleção publicada, mostre id, cota, número de cartões públicos distintos revisados pela leitora desde a meia-noite até agora (inclusive) e saldo restante, mínimo zero. Conte só cartões da coleção. Mantenha coleções com zero revisões. Ordene por id ASC.",
        "plantao(leitora_id, agora), colecoes(id, publicada, cota), revisoes(ovelha_id, colecao_id, recado_id, ocorreu_em), itens_colecao(colecao_id, recado_id), recados(id, publico).",
        "Para uso diário, ligue os itens por ambas as chaves e use COUNT(DISTINCT v.recado_id). Faça LEFT JOIN dos totais e trate NULL como zero antes de subtrair.",
        R"SQL(WITH uso AS (
    SELECT v.colecao_id, COUNT(DISTINCT v.recado_id) AS feitos
    FROM revisoes v JOIN itens_colecao i ON i.colecao_id = v.colecao_id AND i.recado_id = v.recado_id
    JOIN recados r ON r.id = i.recado_id CROSS JOIN plantao p
    WHERE r.publico AND v.ovelha_id = p.leitora_id
      AND v.ocorreu_em >= p.agora::date AND v.ocorreu_em <= p.agora
    GROUP BY v.colecao_id
)
SELECT c.id, c.cota, COALESCE(u.feitos, 0), GREATEST(0, c.cota - COALESCE(u.feitos, 0))
FROM colecoes c LEFT JOIN uso u ON u.colecao_id = c.id
WHERE c.publicada ORDER BY c.id;)SQL",
        {"COUNT ( DISTINCT", "GREATEST", "LEFT JOIN"}
    });
    m[7] = desafio({
        "O Farol em uma só consulta", "Pré-agregação / DISTINCT ON / LEFT JOIN LATERAL", "Oito",
        "«Três relatórios para a mesma coleção davam totais diferentes. Quero uma linha que eu possa ler no rádio sem repetir ninguém.»",
        "Comece pelas coleções publicadas. Teste cada contagem isoladamente. Juntar dois cartões com três interações antes de agregar produz seis linhas.\n\n"
        "DISTINCT ON (grupo) conserva a primeira linha de cada grupo segundo ORDER BY. Comece a ordenação pelo grupo e depois escolha a linha. Por exemplo, SELECT DISTINCT ON (g) g, n FROM (VALUES ('A', 1), ('A', 3), ('B', 2)) AS v(g,n) ORDER BY g, n DESC; dá A/3 e B/2.\n\n"
        "Uma subconsulta LATERAL lê colunas da linha atual à esquerda. Execute SELECT a.n, b.proximo FROM (VALUES (1), (2)) AS a(n) LEFT JOIN LATERAL (SELECT a.n + 1 AS proximo WHERE a.n = 1) b ON true; A linha de n = 2 continua presente com proximo NULL.",
        "Mostre id de cada coleção publicada, número de cartões públicos, número de ovelhas que a guardaram e título do próximo cartão da leitora. Considere a última revisão até agora em cada coleção e cartão (ocorreu_em DESC, id DESC). Escolha entre cartões públicos vencidos ou sem próxima data, por proxima_em ASC NULLS LAST e id ASC. Use NULL quando não houver cartão disponível e ordene as coleções por id.",
        "colecoes(id, publicada), itens_colecao(colecao_id, recado_id), recados(id, titulo, publico), interacoes(colecao_id, guardou), revisoes(id, ovelha_id, colecao_id, recado_id, ocorreu_em, proxima_em), plantao(leitora_id, agora).",
        "Separe as contagens em CTEs. Use DISTINCT ON para obter a última revisão, e LEFT JOIN LATERAL com ORDER BY e LIMIT 1 para o cartão da coleção corrente.",
        R"SQL(WITH publicos AS (
    SELECT i.colecao_id, r.id, r.titulo
    FROM itens_colecao i JOIN recados r ON r.id = i.recado_id WHERE r.publico
), contagem AS (
    SELECT colecao_id, COUNT(*) AS cartoes FROM publicos GROUP BY colecao_id
), guardados AS (
    SELECT colecao_id, COUNT(*) AS total FROM interacoes WHERE guardou GROUP BY colecao_id
), ultimas AS (
    SELECT DISTINCT ON (v.colecao_id, v.recado_id) v.colecao_id, v.recado_id, v.proxima_em
    FROM revisoes v CROSS JOIN plantao p
    WHERE v.ovelha_id = p.leitora_id AND v.ocorreu_em <= p.agora
    ORDER BY v.colecao_id, v.recado_id, v.ocorreu_em DESC, v.id DESC
)
SELECT c.id, COALESCE(n.cartoes, 0), COALESCE(g.total, 0), proximo.titulo
FROM colecoes c CROSS JOIN plantao p
LEFT JOIN contagem n ON n.colecao_id = c.id
LEFT JOIN guardados g ON g.colecao_id = c.id
LEFT JOIN LATERAL (
    SELECT r.titulo FROM publicos r
    LEFT JOIN ultimas u ON u.colecao_id = r.colecao_id AND u.recado_id = r.id
    WHERE r.colecao_id = c.id AND (u.proxima_em IS NULL OR u.proxima_em <= p.agora)
    ORDER BY u.proxima_em ASC NULLS LAST, r.id LIMIT 1
) proximo ON true
WHERE c.publicada ORDER BY c.id;)SQL",
        {"WITH", "LEFT JOIN LATERAL", "NULLS LAST"}
    });
}
