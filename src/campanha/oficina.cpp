#include "campanha/conteudo.hpp"
#include "campanha/dados.hpp"

using namespace dados;

DistritoBase oficinaBase() {
    return {
    Missao {
        "Uma baia que aguenta o tranco", "DDL / CREATE TABLE / PRIMARY KEY / CHECK", "Íris",
        "Íris ergue uma porta recém-soldada. «Preciso de baias identificáveis de verdade. A última planilha aceitava uma baia com capacidade de menos duas ovelhas.»",
        "Até aqui você leu dados com SELECT. DDL, a linguagem de definição de dados, cria ou muda a estrutura do banco: aqui você usa CREATE TABLE para criar uma tabela nova. Esse comando não devolve linhas, por isso a sala confere o resultado com /checar. "
        "No CREATE TABLE, as colunas ficam entre parênteses, separadas por vírgula, cada uma no formato nome tipo restrições. O tipo diz o que a coluna guarda: text para texto e integer para números inteiros. "
        "As restrições são regras que o banco aplica a cada INSERT e UPDATE. PRIMARY KEY identifica cada linha e recusa valores repetidos ou NULL. NOT NULL obriga a coluna a ter valor. CHECK (condição) recusa a linha quando a condição é falsa: com CHECK (capacidade > 0), um INSERT com capacidade -2 falha. Um NULL passa pelo CHECK, por isso ele costuma vir junto com NOT NULL.",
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
        "Íris testa uma baia, depois a outra. Pela primeira vez, a porta errada se recusa a fechar.",
        false, false, {}, {}, std::nullopt, false, nullptr, PainelPedagogico::nenhum, std::nullopt,
        "Você já consultou pecas(entrada_w CHECK > 0) no Pulso; agora muda do modo consulta (SELECT) para DDL (CREATE TABLE). "
        "Declare primeiro a tabela com duas colunas (codigo e capacidade), aplique PRIMARY KEY, NOT NULL e CHECK (capacidade > 0) e valide o resultado com /checar.",
        "CREATE TABLE baias define codigo como chave primária textual e impede valores nulos ou menores que 1 em capacidade por meio de NOT NULL e CHECK (capacidade > 0)."
    },
    Missao {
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
        false, false, {}, {"ALTER TABLE"}, std::nullopt, false, nullptr, PainelPedagogico::nenhum, std::nullopt,
        "Em Faísca e Pulso você ligou pecas.categoria_id a categorias.id com JOIN; agora você protege um vínculo parecido com ALTER TABLE. "
        "Sem apagar os registros atuais, adicione UNIQUE em assinatura e FOREIGN KEY de baia_codigo para baias(codigo), depois rode /checar.",
        "Os dois ALTER TABLE preservam os dados existentes em bilhetes e baias, bloqueando assinaturas duplicadas (UNIQUE) e referências a baias inexistentes (FOREIGN KEY)."
    },
    Missao {
        "A lista do turno", "DML / INSERT / UPDATE / DELETE", "Íris",
        "«A bateria reserva chegou, o sino está pronto e aquele teste falso voltou para a lista. Dá para limpar a troca de turno?»",
        "DML, a linguagem de manipulação de dados, mexe nas linhas de uma tabela que já existe. São três comandos, e cada um tem sua forma. "
        "INSERT INTO tabela (coluna1, coluna2) VALUES (valor1, valor2) acrescenta uma linha. INTO diz em qual tabela ela entra, a lista entre parênteses diz quais colunas você vai preencher e VALUES traz os valores na mesma ordem: o primeiro valor vai para a primeira coluna, e assim por diante. Uma coluna fora da lista recebe o DEFAULT ou NULL. Para inserir várias linhas de uma vez, separe os grupos com vírgula: VALUES (...), (...). "
        "UPDATE tabela SET coluna = valor WHERE condição altera linhas que já existem. SET diz qual coluna muda e qual valor ela passa a ter; para mudar mais de uma, separe com vírgula: SET a = 1, b = 2. O valor pode usar a própria coluna, como SET carga = carga + 10. "
        "DELETE FROM tabela WHERE condição apaga linhas inteiras. FROM diz de qual tabela elas saem; não há lista de colunas, porque DELETE nunca apaga só um campo. "
        "Em UPDATE e DELETE, o WHERE escolhe as linhas afetadas. Sem WHERE, o comando vale para a tabela inteira. RETURNING mostra as linhas afetadas.",
        "Em reparos, adicione reserva com status 'fila', mude sino para 'pronto' e remova simulado. Preserve farol. Rode /checar.",
        "reparos(item, status)",
        "Em UPDATE e DELETE, use WHERE item = '...' para atingir uma linha. A chave primária é item.",
        "INSERT INTO reparos(item,status) VALUES ('reserva','fila') RETURNING item, status;\nUPDATE reparos SET status = 'pronto' WHERE item = 'sino';\nDELETE FROM reparos WHERE item = 'simulado';",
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
    }
    };
}
