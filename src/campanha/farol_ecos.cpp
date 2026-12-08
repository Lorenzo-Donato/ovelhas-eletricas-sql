#include "campanha/conteudo.hpp"

DistritoExtras farolExtras(const DistritoBase& base) {
    return {
        estadoExtra(base[0], {
            "Duas direções, uma árvore", "Íris amplia a busca. «Quero o setor crescente, mas o pulso mais recente primeiro dentro dele.»",
            "Uma árvore pode ser lida na direção inversa, invertendo todas as chaves. Uma ordenação com sentidos mistos pode pedir uma definição explícita de cada chave.",
            "Crie um B-tree em pulsos com (setor ASC, hora DESC). Compare o EXPLAIN da busca pelos primeiros 10 pulsos ordenados por setor ASC, hora DESC e valide.",
            "Coloque ASC e DESC no CREATE INDEX. /plano compara o EXPLAIN original com o atual.",
            "EXPLAIN SELECT setor, hora FROM pulsos ORDER BY setor ASC, hora DESC LIMIT 10;\nCREATE INDEX pulsos_direcoes ON pulsos (setor ASC, hora DESC);\nEXPLAIN SELECT setor, hora FROM pulsos ORDER BY setor ASC, hora DESC LIMIT 10;"
        }, R"SQL(
SELECT EXISTS (SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid JOIN pg_am a ON a.oid=c.relam
 WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid AND i.indpred IS NULL
 AND i.indnkeyatts=2 AND pg_get_indexdef(i.indexrelid,1,false)='setor'
 AND pg_get_indexdef(i.indexrelid,2,false)='hora' AND (i.indoption[0] & 1)=0 AND (i.indoption[1] & 1)=1)
 AS "Indexe setor crescente e hora decrescente";
)SQL", {"CREATE INDEX", "EXPLAIN"}),
        estadoExtra(base[0], {
            "Uma viagem a menos", "Íris quer ver se o índice pode entregar os dados da consulta sem buscar cada linha na tabela.",
            "INCLUDE guarda colunas extras no índice sem torná-las chaves de ordenação. Um Index Only Scan ainda pode consultar a tabela para checar visibilidade.",
            "Crie o B-tree (setor, hora) com INCLUDE (id). Compare o EXPLAIN dos cinco pulsos mais recentes do setor 7 e valide.",
            "Acrescente INCLUDE (id) depois das duas chaves. Use /plano para ver o tipo de scan escolhido.",
            "EXPLAIN SELECT id, hora FROM pulsos WHERE setor=7 ORDER BY hora DESC LIMIT 5;\nCREATE INDEX pulsos_cobertura ON pulsos(setor, hora) INCLUDE (id);\nEXPLAIN SELECT id, hora FROM pulsos WHERE setor=7 ORDER BY hora DESC LIMIT 5;"
        }, R"SQL(
SELECT EXISTS (SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid JOIN pg_am a ON a.oid=c.relam
 WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid AND i.indpred IS NULL
 AND i.indnkeyatts=2 AND i.indnatts=3 AND pg_get_indexdef(i.indexrelid,1,false)='setor'
 AND pg_get_indexdef(i.indexrelid,2,false)='hora' AND pg_get_indexdef(i.indexrelid,3,false)='id')
 AS "Use setor e hora como chaves e id como coluna incluída";
)SQL", {"CREATE INDEX", "EXPLAIN"}, {"INCLUDE"}),
        estadoExtra(base[1], {
            "A frequência de quem já respondeu", "Íris troca o filtro do rádio. «Quero consultar os sinais lidos usando a forma em maiúsculas.»",
            "A expressão e o predicado do índice devem corresponder à forma da consulta que o planejador precisa atender.",
            "Crie um índice por upper(origem) só para estado = 'lido'. Rode EXPLAIN da consulta por upper(origem) = 'ANTENA' no mesmo estado e valide.",
            "Troque lower por upper nos dois lugares e use o predicado dos pulsos lidos.",
            "EXPLAIN SELECT id FROM pulsos WHERE upper(origem)='ANTENA' AND estado='lido';\nCREATE INDEX pulsos_origem_lida ON pulsos (upper(origem)) WHERE estado='lido';\nEXPLAIN SELECT id FROM pulsos WHERE upper(origem)='ANTENA' AND estado='lido';"
        }, R"SQL(
SELECT EXISTS (SELECT FROM pg_index i WHERE i.indrelid='pulsos'::regclass AND i.indisvalid AND i.indnkeyatts=1
 AND pg_get_indexdef(i.indexrelid,1,false)='upper(origem)'
 AND pg_get_expr(i.indpred,i.indrelid) IN ('(estado = ''lido''::text)','(''lido''::text = estado)'))
 AS "Indexe upper(origem) somente para pulsos lidos";
)SQL", {"CREATE INDEX", "EXPLAIN"}),
        estadoExtra(base[1], {
            "A fresta do setor sete", "«O setor sete só precisa das pendências mais recentes de cada origem», diz Íris.",
            "Um índice parcial pode ter mais de uma chave e mais de uma condição. Com igualdade na primeira chave, a segunda pode resolver a ordenação.",
            "Crie um B-tree em (lower(origem), hora) restrito a estado = 'pendente' e setor = 7. Compare EXPLAIN para localizar até cinco sinais recentes da origem antena nesse recorte.",
            "Use WHERE estado='pendente' AND setor=7 no índice. Repita as duas condições e ORDER BY hora DESC na busca.",
            "EXPLAIN SELECT id, hora FROM pulsos WHERE estado='pendente' AND setor=7 AND lower(origem)='antena' ORDER BY hora DESC LIMIT 5;\nCREATE INDEX pulsos_fresta ON pulsos (lower(origem),hora) WHERE estado='pendente' AND setor=7;\nEXPLAIN SELECT id, hora FROM pulsos WHERE estado='pendente' AND setor=7 AND lower(origem)='antena' ORDER BY hora DESC LIMIT 5;"
        }, R"SQL(
SELECT EXISTS (SELECT FROM pg_index i JOIN pg_class c ON c.oid=i.indexrelid JOIN pg_am a ON a.oid=c.relam
 WHERE i.indrelid='pulsos'::regclass AND a.amname='btree' AND i.indisvalid AND i.indnkeyatts=2
 AND pg_get_indexdef(i.indexrelid,1,false)='lower(origem)' AND pg_get_indexdef(i.indexrelid,2,false)='hora'
 AND pg_get_expr(i.indpred,i.indrelid) IN (
 '((estado = ''pendente''::text) AND (setor = 7))','((setor = 7) AND (estado = ''pendente''::text))'))
 AS "Combine as chaves e indexe só pendências do setor 7";
)SQL", {"CREATE INDEX", "EXPLAIN"}),
        consultaExtra(base[2], {
            "O menor número de saltos", "«Quero avisar quem está perto primeiro. O caminho mais curto pode mudar a ordem da chamada.»",
            "Quando a linha recursiva carrega profundidade, UNION sozinho não impede ciclos. Guarde os nós já visitados em um array. "
            "Em um trajeto A → B, 'A' = ANY(ARRAY['A','B']) retorna true, então o passo rejeita o retorno a A. "
            "Para seguir a um ponto novo, ARRAY['A','B'] || 'C'::text devolve {A,B,C}. Cada caminho guarda seu próprio array.",
            "Mostre ponto alcançável a partir de farol e o menor número de enlaces para chegar até ele. Farol tem distância 0. Ignore pontos desconectados.",
            "Na âncora use ARRAY['farol'::text]. No passo recursivo, impeça que o destino já esteja em ANY(trilha) e incremente a distância. Depois use MIN.",
            "WITH RECURSIVE caminhos(ponto, passos, trilha) AS (\n VALUES ('farol'::text, 0, ARRAY['farol'::text])\n UNION ALL SELECT e.destino, c.passos+1, c.trilha || e.destino\n FROM caminhos c JOIN enlaces e ON e.origem=c.ponto WHERE NOT e.destino=ANY(c.trilha)\n) SELECT ponto, MIN(passos) FROM caminhos GROUP BY ponto;"
        }, {"WITH RECURSIVE", "MIN", "GROUP BY"}),
        consultaExtra(base[2], {
            "Quantos caminhos chegam até aqui?", "Oito ouve o mesmo chamado duas vezes, de cabos diferentes. «Quantos caminhos levaram essa voz?»",
            "CYCLE marca as linhas que repetem um ponto no mesmo caminho e impede que elas continuem a recursão. "
            "Depois do parêntese da CTE, escreva CYCLE ponto SET ciclo USING trilha. A coluna ciclo é booleana e trilha guarda a sequência visitada. "
            "Em A → B → A, a segunda visita a A fica marcada. Na consulta externa, WHERE NOT ciclo remove essa linha. UNION ALL preserva caminhos diferentes para contar.",
            "Para cada ponto alcançável, mostre o nome, a distância mínima e a quantidade de caminhos simples a partir de farol. A âncora é um caminho de comprimento zero. Use CYCLE e descarte as linhas marcadas.",
            "Acrescente CYCLE ponto SET ciclo USING trilha depois do fechamento da CTE. Na consulta externa, use WHERE NOT ciclo, MIN e COUNT.",
            "WITH RECURSIVE caminhos(ponto, passos) AS (\n VALUES ('farol'::text, 0)\n UNION ALL SELECT e.destino, c.passos+1 FROM caminhos c JOIN enlaces e ON e.origem=c.ponto\n) CYCLE ponto SET ciclo USING trilha\nSELECT ponto, MIN(passos), COUNT(*) FROM caminhos WHERE NOT ciclo GROUP BY ponto;"
        }, {"WITH RECURSIVE", "UNION ALL", "CYCLE", "COUNT"})
    };
}
