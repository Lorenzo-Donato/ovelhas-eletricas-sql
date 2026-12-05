#include "campanha/queries/conteudo.hpp"

void consultasDeRede(MissoesQueries& m) {
    m[3] = desafio({
        "Quem fala a minha frequência", "EXISTS correlacionado / conjuntos / ranking", "Nuvem",
        "Nuvem gira o rádio entre estática e vozes conhecidas. «Quero uma ovelha que saiba de ponte e de carga, mesmo se publicou uma coisa e só reuniu a outra.»",
        "Quando a pergunta é se um vínculo existe, EXISTS evita que vários recados sobre o mesmo assunto multipliquem uma linha. Faça uma linha por dupla candidata/tema e conte os temas que encontram um caminho.",
        "Recomende ovelhas que não sejam a leitora nem da equipe (staff). Um tema de interesses conta se a candidata publicou um recado público sobre ele ou se publicou uma coleção com algum recado público sobre ele. Mostre id, nome e quantidade de temas distintos. Ordene com selo primeiro, contagem DESC e id ASC.",
        "ovelhas(id, nome, selo, staff), plantao(leitora_id), interesses(tema), recados(id, autora_id, tema, publico), colecoes(id, autora_id, publicada), itens_colecao(colecao_id, recado_id).",
        "Faça CROSS JOIN com interesses. No filtro, combine dois EXISTS correlacionados: autoria de recado e curadoria de coleção.",
        R"SQL(SELECT o.id, o.nome, COUNT(*) AS temas
FROM ovelhas o CROSS JOIN interesses t CROSS JOIN plantao p
WHERE o.id <> p.leitora_id AND NOT o.staff
AND (
    EXISTS (SELECT 1 FROM recados r WHERE r.autora_id = o.id AND r.tema = t.tema AND r.publico)
    OR EXISTS (
        SELECT 1 FROM colecoes c JOIN itens_colecao i ON i.colecao_id = c.id
        JOIN recados r ON r.id = i.recado_id
        WHERE c.autora_id = o.id AND c.publicada AND r.publico AND r.tema = t.tema
    )
)
GROUP BY o.id, o.nome, o.selo
ORDER BY o.selo DESC, temas DESC, o.id;)SQL",
        {"EXISTS", "GROUP BY"}
    });
    m[4] = desafio({
        "Amigas das amigas do Farol", "Grafo não direcionado / COUNT DISTINCT / anti-join", "Duna",
        "«As amizades estão anotadas na ordem do pedido. Para sugerir um novo contato, a gente precisa poder caminhar nos dois sentidos.»",
        "Normalize cada amizade aceita em duas arestas. Percorra dois saltos e conte os intermediários distintos. Faça a exclusão consultando todos os vínculos diretos, mesmo os pendentes ou recusados.",
        "Sugira contatos de segundo grau da leitora por amizades aceitas. Exclua a leitora, staff e quem já tem qualquer vínculo direto com ela, em qualquer sentido. Mostre id, nome e número de amigas em comum. Ordene por contagem DESC e id ASC.",
        "vinculos(origem_id, destino_id, estado), ovelhas(id, nome, staff), plantao(leitora_id).",
        "Use UNION ALL para criar as duas direções. Depois ligue arestas duas vezes e use NOT EXISTS contra vinculos sem filtrar estado.",
        R"SQL(WITH arestas AS (
    SELECT origem_id AS de, destino_id AS para FROM vinculos WHERE estado = 'aceita'
    UNION ALL
    SELECT destino_id, origem_id FROM vinculos WHERE estado = 'aceita'
)
SELECT o.id, o.nome, COUNT(DISTINCT a.para) AS comuns
FROM plantao p JOIN arestas a ON a.de = p.leitora_id
JOIN arestas b ON b.de = a.para JOIN ovelhas o ON o.id = b.para
WHERE o.id <> p.leitora_id AND NOT o.staff
AND NOT EXISTS (
    SELECT 1 FROM vinculos v
    WHERE (v.origem_id = p.leitora_id AND v.destino_id = o.id)
       OR (v.destino_id = p.leitora_id AND v.origem_id = o.id)
)
GROUP BY o.id, o.nome ORDER BY comuns DESC, o.id;)SQL",
        {"WITH", "NOT EXISTS", "COUNT ( DISTINCT"}
    });
}
