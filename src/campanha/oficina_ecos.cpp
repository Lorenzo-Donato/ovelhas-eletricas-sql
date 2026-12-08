#include "campanha/conteudo.hpp"

namespace {
constexpr auto conjuntoReparos = R"SQL(
SELECT
    ARRAY(SELECT item || '/' || status FROM reparos ORDER BY item)
      = ARRAY(SELECT unnest(ARRAY['farol/lacrado','reserva/fila','sino/pronto']) ORDER BY 1) AS "Confira o inventário final";
)SQL";
}

DistritoExtras oficinaExtras(const DistritoBase& base) {
    auto leituras = base[2];
    leituras.seed += R"SQL(
CREATE TABLE leituras(item text PRIMARY KEY, status text NOT NULL);
INSERT INTO leituras VALUES ('sino','pronto'),('reserva','fila');
)SQL";
    leituras.dados = "reparos(item, status) e leituras(item, status)";
    return {
        estadoExtra(base[0], {
            "Baias com estado inicial", "Íris pede que toda baia nova comece aberta, salvo quando a ficha disser o contrário, e que o número de cada baia saia do próprio banco.",
            "DEFAULT aplica um valor quando a coluna fica de fora do INSERT. NOT NULL resolve outra questão: se a coluna pode armazenar NULL. "
            "Para o id, a prática recomendada no PostgreSQL é id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY. bigint guarda inteiros de 8 bytes, até cerca de 9,2 quintilhões; integer para em uns 2,1 bilhões, um limite que uma tabela movimentada pode alcançar. "
            "GENERATED ... AS IDENTITY faz o banco numerar as linhas sozinho: o INSERT deixa o id de fora e recebe 1, 2, 3... ALWAYS recusa um id escrito à mão, a não ser com OVERRIDING SYSTEM VALUE; BY DEFAULT aceitaria. "
            "serial e bigserial fazem algo parecido, mas são o jeito antigo: criam uma sequência à parte, com dono e permissões separados da tabela. "
            "text continua bom para chaves naturais, como o código da baia, que vêm do mundo real; aqui ele fica obrigatório e único (NOT NULL UNIQUE), mas deixa de ser a chave. "
            "Dois nomes costumam confundir: LONG não existe no PostgreSQL (é um tipo do Oracle), e SERIALIZABLE é um nível de isolamento de transação, não um tipo de coluna.",
            "Crie baias com id bigint gerado sempre como identidade e chave primária, codigo text obrigatório e único, capacidade integer obrigatória e positiva e abertura text obrigatória com padrão 'aberta'. Rode /checar.",
            "Comece por id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY. Depois use codigo text NOT NULL UNIQUE, CHECK (capacidade > 0) e abertura text NOT NULL DEFAULT 'aberta'.",
            "CREATE TABLE baias (\n    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,\n    codigo text NOT NULL UNIQUE,\n    capacidade integer NOT NULL CHECK (capacidade > 0),\n    abertura text NOT NULL DEFAULT 'aberta'\n);"
        }, R"SQL(
SELECT
 EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('baias') AND attname='id'
         AND atttypid='bigint'::regtype AND attidentity='a')
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias') AND contype='p'
         AND pg_get_constraintdef(oid)='PRIMARY KEY (id)') AS "Use id bigint GENERATED ALWAYS AS IDENTITY como chave",
 EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('baias') AND attname='codigo'
         AND atttypid='text'::regtype AND attnotnull)
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias') AND contype='u'
         AND pg_get_constraintdef(oid)='UNIQUE (codigo)') AS "Mantenha codigo obrigatório e único",
 EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('baias') AND attname='capacidade'
         AND atttypid='integer'::regtype AND attnotnull)
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias') AND contype='c'
         AND pg_get_expr(conbin, conrelid) IN ('(capacidade > 0)','(capacidade >= 1)','(0 < capacidade)'))
 AS "Exija capacidade inteira positiva",
 EXISTS (SELECT FROM pg_attribute a JOIN pg_attrdef d ON d.adrelid=a.attrelid AND d.adnum=a.attnum
         WHERE a.attrelid=to_regclass('baias') AND a.attname='abertura' AND a.attnotnull
         AND a.atttypid='text'::regtype AND pg_get_expr(d.adbin,d.adrelid)='''aberta''::text')
 AS "Use abertura text NOT NULL DEFAULT aberta";
)SQL", {"CREATE TABLE"}, {"IDENTITY", "DEFAULT"}),

        estadoExtra(base[0], {
            "A placa que se recalcula", "«A placa de vagas ficou errada toda vez que alguém esqueceu de trocar o número à mão.»",
            "Uma coluna gerada STORED é calculada a partir das demais colunas da linha e atualizada quando elas mudam. "
            "Por exemplo, subtotal integer GENERATED ALWAYS AS (quantidade * preco) STORED registra 12 quando a quantidade é 3 e o preço é 4. "
            "No INSERT, forneça os valores de quantidade e preco e deixe subtotal fora. DEFAULT só preenche um valor omitido e não o recalcula num UPDATE.",
            "Crie baias com id bigint GENERATED ALWAYS AS IDENTITY como chave primária, codigo text obrigatório e único e os inteiros obrigatórios capacidade e ocupadas. Garanta capacidade positiva e ocupadas entre zero e capacidade. Crie vagas como capacidade menos ocupadas, gerada e armazenada.",
            "Defina GENERATED ALWAYS AS (capacidade - ocupadas) STORED. Um CHECK pode envolver as duas colunas. O id segue o padrão da sala anterior.",
            "CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE,\n capacidade int NOT NULL CHECK (capacidade > 0),\n ocupadas int NOT NULL CHECK (ocupadas BETWEEN 0 AND capacidade),\n vagas int GENERATED ALWAYS AS (capacidade - ocupadas) STORED);"
        }, R"SQL(
CREATE FUNCTION pg_temp.provar_baia(cap integer, ocup integer, vagas_esperadas integer)
RETURNS boolean LANGUAGE plpgsql AS $$
DECLARE obtido integer;
BEGIN
    INSERT INTO baias(codigo, capacidade, ocupadas) VALUES (md5(random()::text), cap, ocup)
       RETURNING vagas INTO obtido;
    RETURN vagas_esperadas IS NOT NULL AND obtido = vagas_esperadas;
EXCEPTION WHEN check_violation THEN
    RETURN vagas_esperadas IS NULL;
END;
$$;
SELECT
 EXISTS (SELECT FROM pg_attribute WHERE attrelid=to_regclass('baias') AND attname='id'
         AND atttypid='bigint'::regtype AND attidentity='a')
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias')
         AND contype='p' AND pg_get_constraintdef(oid)='PRIMARY KEY (id)')
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias')
         AND contype='u' AND pg_get_constraintdef(oid)='UNIQUE (codigo)') AS "Use id identity como chave e codigo único",
 (SELECT count(*) FROM pg_attribute WHERE attrelid=to_regclass('baias') AND attnotnull
    AND atttypid='integer'::regtype AND attname IN ('capacidade','ocupadas'))=2
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias') AND contype='c'
    AND pg_get_expr(conbin,conrelid) ~ 'capacidade > 0|capacidade >= 1|0 < capacidade')
 AND EXISTS (SELECT FROM pg_constraint WHERE conrelid=to_regclass('baias') AND contype='c'
    AND pg_get_expr(conbin,conrelid) ~ 'ocupadas >= 0|0 <= ocupadas'
    AND pg_get_expr(conbin,conrelid) ~ 'ocupadas <= capacidade|capacidade >= ocupadas')
 AND pg_temp.provar_baia(0,0,NULL) AND pg_temp.provar_baia(5,-1,NULL)
 AND pg_temp.provar_baia(5,6,NULL) AND pg_temp.provar_baia(5,0,5)
 AND pg_temp.provar_baia(5,5,0) AS "Valide a ocupação",
 EXISTS (SELECT FROM pg_attribute a JOIN pg_attrdef d ON d.adrelid=a.attrelid AND d.adnum=a.attnum
         WHERE a.attrelid=to_regclass('baias') AND a.attname='vagas' AND a.attgenerated='s'
         AND pg_get_expr(d.adbin,d.adrelid)='(capacidade - ocupadas)') AS "Gere vagas a partir da ocupação";
)SQL", {"CREATE TABLE"}, {"GENERATED ALWAYS"}),
        estadoExtra(base[1], {
            "Bilhetes presos à baia", "Íris avisa que, quando uma baia for desmontada, seus bilhetes devem sair junto.",
            "Uma chave estrangeira com ON DELETE CASCADE propaga exclusões. Um UNIQUE composto torna única a combinação das colunas.",
            "Em bilhetes, torne único o par assinatura, baia_codigo e ligue baia_codigo a baias(codigo) com ON DELETE CASCADE. Preserve os registros.",
            "Use duas cláusulas ADD. Acrescente ON DELETE CASCADE depois de REFERENCES.",
            "ALTER TABLE bilhetes ADD UNIQUE (assinatura, baia_codigo),\n ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) ON DELETE CASCADE;"
        }, R"SQL(
SELECT
 EXISTS (SELECT FROM pg_constraint WHERE conrelid='bilhetes'::regclass AND contype='u'
    AND pg_get_constraintdef(oid) IN ('UNIQUE (assinatura, baia_codigo)','UNIQUE (baia_codigo, assinatura)'))
 AS "Defina o UNIQUE composto",
 EXISTS (SELECT FROM pg_constraint WHERE conrelid='bilhetes'::regclass AND contype='f' AND convalidated
    AND pg_get_constraintdef(oid)='FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) ON DELETE CASCADE')
 AS "Adicione a chave estrangeira com CASCADE",
 (SELECT array_agg(id ORDER BY id) FROM bilhetes)=ARRAY[1,2]
 AND (SELECT array_agg(codigo ORDER BY codigo) FROM baias)=ARRAY['NORTE','SUL'] AS "Preserve os registros";
)SQL", {"ALTER TABLE"}, {"ON DELETE CASCADE"}),
        estadoExtra(base[1], {
            "Consertar antes de validar", "Íris sabe que há fichas antigas a revisar. «A regra pode começar nas próximas; depois revisitamos as velhas.»",
            "NOT VALID instala a chave estrangeira e já confere INSERTs e alterações da chave. As linhas antigas ainda podem conter referências inválidas. "
            "Por exemplo, uma ficha antiga ligada a um setor inexistente pode permanecer durante a instalação. Uma ficha nova com o mesmo setor é rejeitada. "
            "Corrija a referência antiga antes de executar ALTER TABLE fichas VALIDATE CONSTRAINT nome_da_chave.",
            "Adicione a chave estrangeira bilhetes_baia de bilhetes(baia_codigo) para baias(codigo) com NOT VALID. Depois valide essa constraint. Preserve os registros.",
            "Em dois comandos, use ADD CONSTRAINT ... FOREIGN KEY ... NOT VALID e VALIDATE CONSTRAINT.",
            "ALTER TABLE bilhetes ADD CONSTRAINT bilhetes_baia FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) NOT VALID;\nALTER TABLE bilhetes VALIDATE CONSTRAINT bilhetes_baia;"
        }, R"SQL(
SELECT EXISTS (SELECT FROM pg_constraint WHERE conrelid='bilhetes'::regclass
    AND conname='bilhetes_baia' AND contype='f' AND convalidated
    AND pg_get_constraintdef(oid)='FOREIGN KEY (baia_codigo) REFERENCES baias(codigo)')
 AS "Instale e valide bilhetes_baia",
 (SELECT count(*) FROM bilhetes)=2 AND (SELECT count(*) FROM baias)=2 AS "Preserve os registros";
)SQL", {"ALTER TABLE", "ALTER TABLE"}, {"NOT VALID", "VALIDATE CONSTRAINT"}),
        estadoExtra(leituras, {
            "Copiar só o que chegou", "O terminal da oficina recebe leituras fora de ordem. Íris quer aplicar apenas as que reconhece.",
            "UPDATE ... FROM usa outra tabela para fornecer os novos valores. A condição liga as linhas que serão alteradas.",
            "Copie status de leituras para os itens que já existem em reparos usando UPDATE ... FROM. Preserve todos os itens.",
            "Ligue reparos.item a leituras.item. Reserva ainda não existe em reparos.",
            "UPDATE reparos r SET status = l.status FROM leituras l WHERE l.item = r.item;"
        }, R"SQL(
SELECT ARRAY(SELECT item || '/' || status FROM reparos ORDER BY item)
 = ARRAY(SELECT unnest(ARRAY['farol/lacrado','simulado/fila','sino/pronto']) ORDER BY 1) AS "Só o sino deve mudar";
)SQL", {"UPDATE"}, {"FROM"}),
        estadoExtra(leituras, {
            "O inventário que fecha", "«A lista externa sabe o que chegou. Quero que o inventário reflita o turno, sem apagar o Farol.»",
            "INSERT ... SELECT copia linhas de uma consulta. NOT EXISTS serve para identificar as chaves ausentes.",
            "Atualize o sino a partir das leituras, acrescente os itens de leituras ausentes em reparos com INSERT ... SELECT, remova simulado e preserve farol.",
            "Os comandos da etapa anterior servem para atualizar. No INSERT, use um SELECT de leituras filtrado por NOT EXISTS.",
            "UPDATE reparos r SET status=l.status FROM leituras l WHERE l.item=r.item;\nINSERT INTO reparos SELECT l.item,l.status FROM leituras l WHERE NOT EXISTS (SELECT FROM reparos r WHERE r.item=l.item);\nDELETE FROM reparos WHERE item='simulado';"
        }, conjuntoReparos, {"UPDATE", "INSERT", "DELETE"}, {"NOT EXISTS"})
    };
}
