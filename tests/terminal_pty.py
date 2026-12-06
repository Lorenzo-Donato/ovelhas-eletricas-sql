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
        os.write(self.fd, linha.encode() + b"\r")

    def esperar(self, texto):
        alvo = texto.encode()
        prazo = time.monotonic() + 5
        while alvo not in self.pendente:
            espera = prazo - time.monotonic()
            if espera <= 0 or not select.select([self.fd], [], [], espera)[0]:
                raise RuntimeError(f"Não apareceu {texto!r}. Saída: {self.saida[-1500:]!r}")
            dados = os.read(self.fd, 4096)
            self.pendente.extend(dados)
            self.saida.extend(dados)
        del self.pendente[: self.pendente.index(alvo) + len(alvo)]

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
        for item in ("[1] Novo jogo", "[2] Prefácio", "[3] Idioma / Language", "[4] Sair"):
            console.esperar(item)
        console.esperar("estação> ")
        console.enviar("3")
        console.esperar("[2] English")
        console.esperar("  > ")
        console.enviar("2")
        console.esperar("[1] New game")
        console.esperar("station> ")
        console.enviar("guide")
        console.esperar("SQL Pocket Notebook")
        console.esperar("guide> ")
        console.enviar("back")
        console.esperar("station> ")
        console.enviar("3")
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
        console.enviar("ir A 2")
        console.esperar("Conclua o grau anterior")
        console.esperar("pasto> ")
        console.enviar("m")
        console.esperar("Mapa da vigília")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("/guia")
        console.esperar("Caderno SQL de Bolso")
        console.esperar("guia> ")
        console.enviar("")
        console.esperar("sql> ")
        os.write(console.fd, b"SELECT lixo\x03")
        console.esperar("^C")
        console.esperar("sql> ")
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
        console.esperar("/dica de novo mostra o formato")
        console.esperar("sql> ")
        console.enviar("/dica")
        console.esperar("SELECT ___, ___ FROM ___;")
        console.esperar("sql> ")
        console.enviar("SELECT nome,")
        console.esperar("...> ")
        console.enviar("carga FROM ovelhas;")
        console.esperar("Sinal restaurado")
        console.esperar("Eco liberado nesta sala · ir A 2")
        console.esperar("B / Vigília")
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
        console.esperar("0/18 história · 0/54 desafios")
        console.esperar("pasto> ")
        console.enviar("guia")
        console.esperar("Indisponível no modo difícil")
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
        for comando in ("/hint", "/modelo", "/guide", "/data all", "/fill",
                        "/plan", "/edit", "/editor", "/draft", "/run"):
            console.enviar(comando)
            console.esperar("Indisponível no modo difícil")
            console.esperar("sql> ")
        console.enviar("SEL\t nome FROM ovelhas;")
        console.esperar("Nenhuma instrução executada")
        console.esperar("sql> ")
        console.enviar("SELECT nome FROM ovelha;")
        console.esperar("O PostgreSQL respondeu")
        console.esperar("sql> ")
        console.enviar("SELECT nome, carga FROM ovelhas LIMIT 1;")
        console.esperar("Objetivo ainda não validado")
        console.esperar("sql> ")
        console.enviar("/menu")
        console.esperar("estação> ")
        console.enviar("guide")
        console.esperar("Indisponível no modo difícil")
        console.esperar("estação> ")
        console.enviar("carregar")
        console.esperar("[1] Jornada 1")
        console.esperar("[2] Jornada 2 · ativa")
        console.esperar("Enter para voltar > ")
        console.enviar("1")
        console.esperar("Jornada 1 carregada")
        console.esperar("1/18 história · 1/54 desafios")
        console.esperar("pasto> ")
        console.enviar("sair")
        console.esperar("próxima vigília")
        _, status = os.waitpid(console.pid, 0)
        assert status == 0
        assert b"^[[A" not in console.saida
        crua = console.saida.split("Jornada 2 iniciada".encode(), 1)[1]
        for ajuda in ("Você quis dizer", "Caderno SQL de Bolso", "Tab completa",
                      "Dá para usar /dados", "Uma tabela organiza dados em linhas",
                      "Faltam linhas como", "Confira vírgulas", "HINT:", "100%"):
            assert ajuda.encode() not in crua, crua
    finally:
        console.fechar()

    reaberto = subprocess.run(
        [programa],
        input=("carregar\n2\n/hint\nSELECT nome, carga FROM ovelhas ORDER BY id DESC;\n"
               "menu\napagar\nAPAGAR\ncarregar\n1\nsair\n"),
        env=ambiente, text=True, capture_output=True, timeout=10, check=True,
    )
    assert "Continuar · Jornada 1" in reaberto.stdout
    assert "Jornada 2 carregada" in reaberto.stdout
    assert "Indisponível no modo difícil" in reaberto.stdout
    assert "Sinal restaurado" in reaberto.stdout
    assert "Outra forma de chegar lá" not in reaberto.stdout
    assert "100%" not in reaberto.stdout
    assert "Jornada apagada" in reaberto.stdout
    assert "Jornada 1 carregada" in reaberto.stdout
    assert "1/18 história · 1/54 desafios" in reaberto.stdout
    assert save.exists()
    assert not (Path(pasta) / "jornada.jornadas" / "2.save").exists()


if __name__ == "__main__":
    banco = os.environ.get("OVE_TEST_DB")
    if not banco:
        print("OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.")
        sys.exit(77)
    with tempfile.TemporaryDirectory(prefix="ovelhas-pty-") as temporario:
        jogar(sys.argv[1], temporario, banco)

    with tempfile.TemporaryDirectory(prefix="ovelhas-queries-") as temporario:
        save = Path(temporario) / "jornada"
        save.write_text("ovelhas-1\n17\n-\n")
        env = dict(os.environ, OVE_DB=banco, OVE_SAVE=str(save), OVE_MODO="emacs", NO_COLOR="1")
        env.pop("OVE_LANG", None)

        jornada = subprocess.run(
            [sys.argv[1]], text=True, capture_output=True, check=True, timeout=10, env=env,
            input=(
                "8\n2\nqueries\ncontinue\ne\n"
                "WITH RECURSIVE pontos(p) AS (VALUES ('lighthouse'::text) UNION "
                "SELECT e.destination FROM links e JOIN pontos p ON e.origin=p.p) SELECT p FROM pontos;\n"
                "listen\nqueries\nq\ne\n/hint\n"
                "SELECT r.id, r.title, a.name, v.name FROM posts r JOIN sheep a ON a.id=r.author_id "
                "LEFT JOIN sheep v ON v.id=r.verifier_id CROSS JOIN shift p "
                "WHERE r.is_public OR r.author_id=p.reader_id ORDER BY r.issued_at DESC, r.id DESC;\n"
                "next\ne\n/quit\n"
            ),
        )
        for linha in (
            "The Vigil Station", "QUERIES opens after all 18 Vigil lessons. Remaining: 1.",
            "What the Lighthouse dreams", "Electric Sheep QUERIES unlocked",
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
        assert "Q2 / QUERIES · The page after the signal" in reaberta.stdout, reaberta.stdout
