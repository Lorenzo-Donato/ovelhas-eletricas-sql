import fcntl
import os
from pathlib import Path
import pty
import select
import signal
import struct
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
                    OVE_ANIMACAO="0", NO_COLOR="1", OVE_MODO="emacs")
    console = Console(programa, ambiente)
    try:
        console.esperar("estação> ")
        console.enviar("1")
        console.esperar("pasto> ")
        console.enviar("ir A 2")
        console.esperar("Conclua o grau anterior")
        console.esperar("pasto> ")
        console.enviar("e")
        console.esperar("sql> ")
        console.enviar("SEL\tnome FROM ovelhas;")
        console.esperar("Mostre 2 colunas")
        console.esperar("sql> ")
        console.enviar("\x1b[A")
        console.esperar("Mostre 2 colunas")
        console.esperar("sql> ")
        console.enviar("SELECT nome, carga FROM ovelhas;")
        console.esperar("Sinal restaurado")
        console.esperar("Eco liberado")
        console.esperar("pasto> ")
        console.enviar("sair")
        console.esperar("próxima vigília")
        _, status = os.waitpid(console.pid, 0)
        assert status == 0
        assert b"^[[A" not in console.saida
    finally:
        console.fechar()


if __name__ == "__main__":
    banco = os.environ.get("OVE_TEST_DB")
    if not banco:
        print("OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.")
        sys.exit(77)
    with tempfile.TemporaryDirectory(prefix="ovelhas-pty-") as temporario:
        jogar(sys.argv[1], temporario, banco)
