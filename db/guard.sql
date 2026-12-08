\set ON_ERROR_STOP on

REVOKE ALL ON DATABASE sonhos_sql FROM PUBLIC;
REVOKE CREATE ON SCHEMA public FROM PUBLIC;

-- Objetos grandes ficam no banco, fora dos esquemas medidos por bancada.
REVOKE EXECUTE ON FUNCTION pg_catalog.lo_creat(integer), pg_catalog.lo_create(oid),
    pg_catalog.lo_from_bytea(oid, bytea), pg_catalog.lo_import(text), pg_catalog.lo_import(text, oid),
    pg_catalog.lo_put(oid, bigint, bytea), pg_catalog.lowrite(integer, bytea),
    pg_catalog.lo_truncate(integer, integer), pg_catalog.lo_truncate64(integer, bigint) FROM PUBLIC;

DO $$
DECLARE
    i integer;
    papel text;
BEGIN
    IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = 'vigia') THEN
        CREATE ROLE vigia NOLOGIN NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT;
    END IF;
    IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = 'guard') THEN
        CREATE ROLE guard NOLOGIN NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT;
    END IF;

    FOR i IN 1..16 LOOP
        papel := 'ovelhas_exec_' || i;
        IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = papel) THEN
            EXECUTE format(
                'CREATE ROLE %I LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        ELSE
            EXECUTE format(
                'ALTER ROLE %I WITH LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        END IF;
        EXECUTE format('REVOKE ALL ON DATABASE sonhos_sql FROM %I', papel);
        EXECUTE format('GRANT CONNECT, TEMPORARY ON DATABASE sonhos_sql TO %I', papel);
        EXECUTE format('ALTER ROLE %I IN DATABASE sonhos_sql SET temp_file_limit = %L', papel, '64MB');
        EXECUTE format('GRANT %I TO pastor WITH INHERIT TRUE', papel);
    END LOOP;

    FOR i IN 1..4 LOOP
        papel := 'ovelhas_sec_' || i;
        IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = papel) THEN
            EXECUTE format(
                'CREATE ROLE %I LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        ELSE
            EXECUTE format(
                'ALTER ROLE %I WITH LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        END IF;
        EXECUTE format('REVOKE ALL ON DATABASE sonhos_sql FROM %I', papel);
        EXECUTE format('GRANT CONNECT, TEMPORARY ON DATABASE sonhos_sql TO %I', papel);
        EXECUTE format('ALTER ROLE %I IN DATABASE sonhos_sql SET temp_file_limit = %L', papel, '64MB');
        EXECUTE format('GRANT vigia, guard TO %I WITH INHERIT FALSE', papel);
        EXECUTE format('GRANT %I TO pastor WITH INHERIT TRUE', papel);
    END LOOP;

    FOR i IN 1..16 LOOP
        papel := 'ovelhas_val_' || i;
        IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = papel) THEN
            EXECUTE format(
                'CREATE ROLE %I LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        ELSE
            EXECUTE format(
                'ALTER ROLE %I WITH LOGIN PASSWORD %L NOSUPERUSER NOCREATEDB NOCREATEROLE NOREPLICATION NOBYPASSRLS NOINHERIT',
                papel, 'ovelhas-exec-local'
            );
        END IF;
        EXECUTE format('REVOKE ALL ON DATABASE sonhos_sql FROM %I', papel);
        EXECUTE format('GRANT CONNECT ON DATABASE sonhos_sql TO %I', papel);
        EXECUTE format('ALTER ROLE %I IN DATABASE sonhos_sql SET temp_file_limit = %L', papel, '64MB');
        EXECUTE format('GRANT %I TO pastor WITH INHERIT TRUE', papel);
    END LOOP;
END;
$$;

GRANT guard TO pastor WITH INHERIT FALSE;
GRANT CONNECT ON DATABASE sonhos_sql TO vigia, guard;

-- Vale para novas sessões do jogo e também para bancos já inicializados pelo Compose.
ALTER ROLE pastor IN DATABASE sonhos_sql SET temp_file_limit = '64MB';
