#pragma once

#include <string_view>

namespace queriesDados {
inline constexpr std::string_view esquema = R"SQL(
CREATE TABLE ovelhas (id integer PRIMARY KEY, nome text NOT NULL, selo boolean NOT NULL, staff boolean NOT NULL);
CREATE TABLE plantao (leitora_id integer NOT NULL REFERENCES ovelhas, agora timestamp NOT NULL,
                      cursor_em timestamp NOT NULL, cursor_tipo text NOT NULL, cursor_id integer NOT NULL, colecao_foco integer NOT NULL);
CREATE TABLE recados (id integer PRIMARY KEY, autora_id integer NOT NULL REFERENCES ovelhas, titulo text NOT NULL,
                      tema text NOT NULL, publico boolean NOT NULL, verificador_id integer REFERENCES ovelhas,
                      emitido_em timestamp NOT NULL);
CREATE TABLE colecoes (id integer PRIMARY KEY, autora_id integer REFERENCES ovelhas, titulo text NOT NULL,
                       publicada boolean NOT NULL, cota integer NOT NULL);
CREATE TABLE itens_colecao (colecao_id integer REFERENCES colecoes, recado_id integer REFERENCES recados,
                            PRIMARY KEY (colecao_id, recado_id));
CREATE TABLE interacoes (colecao_id integer REFERENCES colecoes, ovelha_id integer REFERENCES ovelhas,
                         guardou boolean NOT NULL, voto boolean, repartiu_em timestamp,
                         id integer GENERATED ALWAYS AS IDENTITY UNIQUE,
                         PRIMARY KEY (colecao_id, ovelha_id));
CREATE TABLE interesses (tema text PRIMARY KEY);
CREATE TABLE vinculos (origem_id integer REFERENCES ovelhas, destino_id integer REFERENCES ovelhas,
                       estado text NOT NULL, PRIMARY KEY (origem_id,destino_id));
CREATE TABLE revisoes (id integer PRIMARY KEY, ovelha_id integer REFERENCES ovelhas,
                       colecao_id integer REFERENCES colecoes, recado_id integer REFERENCES recados,
                       ocorreu_em timestamp NOT NULL, proxima_em timestamp);
)SQL";

inline constexpr std::string_view original = R"SQL(
INSERT INTO ovelhas VALUES
 (1,'Oito',true,false),(2,'Nuvem',false,false),(3,'Duna',true,false),(4,'Lua',false,false),
 (5,'Íris',true,false),(6,'Fio',true,true),(7,'Eco',false,false),(8,'Pixel',false,false),(9,'Faísca',false,false);
INSERT INTO plantao VALUES (1,'2142-05-18 08:00','2142-05-18 07:00','recado',17,30);
INSERT INTO recados VALUES
 (10,1,'O cabo azul','radio',true,2,'2142-05-18 06:00'),
 (11,1,'Caderno fechado','mapa',false,NULL,'2142-05-18 07:20'),
 (12,2,'As três antenas','radio',true,NULL,'2142-05-18 07:00'),
 (13,2,'Os degraus','mapa',true,1,'2142-05-18 06:20'),
 (14,3,'Eco no pasto','radio',true,5,'2142-05-17 16:00'),
 (15,3,'Trajeto privado','mapa',false,1,'2142-05-18 07:40'),
 (16,4,'Portas da leste','mapa',true,2,'2142-05-18 06:30'),
 (17,5,'O sinal das sete','radio',true,1,'2142-05-18 07:00'),
 (18,4,'A muda','horta',true,NULL,'2142-05-17 12:00'),
 (19,6,'Relatório interno','radio',true,NULL,'2142-05-17 12:00'),
 (20,2,'Segunda antena','radio',true,NULL,'2142-05-18 06:40'),
 (21,8,'Um bilhete que não saiu','mapa',false,NULL,'2142-05-18 07:00');
INSERT INTO colecoes VALUES
 (30,2,'Ar do norte',true,2),(31,3,'Trilhos e postes',true,3),
 (32,4,'Meu caderno',false,1),(33,5,'Guia do rádio',true,1),(34,9,'Caixa vazia',true,2);
INSERT INTO itens_colecao VALUES
 (30,12),(30,13),(30,14),(30,15),(30,20),(31,13),(31,16),(31,17),
 (32,10),(32,14),(33,10),(33,14);
INSERT INTO interacoes VALUES
 (30,1,true,true,'2142-05-18 07:00'),(30,3,true,false,'2142-05-18 06:55'),
 (30,5,false,NULL,NULL),(31,1,false,NULL,'2142-05-18 06:45'),
 (31,2,true,true,NULL),(31,3,true,true,'2142-05-18 07:10'),
 (32,2,true,true,'2142-05-18 06:35'),(33,2,true,false,'2142-05-18 06:00'),
 (33,3,false,NULL,'2142-05-18 10:00');
INSERT INTO interesses VALUES ('radio'),('mapa');
INSERT INTO vinculos VALUES (1,2,'aceita'),(3,1,'aceita'),(1,7,'pendente'),(8,1,'recusada'),
 (2,4,'aceita'),(4,3,'aceita'),(2,5,'aceita'),(3,5,'aceita'),
 (3,7,'aceita'),(6,3,'aceita'),(8,2,'aceita'),(2,9,'pendente');
INSERT INTO revisoes VALUES
 (1,1,30,12,'2142-05-17 11:00','2142-05-17 12:00'),
 (2,1,30,12,'2142-05-18 07:00','2142-05-18 08:00'),
 (3,1,30,12,'2142-05-18 07:00','2142-05-20 07:00'),
 (4,1,30,13,'2142-05-18 06:15','2142-05-18 07:00'),
 (5,1,30,13,'2142-05-18 07:30','2142-05-18 08:00'),
 (6,1,30,14,'2142-05-17 20:00','2142-05-18 08:00'),
 (7,1,30,15,'2142-05-18 06:10',NULL),
 (8,1,31,13,'2142-05-18 00:00',NULL),
 (9,1,31,16,'2142-05-19 00:00','2142-05-21 00:00'),
 (10,2,30,20,'2142-05-18 04:00','2142-05-18 06:00'),
 (11,1,33,10,'2142-05-18 06:00','2142-05-18 06:20'),
 (12,1,33,14,'2142-05-18 06:30','2142-05-18 06:50'),
 (13,1,31,17,'2142-05-18 10:00',NULL);
)SQL";

inline constexpr std::string_view eco = R"SQL(
INSERT INTO ovelhas VALUES
 (1,'Fio',true,true),(2,'Íris',false,false),(3,'Noz',true,false),(4,'Sal',false,false),
 (5,'Lã',true,false),(6,'Tico',false,false),(7,'Runa',false,false),(8,'Oito',true,false),(9,'Orvalho',false,false);
INSERT INTO plantao VALUES (8,'2142-06-02 12:00','2142-06-02 10:00','colecao',1,120);
INSERT INTO recados VALUES
 (101,8,'Escuta técnica','ponte',true,5,'2142-06-02 09:00'),
 (102,8,'Um diário','carga',false,NULL,'2142-06-02 10:45'),
 (103,2,'Ponte nova','ponte',true,NULL,'2142-06-02 10:00'),
 (104,2,'Medir a corrente','carga',true,8,'2142-06-02 09:30'),
 (105,3,'Limpar a lente','horta',true,2,'2142-06-02 08:30'),
 (106,3,'Medida privada','carga',false,8,'2142-06-02 09:30'),
 (107,4,'Um degrau','ponte',true,2,'2142-06-02 09:50'),
 (108,5,'Outro degrau','ponte',true,NULL,'2142-06-02 10:00'),
 (109,1,'Log interno','carga',true,NULL,'2142-06-01 10:00'),
 (110,7,'Sinal da noite','carga',true,8,'2142-06-02 09:40'),
 (111,2,'Rotas extra','ponte',true,NULL,'2142-06-02 08:00');
INSERT INTO colecoes VALUES
 (120,2,'Manual de pontes',true,3),(121,3,'Bateria seca',true,2),
 (122,4,'Lista pessoal',false,3),(123,5,'Cadernos do turno',true,1),(124,9,'Caixa nova',true,1);
INSERT INTO itens_colecao VALUES
 (120,103),(120,104),(120,106),(120,111),(121,103),(121,108),(121,110),(122,103),
 (123,101),(123,104),(123,105);
INSERT INTO interacoes VALUES
 (120,8,true,false,'2142-06-02 10:00'),(120,3,false,true,'2142-06-02 09:45'),
 (121,2,true,true,'2142-06-02 10:00'),(121,4,false,false,NULL),
 (122,8,true,NULL,'2142-06-02 09:45'),(123,3,true,NULL,'2142-06-02 09:35'),
 (123,7,true,true,'2142-06-02 13:00');
INSERT INTO interesses VALUES ('ponte'),('carga');
INSERT INTO vinculos VALUES (8,2,'aceita'),(3,8,'aceita'),(8,7,'pendente'),(6,8,'pendente'),
 (2,4,'aceita'),(4,3,'aceita'),(2,5,'aceita'),(3,5,'aceita'),
 (3,1,'aceita'),(7,2,'aceita'),(6,3,'aceita'),(9,3,'aceita');
INSERT INTO revisoes VALUES
 (21,8,120,103,'2142-06-02 00:00','2142-06-02 08:00'),
 (22,8,120,103,'2142-06-02 09:00','2142-06-02 12:00'),
 (23,8,120,104,'2142-06-01 23:59','2142-06-04 18:00'),
 (24,5,120,111,'2142-06-02 00:00','2142-06-03 00:00'),
 (25,8,121,103,'2142-06-02 08:00',NULL),
 (26,8,121,110,'2142-06-02 07:00','2142-06-03 00:00'),
 (27,8,121,110,'2142-06-03 00:00','2142-06-04 00:00'),
 (28,8,123,101,'2142-06-02 06:00','2142-06-02 11:00'),
 (29,8,123,104,'2142-06-02 07:00','2142-06-02 10:00'),
 (30,8,120,106,'2142-06-02 05:00',NULL);
)SQL";
}
