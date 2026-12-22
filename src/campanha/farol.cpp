#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase farolBase() {
    return {
    Missao {
        "O pulso sem demora", "Índice B-tree composto / EXPLAIN", "Íris",
        "«A lente do Farol tem milhares de pulsos. Preciso dos cinco mais recentes do setor 7 enquanto o transmissor ainda está aberto.»",
        "Um índice B-tree pode acelerar filtros de igualdade ou intervalo e fornecer uma ordem. Num índice composto, a ordem das chaves importa. Para setor = constante e ORDER BY hora, setor e depois hora é um bom ponto de partida. EXPLAIN mostra o plano escolhido.",
        "Crie em pulsos um índice B-tree de duas chaves, na ordem (setor, hora). Execute EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5. Observe o plano e rode /checar.",
        "pulsos(id, setor, hora, origem, estado)\nA tabela tem 24.000 registros. hora é a posição do pulso no tempo.",
        "Use /plano para comparar com a consulta de referência. CREATE INDEX nome ON pulsos (setor, hora) usa B-tree por padrão. A leitura da árvore pode ocorrer na ordem inversa.",
        "EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;\nCREATE INDEX pulsos_setor_hora ON pulsos (setor, hora);\nEXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;",
        pulsos, "", R"SQL(
SELECT EXISTS (
  SELECT FROM pg_index i JOIN pg_class c ON c.oid = i.indexrelid
  JOIN pg_am a ON a.oid = c.relam
  WHERE i.indrelid = 'pulsos'::regclass AND i.indisvalid AND i.indpred IS NULL
    AND a.amname = 'btree' AND i.indnkeyatts = 2
    AND pg_get_indexdef(i.indexrelid, 1, false) = 'setor'
    AND pg_get_indexdef(i.indexrelid, 2, false) = 'hora'
) AS "Crie um B-tree composto com setor primeiro e hora depois";
)SQL",
        "O feixe encontra os pulsos a tempo. Entre eles aparece um pedido assinado por Duna.",
        false, false, {}, {"CREATE INDEX", "EXPLAIN"}, std::nullopt, true
    },
    Missao {
        "Só os pedidos pendentes", "Índice parcial e por expressão / EXPLAIN", "Íris",
        "«Os nomes vieram de rádios diferentes. 'Antena' e 'antena' são o mesmo lugar. E só me interessam os pedidos que ainda esperam resposta.»",
        "Um índice por expressão guarda o resultado de uma expressão como lower(origem). Um índice parcial cobre as linhas de um predicado. O planejador pode usá-lo quando a condição da consulta implica o predicado. Índices ocupam espaço e têm custo de manutenção nas escritas.",
        "Crie em pulsos um índice de uma chave lower(origem) com WHERE estado = 'pendente'. Depois rode EXPLAIN da busca por lower(origem) = 'antena' e estado = 'pendente'. Rode /checar.",
        "pulsos(id, setor, hora, origem, estado)\nA maioria dos pulsos já foi lida; só uma pequena parte está pendente.",
        "A expressão aparece dentro dos parênteses do índice. A cláusula WHERE vem depois. /plano roda a consulta de referência.",
        "EXPLAIN SELECT id FROM pulsos WHERE lower(origem) = 'antena' AND estado = 'pendente';\nCREATE INDEX pulsos_origem_pendente ON pulsos (lower(origem)) WHERE estado = 'pendente';\nEXPLAIN SELECT id FROM pulsos WHERE lower(origem) = 'antena' AND estado = 'pendente';",
        pulsos, "", R"SQL(
SELECT EXISTS (
  SELECT FROM pg_index i JOIN pg_class c ON c.oid = i.indexrelid
  JOIN pg_am a ON a.oid = c.relam
  WHERE i.indrelid = 'pulsos'::regclass AND i.indisvalid AND i.indnkeyatts = 1
    AND a.amname = 'btree' AND pg_get_indexdef(i.indexrelid, 1, false) = 'lower(origem)'
    AND pg_get_expr(i.indpred, i.indrelid) IN
        ('(estado = ''pendente''::text)', '(''pendente''::text = estado)')
) AS "Indexe lower(origem) somente onde estado = 'pendente'";
)SQL",
        "O Farol separa os pedidos abertos. Alguns pedem o despertar. Outros pedem mais cinco minutos.",
        false, false, {}, {"CREATE INDEX", "EXPLAIN"}, std::nullopt, true
    },
    Missao {
        "O que o Farol sonha", "WITH RECURSIVE / UNION / ciclos", "Oito",
        "No pé da torre, Oito se deita no cabo quente. «O Farol repete o próprio sinal. Siga os cabos. Só assim a gente sabe quem ainda está ouvindo.»",
        "Uma CTE recursiva começa pela âncora. Em cada rodada, o passo lê as linhas da rodada anterior. Execute esta sequência de quatro linhas.\n"
        "WITH RECURSIVE passos(n) AS (VALUES (1) UNION ALL SELECT n + 1 FROM passos WHERE n < 4) SELECT n FROM passos ORDER BY n;\n"
        "VALUES começa em 1. O passo gera 2, 3 e 4 em rodadas sucessivas. A condição n < 4 faz a última rodada ficar vazia.\n\n"
        "Num caminho A → B → C → A, o passo segue o enlace a partir do ponto da rodada anterior. Use UNION para descartar uma linha já vista. Se guardar profundidade, (A, 0) e (A, 3) são linhas diferentes e o ciclo exige outro controle.",
        "Partindo de 'farol', siga os enlaces na direção origem → destino. Use WITH RECURSIVE para listar em uma coluna cada ponto alcançável uma vez, incluindo farol. Ignore pontos desconectados ou com caminho apenas de volta.",
        "enlaces(origem, destino)\nOs enlaces são direcionados. Há ciclos e mais de um caminho para o mesmo ponto.",
        "A âncora pode ser VALUES ('farol'::text). No passo recursivo, ligue a origem do enlace ao ponto da CTE e retorne o destino. Use UNION sem ALL.",
        "WITH RECURSIVE sinal(ponto) AS (\n    VALUES ('farol'::text)\n    UNION\n    SELECT e.destino FROM enlaces e JOIN sinal s ON e.origem = s.ponto\n)\nSELECT ponto FROM sinal;",
        rede, outraRede, "",
        "O rádio dá um estalo. De cada ponto alcançado vem uma voz diferente. Oito gira o botão do sino até o volume de uma conversa.",
        true, false, {"WITH RECURSIVE"}, {}, std::nullopt, false, nullptr, PainelPedagogico::nenhum, std::nullopt,
        "No Pulso você percorreu exatamente dois saltos em enlaces com um self-join. Na recursão, a âncora começa em 'farol', o passo repete esse mesmo JOIN sobre os pontos já alcançados e UNION descarta pontos repetidos para interromper ciclos.",
        "WITH RECURSIVE começa na âncora 'farol' e expande enlaces direcionados (e.origem = s.ponto) rodada a rodada; UNION deduplica cada ponto alcançado e encerra a recursão mesmo em grafos cíclicos."
    }
    };
}
