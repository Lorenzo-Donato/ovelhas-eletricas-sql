import fcntl
import os
from pathlib import Path
import pty
import select
import signal
import struct
import subprocess
import sys
import tempfile
import termios
import time


class Console:
    def __init__(self, programa, ambiente):
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            os.execve(programa, [programa], ambiente)
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", 30, 90, 0, 0))
        self.pendente = bytearray()
        self.saida = bytearray()

    def enviar(self, linha):
        if "\x1b" in linha or "\t" in linha:
            self.esperar_edicao()
        os.write(self.fd, linha.encode() + b"\r")

    def esperar(self, texto):
        alvo = texto.encode()
        prazo = time.monotonic() + 10
        while alvo not in self.pendente:
            espera = prazo - time.monotonic()
            if espera <= 0 or not select.select([self.fd], [], [], espera)[0]:
                raise RuntimeError(f"Não apareceu {texto!r}. Saída: {self.saida[-1500:]!r}")
            dados = os.read(self.fd, 4096)
            self.pendente.extend(dados)
            self.saida.extend(dados)
        del self.pendente[: self.pendente.index(alvo) + len(alvo)]

    def esperar_edicao(self):
        # libedit imprime o prompt antes de entrar em tty_rawmode (-isig -icanon -echo) no el_wgetc.
        prazo = time.monotonic() + 10
        mascara = termios.ISIG | termios.ECHO | termios.ICANON
        while termios.tcgetattr(self.fd)[3] & mascara:
            if time.monotonic() >= prazo:
                raise RuntimeError("libedit não entrou em modo de edição (-isig -icanon -echo).")
            time.sleep(0.005)

    def fechar(self):
        os.close(self.fd)
        try:
            if os.waitpid(self.pid, os.WNOHANG)[0] == 0:
                os.kill(self.pid, signal.SIGTERM)
                os.waitpid(self.pid, 0)
        except ChildProcessError:
            pass


def jogar(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    ambiente = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), TERM="xterm",
                    OVE_ANIMACAO="0", NO_COLOR="1", OVE_MODO="emacs", OVE_LANG="pt")
    console = Console(programa, ambiente)
    try:
        for item in (
            "[1] Nunca usei um terminal.",
            "[2] Conheço terminal, mas nunca estudei SQL.",
            "[3] Já conheço SQL.",
        ):
            console.esperar(item)
        console.esperar("perfil> ")
        console.enviar("3")
        for item in (
            "[1] Novo jogo",
            "[2] Pasto Livre · Modo Criativo",
            "[3] Ovelhas Elétricas QUERIES [fechado: 18 salas da Vigília + chefe do Farol]",
            "[4] Ovelhas Elétricas Security / CTF [fechado: 18 salas da Vigília + chefe do Farol]",
            "[5] Prefácio", "[6] Antes do Primeiro Sonho · tutorial", "[7] Idioma / Language", "[8] Sair",
        ):
            console.esperar(item)
        console.esperar("estação> ")
        console.enviar("4")
        console.esperar("Ovelhas Elétricas CTF abre ao concluir a Vigília. Salas restantes: 18.")
        console.esperar("estação> ")
        console.enviar("3")
        console.esperar("Ovelhas Elétricas QUERIES abre ao concluir a Vigília. Salas restantes: 18.")
        console.esperar("estação> ")
        assert not save.exists(), "Consultar QUERIES/CTF bloqueados não deve criar uma jornada"
        console.enviar("7")
        console.esperar("[2] English")
        console.esperar("  > ")
        console.enviar("2")
        console.esperar("[1] New game")
        console.esperar("[2] Free Pasture · Creative Mode")
        console.esperar("[3] Electric Sheep QUERIES [locked: 18 Vigil rooms + Lighthouse boss]")
        console.esperar("[4] Electric Sheep Security / CTF [locked: 18 Vigil rooms + Lighthouse boss]")
        console.esperar("station> ")
        console.enviar("guide")
        console.esperar("SQL Pocket Notebook")
        console.esperar("guide> ")
        console.enviar("back")
        console.esperar("station> ")
        console.enviar("7")
        console.esperar("[1] Português")
        console.esperar("  > ")
        console.enviar("1")
        console.esperar("[1] Novo jogo")
        console.esperar("estação> ")
        console.enviar("guia")
        console.esperar("Caderno SQL de Bolso")
        console.esperar("guia> ")
        console.enviar("1")
        console.esperar("r roda o exemplo")
        console.esperar("guia> ")
        console.enviar("r")
        console.esperar("awake_count")
        console.esperar("guia> ")
        console.enviar("10")
        console.esperar("UNION · um catálogo sem duplicatas")
        console.esperar("p abre o exercício")
        console.esperar("guia> ")
        console.enviar("p")
        console.esperar("Liste em uma coluna")
        console.esperar("sql> ")
        console.enviar("/dados")
        console.esperar("radio_a")
        console.esperar("A-12")
        console.esperar("sql> ")
        console.enviar("SELECT code FROM radio_a")
        console.esperar("...> ")
        console.enviar("UNION")
        console.esperar("...> ")
        console.enviar("SELECT code FROM radio_b ORDER BY code;")
        console.esperar("Exercício concluído")
        console.esperar("guia> ")
        console.enviar("20")
        console.esperar("CTE com WITH")
        console.esperar("Common Table Expression")
        console.esperar("guia> ")
        console.enviar("p")
        console.esperar("Mostre name e o número de leituras")
        console.esperar("sql> ")
        console.enviar("WITH totals AS (SELECT station_id, COUNT(charge) AS n FROM signals GROUP BY station_id)")
        console.esperar("...> ")
        console.enviar("SELECT st.name, COALESCE(t.n, 0) FROM stations st LEFT JOIN totals t ON st.id=t.station_id ORDER BY st.name;")
        console.esperar("Exercício concluído")
        console.esperar("guia> ")
        console.enviar("voltar")
        console.esperar("estação> ")
        assert not save.exists(), "Consultar o caderno não deve criar uma jornada"
        console.enviar("1")
        console.esperar("Enter para Normal ou voltar > ")
        console.enviar("voltar")
        console.esperar("estação> ")
        assert not save.exists(), "Cancelar a dificuldade não deve criar uma jornada"
        console.enviar("1")
        console.esperar("Enter para Normal ou voltar > ")
        console.enviar("")
        console.esperar("pasto> ")
        for comando, sala in (("d", "B"), ("d", "C"), ("s", "F"), ("w", "C"), ("a", "B"), ("a", "A")):
            console.enviar(comando)
            console.esperar(f"{sala} / Vigília")
            console.esperar("pasto> ")
        console.enviar("ir A 4")
        console.esperar("Conclua o grau anterior")
        console.esperar("pasto> ")
        console.enviar("m")
        console.esperar("Mapa da vigília")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("/entrada psql")
        console.esperar("Entrada psql.")
        console.esperar("sql> ")
        console.enviar("SELECT nome FROM ovelhas")
        console.esperar("...> ")
        console.enviar("")
        console.esperar("...> ")
        console.enviar("/rodar")
        console.esperar("Termine com ;")
        console.esperar("...> ")
        console.enviar("WHERE nome <> $tag$texto;interno$tag$ AND carga < 0 /* /* ; */ ; */")
        console.esperar("...> ")
        console.enviar("; -- fim")
        console.esperar("0 linhas")
        console.esperar("sql> ")
        console.enviar("/entrada auto")
        console.esperar("Entrada automática.")
        console.esperar("sql> ")
        console.enviar("ajuda")
        console.esperar("Na sala, os comandos começam com /")
        console.esperar("sql> ")
        console.enviar("SELECT nome carga FROM ovelhas;")
        console.esperar("Faltou uma vírgula?")
        console.esperar("sql> ")
        # Uma colagem de várias linhas, como a do /modelo, vai como uma instrução só.
        os.write(console.fd, b"SELECT nome\rFROM ovelhas\rWHERE carga < 0;\r")
        console.esperar("...> ")
        console.esperar("0 linhas")
        console.esperar("sql> ")
        assert b"Comece por SELECT" not in console.saida, console.saida[-800:]
        console.enviar("/guia")
        console.esperar("Caderno SQL de Bolso")
        console.esperar("guia> ")
        console.enviar("")
        console.esperar("sql> ")
        console.esperar_edicao()
        os.write(console.fd, b"SELECT lixo\x03")
        console.esperar("^C")
        console.esperar("sql> ")
        console.esperar_edicao()
        os.write(console.fd, b"\x03")
        console.esperar("Para encerrar o jogo, use sair ou /sair")
        console.esperar("sql> ")
        console.enviar("SEL\tnome FROM ovelhas;")
        console.esperar("Mostre 2 colunas")
        console.esperar("sql> ")
        console.enviar("\x1b[A")
        console.esperar("Mostre 2 colunas")
        console.esperar("sql> ")
        console.enviar("SELECT nome FROM ovelha;")
        console.esperar("Você quis dizer ovelhas?")
        console.esperar("sql> ")
        console.enviar("SELECT name FROM sheep;")
        console.esperar("No modo português, sheep se chama ovelhas.")
        console.esperar("sql> ")
        console.enviar("SELECT nome, carga FROM ovelhas LIMIT 1;")
        console.esperar("Faltam linhas como:")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("/dica de novo mostra uma estratégia")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("Ponha uma vírgula")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("/dica de novo mostra o formato")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("SELECT ___, ___ FROM ___;")
        console.esperar("sql> ")
        console.enviar("SELECT nome,")
        console.esperar("...> ")
        console.enviar("carga FROM ovelhas;")
        console.esperar("Sinal restaurado")
        console.esperar("Eco liberado nesta sala · ir A 4")
        console.esperar("B / Vigília")
        console.esperar("pasto> ")
        # Reabre A Vigília, envia consulta incorreta e confirma que /explicacao exibe a solução aprovada.
        console.enviar("ir A 3")
        console.esperar("A / Vigília")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("SELECT nome FROM ovelhas;")
        console.esperar("Mostre 2 colunas")
        console.esperar("sql> ")
        console.enviar("/explicacao")
        console.esperar("Como sua solução funcionou")
        console.esperar("SELECT nome,")
        console.esperar("carga FROM ovelhas;")
        console.esperar("sql> ")
        console.enviar("/voltar")
        console.esperar("pasto> ")
        console.enviar("menu")
        console.esperar("[2] Novo jogo")
        console.esperar("estação> ")
        console.enviar("novo jogo")
        console.esperar("[2] Difícil")
        console.esperar("Enter para Normal ou voltar > ")
        console.enviar("2")
        console.esperar("Jornada 2 iniciada")
        console.esperar("Prefácio")
        console.esperar("0/18 história · 0/90 desafios")
        console.esperar("pasto> ")
        console.enviar("guia")
        console.esperar("Caderno SQL de Bolso")
        console.esperar("guia> ")
        console.enviar("voltar")
        console.esperar("pasto> ")
        console.enviar("3")
        console.esperar("pasto> ")
        console.enviar("conversar")
        console.esperar("Todo mundo dormiu na mesma hora")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("Todo mundo dormiu na mesma hora")
        console.esperar("Seu objetivo")
        console.esperar("sql> ")
        console.enviar("/conversar")
        console.esperar("Todo mundo dormiu na mesma hora")
        console.esperar("sql> ")
        console.enviar("/hint")
        console.esperar("sql> ")
        console.enviar("/hint")
        console.esperar("No modo Difícil há apenas 1 dica conceitual por exercício")
        console.esperar("sql> ")
        for comando in ("/modelo", "/fill", "/etapas",
                        "/plan", "/edit", "/editor", "/draft", "/run"):
            console.enviar(comando)
            console.esperar("Indisponível no modo difícil")
            console.esperar("sql> ")
        console.enviar("/dados ovelhas")
        console.esperar("[TABELA] ovelhas")
        console.esperar("ovelhas · 6 registros")
        console.esperar("sql> ")
        console.enviar("SEL\t nome FROM ovelhas;")
        console.esperar("Nenhuma instrução executada")
        console.esperar("sql> ")
        console.enviar("SELECT nome FROM ovelha;")
        console.esperar("O PostgreSQL respondeu")
        console.esperar("sql> ")
        console.enviar("SELECT nome, carga FROM ovelhas LIMIT 1;")
        console.esperar("[ok] Colunas e tipos")
        console.esperar("Objetivo ainda não validado")
        console.esperar("sql> ")
        console.enviar("/menu")
        console.esperar("estação> ")
        console.enviar("guide")
        console.esperar("Caderno SQL de Bolso")
        console.esperar("guia> ")
        console.enviar("voltar")
        console.esperar("estação> ")
        console.enviar("carregar")
        console.esperar("[1] Jornada 1")
        console.esperar("[2] Jornada 2 (ativa)")
        console.esperar("Enter para voltar > ")
        console.enviar("1")
        console.esperar("Jornada 1 carregada")
        console.esperar("1/18 história · 1/90 desafios")
        console.esperar("pasto> ")
        console.enviar("sair")
        console.esperar("próxima vigília")
        _, status = os.waitpid(console.pid, 0)
        assert status == 0
        assert b"^[[A" not in console.saida
        crua = console.saida.split("Jornada 2 iniciada".encode(), 1)[1]
        for ajuda in ("Você quis dizer", "Tab completa",
                      "Dá para usar /dados",
                      "Faltam linhas como", "Confira vírgulas", "HINT:", "100%"):
            assert ajuda.encode() not in crua, crua
    finally:
        console.fechar()

    reaberto = subprocess.run(
        [programa],
        input=("carregar\n2\n/modelo\n/hint\nSELECT nome, carga FROM ovelhas ORDER BY id DESC;\n"
               "menu\napagar\nAPAGAR\ncarregar\n1\nsair\n"),
        env=ambiente, text=True, capture_output=True, timeout=10, check=True,
    )
    assert "Continuar · Jornada 1" in reaberto.stdout
    assert "Jornada 2 carregada" in reaberto.stdout
    assert "Indisponível no modo difícil" in reaberto.stdout
    assert "No modo Difícil há apenas 1 dica conceitual por exercício" in reaberto.stdout
    assert "Sinal restaurado" in reaberto.stdout
    assert "Outra forma de chegar lá" not in reaberto.stdout
    assert "100%" not in reaberto.stdout
    assert "Jornada apagada" in reaberto.stdout
    assert "Jornada 1 carregada" in reaberto.stdout
    assert "1/18 história · 1/90 desafios" in reaberto.stdout
    assert save.exists()
    assert not (Path(pasta) / "jornada.jornadas" / "2.save").exists()


def jogar_ecos_do_pasto(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    # OVE_QA libera o atalho do Pastor que pula direto para o Eco de C.
    ambiente = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), TERM="xterm",
                    OVE_ANIMACAO="0", NO_COLOR="1", OVE_MODO="emacs", OVE_LANG="pt", OVE_QA="1")
    console = Console(programa, ambiente)
    try:
        console.esperar("perfil> ")
        console.enviar("3")
        console.esperar("estação> ")
        console.enviar("novo jogo")
        console.esperar("Enter para Normal ou voltar > ")
        console.enviar("")
        console.esperar("pasto> ")
        console.enviar("3")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("SELECT nome, carga FROM ovelhas;")
        console.esperar("Eco liberado nesta sala")
        console.esperar("pasto> ")
        # Eco A: DISTINCT, ainda sem WHERE.
        console.enviar("ir A 4")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("DISTINCT logo depois de SELECT")
        console.esperar("sql> ")
        console.enviar("SELECT DISTINCT setor_id FROM ovelhas;")
        console.esperar("Sinal restaurado")
        console.esperar("pasto> ")
        # Eco C: a view agenda_revisoes, contas com DATE e IS NULL.
        console.enviar("pastor sala c 4")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("A revisão que não existe")
        console.esperar("sql> ")
        console.enviar("/dados")
        console.esperar("Relações disponíveis")
        console.esperar("[VIEW] agenda_revisoes")
        console.esperar("agenda_revisoes · 6 registros")
        console.esperar("sql> ")
        console.enviar("/dados ag\t")
        console.esperar("[VIEW] agenda_revisoes")
        console.esperar("Nulabilidade")
        console.esperar("dia_revisao")
        console.esperar("date")
        console.esperar("sql> ")
        console.enviar("SELECT nome, dia_revisao + 7, dia_revisao IS NULL FROM ovelhas;")
        console.esperar('column "dia_revisao" does not exist')
        console.esperar("tem a coluna dia_revisao")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("retorno = 2142-05-21")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("a data ausente continua ausente")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("dia_revisao IS NULL como segunda e terceira")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("Formato da solução")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("essas linhas com true")
        console.esperar("sql> ")
        console.enviar("SELECT DATE '2142-05-18' + 3 AS retorno, NULL::date + 3 AS sem_data;")
        console.esperar("2142-05-21")
        console.esperar("sql> ")
        console.enviar("SELECT ag.nome, ag.dia_revisao + 7, ag.dia_revisao IS NULL FROM agenda_revisoes ag ORDER BY ag.dia_r\t;")
        console.esperar("Sinal restaurado")
        console.esperar("pasto> ")
        console.enviar("sair")
        console.esperar("próxima vigília")
    finally:
        console.fechar()

    ingles = subprocess.run(
        [programa], input=("continue\ngo C 4\ne\n/relations\n/schema review_schedule\n"
                           "/data review_schedule\nSELECT review_date FROM sheep;\n/explanation\n/quit\n"),
        env=dict(ambiente, OVE_LANG="en"), text=True, capture_output=True, timeout=10, check=True,
    ).stdout
    for trecho in ("[VIEW] review_schedule", "Nullability", "review_date", "review_schedule · 6 rows",
                   "has the column review_date", "Objective review", "Reference model"):
        assert trecho in ingles, (trecho, ingles)


def jogar_transacao(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n11\n-\n")
    ambiente = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), TERM="xterm",
                    NO_COLOR="1", OVE_MODO="emacs", OVE_LANG="en")
    console = Console(programa, ambiente)
    roteiro = (
        "BEGIN;",
        "UPDATE panel SET charge = 99 WHERE circuit = 'bell';",
        "ROLLBACK;",
        "BEGIN;",
        "UPDATE panel SET charge = 35 WHERE circuit = 'bell';",
        "UPDATE panel SET charge = 45 WHERE circuit = 'bridge';",
        "COMMIT;",
    )
    try:
        console.esperar("station> ")
        console.enviar("continue")
        console.esperar("pasture> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar(roteiro[1])
        console.esperar("Next step in the script: BEGIN")
        console.esperar("sql> ")
        console.enviar("/reset")
        console.esperar("Initial data restored")
        console.esperar("sql> ")
        console.enviar("BEGIN;")
        console.esperar("[open transaction] sql> ")
        console.enviar("UPDATE panel SET")
        console.esperar("...> ")
        console.enviar("/check")
        console.esperar("SQL is still pending")
        console.esperar("...> ")
        console.enviar("charge = 99 WHERE circuit = 'bell'")
        console.esperar("...> ")
        console.enviar("/run")
        console.esperar("Next step in the script: ROLLBACK")
        console.esperar("Pending changes")
        console.esperar("| bell")
        console.esperar("| 99")
        console.esperar("[open transaction] sql> ")
        console.enviar("ROLLBACK;")
        console.esperar("Committed state")
        console.esperar("| bell")
        console.esperar("| 10")
        console.esperar("sql> ")
        console.enviar("BEGIN;")
        console.esperar("[open transaction] sql> ")
        console.enviar("UPDATE panel SET")
        console.esperar("...> ")
        console.enviar("/reset")
        console.esperar("Statement discarded")
        console.esperar("Initial data restored")
        console.esperar("sql> ")
        console.enviar("SELECT CASE WHEN $$primeira")
        console.esperar("...> ")
        console.enviar("/run")
        console.esperar("...> ")
        console.enviar("")
        console.esperar("...> ")
        console.enviar("/check")
        console.esperar("...> ")
        console.enviar("ultima$$ = E'primeira\\n/run\\n\\n/check\\nultima' "
                       "THEN 42 ELSE 0 END AS literal;")
        console.esperar("| literal")
        console.esperar("| 42")
        console.esperar("sql> ")
        console.enviar("\x1b[A")
        console.esperar("| literal")
        console.esperar("| 42")
        console.esperar("sql> ")
        console.enviar("/editor")
        console.esperar("Built-in SQL Editor")
        console.esperar("draft> ")
        console.enviar("/check")
        console.esperar("Use /keep or /cancel")
        console.esperar("draft> ")
        console.enviar("\r".join(roteiro + ("/keep",)))
        console.esperar("Draft saved.")
        console.esperar("sql> ")
        console.enviar("/run")
        console.esperar("Steps run so far")
        console.esperar("sql> ")
        console.enviar("/run")
        console.esperar("already submitted")
        console.esperar("sql> ")
        console.enviar("/editor")
        console.esperar("Existing draft")
        console.esperar("draft> ")
        console.enviar("/clear")
        console.esperar("draft> ")
        console.esperar_edicao()
        os.write(console.fd, b"\x03")
        console.esperar("sql> ")
        console.enviar("/draft")
        console.esperar(roteiro[1])
        console.esperar("sql> ")
        console.enviar("/check")
        console.esperar("Signal restored")
        assert b"syntax error" not in console.saida
    finally:
        console.fechar()


def jogar_tesoura(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n8\n-\n")
    env = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), NO_COLOR="1", OVE_LANG="en")
    saida = subprocess.run(
        [programa], text=True, capture_output=True, check=True, timeout=10, env=env,
        input=("continue\ne\nINSERT INTO repairs(item,status) VALUES ('spare','queued');\n"
               "UPDATE repairs SET status='ready' WHERE item='bell';\n"
               "DELETE FROM repairs WHERE item='simulation';\n/check\n"
               "CREATE TABLE pens(code text PRIMARY KEY, slots integer NOT NULL CHECK (slots>0));\n"
               "INSERT INTO pens SELECT code, slots FROM pen_plans WHERE approved;\n/check\n"
               "ALTER TABLE flock ADD FOREIGN KEY (pen_code) REFERENCES pens(code);\n"
               "UPDATE flock AS fl SET pen_code=mv.code FROM moves AS mv WHERE mv.tag=fl.tag;\n/check\n/quit\n"),
    ).stdout
    for esperado in ("Flock monitor", "Gate [4]", "north [0/2]", "south [2/4]", "Gate [1]", "| * spark",
                     "Objective 3/3"):
        assert esperado in saida, saida


def jogar_isolamento_com_painel(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n18\n-\n")
    env = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), NO_COLOR="1", OVE_LANG="en")
    saida = subprocess.run(
        [programa], text=True, capture_output=True, check=True, timeout=10, env=env,
        input=("continue\ngo L 4\ne\n"
               "BEGIN; UPDATE panel SET charge=99 WHERE circuit='bell'; "
               "UPDATE panel SET charge=99 WHERE circuit='bridge'; ROLLBACK; "
               "BEGIN; UPDATE panel SET charge=55 WHERE circuit='bridge'; COMMIT;\n/check\ne\n"
               "BEGIN;\nUPDATE panel SET charge=99 WHERE circuit='bell';\nROLLBACK;\nBEGIN;\n"
               "/board\nSET TRANSACTION ISOLATION LEVEL SERIALIZABLE;\n"
               "UPDATE panel SET charge=37 WHERE circuit='bell';\nUPDATE panel SET charge=42 WHERE circuit='bridge';\n"
               "COMMIT;\n/check\nquit\n"),
    ).stdout
    assert "L / Dawn" in saida and "The board refreshes after a change" in saida, saida
    assert saida.count("Signal restored") == 2, saida


def conferir_saida_segura(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n11\n-\n")
    env = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), NO_COLOR="1", OVE_LANG="en")

    def jogar(comandos):
        return subprocess.run([programa], input=comandos, capture_output=True, check=True, timeout=10, env=env).stdout

    rascunho = b"SELECT 'x\x1b\xc2\x85\xe2\x80\xaey\xff';"
    jogar(b"continue\ne\n/editor\n" + rascunho + b"\n/keep\n/quit\n")
    saida = jogar(b"continue\n/draft\n/editor\n/cancel\n"
                  b"SELECT 'a' || chr(27) || chr(133) || chr(8238) || 'b' AS label;\n/quit\n")
    assert saida.count("SELECT 'x???y�';".encode()) == 2, saida
    assert b"a???b" in saida and b"\x1b" not in saida, saida
    assert b"\xc2\x85" not in saida and b"\xe2\x80\xae" not in saida and b"\xff" not in saida, saida


def conferir_cancelamento_sql(programa, pasta, conexao):
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n11\n-\n")
    env = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), TERM="xterm", NO_COLOR="1", OVE_LANG="en")
    console = Console(programa, env)
    try:
        console.esperar("station> ")
        console.enviar("continue")
        console.esperar("pasture> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("UPDATE panel SET charge=12 WHERE circuit='bell';")
        console.esperar("sql> ")
        console.enviar("BEGIN; UPDATE panel SET charge=66 WHERE circuit='bell'; COMMIT; SELECT pg_sleep(3);")
        console.esperar("pg_sleep(3);")
        time.sleep(0.25)
        os.write(console.fd, b"\x03")
        console.esperar("Submission interrupted.")
        console.esperar("pasture> ")
        console.enviar("e")
        console.esperar("Committed state")
        console.esperar("| bell")
        console.esperar("| 12")
        console.esperar("sql> ")
        console.enviar("/quit")
        console.esperar("Oito leaves a light on")
    finally:
        console.fechar()


def conferir_eventos_do_app(programa, pasta, conexao):
    """Os eventos OSC 7770 do app Android só saem com OVE_EVENTOS=1; no desktop, nunca."""
    save = Path(pasta) / "jornada"
    save.write_text("ovelhas-1\n11\n-\n")
    base = dict(os.environ, OVE_DB=conexao, OVE_SAVE=str(save), TERM="xterm", NO_COLOR="1", OVE_LANG="en")
    base.pop("OVE_EVENTOS", None)
    for ligado in (False, True):
        console = Console(programa, dict(base, OVE_EVENTOS="1") if ligado else base)
        try:
            console.esperar("station> ")
            console.enviar("continue")
            console.esperar("pasture> ")
            console.enviar("/quit" if not ligado else "menu")
            if ligado:
                console.esperar("station> ")
        finally:
            console.fechar()
        saida = bytes(console.saida)
        if ligado:
            assert b"\x1b]7770;cena=mapa\x07" in saida, saida[-800:]
            assert b"\x1b]7770;retrato=\x07" in saida, saida[-800:]
        else:
            assert b"\x1b]7770" not in saida, "evento do app vazou no terminal do desktop"


if __name__ == "__main__":
    banco = os.environ.get("OVE_TEST_DB")
    if not banco:
        print("OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.")
        sys.exit(77)
    with tempfile.TemporaryDirectory(prefix="ovelhas-pty-") as temporario:
        jogar(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-transacao-") as temporario:
        jogar_transacao(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-eventos-") as temporario:
        conferir_eventos_do_app(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-eco-a-") as temporario:
        jogar_ecos_do_pasto(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-isolamento-") as temporario:
        jogar_isolamento_com_painel(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-saida-") as temporario:
        conferir_saida_segura(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-cancelamento-") as temporario:
        conferir_cancelamento_sql(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-tesoura-") as temporario:
        jogar_tesoura(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-chefe-") as temporario:
        save = Path(temporario) / "jornada"
        save.write_text("ovelhas-1\n2\n-\n")
        env = dict(os.environ, OVE_DB=banco, OVE_SAVE=str(save), OVE_MODO="emacs", NO_COLOR="1", OVE_LANG="pt")
        antes = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=env,
            input=(
                "continuar\ne\nSELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho IS NULL;\n"
                "/voltar\nir D\nproxima\n/dados\n/modelo\nSELECT id FROM crachas;\n"
                "SELECT id FROM crachas WHERE etiqueta IS NULL;\n/menu\nsair\n"
            ),
        )
        for linha in ("A Ovelha Anômala", "Vença o chefe do distrito anterior", "Objetivo 2/2", "Objetivo validado", "Nuvem pergunta:",
                      "crachas(id, etiqueta, carga)", "SELECT id FROM crachas WHERE etiqueta IS NULL;", "faísca"):
            assert linha in antes.stdout, antes.stdout
        assert antes.stdout.count("Objetivo validado") == 1, antes.stdout
        retomada = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=env,
            input="continuar\n/reiniciar\nSELECT id FROM crachas ORDER BY carga DESC, id LIMIT 1;\ne\n/sair\n",
        )
        for linha in ("Objetivo 2/2", "Chefe vencido", "D / Vigília"):
            assert linha in retomada.stdout, retomada.stdout
        assert "Objetivo 1/2" not in retomada.stdout, retomada.stdout

    with tempfile.TemporaryDirectory(prefix="ovelhas-queries-") as temporario:
        save = Path(temporario) / "jornada"
        save.write_text("ovelhas-1\n17\n-\n")
        env = dict(os.environ, OVE_DB=banco, OVE_SAVE=str(save), OVE_MODO="emacs", NO_COLOR="1")
        env.pop("OVE_LANG", None)

        farol = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=env,
            input=(
                "11\n2\nqueries\ncontinue\ne\n"
                "WITH RECURSIVE pontos(p) AS (VALUES ('lighthouse'::text) UNION "
                "SELECT e.destination FROM links e JOIN pontos p ON e.origin=p.p) SELECT p FROM pontos;\n"
                "boss\ne\nwolf\n"
                "SELECT sheep_id FROM (SELECT sheep_id, old_value, ROW_NUMBER() OVER (PARTITION BY sheep_id "
                "ORDER BY changed_at) AS n FROM audit_log WHERE field = 'species') a WHERE n = 1 AND old_value = 'wolf';\n"
                "UPDATE genetics g SET species = 'wolf' FROM suspect s WHERE g.sheep_id = s.sheep_id;\n/check\n"
                "boss\nUPDATE shelter_control SET plan='yard' WHERE id=1;\n/check\n"
                "UPDATE shelter_control SET plan='tunnel' WHERE id=1;\n"
                "CREATE INDEX ON tendons (part) WHERE controllable;\n/check\n/quit\n"
            ),
        )
        for linha in ("QUERIES opens after the Vigil. Rooms remaining: 1.",
                      "What the Lighthouse dreams", "The Forger Wolf", "Wolf unmasked", "The Astronaut God", "Objective 2/5",
                      "That's the one he thought nobody would read.", "Oito lifts the latch.", "I counted five."):
            assert linha in farol.stdout, farol.stdout
        assert farol.stdout.count("Oito closes the gate.") == 2, farol.stdout
        assert "Infiltration detected" in farol.stdout, farol.stdout
        assert farol.stdout.index("Wolf unmasked") < farol.stdout.index("Objective 1/5"), farol.stdout
        assert farol.stdout.count("Objective cleared") == 3, farol.stdout
        assert "Electric Sheep QUERIES unlocked" not in farol.stdout, farol.stdout

        # Recria um checkpoint antigo que já havia aberto o chefe com o último lobo solto.
        checkpoint = save.read_text().splitlines()
        lobos = checkpoint[2].split()
        lobos[-1] = "0"
        checkpoint[2] = " ".join(lobos)
        retomada_bloqueada = save.with_name("chefe-com-lobo")
        retomada_bloqueada.write_text("\n".join(checkpoint) + "\n")
        bloqueada = subprocess.run(
            [sys.argv[1]], input="continue\nquit\n", text=True, capture_output=True, check=True, timeout=10,
            env=dict(env, OVE_SAVE=str(retomada_bloqueada), OVE_LANG="en"),
        )
        assert "Oito closes the gate." in bloqueada.stdout and "Objective 2/5" not in bloqueada.stdout, bloqueada.stdout
        estado = retomada_bloqueada.read_text().splitlines()[1].split()
        assert estado[8] == "-1" and estado[-1] == checkpoint[1].split()[-1] == "1", estado

        farol_pt = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=dict(env, OVE_LANG="pt"),
            input=(
                "continuar\n/limpar\n/cena\n/dados\n"
                "SELECT ar.peca FROM armadura ar JOIN controle_abrigo sc ON sc.rota=ar.lado "
                "LEFT JOIN escudos sh ON sh.peca=ar.peca WHERE sh.peca IS NULL;\n/sair\n"
            ),
        )
        for linha in (
            "[6] Ovelhas Elétricas QUERIES [fechado: 18 salas da Vigília + chefe do Farol]",
            "[7] Ovelhas Elétricas Security / CTF [fechado: 18 salas da Vigília + chefe do Farol]",
            "Objetivo 2/5", "Objetivo 3/5", "controle_abrigo(id, rota)", "dobradica",
        ):
            assert linha in farol_pt.stdout, farol_pt.stdout
        jornada = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=env,
            input=(
                "continue\n"
                "SELECT tn.circuit FROM tendons tn LEFT JOIN weak_points wp USING (part) GROUP BY tn.circuit "
                "HAVING COUNT(wp.part)>0 AND SUM(CASE WHEN NOT tn.controllable THEN 1 ELSE 0 END)=0;\n"
                "SELECT ac.circuit || '-' || sc.plan FROM active_circuits ac CROSS JOIN shelter_control sc;\n"
                "WITH RECURSIVE signal(point) AS (SELECT port FROM signal_ports UNION SELECT lk.destination "
                "FROM links lk JOIN signal sg ON sg.point=lk.origin) SELECT point FROM signal;\n"
                "listen\nqueries\nq\ne\n/hint\n/hint\n"
                "SELECT r.id, r.title, a.name, v.name FROM posts r JOIN sheep a ON a.id=r.author_id "
                "LEFT JOIN sheep v ON v.id=r.verifier_id CROSS JOIN shift p "
                "WHERE r.is_public OR r.author_id=p.reader_id ORDER BY r.issued_at DESC, r.id DESC;\n"
                "next\ne\n/quit\n"
            ),
        )
        for linha in (
            "The Vigil Station", "Objective 3/5", "beam-1-tunnel", "Electric Sheep QUERIES unlocked",
            "Type Q1–Q15 to pick a query. To exit the game, use quit.",
            "Who can read what?", "Join sheep twice with different aliases.",
            "Result confirmed against both datasets", "Q2 / QUERIES · The page after the signal",
        ):
            assert linha in jornada.stdout, jornada.stdout
        reaberta = subprocess.run(
            [sys.argv[1]], input="continue\n/quit\n", text=True, capture_output=True,
            check=True, timeout=10, env=env,
        )
        assert "The Vigil Station" in reaberta.stdout, reaberta.stdout
        assert "[6] Electric Sheep QUERIES\n" in reaberta.stdout, reaberta.stdout
        assert "[7] Electric Sheep Security / CTF\n" in reaberta.stdout, reaberta.stdout
        assert "Q2 / QUERIES · The page after the signal" in reaberta.stdout, reaberta.stdout

        # Valida melhorias pedagógicas 4.0: prólogo Antes do Primeiro Sonho, resumo de saves,
        # esquema com PK/FK, decomposição de critérios, contraexemplo de Conrad e granularidade GROUP BY.
        save_v4 = Path(temporario) / "v4_pedagogia"
        env_v4 = dict(os.environ, OVE_DB=banco, OVE_SAVE=str(save_v4), NO_COLOR="1", OVE_LANG="pt", OVE_QA="1")
        prologo = subprocess.run(
            [sys.argv[1], "--sem-animacao"], text=True, capture_output=True, check=True, timeout=15, env=env_v4,
            input=(
                "passos\n1\n\noi\n\n/dados\nSELECT * FROM ovelhas;\nSELECT nome FROM ovelhas;\n"
                "\nSELECT nome FROM ovelhas;\n\nSELECT nome, carga FROM ovelhas;\n"
                "passos\n2\npular\nsair\n"
            ),
        )
        for trecho in (
            "[1] Nunca usei um terminal.",
            "[2] Conheço terminal, mas nunca estudei SQL.",
            "[3] Já conheço SQL.",
            "Antes do Primeiro Sonho · Primeiros Passos",
            "1/10 · O que é um terminal",
            "4/10 · Comandos do jogo (/dados) vs instruções SQL",
            "8/10 · Como corrigir um erro de SQL",
            "9/10 · Voltar ao mapa, salvar e continuar depois",
            "Antes do Primeiro Sonho concluído!",
            "Trilha direta ao SQL (7 passos)",
        ):
            assert trecho in prologo.stdout, prologo.stdout

        v4 = subprocess.run(
            [sys.argv[1], "--sem-animacao"], text=True, capture_output=True, check=True, timeout=15, env=env_v4,
            input=(
                "novo jogo\n1\npastor sala b 3\ne\n"
                "SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome ASC LIMIT 2;\n"
                "SELECT nome, carga FROM ovelhas WHERE carga >= 80 ORDER BY carga DESC, nome ASC LIMIT 2;\n"
                "ir B 3\ne\n/explicacao\n/voltar\n"
                "pastor sala f 1\ne\n"
                "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id, id;\n"
                "/etapas\n"
                "/etapas SELECT nome, sonho IS DISTINCT FROM 'chuva' FROM ovelhas WHERE carga > 40;\n"
                "/etapas SELECT nome FROM ovelhas UNION SELECT nome FROM setores;\n"
                "/voltar\nexplorar\n1\n"
                "SELECT nome FROM ovelhas WHERE acordada AND carga > 70 AND sonho IS NOT NULL ORDER BY nome;\n"
                "1\n"
                "SELECT nome FROM ovelhas WHERE acordada AND carga > 70 AND sonho IS NOT NULL ORDER BY nome;\n"
                "diario\nvoltar\n"
                "ir A 3\nconversar\n"
                "menu\ncarregar\n\nsair\n"
            ),
        )
        for trecho in (
            "Banco desta sala",
            "ovelhas(id [PK], nome, setor_id [FK->setores]",
            "[ok] Colunas e tipos",
            "[ x] Generalização (outros conjuntos)",
            "devolveu 2 linhas quando o esperado era 1",
            "Exemplo concreto:",
            "Como sua solução funcionou",
            "Diagnóstico de granularidade: seu GROUP BY criou mais grupos",
            "Etapas lógicas da consulta",
            "Prévia intermediária (linhas após FROM/WHERE, antes de agrupar/projetar",
            "UNION (2 ramos combinados)",
            "Exploração do Pasto · Contratos e Segredos (0/6)",
            "Segredo do pasto descoberto! (1/6)",
            "Contrato revisitado · segredo já registrado no Diário.",
            "Diário de Segredos · 1/6",
            "Nuvem acena do galpão",
            "segredos 1/6",
            "Jornadas salvas · escolha qual retomar",
            "Jornada 1 (ativa) · Normal",
        ):
            assert trecho in v4.stdout, v4.stdout

        reaberta_v4 = subprocess.run(
            [sys.argv[1], "--sem-animacao"], text=True, capture_output=True, check=True, timeout=10, env=env_v4,
            input="continuar\ndiario\nsair\n",
        )
        assert "Diário de Segredos · 1/6" in reaberta_v4.stdout, reaberta_v4.stdout
        assert "A ovelha que conta estrelas" in reaberta_v4.stdout, reaberta_v4.stdout

        diag = subprocess.run(
            [sys.argv[1], "--diagnostico"], text=True, capture_output=True, check=True, timeout=10, env=env_v4,
        )
        assert "[ok] PostgreSQL conectado e validado" in diag.stdout, diag.stdout
