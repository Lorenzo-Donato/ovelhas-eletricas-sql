#include "campanha.hpp"

namespace {
constexpr auto rebanho = R"SQL(
CREATE TABLE setores(id integer PRIMARY KEY, nome text NOT NULL);
INSERT INTO setores VALUES (1,'Antena'),(2,'Oficina'),(3,'Pasto'),(4,'Estacao');
CREATE TABLE ovelhas (
    id integer PRIMARY KEY, nome text NOT NULL, setor_id integer REFERENCES setores,
    carga integer NOT NULL, sonho text, acordada boolean NOT NULL
);
INSERT INTO ovelhas VALUES
    (1,'Oito',1,92,'chuva',true),(2,'Nuvem',2,41,NULL,false),
    (3,'Pixel',1,83,'mar',true),(4,'Faísca',3,77,'grama',true),
    (5,'Lua',2,25,NULL,false),(6,'Duna',NULL,96,'areia',true);
)SQL";
constexpr auto outroRebanho = R"SQL(
CREATE TABLE setores(id integer PRIMARY KEY, nome text NOT NULL);
INSERT INTO setores VALUES (10,'Torre'),(12,'Jardim'),(17,'Garagem'),(21,'Doca');
CREATE TABLE ovelhas (
    id integer PRIMARY KEY, nome text NOT NULL, setor_id integer REFERENCES setores,
    carga integer NOT NULL, sonho text, acordada boolean NOT NULL
);
INSERT INTO ovelhas VALUES
    (1,'Fio',10,78,NULL,true),(2,'Iris',12,81,'lua',true),
    (3,'Neon',10,99,'rio',true),(4,'Eco',17,31,NULL,false),
    (5,'Renda',12,28,'noite',false),(6,'Sal',NULL,94,'duna',true),
    (7,'Vaga',10,88,NULL,true),(8,'Bela',12,94,'sino',true);
)SQL";
constexpr auto painel = R"SQL(
CREATE TABLE painel (circuito text PRIMARY KEY, carga integer NOT NULL);
INSERT INTO painel VALUES ('sino',10),('ponte',20);
CREATE FUNCTION registrar_teste() RETURNS trigger LANGUAGE plpgsql AS $$
BEGIN
    RAISE NOTICE USING ERRCODE = 'P0OV1', MESSAGE = NEW.circuito || '=' || NEW.carga::text;
    RETURN NEW;
END;
$$;
CREATE TRIGGER teste_painel AFTER UPDATE ON painel
FOR EACH ROW EXECUTE FUNCTION registrar_teste();
)SQL";
constexpr auto pulsos = R"SQL(
CREATE TABLE pulsos(id integer PRIMARY KEY, setor integer NOT NULL,
                    hora integer NOT NULL, origem text NOT NULL, estado text NOT NULL);
INSERT INTO pulsos
SELECT n, n % 80, n, CASE WHEN n % 97 = 0 THEN 'Antena' ELSE 'Pasto' END,
       CASE WHEN n % 43 = 0 THEN 'pendente' ELSE 'lido' END
FROM generate_series(1,24000) AS n;
ANALYZE pulsos;
)SQL";
constexpr auto rede = R"SQL(
CREATE TABLE enlaces(origem text NOT NULL, destino text NOT NULL,
                     PRIMARY KEY(origem, destino));
INSERT INTO enlaces VALUES ('farol','antena'),('farol','banco'),('antena','pasto'),
   ('banco','arquivo'),('arquivo','antena'),('pasto','farol'),('arquivo','sino'),
   ('ilha','estufa');
)SQL";
constexpr auto outraRede = R"SQL(
CREATE TABLE enlaces(origem text NOT NULL, destino text NOT NULL,
                     PRIMARY KEY(origem, destino));
INSERT INTO enlaces VALUES ('farol','lago'),('farol','abismo'),('lago','duna'),
   ('duna','lago'),('duna','ponte'),('ponte','farol'),('abismo','duna'),
   ('ponte','chuva'),('janela','farol');
)SQL";
}

const std::vector<Distrito> distritos = {
    {"Pasto de Espera", "Primeiras consultas", R"ART(
       .                         .
          _  _          _  _
        _( \/ )_      _( \/ )_
       (       o>    (       o>
        '-m-m-'       '-m-m-'
   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "Oito põe a orelha no chão. O sino das cinco bateu dentro da terra, onde os cabos deveriam levar só energia."},
    {"Estação das Pontes", "Relações e agregações", R"ART(
            |\                    /|
       _____|_\__________________/_|_____
       \___/\___/\___/\___/\___/\___/___/
     ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
)ART", "Os registros da estação mostram que o sino chegou a todos os setores. Alguém na oficina cortou o fio de resposta."},
    {"Oficina de Lã", "Estrutura e integridade", R"ART(
           _____   ___   _____
          |     |_|   |_|     |
          |  [o]     [o]  [] |
       ___|_________//________|___
          /_/  /_/     \_\  \_\
)ART", "Íris entrega o fio arrancado. No cobre, uma inscrição microscópica identifica a voz que ordenava o despertar. A voz é de Oito."},
    {"Arquivo do Vigia", "Dados e permissões", R"ART(
     +--------+  +--------+  +----+
     | -   -  |  | -   -  |  | () |
     | ,===.  |  | ,===.  |  | || |
     +--------+  +--------+  +----+
)ART", "O registro contém o pedido de Oito para que o rebanho só acorde quando pedir. O controlador perdeu a última parte da frase."},
    {"Subsolo da Hora", "Transações e consultas em etapas", R"ART(
             .--------.
           .'    12    '.
          | 9    |     3 |
          |      o--     |
           '.     6    .'
             '--------'
)ART", "Quando o sino volta a funcionar, ele toca uma única vez. A rede responde de baixo do Farol, com vozes que Oito reconhece."},
    {"Farol dos Sonhos", "Janelas, índices e recursão", R"ART(
            .     /\     .
         <------ /[]\ ------>
                |::::|
                | [] |
       _________|____|_________
)ART", ""}
};

const std::vector<Missao> missoes = {
    {
        "O censo das 05h", "SELECT", "Oito",
        "Oito empurra você com o focinho. «Todo mundo dormiu na mesma hora. Leia as plaquinhas antes que elas apaguem.»",
        "Uma tabela organiza dados em linhas e colunas. Cada linha de ovelhas descreve um animal. SELECT escolhe as colunas. FROM indica de qual tabela elas vêm.",
        "Mostre o nome e a carga de todas as ovelhas, nessa ordem de colunas. A ordem das linhas é livre.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "Ponha uma vírgula entre nome e carga. Um ponto e vírgula pode encerrar o comando.",
        "SELECT nome, carga FROM ovelhas;",
        rebanho, outroRebanho, "",
        "Oito conta seis crachás. «Ainda estamos todos aqui.» O primeiro poste acende.",
        true, false, {},
        {},
        Preencher{{"SELECT ", " FROM ", ";"}, {"colunas", "tabela"}}
    },
    {
        "Carga para atravessar", "WHERE / ORDER BY / LIMIT", "Oito",
        "«A ponte tem energia para duas viagens. Quero mandar as baterias mais carregadas primeiro.»",
        "WHERE mantém apenas linhas que satisfazem uma condição. ORDER BY define a sequência de saída. DESC ordena do maior para o menor. LIMIT limita o número de linhas depois da ordenação.",
        "Mostre nome e carga das duas ovelhas com maior carga entre as que têm pelo menos 80. Ordene por carga decrescente e, em caso de empate, por nome crescente.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "Use carga >= 80. Separe os dois critérios de ordenação com uma vírgula. ASC é a ordem crescente padrão.",
        "SELECT nome, carga FROM ovelhas\nWHERE carga >= 80\nORDER BY carga DESC, nome ASC\nLIMIT 2;",
        rebanho, outroRebanho, "",
        "Duna cruza a ponte. Um segundo par de pegadas aparece na fuligem.",
        true, true, {"WHERE", "ORDER BY", "LIMIT"}, {},
        Preencher{{"SELECT nome, carga FROM ovelhas\nWHERE ", "\nORDER BY ", "\nLIMIT ", ";"}, {"condição", "ordenação", "limite"}}
    },
    {
        "O sonho sem nome", "NULL / IS NULL / COALESCE", "Nuvem",
        "«No meu crachá, o sonho está em branco. Isso quer dizer que eu parei de sonhar?»",
        "NULL representa um valor ausente ou desconhecido. Use IS NULL para localizar a ausência. COALESCE devolve o primeiro argumento que tiver valor, e pode mostrar um rótulo na saída sem alterar o dado.",
        "Liste nome e o texto 'sem registro' para as ovelhas cujo sonho é NULL. Use IS NULL e mostre o rótulo com COALESCE.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "COALESCE(sonho, 'sem registro') pode ser a segunda coluna do SELECT. Use a coluna sonho original na condição WHERE.",
        "SELECT nome, COALESCE(sonho, 'sem registro') AS relato\nFROM ovelhas\nWHERE sonho IS NULL;",
        rebanho, outroRebanho, "",
        "Nuvem guarda a plaquinha virada para cima. «Então ainda posso contar o que vi.»",
        true, false, {"COALESCE", "IS NULL"}, {},
        Preencher{{"SELECT nome, ", "\nFROM ovelhas\nWHERE ", ";"}, {"expressão para o relato", "condição do filtro"}}
    },
    {
        "Duas placas para cada lugar", "INNER JOIN / chaves", "Faísca",
        "«Os crachás guardam número, as placas guardam nome. Como eu descubro quem pegou a linha da Antena?»",
        "JOIN combina linhas de duas tabelas. ON define como elas correspondem. setores.id identifica um setor. A coluna ovelhas.setor_id aponta para esse identificador. Um INNER JOIN mantém pares que correspondem.",
        "Mostre o nome de cada ovelha com setor cadastrado e o nome do setor correspondente. Use JOIN para ligar as duas tabelas.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Use o como alias de ovelhas e s como alias de setores. A correspondência é o.setor_id = s.id. Selecione o.nome e s.nome.",
        "SELECT o.nome, s.nome FROM ovelhas AS o\nJOIN setores AS s ON o.setor_id = s.id;",
        rebanho, outroRebanho, "",
        "As placas voltam a piscar em sincronia. Faísca nota que Duna sumiu do painel.",
        true, false, {"JOIN"}
    },
    {
        "A ovelha fora da rota", "LEFT JOIN / COALESCE", "Duna",
        "Duna aparece de trás de uma pilastra. «No mapa eu desapareci. Posso continuar na lista enquanto meu setor está em branco?»",
        "LEFT JOIN preserva todas as linhas da tabela à esquerda. Quando falta uma correspondência à direita, as colunas da direita recebem NULL.",
        "Mostre o nome de todas as ovelhas e seu setor. Exiba 'sem setor' quando não houver correspondência. Use LEFT JOIN.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Ponha ovelhas à esquerda do JOIN e aplique COALESCE a s.nome na lista de colunas.",
        "SELECT o.nome, COALESCE(s.nome, 'sem setor')\nFROM ovelhas AS o LEFT JOIN setores AS s ON o.setor_id = s.id;",
        rebanho, outroRebanho, "",
        "A lâmpada de Duna pisca na margem do painel. Ela decide ajudar na contagem.",
        true, false, {"LEFT"}
    },
    {
        "Onde o sino faz eco", "GROUP BY / COUNT / HAVING", "Faísca",
        "«Com duas vozes ou mais dá para ouvir o sino do outro lado. Onde nós temos gente suficiente?»",
        "GROUP BY reúne linhas com a mesma chave. COUNT(*) conta as linhas de cada grupo. HAVING filtra os grupos depois da agregação. WHERE pode filtrar as linhas antes de agrupá-las.",
        "Mostre o nome e a contagem de ovelhas dos setores que têm pelo menos duas. Use GROUP BY e HAVING; deixe de fora ovelhas sem setor.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Junte as tabelas, agrupe por s.id e s.nome e use HAVING COUNT(*) >= 2.",
        "SELECT s.nome, COUNT(*) AS total\nFROM setores AS s JOIN ovelhas AS o ON o.setor_id = s.id\nGROUP BY s.id, s.nome\nHAVING COUNT(*) >= 2;",
        rebanho, outroRebanho, "",
        "Faísca grava o eco de cada grupo. Ao ouvir os registros juntos, ela identifica um clique vindo da oficina.",
        true, false, {"GROUP BY", "HAVING", "COUNT"}
    },
    {
        "Uma baia que aguenta o tranco", "DDL / CREATE TABLE / PRIMARY KEY / CHECK", "Íris",
        "Íris ergue uma porta recém-soldada. «Preciso de baias identificáveis de verdade. A última planilha aceitava uma baia com capacidade de menos duas ovelhas.»",
        "DDL é a linguagem de definição de dados. CREATE TABLE cria a estrutura. PRIMARY KEY identifica cada linha de forma única. NOT NULL exige um valor e CHECK aplica uma condição ao valor informado.",
        "Crie baias com codigo do tipo text como chave primária. Defina capacidade como integer obrigatório, com CHECK para exigir valor maior que zero. Rode /checar.",
        "A oficina começa vazia nesta missão.",
        "Defina as restrições logo após os tipos. Use codigo text PRIMARY KEY e capacidade integer NOT NULL CHECK (...).",
        "CREATE TABLE baias (\n    codigo text PRIMARY KEY,\n    capacidade integer NOT NULL CHECK (capacidade > 0)\n);",
        "", "", R"SQL(
SELECT
  EXISTS (SELECT FROM pg_class WHERE oid = to_regclass('baias') AND relkind = 'r')
    AS "Crie a tabela baias",
  ARRAY(SELECT attname::text FROM pg_attribute
        WHERE attrelid = to_regclass('baias') AND attnum > 0 AND NOT attisdropped
        ORDER BY attname) = ARRAY['capacidade','codigo']
    AND EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('baias')
                AND attname = 'codigo' AND atttypid = 'text'::regtype)
    AND EXISTS (SELECT FROM pg_attribute WHERE attrelid = to_regclass('baias')
                AND attname = 'capacidade' AND atttypid = 'integer'::regtype AND attnotnull)
    AS "Declare codigo text e capacidade integer NOT NULL",
  EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a
    ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
    WHERE c.conrelid = to_regclass('baias') AND c.contype = 'p' AND a.attname = 'codigo')
    AS "Use codigo como chave primária",
  EXISTS (SELECT FROM pg_constraint WHERE conrelid = to_regclass('baias') AND contype = 'c'
       AND convalidated AND pg_get_expr(conbin, conrelid) IN
            ('(capacidade > 0)', '(0 < capacidade)', '(capacidade >= 1)', '(1 <= capacidade)'))
    AS "Exija capacidade > 0 com CHECK";
)SQL",
        "Íris testa uma baia, depois a outra. Pela primeira vez, a porta errada se recusa a fechar."
    },
    {
        "Bilhete com remetente", "DDL / ALTER TABLE / FOREIGN KEY / UNIQUE", "Íris",
        "«Encontrei o mesmo bilhete em dois armários. E outro assinado por uma baia que nem existe.»",
        "ALTER TABLE muda uma estrutura existente. FOREIGN KEY exige que o valor referencie uma linha válida de outra tabela. UNIQUE impede o uso repetido de um valor. Aqui, assinatura já é NOT NULL.",
        "Em bilhetes, torne assinatura única e faça baia_codigo referenciar baias(codigo). Preserve as duas tabelas e os registros existentes. Rode /checar.",
        "baias(codigo, capacidade)\nbilhetes(id, assinatura, baia_codigo)",
        "Use ALTER TABLE bilhetes ADD UNIQUE (assinatura) e ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo). Você pode usar dois comandos.",
        "ALTER TABLE bilhetes ADD UNIQUE (assinatura);\nALTER TABLE bilhetes ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo);",
        R"SQL(
CREATE TABLE baias(codigo text PRIMARY KEY, capacidade integer NOT NULL CHECK(capacidade > 0));
CREATE TABLE bilhetes(id integer PRIMARY KEY, assinatura text NOT NULL, baia_codigo text NOT NULL);
INSERT INTO baias VALUES ('NORTE',3),('SUL',5);
INSERT INTO bilhetes VALUES (1,'oito-05','NORTE'),(2,'iris-12','SUL');
)SQL", "", R"SQL(
SELECT
  EXISTS (SELECT FROM pg_constraint c JOIN pg_attribute a
          ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
          WHERE c.conrelid = 'bilhetes'::regclass AND c.contype = 'u' AND a.attname = 'assinatura')
    AS "Adicione UNIQUE a assinatura",
  EXISTS (SELECT FROM pg_constraint c
          JOIN pg_attribute a ON a.attrelid = c.conrelid AND c.conkey = ARRAY[a.attnum]
          JOIN pg_attribute b ON b.attrelid = c.confrelid AND c.confkey = ARRAY[b.attnum]
          WHERE c.conrelid = 'bilhetes'::regclass AND c.confrelid = 'baias'::regclass
            AND c.contype = 'f' AND c.convalidated AND a.attname = 'baia_codigo' AND b.attname = 'codigo')
    AS "Ligue baia_codigo a baias(codigo) com FOREIGN KEY",
  (SELECT array_agg(concat_ws('/', id, assinatura, baia_codigo) ORDER BY id) FROM bilhetes)
     = ARRAY['1/oito-05/NORTE','2/iris-12/SUL']
  AND (SELECT array_agg(concat_ws('/',codigo,capacidade) ORDER BY codigo) FROM baias)
     = ARRAY['NORTE/3','SUL/5']
    AS "Preserve os bilhetes e as baias originais";
)SQL",
        "O bilhete de Oito tem um remetente válido. Íris reconhece o número do fio escrito no verso.",
        false, false, {}, {"ALTER TABLE"}
    },
    {
        "A lista do turno", "DML / INSERT / UPDATE / DELETE", "Íris",
        "«A bateria reserva chegou, o sino está pronto e aquele teste falso voltou para a lista. Dá para limpar a troca de turno?»",
        "DML é a linguagem de manipulação de dados. INSERT acrescenta registros, UPDATE altera colunas e DELETE remove registros. Um WHERE preciso delimita o que UPDATE e DELETE vão modificar.",
        "Em reparos, adicione reserva com status 'fila', mude sino para 'pronto' e remova simulado. Preserve farol. Rode /checar.",
        "reparos(item, status)",
        "Em UPDATE e DELETE, use WHERE item = '...' para atingir uma linha. A chave primária é item.",
        "INSERT INTO reparos(item,status) VALUES ('reserva','fila');\nUPDATE reparos SET status = 'pronto' WHERE item = 'sino';\nDELETE FROM reparos WHERE item = 'simulado';",
        R"SQL(
CREATE TABLE reparos(item text PRIMARY KEY, status text NOT NULL);
INSERT INTO reparos VALUES ('sino','fila'),('simulado','fila'),('farol','lacrado');
)SQL", "", R"SQL(
SELECT
  EXISTS (SELECT FROM reparos WHERE item = 'reserva' AND status = 'fila') AS "Registre a reserva na fila",
  EXISTS (SELECT FROM reparos WHERE item = 'sino' AND status = 'pronto') AS "Marque o sino como pronto",
  NOT EXISTS (SELECT FROM reparos WHERE item = 'simulado') AS "Remova simulado",
  EXISTS (SELECT FROM reparos WHERE item = 'farol' AND status = 'lacrado')
    AND (SELECT count(*) FROM reparos) = 3 AS "Preserve o farol e mantenha só os três itens finais";
)SQL",
        "A bateria reserva liga o gravador do arquivo. Ele tem uma cópia da ordem que pôs o pasto para dormir.",
        false, false, {}, {"INSERT", "UPDATE", "DELETE"}
    },
    {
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
    {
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
    {
        "Dois testes para um sino", "TCL / BEGIN / COMMIT / ROLLBACK", "Cobre",
        "«O último teste queimou uma bobina. Quero tentar noventa e nove no simulador, desfazer o teste e gravar as cargas reais juntas.»",
        "TCL controla transações. BEGIN abre um bloco. COMMIT confirma todas as mudanças do bloco. ROLLBACK descarta todas elas. O teste e a operação final podem ficar em transações distintas.",
        "Em painel, dentro de uma transação, teste 99 no sino e desfaça com ROLLBACK. Em outra, grave 35 no sino e 45 na ponte e confirme com COMMIT. Rode /checar.",
        "painel(circuito, carga)\nO sino começa em 10 e a ponte em 20.",
        "Abra e encerre cada transação explicitamente. Use /editor para enviar o roteiro inteiro ou execute uma linha por vez.",
        "BEGIN;\nUPDATE painel SET carga = 99 WHERE circuito = 'sino';\nROLLBACK;\nBEGIN;\nUPDATE painel SET carga = 35 WHERE circuito = 'sino';\nUPDATE painel SET carga = 45 WHERE circuito = 'ponte';\nCOMMIT;",
        painel, "", R"SQL(
SELECT EXISTS (SELECT FROM painel WHERE circuito='sino' AND carga=35) AS "Confirme 35 no sino",
       EXISTS (SELECT FROM painel WHERE circuito='ponte' AND carga=45) AS "Confirme 45 na ponte",
       (SELECT count(*) FROM painel) = 2 AS "Preserve os dois circuitos";
)SQL",
        "O sino toca tão baixo que as ovelhas adormecidas mexem apenas as orelhas.",
        false, false, {}, {"BEGIN", "sino=99", "ROLLBACK", "BEGIN", "UPDATE", "COMMIT"}, std::nullopt, true
    },
    {
        "Marca na escada", "TCL / SAVEPOINT / ROLLBACK TO", "Oito",
        "«Se eu errar a ponte de novo, preciso voltar até o degrau anterior. A carga do sino já está certa.»",
        "SAVEPOINT marca um ponto dentro da transação. ROLLBACK TO SAVEPOINT desfaz as operações posteriores à marca e mantém a transação aberta para COMMIT.",
        "Numa única transação, mude o sino para 35. Marque um SAVEPOINT, teste 99 na ponte e volte à marca. Confirme a mudança do sino com COMMIT mantendo a ponte em 20. Rode /checar.",
        "painel(circuito, carga)\nO sino começa em 10 e a ponte em 20.",
        "Use BEGIN e ajuste o sino. Marque SAVEPOINT teste, faça o teste da ponte, volte com ROLLBACK TO teste e confirme com COMMIT.",
        "BEGIN;\nUPDATE painel SET carga = 35 WHERE circuito = 'sino';\nSAVEPOINT teste;\nUPDATE painel SET carga = 99 WHERE circuito = 'ponte';\nROLLBACK TO SAVEPOINT teste;\nCOMMIT;",
        painel, "", R"SQL(
SELECT EXISTS (SELECT FROM painel WHERE circuito='sino' AND carga=35) AS "Mantenha 35 no sino",
       EXISTS (SELECT FROM painel WHERE circuito='ponte' AND carga=20) AS "Preserve a ponte em 20",
       (SELECT count(*) FROM painel) = 2 AS "Preserve os dois circuitos";
)SQL",
        "Oito risca o degrau com giz. O caminho agora fica legível até de olhos fechados.",
        false, false, {"SAVEPOINT", "ROLLBACK TO"}, {"BEGIN", "sino=35", "SAVEPOINT", "ponte=99", "ROLLBACK", "COMMIT"}, std::nullopt, true
    },
    {
        "A patrulha em duas etapas", "CTE / WITH", "Cobre",
        "«Separe quem está acordada. Depois me dê só os setores dessa patrulha e a soma das baterias.»",
        "Uma CTE (Common Table Expression) é uma expressão nomeada com WITH. Ela existe durante uma instrução e pode servir como entrada para a próxima etapa da consulta.",
        "Use uma CTE para selecionar as ovelhas acordadas. Na consulta principal, mostre o nome dos setores que têm pelo menos uma delas e a soma de sua carga. Ignore ovelhas sem setor.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Na CTE, selecione setor_id e carga com WHERE acordada. Na consulta principal, use JOIN e SUM(carga).",
        "WITH patrulha AS (\n    SELECT setor_id, carga FROM ovelhas WHERE acordada\n)\nSELECT s.nome, SUM(p.carga)\nFROM patrulha p JOIN setores s ON s.id = p.setor_id\nGROUP BY s.id, s.nome;",
        rebanho, outroRebanho, "",
        "O rádio anuncia as reservas por setor. Há energia suficiente para reler a vigília inteira.",
        true, false, {"WITH", "SUM"}
    },
    {
        "Fila sob a mesma lua", "Funções de janela / ROW_NUMBER / OVER", "Nuvem",
        "«Cada setor quer uma fila própria para recarregar. Pode numerar os crachás sem juntar ninguém numa linha só?»",
        "Uma função de janela calcula um valor para cada linha. OVER define a janela. PARTITION BY separa as filas, e ORDER BY dentro de OVER determina o lugar de cada linha em sua fila.",
        "Para cada ovelha com setor, mostre nome do setor, nome da ovelha e sua posição. Numere com ROW_NUMBER do maior para o menor em carga, desempatando pelo nome crescente. A ordem final das linhas é livre.",
        "ovelhas(id, nome, setor_id, carga, sonho, acordada)\nsetores(id, nome)",
        "Use ROW_NUMBER() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.nome), depois de ligar ovelhas a setores.",
        "SELECT s.nome, o.nome,\n       ROW_NUMBER() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.nome)\nFROM ovelhas o JOIN setores s ON s.id = o.setor_id;",
        rebanho, outroRebanho, "",
        "Nuvem ganha o primeiro lugar na Oficina. Ela troca sua vez com Lua e rasura as duas plaquinhas à mão.",
        true, false, {"ROW_NUMBER", "OVER", "PARTITION BY"}
    },
    {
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
    {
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
    {
        "O que o Farol sonha", "WITH RECURSIVE / UNION / ciclos", "Oito",
        "No pé da torre, Oito se deita no cabo quente. «O Farol repete o próprio sinal. Siga os cabos. Só assim a gente sabe quem ainda está ouvindo.»",
        "Uma CTE recursiva tem uma âncora e um passo que usa as linhas já descobertas. UNION elimina duplicatas. Se a CTE carrega somente o nó visitado, a deduplicação evita revisitas em um ciclo. Incluir profundidade na linha mudaria a condição de duplicata.",
        "Partindo de 'farol', siga os enlaces na direção origem → destino. Use WITH RECURSIVE para listar em uma coluna cada ponto alcançável uma vez, incluindo farol. Ignore pontos desconectados ou com caminho apenas de volta.",
        "enlaces(origem, destino)\nOs enlaces são direcionados. Há ciclos e mais de um caminho para o mesmo ponto.",
        "A âncora pode ser VALUES ('farol'::text). No passo recursivo, ligue a origem do enlace ao ponto da CTE e retorne o destino. Use UNION sem ALL.",
        "WITH RECURSIVE sinal(ponto) AS (\n    VALUES ('farol'::text)\n    UNION\n    SELECT e.destino FROM enlaces e JOIN sinal s ON e.origem = s.ponto\n)\nSELECT ponto FROM sinal;",
        rede, outraRede, "",
        "O rádio dá um estalo. De cada ponto alcançado vem uma voz diferente. Oito gira o botão do sino até o volume de uma conversa.",
        true, false, {"WITH RECURSIVE"}
    }
};
