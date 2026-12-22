#pragma once

#include "negativos_tipos.hpp"

// Matriz completa de equivalência e testes negativos para todas as 54 missões Vigília, Eco e Aurora (A–R).
inline const std::vector<CasoMatriz> matrizCampanha = {
    // Distrito 1 — Pasto de Espera (A, B, C)
    {'A', Grau::vigilia,
     "SELECT o.nome, o.carga FROM ovelhas AS o;",
     {{"SELECT carga, nome FROM ovelhas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},
    {'A', Grau::eco,
     "SELECT DISTINCT o.setor_id FROM ovelhas AS o;",
     {{"SELECT setor_id FROM ovelhas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT setor_id FROM ovelhas GROUP BY setor_id;", MotivoRejeicao::tecnicaAusente}}},
    {'A', Grau::aurora,
     "SELECT nome, carga, CASE WHEN carga < 80 THEN 'rotina' ELSE 'prioridade' END FROM ovelhas;",
     {{"SELECT nome, carga, CASE WHEN carga > 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga, 'rotina' FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},

    {'B', Grau::vigilia,
     "SELECT nome, carga FROM ovelhas WHERE carga >= 80 ORDER BY carga DESC, nome LIMIT 2;",
     {{"SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome LIMIT 2;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM ovelhas WHERE carga > 80 ORDER BY carga DESC, nome LIMIT 2;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM ovelhas WHERE carga >= 0 ORDER BY carga DESC, nome LIMIT 2;", MotivoRejeicao::generalizacaoOculta}}},
    {'B', Grau::eco,
     "SELECT nome, carga FROM bilhetes_trem WHERE bilhete LIKE 'T1-%' AND carga BETWEEN 40 AND 94 ORDER BY carga DESC, nome ASC;",
     {{"SELECT nome, carga FROM bilhetes_trem WHERE bilhete LIKE 'T1-%' AND carga > 40 AND carga <= 94 ORDER BY carga DESC, nome;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM bilhetes_trem WHERE bilhete LIKE 'T1-%' AND carga BETWEEN 40 AND 93 ORDER BY carga DESC, nome;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM bilhetes_trem WHERE bilhete LIKE 'T1-%' AND carga >= 40 ORDER BY carga DESC, nome;", MotivoRejeicao::generalizacaoOculta}}},
    {'B', Grau::aurora,
     "SELECT nome, carga FROM (SELECT nome, carga FROM ovelhas ORDER BY carga DESC FETCH FIRST 2 ROWS WITH TIES) AS topo ORDER BY carga DESC, nome ASC;",
     {{"SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome LIMIT 2;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM (SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome FETCH FIRST 2 ROWS WITH TIES) AS topo ORDER BY carga DESC, nome;", MotivoRejeicao::generalizacaoOculta}}},

    {'C', Grau::vigilia,
     "SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho IS NULL;",
     {{"SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho = NULL;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho IS NULL OR sonho = '';", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, 'sem registro' FROM ovelhas WHERE sonho IS NULL;", MotivoRejeicao::tecnicaAusente}}},
    {'C', Grau::eco,
     "SELECT nome, dia_revisao + 7, dia_revisao IS NULL FROM agenda_revisoes;",
     {{"SELECT nome, dia_revisao + 7, dia_revisao IS NULL FROM agenda_revisoes WHERE dia_revisao IS NOT NULL;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome, dia_revisao + 6, dia_revisao IS NULL FROM agenda_revisoes;", MotivoRejeicao::resultadoIncorreto}}},
    {'C', Grau::aurora,
     "SELECT nome, COALESCE(NULLIF(BTRIM(sonho), ''), 'sem registro') AS limpo FROM ovelhas;",
     {{"SELECT nome, COALESCE(NULLIF(sonho, ''), 'sem registro') FROM ovelhas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome, COALESCE(BTRIM(sonho), 'sem registro') FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},

    // Distrito 2 — Estação das Pontes (D, E, F)
    {'D', Grau::vigilia,
     "SELECT o.nome, s.nome FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id;",
     {{"SELECT o.nome, s.nome FROM ovelhas o LEFT JOIN setores s ON o.setor_id = s.id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT o.nome, s.nome FROM ovelhas o CROSS JOIN setores s;", MotivoRejeicao::resultadoIncorreto}}},
    {'D', Grau::eco,
     "SELECT s.nome, o.nome, o.carga FROM prazos_patrulha p JOIN ovelhas o ON o.id = p.ovelha_id JOIN setores s ON s.id = o.setor_id WHERE o.acordada = true AND p.vence_em <= NOW();",
     {{"SELECT s.nome, o.nome, o.carga FROM ovelhas o JOIN setores s ON s.id = o.setor_id JOIN prazos_patrulha p ON p.ovelha_id = o.id WHERE o.acordada AND p.vence_em < NOW();", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome, o.nome, o.carga FROM ovelhas o JOIN setores s ON s.id = o.setor_id JOIN prazos_patrulha p ON p.ovelha_id = o.id WHERE p.vence_em <= NOW();", MotivoRejeicao::generalizacaoOculta}}},
    {'D', Grau::aurora,
     "SELECT s.nome, a.nome, b.nome FROM setores s JOIN ovelhas a ON a.setor_id = s.id JOIN ovelhas b ON b.setor_id = s.id AND a.id < b.id;",
     {{"SELECT s.nome, a.nome, b.nome FROM ovelhas a JOIN ovelhas b ON a.setor_id = b.setor_id AND a.nome < b.nome JOIN setores s ON s.id = a.setor_id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome, a.nome, b.nome FROM ovelhas a JOIN ovelhas b ON a.setor_id = b.setor_id AND a.id <> b.id JOIN setores s ON s.id = a.setor_id;", MotivoRejeicao::resultadoIncorreto}}},

    {'E', Grau::vigilia,
     "SELECT o.nome, COALESCE(s.nome, 'sem setor') FROM ovelhas o LEFT OUTER JOIN setores s ON s.id = o.setor_id;",
     {{"SELECT o.nome, COALESCE(s.nome, 'sem setor') FROM ovelhas o INNER JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT o.nome, s.nome FROM ovelhas o LEFT JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::resultadoIncorreto}}},
    {'E', Grau::eco,
     "SELECT s.nome FROM setores s LEFT OUTER JOIN ovelhas o ON o.setor_id = s.id AND o.acordada = true WHERE o.id IS NULL;",
     {{"SELECT s.nome FROM setores s LEFT JOIN ovelhas o ON o.setor_id = s.id WHERE o.id IS NULL;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome FROM setores s LEFT JOIN ovelhas o ON o.setor_id = s.id AND o.acordada WHERE o.sonho IS NULL;", MotivoRejeicao::generalizacaoOculta}}},
    {'E', Grau::aurora,
     "SELECT DISTINCT i.codigo, c.codigo FROM ocorrencias i JOIN passagens p ON p.setor_id = i.setor_id AND p.horario >= i.inicio AND p.horario < i.fim "
     "JOIN credenciais c ON c.id = p.credencial_id AND p.horario >= c.valida_desde AND p.horario < c.valida_ate "
     "LEFT OUTER JOIN autorizacoes a ON a.credencial_id = c.id AND a.setor_id = i.setor_id AND a.aprovada = true AND p.horario >= a.inicio AND p.horario < a.fim "
     "WHERE i.confirmada = true AND p.entrada = true AND a.id IS NULL;",
     {{"SELECT DISTINCT i.codigo, c.codigo FROM ocorrencias i JOIN passagens p ON p.setor_id = i.setor_id AND p.horario >= i.inicio AND p.horario <= i.fim "
       "JOIN credenciais c ON c.id = p.credencial_id AND p.horario >= c.valida_desde AND p.horario < c.valida_ate "
       "LEFT JOIN autorizacoes a ON a.credencial_id = c.id AND a.setor_id = i.setor_id AND a.aprovada AND p.horario >= a.inicio AND p.horario < a.fim "
       "WHERE i.confirmada AND p.entrada AND a.id IS NULL;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT DISTINCT i.codigo, c.codigo FROM ocorrencias i JOIN passagens p ON p.setor_id = i.setor_id AND p.horario >= i.inicio AND p.horario < i.fim "
       "JOIN credenciais c ON c.id = p.credencial_id AND p.horario >= c.valida_desde AND p.horario < c.valida_ate "
       "LEFT JOIN autorizacoes a ON a.credencial_id = c.id AND a.setor_id = i.setor_id AND a.aprovada AND p.horario >= a.inicio AND p.horario <= a.fim "
       "WHERE i.confirmada AND p.entrada AND a.id IS NULL;", MotivoRejeicao::resultadoIncorreto}}},

    {'F', Grau::vigilia,
     "SELECT s.nome, COUNT(o.id) FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome HAVING COUNT(o.id) >= 2;",
     {{"SELECT s.nome, COUNT(*) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome, o.id HAVING COUNT(*) >= 2;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome, COUNT(*) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome HAVING COUNT(*) > 2;", MotivoRejeicao::resultadoIncorreto}}},
    {'F', Grau::eco,
     "SELECT s.nome, SUM(o.carga), ROUND(AVG(o.carga), 2) FROM ovelhas o JOIN setores s ON s.id = o.setor_id GROUP BY s.id, s.nome HAVING SUM(o.carga) > 100;",
     {{"SELECT s.nome, SUM(o.carga), ROUND(AVG(o.carga), 2) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome HAVING SUM(o.carga) >= 100;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT s.nome, SUM(o.carga), AVG(o.carga) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome HAVING SUM(o.carga) > 100;", MotivoRejeicao::generalizacaoOculta}}},
    {'F', Grau::aurora,
     "SELECT s.nome, COUNT(DISTINCT d.ovelha_id) FROM depoimentos d JOIN ocorrencias i ON i.id = d.ocorrencia_id JOIN setores s ON s.id = i.setor_id "
     "WHERE i.confirmada AND NOT d.retratado GROUP BY s.id, s.nome HAVING COUNT(DISTINCT d.ovelha_id) >= 2;",
     {{"SELECT s.nome, COUNT(d.ovelha_id) FROM setores s JOIN ocorrencias i ON i.setor_id = s.id AND i.confirmada JOIN depoimentos d ON d.ocorrencia_id = i.id AND NOT d.retratado GROUP BY s.id, s.nome HAVING COUNT(d.ovelha_id) >= 2;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome, COUNT(DISTINCT d.ovelha_id) FROM setores s JOIN ocorrencias i ON i.setor_id = s.id JOIN depoimentos d ON d.ocorrencia_id = i.id AND NOT d.retratado GROUP BY s.id, s.nome HAVING COUNT(DISTINCT d.ovelha_id) >= 2;", MotivoRejeicao::resultadoIncorreto}}},

    // Distrito 3 — Oficina de Lã (G, H, I — DDL/DML)
    {'G', Grau::vigilia,
     "CREATE TABLE baias (codigo text, capacidade integer NOT NULL, PRIMARY KEY (codigo), CHECK (capacidade >= 1));",
     {{"CREATE TABLE baias (codigo text PRIMARY KEY, capacidade integer NOT NULL);", MotivoRejeicao::estadoIncorreto},
      {"CREATE TABLE baias (codigo text PRIMARY KEY, capacidade integer CHECK (capacidade > 0));", MotivoRejeicao::estadoIncorreto}}},
    {'G', Grau::eco,
     "CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY, codigo text NOT NULL, capacidade integer NOT NULL, abertura text NOT NULL DEFAULT 'aberta', PRIMARY KEY (id), UNIQUE (codigo), CHECK (capacidade >= 1));",
     {{"CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE, capacidade integer NOT NULL CHECK (capacidade > 0), abertura text NOT NULL);", MotivoRejeicao::estadoIncorreto},
      {"CREATE TABLE baias (id integer GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE, capacidade integer NOT NULL CHECK (capacidade > 0), abertura text NOT NULL DEFAULT 'aberta');", MotivoRejeicao::estadoIncorreto}}},
    {'G', Grau::aurora,
     "CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE, capacidade integer NOT NULL CHECK (capacidade >= 1), ocupadas integer NOT NULL CHECK (ocupadas >= 0 AND ocupadas <= capacidade), vagas integer GENERATED ALWAYS AS (capacidade - ocupadas) STORED);",
     {{"CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE, capacidade integer NOT NULL CHECK (capacidade > 0), ocupadas integer NOT NULL CHECK (ocupadas >= 0), vagas integer GENERATED ALWAYS AS (capacidade - ocupadas) STORED);", MotivoRejeicao::estadoIncorreto},
      {"CREATE TABLE baias (id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY, codigo text NOT NULL UNIQUE, capacidade integer NOT NULL CHECK (capacidade > 0), ocupadas integer NOT NULL CHECK (ocupadas BETWEEN 0 AND capacidade), vagas integer NOT NULL DEFAULT 0);", MotivoRejeicao::estadoIncorreto}}},

    {'H', Grau::vigilia,
     "ALTER TABLE bilhetes ADD CONSTRAINT uq_ass UNIQUE (assinatura), ADD CONSTRAINT fk_baia FOREIGN KEY (baia_codigo) REFERENCES baias(codigo);",
     {{"ALTER TABLE bilhetes ADD UNIQUE (assinatura);", MotivoRejeicao::estadoIncorreto},
      {"ALTER TABLE bilhetes ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo);", MotivoRejeicao::estadoIncorreto}}},
    {'H', Grau::eco,
     "ALTER TABLE bilhetes ADD UNIQUE (baia_codigo, assinatura); ALTER TABLE bilhetes ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) ON DELETE CASCADE;",
     {{"ALTER TABLE bilhetes ADD UNIQUE (assinatura, baia_codigo), ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo);", MotivoRejeicao::estadoIncorreto},
      {"ALTER TABLE bilhetes ADD UNIQUE (assinatura), ADD FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) ON DELETE CASCADE;", MotivoRejeicao::estadoIncorreto}}},
    {'H', Grau::aurora,
     "ALTER TABLE bilhetes ADD CONSTRAINT bilhetes_baia FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) NOT VALID; ALTER TABLE bilhetes VALIDATE CONSTRAINT bilhetes_baia;",
     {{"ALTER TABLE bilhetes ADD CONSTRAINT bilhetes_baia FOREIGN KEY (baia_codigo) REFERENCES baias(codigo) NOT VALID;", MotivoRejeicao::estadoIncorreto},
      {"ALTER TABLE bilhetes ADD CONSTRAINT bilhetes_baia FOREIGN KEY (baia_codigo) REFERENCES baias(codigo);", MotivoRejeicao::tecnicaAusente}}},

    {'I', Grau::vigilia,
     "INSERT INTO reparos VALUES ('reserva', 'fila'); UPDATE reparos SET status = 'pronto' WHERE item = 'sino'; DELETE FROM reparos WHERE item = 'simulado';",
     {{"INSERT INTO reparos VALUES ('reserva', 'fila'); UPDATE reparos SET status = 'pronto' WHERE item = 'sino';", MotivoRejeicao::estadoIncorreto},
      {"INSERT INTO reparos VALUES ('reserva', 'fila'); UPDATE reparos SET status = 'pronto'; DELETE FROM reparos WHERE item = 'simulado';", MotivoRejeicao::estadoIncorreto}}},
    {'I', Grau::eco,
     "UPDATE reparos SET status = leituras.status FROM leituras WHERE reparos.item = leituras.item;",
     {{"UPDATE reparos SET status = 'pronto' WHERE item = 'sino';", MotivoRejeicao::tecnicaAusente},
      {"UPDATE reparos r SET status = l.status FROM leituras l;", MotivoRejeicao::estadoIncorreto}}},
    {'I', Grau::aurora,
     "UPDATE reparos r SET status = l.status FROM leituras l WHERE r.item = l.item; "
     "INSERT INTO reparos(item, status) SELECT l.item, l.status FROM leituras l WHERE NOT EXISTS (SELECT 1 FROM reparos r WHERE r.item = l.item); "
     "DELETE FROM reparos WHERE item = 'simulado';",
     {{"UPDATE reparos r SET status = l.status FROM leituras l WHERE r.item = l.item; DELETE FROM reparos WHERE item = 'simulado';", MotivoRejeicao::estadoIncorreto},
      {"UPDATE reparos SET status = 'pronto' WHERE item = 'sino'; INSERT INTO reparos VALUES ('reserva', 'fila'); DELETE FROM reparos WHERE item = 'simulado';", MotivoRejeicao::tecnicaAusente}}},

    // Distrito 4 — Arquivo do Vigia (J, K, L — ON CONFLICT / DCL / TCL)
    {'J', Grau::vigilia,
     "INSERT INTO canais VALUES ('antena', 92), ('sino', 110) ON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia;",
     {{"INSERT INTO canais VALUES ('antena', 92), ('sino', 110) ON CONFLICT (nome) DO NOTHING;", MotivoRejeicao::estadoIncorreto},
      {"INSERT INTO canais VALUES ('antena', 92), ('sino', 110);", MotivoRejeicao::erroSql}}},
    {'J', Grau::eco,
     "INSERT INTO canais(nome, frequencia) VALUES ('antena', 7), ('sino', 110) ON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia + canais.frequencia;",
     {{"INSERT INTO canais VALUES ('antena', 7), ('sino', 110) ON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia;", MotivoRejeicao::estadoIncorreto},
      {"INSERT INTO canais VALUES ('antena', 92), ('sino', 110) ON CONFLICT (nome) DO NOTHING;", MotivoRejeicao::estadoIncorreto}}},
    {'J', Grau::aurora,
     "INSERT INTO canais(nome, frequencia) VALUES ('antena', 92), ('farol', 90), ('sino', 110) ON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia WHERE canais.frequencia < EXCLUDED.frequencia;",
     {{"INSERT INTO canais VALUES ('antena', 92), ('farol', 90), ('sino', 110) ON CONFLICT (nome) DO UPDATE SET frequencia = EXCLUDED.frequencia;", MotivoRejeicao::estadoIncorreto},
      {"INSERT INTO canais VALUES ('antena', 92), ('farol', 90), ('sino', 110) ON CONFLICT (nome) DO NOTHING;", MotivoRejeicao::estadoIncorreto}}},

    {'K', Grau::vigilia,
     "REVOKE UPDATE ON TABLE ocorrencias FROM vigia; GRANT SELECT ON TABLE ocorrencias TO vigia;",
     {{"GRANT SELECT ON ocorrencias TO vigia;", MotivoRejeicao::estadoIncorreto},
      {"REVOKE UPDATE ON ocorrencias FROM vigia;", MotivoRejeicao::estadoIncorreto}}},
    {'K', Grau::eco,
     "REVOKE UPDATE ON ocorrencias FROM vigia; GRANT SELECT (id) ON TABLE ocorrencias TO vigia;",
     {{"GRANT SELECT ON ocorrencias TO vigia; REVOKE UPDATE ON ocorrencias FROM vigia;", MotivoRejeicao::estadoIncorreto},
      {"GRANT SELECT (id) ON ocorrencias TO vigia;", MotivoRejeicao::estadoIncorreto}}},
    {'K', Grau::aurora,
     "CREATE OR REPLACE VIEW ocorrencias_publicas AS SELECT id FROM ocorrencias; GRANT SELECT ON TABLE ocorrencias_publicas TO vigia; REVOKE UPDATE ON ocorrencias FROM vigia;",
     {{"CREATE VIEW ocorrencias_publicas AS SELECT id, mensagem FROM ocorrencias; GRANT SELECT ON ocorrencias_publicas TO vigia; REVOKE UPDATE ON ocorrencias FROM vigia;", MotivoRejeicao::estadoIncorreto},
      {"CREATE VIEW ocorrencias_publicas AS SELECT id FROM ocorrencias; GRANT SELECT ON ocorrencias_publicas TO vigia;", MotivoRejeicao::estadoIncorreto}}},

    {'L', Grau::vigilia,
     "BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK WORK; BEGIN; UPDATE painel SET carga = 45 WHERE circuito = 'ponte'; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; COMMIT WORK;",
     {{"UPDATE painel SET carga = 35 WHERE circuito = 'sino'; UPDATE painel SET carga = 45 WHERE circuito = 'ponte';", MotivoRejeicao::tecnicaAusente},
      {"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::estadoIncorreto}}},
    {'L', Grau::eco,
     "BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; ROLLBACK WORK; BEGIN; UPDATE painel SET carga = 55 WHERE circuito = 'ponte'; COMMIT WORK;",
     {{"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK; BEGIN; UPDATE painel SET carga = 55 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::tecnicaAusente},
      {"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::estadoIncorreto}}},
    {'L', Grau::aurora,
     "BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK; BEGIN; SET TRANSACTION ISOLATION LEVEL SERIALIZABLE; UPDATE painel SET carga = 42 WHERE circuito = 'ponte'; UPDATE painel SET carga = 37 WHERE circuito = 'sino'; COMMIT;",
     {{"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK; BEGIN; UPDATE painel SET carga = 37 WHERE circuito = 'sino'; UPDATE painel SET carga = 42 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::tecnicaAusente},
      {"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK; BEGIN; SET TRANSACTION ISOLATION LEVEL SERIALIZABLE; UPDATE painel SET carga = 37 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::estadoIncorreto}}},

    // Distrito 5 — Subsolo da Hora (M: SAVEPOINT, N: CTE, O: Window)
    {'M', Grau::vigilia,
     "BEGIN; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; SAVEPOINT sp1; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; ROLLBACK TO sp1; COMMIT;",
     {{"BEGIN; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; SAVEPOINT sp1; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::estadoIncorreto},
      {"BEGIN; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::tecnicaAusente}}},
    {'M', Grau::eco,
     "BEGIN; SAVEPOINT inicio; UPDATE painel SET carga = 45 WHERE circuito = 'ponte'; SAVEPOINT teste; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK TO SAVEPOINT teste; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; COMMIT;",
     {{"BEGIN; SAVEPOINT inicio; UPDATE painel SET carga = 45 WHERE circuito = 'ponte'; SAVEPOINT teste; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK TO inicio; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::estadoIncorreto},
      {"BEGIN; UPDATE painel SET carga = 45 WHERE circuito = 'ponte'; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::tecnicaAusente}}},
    {'M', Grau::aurora,
     "BEGIN; SAVEPOINT marco; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; SAVEPOINT interno; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; RELEASE SAVEPOINT interno; ROLLBACK TO SAVEPOINT marco; UPDATE painel SET carga = 50 WHERE circuito = 'ponte'; COMMIT;",
     {{"BEGIN; SAVEPOINT marco; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; SAVEPOINT interno; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; ROLLBACK TO marco; UPDATE painel SET carga = 50 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::tecnicaAusente},
      {"BEGIN; SAVEPOINT marco; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; SAVEPOINT interno; UPDATE painel SET carga = 99 WHERE circuito = 'ponte'; RELEASE SAVEPOINT interno; UPDATE painel SET carga = 50 WHERE circuito = 'ponte'; COMMIT;", MotivoRejeicao::estadoIncorreto}}},

    {'N', Grau::vigilia,
     "WITH acordadas AS (SELECT setor_id, carga FROM ovelhas WHERE acordada = true) SELECT s.nome, SUM(a.carga) FROM setores s JOIN acordadas a ON a.setor_id = s.id GROUP BY s.id, s.nome;",
     {{"SELECT s.nome, SUM(o.carga) FROM ovelhas o JOIN setores s ON s.id = o.setor_id WHERE o.acordada GROUP BY s.id, s.nome;", MotivoRejeicao::tecnicaAusente},
      {"WITH patrulha AS (SELECT setor_id, carga FROM ovelhas) SELECT s.nome, SUM(p.carga) FROM patrulha p JOIN setores s ON s.id = p.setor_id GROUP BY s.id, s.nome;", MotivoRejeicao::resultadoIncorreto}}},
    {'N', Grau::eco,
     "WITH patrulha AS (SELECT setor_id, carga FROM ovelhas WHERE acordada = true AND setor_id IS NOT NULL), "
     "totais AS (SELECT setor_id, SUM(carga) AS soma FROM patrulha GROUP BY setor_id) "
     "SELECT s.nome, t.soma FROM setores s JOIN totais t ON t.setor_id = s.id WHERE t.soma >= 100;",
     {{"WITH patrulha AS (SELECT setor_id, carga FROM ovelhas WHERE acordada AND setor_id IS NOT NULL), "
       "totais AS (SELECT setor_id, SUM(carga) AS carga FROM patrulha GROUP BY setor_id) "
       "SELECT s.nome, t.carga FROM totais t JOIN setores s ON s.id = t.setor_id WHERE t.carga > 100;", MotivoRejeicao::generalizacaoOculta},
      {"WITH patrulha AS (SELECT setor_id, carga FROM ovelhas WHERE setor_id IS NOT NULL), "
       "totais AS (SELECT setor_id, SUM(carga) AS carga FROM patrulha GROUP BY setor_id) "
       "SELECT s.nome, t.carga FROM totais t JOIN setores s ON s.id = t.setor_id WHERE t.carga >= 100;", MotivoRejeicao::generalizacaoOculta}}},
    {'N', Grau::aurora,
     "WITH entradas AS (SELECT p.setor_id, p.horario, c.ovelha_id FROM passagens p JOIN credenciais c ON c.id = p.credencial_id WHERE p.entrada = true AND p.horario >= c.valida_desde AND p.horario < c.valida_ate) "
     "SELECT DISTINCT i.codigo, o.nome FROM ocorrencias i JOIN entradas e ON e.setor_id = i.setor_id AND e.horario >= i.inicio AND e.horario < i.fim JOIN ovelhas o ON o.id = e.ovelha_id WHERE i.confirmada = true;",
     {{"WITH entradas AS (SELECT p.setor_id, p.horario, c.ovelha_id FROM passagens p JOIN credenciais c ON c.id = p.credencial_id WHERE p.horario >= c.valida_desde AND p.horario < c.valida_ate) "
       "SELECT DISTINCT i.codigo, o.nome FROM ocorrencias i JOIN entradas e ON e.setor_id = i.setor_id AND e.horario >= i.inicio AND e.horario < i.fim JOIN ovelhas o ON o.id = e.ovelha_id WHERE i.confirmada;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT DISTINCT i.codigo, o.nome FROM ocorrencias i JOIN passagens p ON p.setor_id = i.setor_id AND p.horario >= i.inicio AND p.horario < i.fim JOIN credenciais c ON c.id = p.credencial_id AND p.horario >= c.valida_desde AND p.horario < c.valida_ate JOIN ovelhas o ON o.id = c.ovelha_id WHERE i.confirmada AND p.entrada;", MotivoRejeicao::tecnicaAusente}}},

    {'O', Grau::vigilia,
     "SELECT s.nome, o.nome, ROW_NUMBER() OVER (PARTITION BY o.setor_id ORDER BY o.carga DESC, o.nome ASC) FROM ovelhas o INNER JOIN setores s ON s.id = o.setor_id;",
     {{"SELECT s.nome, o.nome, ROW_NUMBER() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.id) FROM ovelhas o JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT s.nome, o.nome, ROW_NUMBER() OVER (ORDER BY o.carga DESC, o.nome) FROM ovelhas o JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::resultadoIncorreto}}},
    {'O', Grau::eco,
     "SELECT s.nome, o.nome, DENSE_RANK() OVER (PARTITION BY o.setor_id ORDER BY o.carga DESC) FROM ovelhas o INNER JOIN setores s ON s.id = o.setor_id;",
     {{"SELECT s.nome, o.nome, DENSE_RANK() OVER (PARTITION BY s.id ORDER BY o.carga DESC, o.nome) FROM ovelhas o JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT s.nome, o.nome, RANK() OVER (PARTITION BY s.id ORDER BY o.carga DESC) FROM ovelhas o JOIN setores s ON s.id = o.setor_id;", MotivoRejeicao::generalizacaoOculta}}},
    {'O', Grau::aurora,
     "WITH relatos AS (SELECT i.codigo, o.nome AS testemunha, s.nome AS setor, ROW_NUMBER() OVER (PARTITION BY i.id ORDER BY d.horario DESC, d.id ASC) AS ordem "
     "FROM ocorrencias i JOIN depoimentos d ON d.ocorrencia_id = i.id JOIN ovelhas o ON o.id = d.ovelha_id JOIN setores s ON s.id = o.setor_id "
     "WHERE i.confirmada AND NOT d.retratado AND d.horario >= (i.fim AT TIME ZONE 'America/Sao_Paulo') AND d.horario < (i.fim AT TIME ZONE 'America/Sao_Paulo') + INTERVAL '10 minutes') "
     "SELECT codigo, testemunha, setor FROM relatos WHERE ordem = 1;",
     {{"SELECT codigo, testemunha, setor FROM (SELECT i.codigo, o.nome AS testemunha, s.nome AS setor, ROW_NUMBER() OVER (PARTITION BY i.id ORDER BY d.horario DESC, d.id DESC) AS ordem "
       "FROM ocorrencias i JOIN depoimentos d ON d.ocorrencia_id = i.id JOIN ovelhas o ON o.id = d.ovelha_id JOIN setores s ON s.id = o.setor_id "
       "WHERE i.confirmada AND NOT d.retratado AND d.horario >= (i.fim AT TIME ZONE 'America/Sao_Paulo') AND d.horario < (i.fim AT TIME ZONE 'America/Sao_Paulo') + INTERVAL '10 minutes') AS r WHERE ordem = 1;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT codigo, testemunha, setor FROM (SELECT i.codigo, o.nome AS testemunha, s.nome AS setor, ROW_NUMBER() OVER (PARTITION BY i.id ORDER BY d.horario DESC, d.id) AS ordem "
       "FROM ocorrencias i JOIN depoimentos d ON d.ocorrencia_id = i.id JOIN ovelhas o ON o.id = d.ovelha_id JOIN setores s ON s.id = o.setor_id "
       "WHERE i.confirmada AND d.horario >= (i.fim AT TIME ZONE 'America/Sao_Paulo') AND d.horario <= (i.fim AT TIME ZONE 'America/Sao_Paulo') + INTERVAL '10 minutes') AS r WHERE ordem = 1;", MotivoRejeicao::resultadoIncorreto}}},

    // Distrito 6 — Farol dos Sonhos (P, Q: Índices, R: Recursão)
    {'P', Grau::vigilia,
     "CREATE INDEX idx_setor_hora ON pulsos USING btree (setor, hora); EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;",
     {{"CREATE INDEX idx_hora_setor ON pulsos (hora, setor); EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_setor_hora ON pulsos (setor, hora);", MotivoRejeicao::tecnicaAusente}}},
    {'P', Grau::eco,
     "CREATE INDEX idx_dir ON pulsos USING btree (setor ASC, hora DESC); EXPLAIN SELECT setor, hora FROM pulsos ORDER BY setor ASC, hora DESC LIMIT 10;",
     {{"CREATE INDEX idx_dir ON pulsos (setor ASC, hora ASC); EXPLAIN SELECT setor, hora FROM pulsos ORDER BY setor ASC, hora DESC LIMIT 10;", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_dir ON pulsos (setor ASC, hora DESC);", MotivoRejeicao::tecnicaAusente}}},
    {'P', Grau::aurora,
     "CREATE INDEX idx_cob ON pulsos USING btree (setor, hora) INCLUDE (id); EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;",
     {{"CREATE INDEX idx_cob ON pulsos (setor, hora, id); EXPLAIN SELECT id, hora FROM pulsos WHERE setor = 7 ORDER BY hora DESC LIMIT 5;", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_cob ON pulsos (setor, hora) INCLUDE (id);", MotivoRejeicao::tecnicaAusente}}},

    {'Q', Grau::vigilia,
     "CREATE INDEX idx_orig_pend ON pulsos USING btree (lower(origem)) WHERE estado = 'pendente'; EXPLAIN SELECT id FROM pulsos WHERE lower(origem) = 'antena' AND estado = 'pendente';",
     {{"CREATE INDEX idx_orig_all ON pulsos (lower(origem)); EXPLAIN SELECT id FROM pulsos WHERE lower(origem) = 'antena' AND estado = 'pendente';", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_orig_pend ON pulsos (origem) WHERE estado = 'pendente'; EXPLAIN SELECT id FROM pulsos WHERE lower(origem) = 'antena' AND estado = 'pendente';", MotivoRejeicao::estadoIncorreto}}},
    {'Q', Grau::eco,
     "CREATE INDEX idx_orig_lida ON pulsos USING btree (upper(origem)) WHERE estado = 'lido'; EXPLAIN SELECT id FROM pulsos WHERE upper(origem) = 'ANTENA' AND estado = 'lido';",
     {{"CREATE INDEX idx_orig_lida ON pulsos (lower(origem)) WHERE estado = 'lido'; EXPLAIN SELECT id FROM pulsos WHERE upper(origem) = 'ANTENA' AND estado = 'lido';", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_orig_lida ON pulsos (upper(origem)) WHERE estado = 'pendente'; EXPLAIN SELECT id FROM pulsos WHERE upper(origem) = 'ANTENA' AND estado = 'lido';", MotivoRejeicao::estadoIncorreto}}},
    {'Q', Grau::aurora,
     "CREATE INDEX idx_fresta ON pulsos USING btree (lower(origem), hora) WHERE setor = 7 AND estado = 'pendente'; EXPLAIN SELECT id, hora FROM pulsos WHERE estado = 'pendente' AND setor = 7 AND lower(origem) = 'antena' ORDER BY hora DESC LIMIT 5;",
     {{"CREATE INDEX idx_fresta ON pulsos (lower(origem), hora) WHERE estado = 'pendente'; EXPLAIN SELECT id, hora FROM pulsos WHERE estado = 'pendente' AND setor = 7 AND lower(origem) = 'antena' ORDER BY hora DESC LIMIT 5;", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_fresta ON pulsos (hora, lower(origem)) WHERE estado = 'pendente' AND setor = 7; EXPLAIN SELECT id, hora FROM pulsos WHERE estado = 'pendente' AND setor = 7 AND lower(origem) = 'antena' ORDER BY hora DESC LIMIT 5;", MotivoRejeicao::estadoIncorreto}}},

    {'R', Grau::vigilia,
     "WITH RECURSIVE alc(ponto) AS (SELECT 'farol'::text UNION SELECT e.destino FROM enlaces e INNER JOIN alc a ON e.origem = a.ponto) SELECT ponto FROM alc;",
     {{"WITH RECURSIVE alc(ponto) AS (SELECT 'farol'::text UNION SELECT e.origem FROM enlaces e JOIN alc a ON e.destino = a.ponto) SELECT ponto FROM alc;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT DISTINCT origem FROM enlaces UNION SELECT DISTINCT destino FROM enlaces;", MotivoRejeicao::resultadoIncorreto}}},
    {'R', Grau::eco,
     "WITH RECURSIVE caminhos(ponto, passos, trilha) AS (SELECT 'farol'::text, 0, ARRAY['farol'::text] UNION ALL SELECT e.destino, c.passos + 1, c.trilha || e.destino FROM caminhos c INNER JOIN enlaces e ON e.origem = c.ponto WHERE NOT (e.destino = ANY(c.trilha))) SELECT ponto, MIN(passos) FROM caminhos GROUP BY ponto;",
     {{"WITH RECURSIVE caminhos(ponto, passos, trilha) AS (VALUES ('farol'::text, 0, ARRAY['farol'::text]) UNION ALL SELECT e.destino, c.passos + 1, c.trilha || e.destino FROM caminhos c JOIN enlaces e ON e.origem = c.ponto WHERE NOT e.destino = ANY(c.trilha)) SELECT ponto, MAX(passos) FROM caminhos GROUP BY ponto;", MotivoRejeicao::resultadoIncorreto},
      {"WITH RECURSIVE caminhos(ponto, passos, trilha) AS (VALUES ('farol'::text, 1, ARRAY['farol'::text]) UNION ALL SELECT e.destino, c.passos + 1, c.trilha || e.destino FROM caminhos c JOIN enlaces e ON e.origem = c.ponto WHERE NOT e.destino = ANY(c.trilha)) SELECT ponto, MIN(passos) FROM caminhos GROUP BY ponto;", MotivoRejeicao::resultadoIncorreto}}},
    {'R', Grau::aurora,
     "WITH RECURSIVE caminhos(ponto, passos) AS (SELECT 'farol'::text, 0 UNION ALL SELECT e.destino, c.passos + 1 FROM caminhos c INNER JOIN enlaces e ON e.origem = c.ponto) CYCLE ponto SET ciclo USING trilha SELECT ponto, MIN(passos), COUNT(1) FROM caminhos WHERE ciclo = false GROUP BY ponto;",
     {{"WITH RECURSIVE caminhos(ponto, passos) AS (VALUES ('farol'::text, 0) UNION ALL SELECT e.destino, c.passos + 1 FROM caminhos c JOIN enlaces e ON e.origem = c.ponto) CYCLE ponto SET ciclo USING trilha SELECT ponto, MIN(passos), COUNT(*) FROM caminhos GROUP BY ponto;", MotivoRejeicao::resultadoIncorreto},
      {"WITH RECURSIVE caminhos(ponto, passos) AS (VALUES ('farol'::text, 0) UNION ALL SELECT e.destino, c.passos + 1 FROM caminhos c JOIN enlaces e ON e.origem = c.ponto) CYCLE ponto SET ciclo USING trilha SELECT ponto, MAX(passos), COUNT(*) FROM caminhos WHERE NOT ciclo GROUP BY ponto;", MotivoRejeicao::resultadoIncorreto}}},
};
