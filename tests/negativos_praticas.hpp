#pragma once

#include "negativos_tipos.hpp"

inline const std::vector<CasoMatriz> matrizPraticas = {
    // A Faísca / Pulso
    {'A', Grau::faisca,
     "SELECT id, nome, setor_id, carga, sonho, acordada FROM ovelhas;",
     {{"SELECT nome FROM ovelhas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT * FROM ovelhas WHERE carga > 50;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT * FROM ovelha;", MotivoRejeicao::erroSql}}},
    {'A', Grau::pulso,
     "SELECT o.nome FROM ovelhas AS o;",
     {{"SELECT * FROM ovelhas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome FROM ovelhas WHERE acordada;", MotivoRejeicao::resultadoIncorreto}}},

    // B Faísca / Pulso
    {'B', Grau::faisca,
     "SELECT nome, carga FROM ovelhas WHERE NOT (carga < 80);",
     {{"SELECT nome, carga FROM ovelhas WHERE carga > 80;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},
    {'B', Grau::pulso,
     "SELECT nome FROM ovelhas ORDER BY char_length(nome) ASC, nome ASC;",
     {{"SELECT nome FROM ovelhas ORDER BY LENGTH(nome);", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome FROM ovelhas ORDER BY nome;", MotivoRejeicao::resultadoIncorreto}}},

    // C Faísca / Pulso
    {'C', Grau::faisca,
     "SELECT nome FROM ovelhas WHERE NOT (sonho IS NOT NULL);",
     {{"SELECT nome FROM ovelhas WHERE sonho = NULL;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome FROM ovelhas WHERE sonho = '';", MotivoRejeicao::resultadoIncorreto}}},
    {'C', Grau::pulso,
     "SELECT CONCAT(nome, ' ', COALESCE(sonho, '?')) FROM ovelhas WHERE acordada = true;",
     {{"SELECT nome || ' ' || sonho FROM ovelhas WHERE acordada;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome || ' ' || COALESCE(sonho, '?') FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},

    // D Faísca / Pulso — IDs fixos e prefixo codigo LIKE 'RX%' DEVEM falhar nos datasets ocultos!
    {'D', Grau::faisca,
     "SELECT codigo FROM pecas WHERE fornecedor_id IN (SELECT id FROM fornecedores WHERE nome = 'Lume');",
     {{"SELECT codigo FROM pecas WHERE fornecedor_id = 1;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id = p.fornecedor_id WHERE f.nome = 'Cobre';", MotivoRejeicao::resultadoIncorreto}}},
    {'D', Grau::pulso,
     "SELECT p.codigo FROM pecas p WHERE EXISTS (SELECT 1 FROM categorias c WHERE c.id = p.categoria_id AND c.nome = 'RX');",
     {{"SELECT codigo FROM pecas WHERE categoria_id = 1;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT codigo FROM pecas WHERE codigo LIKE 'RX%';", MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN categorias c ON c.id = p.categoria_id WHERE c.tarifa = 3;",
       MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN categorias c ON c.id = p.categoria_id WHERE c.nome = 'TX';", MotivoRejeicao::resultadoIncorreto}}},

    // E Faísca / Pulso
    {'E', Grau::faisca,
     "SELECT p.codigo FROM pecas p WHERE p.categoria_id IN (SELECT id FROM categorias WHERE nome = 'RX') "
     "AND p.fornecedor_id IN (SELECT id FROM fornecedores WHERE nome = 'Lume');",
     {{"SELECT codigo FROM pecas WHERE categoria_id = 1 AND fornecedor_id = 1;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN categorias c ON c.id = p.categoria_id "
       "JOIN fornecedores f ON f.id = p.fornecedor_id WHERE c.nome = 'RX' AND f.nome <> 'Cobre';",
       MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN categorias c ON c.id = p.categoria_id "
       "JOIN fornecedores f ON f.id = p.fornecedor_id WHERE c.tarifa = 3 AND f.nome = 'Lume';",
       MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id = p.fornecedor_id WHERE f.nome = 'Lume' AND p.codigo LIKE 'RX%';", MotivoRejeicao::generalizacaoOculta},
      {"SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id = p.fornecedor_id WHERE f.nome = 'Lume';", MotivoRejeicao::resultadoIncorreto}}},
    {'E', Grau::pulso,
     "SELECT s.nome, o.nome FROM setores s LEFT OUTER JOIN ovelhas o ON s.id = o.setor_id;",
     {{"SELECT s.nome, o.nome FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT s.nome, o.nome FROM ovelhas o LEFT JOIN setores s ON o.setor_id = s.id;", MotivoRejeicao::resultadoIncorreto}}},

    // F Faísca / Pulso
    {'F', Grau::faisca,
     "SELECT setor_id, COUNT(id) FROM ovelhas GROUP BY setor_id;",
     {{"SELECT setor_id, COUNT(*) FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT setor_id, COUNT(setor_id) FROM ovelhas GROUP BY setor_id;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id, id;", MotivoRejeicao::resultadoIncorreto}}},
    {'F', Grau::pulso,
     "SELECT setor_id, COUNT(1) FROM ovelhas GROUP BY setor_id HAVING COUNT(1) > 1;",
     {{"SELECT setor_id, COUNT(*) FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id HAVING COUNT(*) >= 2;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT setor_id, COUNT(setor_id) FROM ovelhas GROUP BY setor_id HAVING COUNT(setor_id) >= 2;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) > 2;", MotivoRejeicao::resultadoIncorreto}}},

    // G Faísca / Pulso
    {'G', Grau::faisca,
     "SELECT ROUND(SUM(carga)::numeric / COUNT(*), 2) FROM ovelhas;",
     {{"SELECT AVG(carga) FROM ovelhas;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT ROUND(AVG(carga), 0) FROM ovelhas;", MotivoRejeicao::generalizacaoOculta}}},
    {'G', Grau::pulso,
     "SELECT codigo, ROUND(((entrada_w - saida_w)::numeric * 100) / entrada_w, 1) FROM pecas;",
     {{"SELECT codigo, ROUND(100 * (entrada_w - saida_w) / entrada_w, 1) FROM pecas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT codigo, ROUND(100.0 * saida_w / entrada_w, 1) FROM pecas;", MotivoRejeicao::resultadoIncorreto}}},

    // H Faísca / Pulso
    {'H', Grau::faisca,
     "SELECT c.nome, SUM(p.quantidade) FROM pecas p INNER JOIN categorias c ON c.id = p.categoria_id GROUP BY c.id, c.nome;",
     {{"SELECT c.nome, SUM(p.quantidade) FROM categorias c LEFT JOIN pecas p ON p.categoria_id = c.id GROUP BY c.id, c.nome;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT c.nome, COUNT(*) FROM categorias c JOIN pecas p ON p.categoria_id = c.id GROUP BY c.id, c.nome;", MotivoRejeicao::resultadoIncorreto}}},
    {'H', Grau::pulso,
     "SELECT ROUND(SUM(saida_w * quantidade * 1.0) / SUM(quantidade), 2) FROM pecas;",
     {{"SELECT ROUND(AVG(saida_w), 2) FROM pecas;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT ROUND(SUM(saida_w * quantidade) / SUM(quantidade), 2) FROM pecas;", MotivoRejeicao::generalizacaoOculta}}},

    // I Faísca / Pulso (estado)
    {'I', Grau::faisca,
     "INSERT INTO estoque VALUES ('TX', 2);",
     {{"INSERT INTO estoque VALUES ('TX', 5);", MotivoRejeicao::estadoIncorreto},
      {"DELETE FROM estoque WHERE codigo = 'RX';", MotivoRejeicao::estadoIncorreto},
      {"INSERT INTO estoque VALUES ('RX', 2);", MotivoRejeicao::erroSql}}},
    {'I', Grau::pulso,
     "DELETE FROM estoque WHERE codigo = 'ZZ'; UPDATE estoque SET quantidade = quantidade + 2 WHERE codigo = 'RX';",
     {{"UPDATE estoque SET quantidade = 5 WHERE codigo = 'RX';", MotivoRejeicao::estadoIncorreto},
      {"DELETE FROM estoque;", MotivoRejeicao::estadoIncorreto}}},

    // J Faísca / Pulso
    {'J', Grau::faisca,
     "SELECT LEFT(codigo, 2) || '-' || SUBSTR(codigo, 3) FROM pecas;",
     {{"SELECT SUBSTRING(codigo FROM 1 FOR 2) || '-' || SUBSTRING(codigo FROM 3 FOR 3) FROM pecas;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT codigo FROM pecas;", MotivoRejeicao::resultadoIncorreto}}},
    {'J', Grau::pulso,
     "INSERT INTO estoque VALUES ('RX', 99), ('TX', 1) ON CONFLICT DO NOTHING;",
     {{"INSERT INTO estoque VALUES ('TX', 1);", MotivoRejeicao::tecnicaAusente},
      {"INSERT INTO estoque VALUES ('RX', 2), ('TX', 1);", MotivoRejeicao::erroSql},
      {"INSERT INTO estoque VALUES ('RX', 2), ('TX', 1) ON CONFLICT (codigo) DO UPDATE SET quantidade = EXCLUDED.quantidade;", MotivoRejeicao::estadoIncorreto}}},

    // K Faísca / Pulso
    {'K', Grau::faisca,
     "SELECT nome, CASE WHEN carga < 40 THEN 'C' WHEN carga < 80 THEN 'B' ELSE 'A' END FROM ovelhas;",
     {{"SELECT nome, CASE WHEN carga > 80 THEN 'A' WHEN carga > 40 THEN 'B' ELSE 'C' END FROM ovelhas;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, CASE WHEN carga >= 40 THEN 'B' WHEN carga >= 80 THEN 'A' ELSE 'C' END FROM ovelhas;", MotivoRejeicao::resultadoIncorreto}}},
    {'K', Grau::pulso,
     "GRANT SELECT ON TABLE ocorrencias TO vigia;",
     {{"GRANT ALL ON ocorrencias TO vigia;", MotivoRejeicao::estadoIncorreto},
      {"GRANT UPDATE ON ocorrencias TO vigia;", MotivoRejeicao::estadoIncorreto}}},

    // L Faísca / Pulso
    {'L', Grau::faisca,
     "SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada = true GROUP BY setor_id HAVING COUNT(*) > 1;",
     {{"SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) >= 2;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada AND setor_id IS NOT NULL GROUP BY setor_id HAVING COUNT(*) >= 2;", MotivoRejeicao::generalizacaoOculta}}},
    {'L', Grau::pulso,
     "BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK WORK;",
     {{"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; COMMIT;", MotivoRejeicao::estadoIncorreto},
      {"BEGIN; ROLLBACK;", MotivoRejeicao::tecnicaAusente}}},

    // M Faísca / Pulso
    {'M', Grau::faisca,
     "SELECT setor_id, acordada, COUNT(1) FROM ovelhas GROUP BY setor_id, acordada HAVING COUNT(1) >= 2;",
     {{"SELECT setor_id, acordada, COUNT(*) FROM ovelhas GROUP BY setor_id, acordada;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT setor_id, acordada, COUNT(setor_id) FROM ovelhas GROUP BY setor_id, acordada HAVING COUNT(setor_id) > 1;", MotivoRejeicao::generalizacaoOculta}}},
    {'M', Grau::pulso,
     "WITH media AS (SELECT AVG(carga) AS m FROM ovelhas) SELECT o.nome FROM ovelhas o, media WHERE o.carga > media.m;",
     {{"SELECT nome FROM ovelhas WHERE carga > 69;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome FROM ovelhas WHERE carga >= (SELECT AVG(carga) FROM ovelhas);", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome FROM ovelhas WHERE carga >= 80;", MotivoRejeicao::resultadoIncorreto}}},

    // N Faísca / Pulso
    {'N', Grau::faisca,
     "WITH turno AS (SELECT id, nome FROM ovelhas WHERE acordada = true) SELECT nome FROM turno;",
     {{"SELECT nome FROM ovelhas WHERE acordada;", MotivoRejeicao::tecnicaAusente},
      {"WITH turno AS (SELECT nome FROM ovelhas) SELECT nome FROM turno;", MotivoRejeicao::resultadoIncorreto}}},
    {'N', Grau::pulso,
     "WITH grupos AS (SELECT setor_id, COUNT(*) AS n FROM ovelhas GROUP BY setor_id) SELECT MAX(n) FROM grupos;",
     {{"SELECT MAX(n) FROM (SELECT COUNT(*) AS n FROM ovelhas GROUP BY setor_id) s;", MotivoRejeicao::tecnicaAusente},
      {"WITH grupos AS (SELECT COUNT(*) AS n FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id) SELECT MAX(n) FROM grupos;", MotivoRejeicao::generalizacaoOculta}}},

    // O Faísca / Pulso
    {'O', Grau::faisca,
     "SELECT nome, carga FROM ovelhas ORDER BY carga DESC, id ASC;",
     {{"SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome ASC;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, carga FROM ovelhas ORDER BY carga ASC, id ASC;", MotivoRejeicao::resultadoIncorreto}}},
    {'O', Grau::pulso,
     "SELECT nome, ROW_NUMBER() OVER (ORDER BY carga DESC, id ASC) AS pos FROM ovelhas;",
     {{"SELECT nome, RANK() OVER (ORDER BY carga DESC) FROM ovelhas;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT nome, ROW_NUMBER() OVER (ORDER BY carga DESC, nome) FROM ovelhas;", MotivoRejeicao::generalizacaoOculta}}},

    // P Faísca / Pulso
    {'P', Grau::faisca,
     "SELECT id FROM ovelhas WHERE carga >= 40 AND carga <= 80;",
     {{"SELECT id FROM ovelhas WHERE carga > 40 AND carga <= 80;", MotivoRejeicao::generalizacaoOculta},
      {"SELECT id FROM ovelhas WHERE carga >= 40 AND carga < 80;", MotivoRejeicao::generalizacaoOculta}}},
    {'P', Grau::pulso,
     "CREATE INDEX idx_pulsos_setor ON pulsos USING btree (setor);",
     {{"CREATE INDEX idx_pulsos_hora ON pulsos (hora);", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_pulsos_parcial ON pulsos (setor) WHERE estado = 'pendente';", MotivoRejeicao::estadoIncorreto}}},

    // Q Faísca / Pulso
    {'Q', Grau::faisca,
     "SELECT nome FROM ovelhas WHERE (sonho IS NULL AND carga < 50) OR (sonho IS NULL AND carga > 90);",
     {{"SELECT nome FROM ovelhas WHERE sonho IS NULL AND carga < 50 OR carga > 90;", MotivoRejeicao::resultadoIncorreto},
      {"SELECT nome FROM ovelhas WHERE sonho IS NULL AND (carga <= 50 OR carga >= 90);", MotivoRejeicao::generalizacaoOculta}}},
    {'Q', Grau::pulso,
     "CREATE INDEX idx_pend_setor ON pulsos USING btree (setor) WHERE estado = 'pendente';",
     {{"CREATE INDEX idx_sem_filtro ON pulsos (setor);", MotivoRejeicao::estadoIncorreto},
      {"CREATE INDEX idx_outro_estado ON pulsos (setor) WHERE estado = 'lido';", MotivoRejeicao::estadoIncorreto}}},

    // R Faísca / Pulso
    {'R', Grau::faisca,
     "SELECT f.nome, SUM(p.quantidade * c.tarifa + CASE WHEN p.saida_w >= 80 THEN p.quantidade * 2 ELSE 0 END) "
     "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;",
     {{"SELECT f.nome, SUM(p.quantidade * (c.tarifa + CASE WHEN p.saida_w > 80 THEN 2 ELSE 0 END)) "
       "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;",
       MotivoRejeicao::resultadoIncorreto},
      {"SELECT f.nome, SUM(c.tarifa + CASE WHEN p.saida_w >= 80 THEN 2 ELSE 0 END) "
       "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;",
       MotivoRejeicao::resultadoIncorreto}}},
    {'R', Grau::pulso,
     "SELECT DISTINCT e2.destino FROM enlaces e1 INNER JOIN enlaces e2 ON e1.destino = e2.origem WHERE e1.origem = 'farol';",
     {{"SELECT b.destino FROM enlaces a JOIN enlaces b ON b.origem = a.destino WHERE a.origem = 'farol';", MotivoRejeicao::generalizacaoOculta},
      {"SELECT destino FROM enlaces WHERE origem = 'farol';", MotivoRejeicao::resultadoIncorreto}}},
};
