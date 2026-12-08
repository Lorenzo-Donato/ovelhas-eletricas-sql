import os
from pathlib import Path
import subprocess
import sys
import tempfile


def executar(save, comandos, qa=False, idioma="en", timeout=10):
    resultado = subprocess.run(
        [sys.argv[1], "--sem-animacao"], input=comandos, text=True, capture_output=True, timeout=timeout,
        env=dict(os.environ, OVE_DB=os.environ["OVE_TEST_DB"], OVE_SAVE=str(save), NO_COLOR="1",
                 OVE_LANG=idioma, OVE_QA="1" if qa else "0"),
    )
    assert resultado.returncode == 0 and not resultado.stderr, (resultado.stderr, resultado.stdout[-3000:])
    return resultado.stdout


def jogar(pasta, salas_resolvidas, dentro_da_sala, comandos, eco_resolvido=None, dificuldade=1):
    save = Path(pasta) / "jornada"
    save.write_text(
        f"ovelhas-5\n{min(salas_resolvidas, 17)} 0 {int(dentro_da_sala)} 1 0 {dificuldade}\n"
        + "".join(
            f'0 0 {int((sala < salas_resolvidas and grau == 0) or (sala == eco_resolvido and grau == 1))} 0 0 0\n""\n""\n0\n'
            for sala in range(18) for grau in range(3)
        )
        + '0 0 0 0 0 0\n""\n""\n0\n' * 15
    )
    return executar(save, comandos)


def testar_checagem(pasta):
    saida = jogar(pasta, 6, True, (
        "continue\n/check\nCREATE TABLE pens(code text PRIMARY KEY, capacity integer);\n"
        "/check\nALTER TABLE pens ALTER COLUMN capacity SET NOT NULL, ADD CHECK (capacity > 0);\n"
        "/check\nquit\n"
    ))
    assert saida.count("Objective not yet met.") == 2, saida
    for retorno in ("CREATE TABLE", "ALTER TABLE", "Signal restored"):
        assert retorno in saida, saida
    for ajuda in ("Create the pens table.", "The lab did not find the requested structure",
                  "Database state confirmed", "100%"):
        assert ajuda not in saida, saida


def testar_queries(pasta):
    saida = jogar(pasta, 18, False, (
        "queries\nguide\ne\n/talk\n/guide\n/solution\nSELECT 1;\n"
        "WITH p AS (SELECT reader_id FROM shift) "
        "SELECT r.id, r.title, a.name, v.name FROM posts r JOIN sheep a ON a.id=r.author_id "
        "LEFT JOIN sheep v ON v.id=r.verifier_id CROSS JOIN p "
        "WHERE r.is_public OR r.author_id=p.reader_id ORDER BY r.issued_at DESC, r.id DESC;\nquit\n"
    ))
    assert saida.count("Unavailable in Hard mode.") == 3, saida
    assert saida.count("Messages came in from across the pasture.") == 2, saida
    for retorno in ("Echo Archive · 0/15 · Hard", "Q1 / QUERIES", "Objective not yet met.",
                    "Signal restored", "Echo Archive · 1/15 · Hard"):
        assert retorno in saida, saida
    for ajuda in ("SQL Pocket Notebook", "Result confirmed against both datasets",
                  "Another way to get there", "Join sheep twice", "100%"):
        assert ajuda not in saida, saida


def testar_investigacao(pasta):
    abertura = "continue\ngo E 3\ntalk\ne\n"
    consulta = (
        "SELECT DISTINCT i.code, c.code FROM incidents i "
        "JOIN passages p ON p.sector_id=i.sector_id AND p.recorded_at>=i.starts_at AND p.recorded_at<i.ends_at "
        "JOIN credentials c ON c.id=p.credential_id AND p.recorded_at>=c.valid_from AND p.recorded_at<c.valid_until "
        "LEFT JOIN authorizations a ON a.credential_id=c.id AND a.sector_id=i.sector_id AND a.approved "
        "AND p.recorded_at>=a.starts_at AND p.recorded_at<a.ends_at "
        "WHERE i.confirmed AND p.is_entry AND a.id IS NULL;\n"
    )
    dificil = jogar(pasta, 5, False, abertura + "SELECT 1;\n" + consulta + "quit\n", eco_resolvido=4)
    normal = jogar(pasta, 5, False, abertura + "/data\n/hint\n/hint\n" + consulta + "quit\n",
                   eco_resolvido=4, dificuldade=0)
    for saida in (normal, dificil):
        for trecho in ("E / Dawn", "Passage without clearance", "Duna spreads the blackout permits", "Signal restored", "CR-103"):
            assert trecho in saida, saida
    assert "Objective not yet met." in dificil, dificil
    for ajuda in ("LEFT JOIN / anti-join with time windows", "LEFT JOIN keeps an entry even when there is no authorization.",
                  "Join incidents to passages by sector_id", "credentials(id, sheep_id, code, valid_from, valid_until)",
                  "Result confirmed against both datasets"):
        assert ajuda in normal, normal
        assert ajuda not in dificil, dificil


def testar_pesadelo_e_revisao(pasta):
    save = Path(pasta) / "pesadelo"
    env = dict(os.environ, OVE_DB=os.environ["OVE_TEST_DB"], OVE_SAVE=str(save),
               NO_COLOR="1", OVE_LANG="en")
    def jogar_com(comandos):
        resultado = subprocess.run(
            [sys.argv[1]], input=comandos, text=True, capture_output=True, check=True, timeout=10, env=env,
        )
        assert not resultado.stderr, resultado.stderr
        return resultado.stdout

    saida = jogar_com("new game\n3\ne\n/hint\nSELECT 1;\nSELECT name, charge FROM sheep;\nreview\nquit\n")
    for retorno in ("[3] Nightmare", "Unavailable in Nightmare mode.", "Signal restored", "No reviews due today."):
        assert retorno in saida, saida
    linhas = save.read_text().splitlines()
    assert linhas[0] == "ovelhas-14" and linhas[1].split()[5] == "2" and linhas[1].split()[7] == "2"
    # Depois dos lobos, do coliseu e de Gênesis vêm as estatísticas das salas.
    assert linhas[3].split() == ["0"] * 6
    assert linhas[4] == "genesis inicio cronos 0 leviata 0 horizonte 0 apoteose 0 devorador 0 0"
    estatistica = linhas[5].split()
    assert estatistica[1:4] == ["2", "1", "2"] and int(estatistica[6]) > 1

    # Simula o vencimento da primeira revisão sem depender da data local.
    estatistica[6] = "1"
    linhas[5] = " ".join(estatistica)
    save.write_text("\n".join(linhas) + "\n")
    saida = jogar_com("review\n1\nSELECT name, charge FROM sheep;\nreview\nquit\n")
    for retorno in ("[1] A · Vigil", "Signal restored", "No reviews due today."):
        assert retorno in saida, saida
    reaberto = save.read_text().splitlines()
    assert reaberto[1].split()[5:] == linhas[1].split()[5:]
    assert reaberto[5].split()[-1] == "1"


    # Testa validadores CLI oficiais (--validar-save / --validar-desafio) sem precisar de banco.
    save_truncado = Path(pasta) / "truncado.save"
    save_truncado.write_text("ovelhas-14\n0 0 0 1 0\n")
    ok_save = subprocess.run([sys.argv[1], "--validar-save", str(save)], text=True, capture_output=True, timeout=5)
    assert ok_save.returncode == 0, ok_save.stderr
    bad_save = subprocess.run([sys.argv[1], "--validar-save", str(save_truncado)], text=True, capture_output=True, timeout=5)
    assert bad_save.returncode != 0, "Save truncado com cabeçalho ovelhas-14 deve ser rejeitado por --validar-save"

    def bloco(chave, valor):
        raw = valor.encode("utf-8")
        return f"{chave} {len(raw)}\n{valor}\n"

    desafio_ok = Path(pasta) / "ok.ovdesafio"
    desafio_ok.write_text(
        "ovelhas-custom-1\n"
        + bloco("id", "teste-cli")
        + bloco("titulo", "Teste CLI")
        + bloco("objetivo", "Liste tudo.")
        + bloco("seed", "CREATE TABLE t(id int);")
        + bloco("solucao", "SELECT id FROM t;")
        + bloco("dica", "Use SELECT.")
        + bloco("ordem", "0"),
        encoding="utf-8",
    )
    desafio_ruim = Path(pasta) / "ruim.ovdesafio"
    desafio_ruim.write_text("ovelhas-custom-1\ntitulo 999\nTruncado\n", encoding="utf-8")
    assert subprocess.run([sys.argv[1], "--validar-desafio", str(desafio_ok)], capture_output=True, timeout=5).returncode == 0
    assert subprocess.run([sys.argv[1], "--validar-desafio", str(desafio_ruim)], capture_output=True, timeout=5).returncode != 0


def testar_console_expandido_e_paginacao(pasta):
    saida = jogar(pasta, 0, True, (
        "continue\n"
        "SELECT n, CASE WHEN n = 1 THEN '' WHEN n = 2 THEN NULL ELSE 'ok' END AS txt "
        "FROM generate_series(1, 18) AS n;\n"
        "/more\n"
        "/more\n"
        "/expand\n"
        "SELECT '' AS empty_txt, NULL AS missing_txt;\n"
        "/expand\n"
        "SELECT chage FROM sheep;\n"
        "/guide\n"
        "21\n"
        "r\n"
        "p\n"
        "WITH p AS (SELECT station_id, SUM(mw) AS mw FROM turbines GROUP BY station_id), "
        "a AS (SELECT station_id, COUNT(*) AS c FROM alerts GROUP BY station_id) "
        "SELECT st.name, COALESCE(p.mw, 0), COALESCE(a.c, 0) FROM stations st "
        "LEFT JOIN p ON p.station_id = st.id LEFT JOIN a ON a.station_id = st.id ORDER BY st.name;\n"
        "22\n"
        "r\n"
        "p\n"
        "SELECT sector_code, slot_no, r.capacity, COUNT(a.operator_name) "
        "FROM racks r LEFT JOIN assignments a USING (sector_code, slot_no) "
        "GROUP BY sector_code, slot_no, r.capacity ORDER BY sector_code, slot_no;\n"
        "23\n"
        "p\n"
        "SELECT st.name, COUNT(sg.label) FROM stations st LEFT JOIN signals sg "
        "ON sg.station_id = st.id AND sg.charge >= 40 GROUP BY st.id, st.name ORDER BY st.name;\n"
        "back\n"
        "/quit\n"
    ), dificuldade=0)
    for trecho in (
        "18 rows (preview · /more)",
        "| \"\"",
        "| <NULL>",
        "18 rows (13-18)",
        "End of result (18 rows).",
        "Expanded vertical view enabled",
        "-[ Record 1 ]",
        "empty_txt   | \"\"",
        "missing_txt | <NULL>",
        "Grid view enabled.",
        "SELECT chage FROM sheep;",
        "^",
        "sheep.charge",
        "Granularity and fan-out",
        "Composite keys and USING",
        "LEFT JOIN · filter matching rows in ON",
    ):
        assert trecho in saida, (trecho, saida[-2500:])
    assert saida.count("Exercise complete.") == 3, saida


def testar_hidra(pasta):
    save = Path(pasta) / "hidra"

    def na_estacao(objetivos_do_chefe, comandos):
        # Seis salas da Vigília completas, com o chefe da Estação prestes a cair ou já vencido.
        vazio = '0 0 0 0 0 0 0 0\n""\n""\n0\n'
        resolvido = '1 1 1 1 0 0 0 0\n""\n""\n0\n'
        save.write_text(
            f"ovelhas-10\n5 0 0 1 0 2 42 2 -1 0 0 2 {objetivos_do_chefe} 0 0 0 0\n"
            "-1 0 0 0 0 0 0 0\n0 0 0 0 0 0\n"
            + (resolvido + vazio * 2) * 6 + vazio * 60
        )
        return executar(save, comandos)

    bloqueada = na_estacao(2, "continue\nbridges\nquit\n")
    assert "Restore Bridge Station and defeat its boss" in bloqueada, bloqueada
    assert "Objective 1/3" not in bloqueada, bloqueada

    primeira = ("SELECT b.name, COUNT(i.id) FROM bridges b LEFT JOIN inspections i "
                "ON b.id = i.bridge_id AND i.passed GROUP BY b.id, b.name ORDER BY b.name;\n")
    saida = na_estacao(3, (
        "continue\nbridges\n/hint\n" + primeira + "/back\n"
        "bridges\n" + primeira +
        "SELECT b.name FROM bridges b WHERE EXISTS (SELECT 1 FROM crossings c WHERE c.bridge_id = b.id) "
        "AND NOT EXISTS (SELECT 1 FROM inspections i WHERE i.bridge_id = b.id AND i.passed) ORDER BY b.name;\n"
        "SELECT b.name, COALESCE((SELECT SUM(sheep_count) FROM crossings c WHERE c.bridge_id = b.id), 0), "
        "(SELECT COUNT(*) FROM inspections i WHERE i.bridge_id = b.id AND i.passed) FROM bridges b ORDER BY b.name;\n"
        "quit\n"
    ))
    for trecho in ("Unavailable in Nightmare mode.", "Objective 3/3", "Cartesian Hydra defeated", "6/18 story"):
        assert trecho in saida, (trecho, saida[-3000:])
    assert saida.count("Objective 1/3") == 2, saida
    assert saida.count("Objective cleared") == 4, saida


def testar_memorias_e_atalhos(pasta):
    # A memória de cada distrito só desperta depois da derrota do chefe, não antes.
    antes = jogar(pasta, 2, False, (
        "continue\ne\nSELECT name, COALESCE(dream, 'no record') FROM sheep WHERE dream IS NULL;\n"
        "/back\nmemories\n1\n6\n\nguide join\n\nquit\n"
    ), dificuldade=0)
    assert "Memory I stored" not in antes, antes
    assert "Vigil memories" in antes and "(still asleep)" in antes, antes
    assert "Defeat that district's boss to wake this memory." in antes, antes
    assert "Defeat the Lighthouse boss to wake this memory." in antes and "Matching cards" in antes, antes

    depois = jogar(pasta, 2, False, (
        "continue\ne\nSELECT name, COALESCE(dream, 'no record') FROM sheep WHERE dream IS NULL;\n"
        "SELECT id FROM badges WHERE tag IS NULL;\n"
        "SELECT id FROM badges ORDER BY charge DESC, id LIMIT 1;\n"
        "memories\n1\n\nquit\n"
    ), dificuldade=0)
    assert depois.count("Memory I stored") == 2, depois
    assert depois.index("Boss defeated") < depois.index("Memory I · the bell beneath the pasture"), depois

    # Os atalhos do Pastor preparam saves coerentes e ficam fora da ajuda.
    save = Path(pasta) / "atalhos"
    desativado = executar(save, "pastor vigil\nquit\n")
    assert "The Shepherd adjusts the flock." not in desativado and not save.exists(), desativado
    abertura = executar(save, "pastor wolf 2\ncontinue\nhelp\nquit\n", qa=True)
    assert "The Shepherd adjusts the flock." in abertura, abertura
    assert "[!] Wolf in the flock" in abertura, abertura
    assert "pastor" not in abertura.split("The Shepherd adjusts the flock.", 1)[1].lower().replace("pasture", ""), abertura
    expansao = executar(save, "pastor queries 3\ncontinue\nqueries\nquit\n", qa=True)
    assert "Echo Archive · 2/15" in expansao or "Echo Archive · 0/15" in expansao, expansao
    invalido = executar(save, "pastor queries -1\nquit\n", qa=True)
    assert "Shepherd code not recognized." in invalido, invalido


def testar_jardim(pasta):
    save = Path(pasta) / "jardim"
    save.write_text("ovelhas-1\n17\n-\n")
    bloqueado = executar(save, "continue\ngenesis\nquit\n")
    assert "Complete the Vigil and defeat the Lighthouse boss" in bloqueado, bloqueado

    save.write_text("ovelhas-1\n18\nescutar\n")
    primeira = executar(save, (
        "continue\ngenesis\n"
        "CREATE TABLE sectors(code text PRIMARY KEY, name text NOT NULL);\n"
        "CREATE TABLE pens(sector_code text REFERENCES sectors(code), pen_no integer, "
        "capacity integer NOT NULL, PRIMARY KEY (sector_code, pen_no));\n"
        "INSERT INTO sectors SELECT DISTINCT sector_code, sector_name FROM intake;\n"
        "INSERT INTO pens SELECT DISTINCT sector_code, pen_no, capacity FROM intake;\n"
        "/check\n/quit\n"
    ))
    assert "Objective 1/2" in primeira and "Objective 2/2" in primeira, primeira
    linhas = save.read_text().splitlines()
    assert linhas[4].startswith("genesis jardim-livro ")
    linhas[0] = "ovelhas-11"
    linhas[4] = "jardim 1"
    if linhas and linhas[-1].startswith("idiomas "):
        linhas.pop()
    save.write_text("\n".join(linhas) + "\n")
    segunda = executar(save, (
        "continue\ngenesis\n"
        "CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL, sector_code text NOT NULL, pen_no integer NOT NULL, "
        "FOREIGN KEY (sector_code, pen_no) REFERENCES pens(sector_code, pen_no));\n"
        "INSERT INTO sheep SELECT sheep_id, sheep_name, sector_code, pen_no FROM intake;\n"
        "/check\ngenesis\n/back\nquit\n"
    ))
    assert "Objective 1/2" not in segunda and "Objective 2/2" in segunda, segunda
    assert "Garden restored" in segunda and "Genesis · City" in segunda, segunda
    assert save.read_text().splitlines()[4].startswith("genesis jardim-ovelhas cronos 0 ")

    restante = executar(save, (
        "continue\ncronos\ngenesis\n"
        "WITH RECURSIVE c(attrs) AS (SELECT ARRAY(SELECT attr FROM start_attributes ORDER BY attr) UNION "
        "SELECT ARRAY(SELECT DISTINCT v FROM unnest(c.attrs || ARRAY(SELECT target FROM dependencies "
        "WHERE source <@ c.attrs)) AS u(v) ORDER BY v) FROM c) "
        "SELECT DISTINCT unnest(attrs) AS attr FROM c ORDER BY attr;\n"
        "ALTER TABLE registry ADD UNIQUE (notebook), ADD UNIQUE (district, badge);\n/check\ngenesis\n"
        "CREATE TABLE radio_channels(radio_id integer REFERENCES radios(id), channel text, PRIMARY KEY(radio_id,channel));\n"
        "INSERT INTO radio_channels SELECT DISTINCT id, unnest(channels) FROM radios;\n/check\ngenesis\n"
        "CREATE TABLE posts(code text PRIMARY KEY, district text NOT NULL);\n"
        "CREATE TABLE post_shifts(id integer PRIMARY KEY, inspector text NOT NULL, post_code text NOT NULL REFERENCES posts(code));\n"
        "INSERT INTO posts SELECT DISTINCT post_code, district FROM legacy_shifts;\n"
        "INSERT INTO post_shifts SELECT id, inspector, post_code FROM legacy_shifts;\n/check\ngenesis\n"
        "SELECT DISTINCT b.flock FROM dispatches b JOIN dispatches w ON b.flock=w.flock "
        "WHERE NOT EXISTS (SELECT 1 FROM dispatches d WHERE d.flock=b.flock AND d.beacon=b.beacon AND d.watch=w.watch) "
        "ORDER BY b.flock;\n"
        "cronos\n1\n2\n\nquit\n"
    ))
    assert "Complete Genesis to unlock Cronos." in restante and "Genesis complete" in restante, restante
    assert "Use what you observed in the two sessions and try again." in restante, restante
    assert save.read_text().splitlines()[4].startswith("genesis deus-relatorio cronos 1 leviata 0 ")

    cronos = executar(save, "continue\ncronos\n1\n3\n2\n\nquit\n")
    for trecho in ("The shepherd of two realities", "55P03", "40P01", "Leviathan is available"):
        assert trecho in cronos, (trecho, cronos[-3800:])
    assert save.read_text().splitlines()[4].startswith("genesis deus-relatorio cronos 4 leviata 0 ")

    leviata = executar(save, (
        "continue\nleviata\nCREATE INDEX wrong_order ON readings(recorded_at, station);\n/check\n"
        "CREATE INDEX right_order ON readings(station, recorded_at);\n/plan\n/check\n"
        "CREATE INDEX cover ON readings(station, recorded_at) INCLUDE (charge);\n/plan\n/check\nquit\n"
    ))
    for trecho in ("Use a B-tree with station followed by recorded_at", "Original plan", "Current plan", "Leviathan's archive restored"):
        assert trecho in leviata, (trecho, leviata[-5000:])
    assert save.read_text().splitlines()[4].startswith("genesis deus-relatorio cronos 4 leviata 2 ")

    cronos_avancado = executar(save, "continue\ncronos\n2\n1\n3\n\nquit\n")
    for trecho in ("Four levels, two reads", "READ UNCOMMITTED", "READ COMMITTED", "REPEATABLE READ",
                   "SERIALIZABLE", "try again", "40001", "keeps the last station online"):
        assert trecho in cronos_avancado, (trecho, cronos_avancado[-6000:])
    assert save.read_text().splitlines()[4].startswith("genesis deus-relatorio cronos 6 leviata 2 ")

    arquivo = executar(save, (
        "continue\ngenesis\n"
        "SELECT DISTINCT p.probe, c.channel FROM probe_orbits p JOIN orbit_channels c USING (orbit) "
        "WHERE EXISTS (SELECT FROM probe_orbits p2 JOIN orbit_channels c2 USING (orbit) "
        "WHERE p2.probe=p.probe AND c2.channel=c.channel AND p2.orbit<>p.orbit) ORDER BY p.probe, c.channel;\n"
        "SELECT DISTINCT d.route, d.courier, r.permit FROM deliveries d JOIN deliveries r ON r.route=d.route "
        "WHERE EXISTS (SELECT FROM deliveries cp WHERE cp.courier=d.courier AND cp.permit=r.permit) "
        "AND NOT EXISTS (SELECT FROM deliveries old WHERE (old.route,old.courier,old.permit)="
        "(d.route,d.courier,r.permit)) ORDER BY d.route,d.courier,r.permit;\nquit\n"
    ))
    for trecho in ("The rule the decomposition lost", "The third link", "Iris's archive restored"):
        assert trecho in arquivo, (trecho, arquivo[-6000:])
    assert save.read_text().splitlines()[4].startswith("genesis arquivo-5fn cronos 6 leviata 2 ")

    final = executar(save, (
        "continue\napotheosis\nhorizon\n2\n1\n3\n\napotheosis\n"
        "WITH confirmed AS (SELECT station, version, charge FROM votes GROUP BY station, version, charge "
        "HAVING COUNT(DISTINCT replica) >= 2) SELECT s.id, v.version, v.charge FROM stations s "
        "LEFT JOIN LATERAL (SELECT version, charge FROM confirmed WHERE station=s.id ORDER BY version DESC LIMIT 1) v ON true "
        "ORDER BY s.id;\n"
        "INSERT INTO ledger SELECT * FROM recovered ON CONFLICT (station) DO UPDATE SET "
        "version=EXCLUDED.version, charge=EXCLUDED.charge WHERE EXCLUDED.version>ledger.version;\n"
        "/check\n\nquit\n"
    ))
    for trecho in ("Complete Horizon to unlock Apotheosis.", "Local simulation with three replicas",
                   "Apotheosis is available.", "Defend the recovery"):
        assert trecho in final, (trecho, final[-5000:])
    assert save.read_text().splitlines()[4] == "genesis arquivo-5fn cronos 6 leviata 2 horizonte 3 apoteose 2 devorador 0 0"
    assert "City of Dreams restored" not in final and "Shepherd of Eternity" not in final, final[-5000:]

    defesa = executar(save, "continue\nhorizon\n2\napotheosis\n1\n2\n1\n3\napotheosis\nquit\n")
    for trecho in ("Two writers, two versions", "[2,1] · 50", "Horizon simulation complete", "Defend the recovery",
                   "try a different justification", "City of Dreams restored", "Shepherd of Eternity", "has been restored"):
        assert trecho in defesa, (trecho, defesa[-5000:])
    assert "Objective 1/2" not in defesa and "Objective 2/2" not in defesa, defesa[-5000:]
    assert save.read_text().splitlines()[4] == "genesis arquivo-5fn cronos 6 leviata 2 horizonte 4 apoteose 3 devorador 0 0"

    sistemas = executar(save, (
        "continue\nleviata\n"
        "SELECT n, current_setting('block_size')::int, pg_relation_size(n::regclass) "
        "/ current_setting('block_size')::int FROM (VALUES ('signals'),('spare_signals')) v(n) ORDER BY n;\n"
        "WITH log AS (SELECT p.page_id,p.charge,c.lsn FROM checkpoint_pages p CROSS JOIN checkpoint_meta c "
        "UNION ALL SELECT w.page_id,w.charge,w.lsn FROM journal w CROSS JOIN checkpoint_meta c "
        "WHERE w.kind='page' AND w.lsn>c.lsn), ranked AS (SELECT *,row_number() OVER "
        "(PARTITION BY page_id ORDER BY lsn DESC) AS pos FROM log) "
        "SELECT page_id,charge FROM ranked WHERE pos=1 ORDER BY page_id;\n"
        "WITH committed AS (SELECT w.page_id,w.charge,w.lsn FROM journal w "
        "JOIN journal c ON c.tx=w.tx AND c.kind='commit' AND c.lsn>w.lsn "
        "WHERE w.kind='page' AND w.lsn>(SELECT lsn FROM checkpoint_meta)), ranked AS ("
        "SELECT *, row_number() OVER (PARTITION BY page_id ORDER BY lsn DESC) AS pos FROM ("
        "SELECT page_id,charge,lsn FROM committed UNION ALL SELECT page_id,charge,lsn "
        "FROM checkpoint_pages CROSS JOIN checkpoint_meta) log) "
        "SELECT page_id,charge FROM ranked WHERE pos=1 ORDER BY page_id;\n"
        "horizon\n"
        "SELECT station, doc #>> '{location,district}' FROM station_docs "
        "WHERE doc #>> '{recovery,enabled}' = 'true' ORDER BY station;\n"
        "SELECT station, doc #>> '{location,district}' FROM station_docs "
        "WHERE doc #> '{recovery,enabled}' = 'true'::jsonb ORDER BY station;\n"
        "SELECT key,value FROM station_values WHERE key IN (SELECT key FROM district_keys "
        "WHERE district = (SELECT district FROM dispatch_request)) ORDER BY key;\nquit\n"
    ))
    for trecho in ("How many pages does the archive use?", "Archive recovered from the log",
                   "A station record in one document", "A second way to find a station", "Horizon data models complete"):
        assert trecho in sistemas, (trecho, sistemas[-7000:])
    assert sistemas.count("Objective cleared") == 4, sistemas[-7000:]
    assert "failed on a second dataset" in sistemas, sistemas[-7000:]
    assert save.read_text().splitlines()[4] == "genesis arquivo-5fn cronos 6 leviata 4 horizonte 6 apoteose 3 devorador 0 0"

    oficina_modelos = executar(save, (
        "continue\ngenesis\n"
        "SELECT s.station FROM (SELECT DISTINCT station FROM station_protocols) AS s "
        "WHERE NOT EXISTS (SELECT 1 FROM required_protocols r WHERE NOT EXISTS ("
        "SELECT 1 FROM station_protocols sp WHERE sp.station=s.station AND sp.protocol=r.protocol)) ORDER BY s.station;\n"
        "CREATE TABLE orbit_channels(orbit text PRIMARY KEY, channel text NOT NULL, UNIQUE (orbit, channel));\n"
        "CREATE TABLE probe_assignments(probe text NOT NULL, channel text NOT NULL, orbit text NOT NULL, "
        "PRIMARY KEY (probe, channel), FOREIGN KEY (orbit, channel) REFERENCES orbit_channels(orbit, channel));\n"
        "INSERT INTO orbit_channels SELECT DISTINCT orbit, channel FROM raw_assignments;\n"
        "INSERT INTO probe_assignments SELECT probe, channel, orbit FROM raw_assignments;\n/check\n"
        "CREATE TABLE sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL);\n"
        "INSERT INTO sector_totals SELECT sector, SUM(charge)::integer FROM ledger_entries GROUP BY sector;\n"
        "CREATE FUNCTION sync_sector_totals() RETURNS trigger LANGUAGE plpgsql AS $$ BEGIN "
        "DELETE FROM sector_totals; INSERT INTO sector_totals SELECT sector, SUM(charge)::integer "
        "FROM ledger_entries GROUP BY sector; RETURN NULL; END; $$;\n"
        "CREATE TRIGGER trg_sync AFTER INSERT OR UPDATE OR DELETE ON ledger_entries "
        "FOR EACH STATEMENT EXECUTE FUNCTION sync_sector_totals();\n/check\nquit\n"
    ))
    for trecho in ("Genesis · Model Workshop", "Division in relational algebra",
                   "Choosing a decomposition: 3NF vs BCNF", "Controlled denormalization",
                   "Model Workshop complete"):
        assert trecho in oficina_modelos, (trecho, oficina_modelos[-6000:])
    assert oficina_modelos.count("Objective cleared") == 3, oficina_modelos[-6000:]
    assert save.read_text().splitlines()[4] == "genesis arquivo-desnormalizacao cronos 6 leviata 4 horizonte 6 apoteose 3 devorador 0 0"

    cronos_recuperacao = executar(save, "continue\ncronos\n1\n2\n1\nquit\n")
    for trecho in ("Partial recovery inside a transaction", "23505", "25P02",
                   "Crash before and after COMMIT", "terminate_backend(A)", "Cronos complete"):
        assert trecho in cronos_recuperacao, (trecho, cronos_recuperacao[-6000:])
    assert save.read_text().splitlines()[4] == "genesis arquivo-desnormalizacao cronos 8 leviata 4 horizonte 6 apoteose 3 devorador 0 0"


def testar_pos_jogo_e_versao(pasta):
    versao = subprocess.run([sys.argv[1], "--version"], text=True, capture_output=True, timeout=5, check=True)
    assert versao.stdout.startswith("ovelhas ") and not versao.stderr, versao

    # Depois da Vigília, o mapa cita os modos numa linha e o hub detalha cada um.
    save = Path(pasta) / "pos-jogo"
    save.write_text("ovelhas-1\n18\nescutar\n")
    saida = executar(save, "continue\nhub\ngenesis\n/sair\nsair\n", idioma="pt")
    assert "hub lista o pós-jogo: queries · ctf · coliseu · genesis" in saida, saida[-4000:]
    for trecho in ("Pós-jogo", "queries abre o Arquivo de Ecos (", "genesis abre a campanha de modelagem (0/"):
        assert trecho in saida, (trecho, saida[-4000:])
    # Gênesis em português: tabelas e colunas do Jardim seguem o idioma da jornada.
    assert "entrada(setor_codigo, setor_nome, baia_num, capacidade, ovelha_id, ovelha_nome)" in saida, saida[-4000:]
    assert "intake" not in saida.split("Pós-jogo", 1)[1], saida[-4000:]


if __name__ == "__main__":
    if not os.environ.get("OVE_TEST_DB"):
        print("OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.")
        sys.exit(77)
    with tempfile.TemporaryDirectory(prefix="ovelhas-dificil-") as temporario:
        testar_checagem(temporario)
        testar_queries(temporario)
        testar_investigacao(temporario)
        testar_pesadelo_e_revisao(temporario)
        testar_console_expandido_e_paginacao(temporario)
        testar_hidra(temporario)
        testar_memorias_e_atalhos(temporario)
        testar_jardim(temporario)
        testar_pos_jogo_e_versao(temporario)
