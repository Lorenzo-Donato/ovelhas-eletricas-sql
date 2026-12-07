#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase arquivoBase() {
    return {
    Missao {
        "A frequência nova", "DML / INSERT ... ON CONFLICT", "Cobre",
        "O vigia segura o rádio com as duas patas. «Se a antena já estiver no registro, troque a frequência. Se ainda não estiver, cadastre. O sino também precisa entrar.»",
        "ON CONFLICT é uma cláusula do INSERT no PostgreSQL. Com DO UPDATE, um conflito em uma chave única vira atualização. EXCLUDED representa a linha proposta pelo INSERT.",
        "Use um único INSERT ... ON CONFLICT DO UPDATE para registrar antena em 92 e sino em 110 na tabela canais. Preserve farol. Rode /checar.",
        "canais(nome, frequencia)",
        "A chave de conflito é nome. Use uma lista VALUES com duas linhas, depois DO UPDATE SET frequencia = EXCLUDED.frequencia.",
        "INSERT INTO canais(nome,frequencia) VALUES ('antena',92),('sino',110)\nON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia;",
        R"SQL(
CREATE TABLE canais(nome text PRIMARY KEY, frequencia integer NOT NULL);
INSERT INTO canais VALUES ('antena',85),('farol',100);
)SQL", "", R"SQL(
SELECT EXISTS (SELECT FROM canais WHERE nome = 'antena' AND frequencia = 92) AS "Atualize a antena",
       EXISTS (SELECT FROM canais WHERE nome = 'sino' AND frequencia = 110) AS "Cadastre o sino",
       EXISTS (SELECT FROM canais WHERE nome = 'farol' AND frequencia = 100)
         AND (SELECT count(*) FROM canais) = 3 AS "Preserve o farol e os três canais finais";
)SQL",
        "O rádio pega uma gravação pela metade. Cobre se aproxima para ouvir, mas a porta do arquivo não o reconhece.",
        false, false, {"ON CONFLICT", "DO UPDATE"}, {"INSERT"}
    },
    Missao {
        "A chave de leitura", "DCL / GRANT / REVOKE", "Cobre",
        "«Quero ver o livro de ocorrências. A chave que me deram abre a tinta e deixa o livro fechado.»",
        "DCL controla permissões. Um papel (role) representa uma identidade ou grupo no PostgreSQL. GRANT concede privilégios; REVOKE retira privilégios concedidos. SELECT permite ler, UPDATE permite alterar.",
        "Dê ao papel vigia permissão SELECT na tabela ocorrencias e retire o UPDATE que ele já tem. O vigia deve poder ler a tabela sem poder gravar. Rode /checar.",
        "ocorrencias(id, mensagem)\nO papel vigia já existe, pode acessar o esquema e começa com UPDATE na tabela.",
        "Use GRANT SELECT ON ocorrencias TO vigia e REVOKE UPDATE ON ocorrencias FROM vigia.",
        "GRANT SELECT ON ocorrencias TO vigia;\nREVOKE UPDATE ON ocorrencias FROM vigia;",
        R"SQL(
CREATE TABLE ocorrencias(id integer PRIMARY KEY, mensagem text NOT NULL);
INSERT INTO ocorrencias VALUES (1,'Oito autorizou o despertar sob pedido do rebanho.');
GRANT UPDATE ON ocorrencias TO vigia;
)SQL", "", R"SQL(
SELECT has_table_privilege('vigia','ocorrencias','SELECT') AS "Conceda SELECT a vigia",
       NOT has_table_privilege('vigia','ocorrencias','INSERT, UPDATE, DELETE, TRUNCATE')
       AND NOT has_any_column_privilege('vigia','ocorrencias','INSERT, UPDATE')
         AS "Retire UPDATE e mantenha a tabela sem privilégios de escrita",
       EXISTS (SELECT FROM ocorrencias WHERE id = 1 AND mensagem = 'Oito autorizou o despertar sob pedido do rebanho.')
         AND (SELECT count(*) FROM ocorrencias) = 1 AS "Preserve o registro de ocorrência";
)SQL",
        "Cobre lê a autorização em voz alta. Oito se lembra de ter escolhido cada palavra.",
        false, false, {}, {"GRANT", "REVOKE"}
    },
    Missao {
        "Dois testes para um sino", "TCL / BEGIN / COMMIT / ROLLBACK", "Cobre",
        "«O último teste queimou uma bobina. Quero tentar noventa e nove no simulador, desfazer o teste e gravar as cargas reais juntas.»",
        "Fora de BEGIN, cada comando bem-sucedido é confirmado automaticamente. Dentro do bloco, COMMIT confirma todas as mudanças juntas e ROLLBACK descarta todas. Um erro de SQL pode abortar o bloco; use ROLLBACK antes de começar outro. O painel distingue cargas pendentes das confirmadas.",
        "Em painel, dentro de uma transação, teste 99 no sino e desfaça com ROLLBACK. Em outra, grave 35 no sino e 45 na ponte e confirme com COMMIT. Rode /checar.",
        "painel(circuito, carga)\nO sino começa em 10 e a ponte em 20.",
        "Abra e encerre cada transação explicitamente. Para enviar o roteiro inteiro, abra /editor, cole o SQL e digite /rodar no prompt rascunho>. Depois use /checar.",
        "BEGIN;\nUPDATE painel SET carga = 99 WHERE circuito = 'sino';\nROLLBACK;\nBEGIN;\nUPDATE painel SET carga = 35 WHERE circuito = 'sino';\nUPDATE painel SET carga = 45 WHERE circuito = 'ponte';\nCOMMIT;",
        painel, "", R"SQL(
SELECT EXISTS (SELECT FROM painel WHERE circuito='sino' AND carga=35) AS "Confirme 35 no sino",
       EXISTS (SELECT FROM painel WHERE circuito='ponte' AND carga=45) AS "Confirme 45 na ponte",
       (SELECT count(*) FROM painel) = 2 AS "Preserve os dois circuitos";
)SQL",
        "O sino toca tão baixo que as ovelhas adormecidas mexem apenas as orelhas.",
        false, false, {}, {"BEGIN", "sino=99", "ROLLBACK", "BEGIN", "UPDATE", "COMMIT"}, std::nullopt, true,
        nullptr, PainelPedagogico::circuitos
    }
    };
}
