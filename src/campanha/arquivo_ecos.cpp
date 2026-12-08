#include "campanha/conteudo.hpp"

namespace {
constexpr auto canaisMais = R"SQL(
SELECT (SELECT array_agg(nome || '/' || frequencia ORDER BY frequencia) FROM canais)
 = ARRAY['antena/92','farol/100','sino/110'] AS "Confira as três frequências";
)SQL";
}

DistritoExtras arquivoExtras(const DistritoBase& base) {
    return {
        estadoExtra(base[0], {
            "Ajuste de sintonia", "«Se já existe frequência, julgue a diferença. Se é um canal novo, use o valor inteiro.»",
            "Na ação DO UPDATE, a tabela tem o valor atual e EXCLUDED tem o valor proposto. Os dois podem participar da mesma expressão.",
            "Faça um upsert para acrescentar 7 à frequência atual de antena e incluir sino em 110. Preserve farol.",
            "A linha proposta para antena leva 7. Em DO UPDATE some canais.frequencia e EXCLUDED.frequencia.",
            "INSERT INTO canais VALUES ('antena',7),('sino',110) ON CONFLICT (nome) DO UPDATE\nSET frequencia = canais.frequencia + EXCLUDED.frequencia;"
        }, canaisMais, {"INSERT"}, {"ON CONFLICT", "DO UPDATE", "EXCLUDED"}),
        estadoExtra(base[0], {
            "Atualização sem retrocesso", "Cobre recebe uma fita antiga. Farol aparece com 90, mas a frequência atual é 100.",
            "Um WHERE em DO UPDATE avalia a condição somente para linhas que tiveram conflito. Linhas novas seguem o INSERT.",
            "Num único upsert, proponha antena em 92, farol em 90 e sino em 110. Em caso de conflito, atualize somente se o valor proposto for maior que o atual.",
            "Depois de SET, compare EXCLUDED.frequencia com canais.frequencia em WHERE.",
            "INSERT INTO canais VALUES ('antena',92),('farol',90),('sino',110) ON CONFLICT (nome) DO UPDATE\nSET frequencia=EXCLUDED.frequencia WHERE EXCLUDED.frequencia > canais.frequencia;"
        }, canaisMais, {"INSERT"}, {"ON CONFLICT", "DO UPDATE", "WHERE"}),
        estadoExtra(base[1], {
            "Uma coluna de cada vez", "Cobre só precisa contar os IDs. O texto de cada ocorrência fica com quem escreveu.",
            "GRANT pode indicar colunas. Por exemplo, GRANT SELECT (titulo) ON boletins TO leitor concede leitura de titulo. "
            "Se leitor já possui SELECT na tabela inteira, esse privilégio continua dando acesso às demais colunas. "
            "has_column_privilege('leitor', 'boletins', 'rascunho', 'SELECT') também considera permissões obtidas por outros papéis ou por PUBLIC.",
            "Conceda ao vigia leitura de ocorrencias.id, sem acesso a mensagem. Revogue o privilégio UPDATE que ele já tem.",
            "Use GRANT SELECT (id) ON ocorrencias TO vigia. Verifique com /checar.",
            "GRANT SELECT (id) ON ocorrencias TO vigia;\nREVOKE UPDATE ON ocorrencias FROM vigia;"
        }, R"SQL(
SELECT has_column_privilege('vigia','ocorrencias','id','SELECT') AS "Autorize a leitura de id",
 NOT has_column_privilege('vigia','ocorrencias','mensagem','SELECT') AS "Proteja mensagem",
 NOT has_table_privilege('vigia','ocorrencias','UPDATE,INSERT,DELETE,TRUNCATE')
 AND NOT has_any_column_privilege('vigia','ocorrencias','UPDATE,INSERT') AS "Retire a escrita";
)SQL", {"GRANT", "REVOKE"}),
        estadoExtra(base[1], {
            "Uma janela para o arquivo", "«Quero um painel público que mostre a lista de números. O livro fica guardado.»",
            "Uma view comum guarda a definição de uma consulta. Você pode autorizar a leitura dessa view enquanto mantém a tabela base restrita.",
            "Crie a view ocorrencias_publicas com uma única coluna id vinda de ocorrencias. Dê SELECT na view ao vigia, sem leitura ou escrita na tabela original.",
            "Use CREATE VIEW, GRANT para a view e REVOKE para a permissão inicial de UPDATE na tabela.",
            "CREATE VIEW ocorrencias_publicas AS SELECT id FROM ocorrencias;\nGRANT SELECT ON ocorrencias_publicas TO vigia;\nREVOKE UPDATE ON ocorrencias FROM vigia;"
        }, R"SQL(
SELECT
 EXISTS (SELECT FROM pg_class WHERE oid=to_regclass('ocorrencias_publicas') AND relkind='v')
 AND ARRAY(SELECT attname::text FROM pg_attribute WHERE attrelid=to_regclass('ocorrencias_publicas')
           AND attnum>0 AND NOT attisdropped)=ARRAY['id']
 AND (SELECT array_agg(id ORDER BY id) FROM ocorrencias_publicas)
      =(SELECT array_agg(id ORDER BY id) FROM ocorrencias) AS "A view deve expor apenas os IDs",
 has_table_privilege('vigia','ocorrencias_publicas','SELECT') AS "Conceda leitura da view",
 NOT has_table_privilege('vigia','ocorrencias','SELECT,UPDATE,INSERT,DELETE,TRUNCATE')
 AND NOT has_any_column_privilege('vigia','ocorrencias','SELECT,UPDATE,INSERT') AS "Restrinja a tabela base";
)SQL", {"CREATE VIEW", "GRANT", "REVOKE"}),
        estadoExtra(base[2], {
            "Dois circuitos, um teste", "Cobre simula um pico simultâneo. Na operação real, só a ponte precisa de ajuste.",
            "Uma transação pode agrupar mudanças em várias linhas. O ROLLBACK desfaz o bloco inteiro, e outra transação pode começar em seguida.",
            "Abra uma transação, teste 99 no sino e na ponte nessa ordem, e desfaça. Em nova transação, grave 55 na ponte e confirme. O sino deve terminar em 10.",
            "Use dois UPDATE na primeira transação antes de ROLLBACK e um UPDATE na segunda.",
            "BEGIN;\nUPDATE painel SET carga=99 WHERE circuito='sino';\nUPDATE painel SET carga=99 WHERE circuito='ponte';\nROLLBACK;\nBEGIN;\nUPDATE painel SET carga=55 WHERE circuito='ponte';\nCOMMIT;"
        }, R"SQL(
SELECT (SELECT array_agg(carga ORDER BY circuito = 'sino') FROM painel)=ARRAY[55,10] AS "Deixe ponte em 55 e sino em 10";
)SQL", {"BEGIN", "sino=99", "ponte=99", "ROLLBACK", "BEGIN", "UPDATE", "COMMIT"}),
        estadoExtra(base[2], {
            "Uma vigília isolada", "«A decisão final precisa de uma visão coerente do painel. Primeiro descarte o teste e reabra o circuito.»",
            "SET TRANSACTION ISOLATION LEVEL configura a transação corrente. Faça isso antes de consultar ou alterar o painel. SERIALIZABLE é o nível de isolamento mais estrito.",
            "Teste 99 no sino e desfaça numa transação. Comece outra no nível SERIALIZABLE via SET TRANSACTION, grave sino 37 e ponte 42 e confirme.",
            "Depois do segundo BEGIN, use SET TRANSACTION ISOLATION LEVEL SERIALIZABLE antes do primeiro UPDATE.",
            "BEGIN;\nUPDATE painel SET carga=99 WHERE circuito='sino';\nROLLBACK;\nBEGIN;\nSET TRANSACTION ISOLATION LEVEL SERIALIZABLE;\nUPDATE painel SET carga=37 WHERE circuito='sino';\nUPDATE painel SET carga=42 WHERE circuito='ponte';\nCOMMIT;"
        }, R"SQL(
SELECT (SELECT array_agg(carga ORDER BY circuito = 'sino') FROM painel)=ARRAY[42,37] AS "Confirme ponte em 42 e sino em 37";
)SQL", {"BEGIN", "sino=99", "ROLLBACK", "BEGIN", "SET", "UPDATE", "COMMIT"},
        {"SET TRANSACTION ISOLATION LEVEL SERIALIZABLE"})
    };
}
