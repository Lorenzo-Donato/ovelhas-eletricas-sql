\set ON_ERROR_STOP on

DO $$
BEGIN
    IF NOT EXISTS (SELECT FROM pg_roles WHERE rolname = 'guard') THEN
        CREATE ROLE guard NOLOGIN;
    END IF;
END;
$$;

GRANT guard TO pastor WITH INHERIT FALSE;
GRANT CONNECT ON DATABASE sonhos_sql TO guard;
