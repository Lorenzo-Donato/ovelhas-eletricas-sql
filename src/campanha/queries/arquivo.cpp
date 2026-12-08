#include "campanha/queries/conteudo.hpp"

void consultasDeArquivo(MissoesQueries& m) {
    m[0] = desafio({
        "Quem pode ler o quê", "Feed / visibilidade / LEFT JOIN", "Oito",
        "«Chegaram recados de todo o pasto. Os bilhetes fechados só podem aparecer para quem os escreveu.»",
        "Um feed faz duas escolhas diferentes: quais linhas a leitora pode ver e quais informações opcionais devem acompanhá-las. Uma junção interna com a verificadora esconderia mensagens ainda sem selo.",
        "Para a leitora em plantao, mostre id do recado, título, nome da autora e nome da verificadora. Inclua todo recado público e os privados da própria leitora. Deixe a verificadora NULL quando ausente. Ordene por emitido_em DESC, id DESC.",
        "plantao(leitora_id), recados(id, autora_id, titulo, publico, verificador_id, emitido_em), ovelhas(id, nome).",
        "Ligue ovelhas duas vezes, com aliases diferentes. Use LEFT JOIN para quem verificou e um OR entre as condições de acesso.",
        R"SQL(SELECT r.id, r.titulo, a.nome, v.nome
FROM recados r
JOIN ovelhas a ON a.id = r.autora_id
LEFT JOIN ovelhas v ON v.id = r.verificador_id
CROSS JOIN plantao p
WHERE r.publico OR r.autora_id = p.leitora_id
ORDER BY r.emitido_em DESC, r.id DESC;)SQL",
        {"LEFT JOIN", "OR"}
    });
    m[1] = desafio({
        "A página depois do sinal", "UNION ALL / paginação por cursor / comparação de tuplas", "Cobre",
        "Cobre cola duas fitas no carretel. «Uma carrega recados, a outra traz coleções repartidas. Quero continuar exatamente onde parei.»",
        "Uma linha de cada fonte precisa ter o mesmo formato para entrar no UNION ALL. O cursor usa todas as chaves da ordenação. "
        "Execute SELECT (8,2) < (8,3), (7,99) < (8,3); para obter true nas duas comparações. A primeira posição diferente decide a ordem. "
        "Quando todas as chaves da página estão em DESC, a página seguinte usa a tupla menor que a última da página anterior.",
        "Una recados visíveis à leitora (públicos ou próprios) com compartilhamentos de coleções publicadas que tenham repartiu_em. Mostre instante, tipo ('recado' ou 'colecao'), id do evento (recados.id ou interacoes.id) e título. Retorne até cinco linhas estritamente anteriores ao cursor de plantao, ordenadas por instante, tipo e id, todos DESC.",
        "plantao(leitora_id, cursor_em, cursor_tipo, cursor_id), recados(id, autora_id, titulo, publico, emitido_em), colecoes(id, titulo, publicada), interacoes(id, colecao_id, repartiu_em).",
        "Alinhe os quatro campos em uma CTE. Use (instante, tipo, id) < (p.cursor_em, p.cursor_tipo, p.cursor_id).",
        R"SQL(WITH linha_do_tempo AS (
    SELECT r.emitido_em AS instante, 'recado'::text AS tipo, r.id, r.titulo
    FROM recados r CROSS JOIN plantao p WHERE r.publico OR r.autora_id = p.leitora_id
    UNION ALL
    SELECT i.repartiu_em, 'colecao', i.id, c.titulo
    FROM interacoes i JOIN colecoes c ON c.id = i.colecao_id
    WHERE c.publicada AND i.repartiu_em IS NOT NULL
)
SELECT f.instante, f.tipo, f.id, f.titulo
FROM linha_do_tempo f CROSS JOIN plantao p
WHERE (f.instante, f.tipo, f.id) < (p.cursor_em, p.cursor_tipo, p.cursor_id)
ORDER BY f.instante DESC, f.tipo DESC, f.id DESC LIMIT 5;)SQL",
        {"UNION ALL", "ORDER BY", "LIMIT"}
    });
    m[2] = desafio({
        "Um painel, todas as reações", "Agregação em lote / FILTER / COALESCE", "Íris",
        "«A primeira caixa recebeu nove chamadas. Mesmo assim, a caixa vazia também merece uma linha no painel.»",
        "Agregue os eventos antes de ligá-los ao catálogo. FILTER limita quais linhas alimentam aquele agregado. "
        "Execute SELECT COUNT(*) FILTER (WHERE n > 0), COUNT(*) FROM (VALUES (-1),(2),(NULL)) AS v(n); para obter 1 e 3. "
        "Use COALESCE depois do LEFT JOIN para dar zero às coleções sem eventos. Um voto NULL fica fora das contagens de votos positivos e negativos.",
        "Mostre id da coleção publicada e, nessa ordem, contagens de guardados, votos positivos e votos negativos. Inclua coleções sem interação com zeros. Ordene por id crescente.",
        "colecoes(id, publicada), interacoes(colecao_id, guardou, voto).",
        "Na CTE, use COUNT(*) FILTER (WHERE voto IS FALSE) para negativos. Depois faça LEFT JOIN com as coleções publicadas.",
        R"SQL(WITH placar AS (
    SELECT colecao_id,
           COUNT(*) FILTER (WHERE guardou) AS guardados,
           COUNT(*) FILTER (WHERE voto IS TRUE) AS positivos,
           COUNT(*) FILTER (WHERE voto IS FALSE) AS negativos
    FROM interacoes GROUP BY colecao_id
)
SELECT c.id, COALESCE(s.guardados, 0), COALESCE(s.positivos, 0), COALESCE(s.negativos, 0)
FROM colecoes c LEFT JOIN placar s ON s.colecao_id = c.id
WHERE c.publicada ORDER BY c.id;)SQL",
        {"FILTER", "LEFT JOIN"}
    });
}
