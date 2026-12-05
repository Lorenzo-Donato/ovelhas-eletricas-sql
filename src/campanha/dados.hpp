#pragma once

namespace dados {
inline constexpr auto rebanho = R"SQL(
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
inline constexpr auto outroRebanho = R"SQL(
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
inline constexpr auto painel = R"SQL(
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
inline constexpr auto pulsos = R"SQL(
CREATE TABLE pulsos(id integer PRIMARY KEY, setor integer NOT NULL,
                    hora integer NOT NULL, origem text NOT NULL, estado text NOT NULL);
INSERT INTO pulsos
SELECT n, n % 80, n, CASE WHEN n % 97 = 0 THEN 'Antena' ELSE 'Pasto' END,
       CASE WHEN n % 43 = 0 THEN 'pendente' ELSE 'lido' END
FROM generate_series(1,24000) AS n;
ANALYZE pulsos;
)SQL";
inline constexpr auto rede = R"SQL(
CREATE TABLE enlaces(origem text NOT NULL, destino text NOT NULL,
                     PRIMARY KEY(origem, destino));
INSERT INTO enlaces VALUES ('farol','antena'),('farol','banco'),('antena','pasto'),
   ('banco','arquivo'),('arquivo','antena'),('pasto','farol'),('arquivo','sino'),
   ('ilha','estufa');
)SQL";
inline constexpr auto outraRede = R"SQL(
CREATE TABLE enlaces(origem text NOT NULL, destino text NOT NULL,
                     PRIMARY KEY(origem, destino));
INSERT INTO enlaces VALUES ('farol','lago'),('farol','abismo'),('lago','duna'),
   ('duna','lago'),('duna','ponte'),('ponte','farol'),('abismo','duna'),
   ('ponte','chuva'),('janela','farol');
)SQL";
}
