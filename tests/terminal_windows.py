"""Exercita o console do pacote com a mesma rota do duplo clique no Windows."""

import os
from pathlib import Path
import sys
import tempfile
import time

from winpty import Backend, PTY


def esperar(terminal, marcador):
    saida = ""
    limite = time.monotonic() + 45
    while time.monotonic() < limite:
        try:
            saida += terminal.read(False)
        except EOFError:
            break
        if marcador in saida:
            return saida
        time.sleep(0.05)
    raise AssertionError(f"{marcador!r} não apareceu no console:\n{saida}")


def sair(terminal):
    limite = time.monotonic() + 15
    while terminal.isalive() and time.monotonic() < limite:
        try:
            terminal.read(False)
        except EOFError:
            break
        time.sleep(0.05)
    assert terminal.get_exitstatus() == 0, "O pacote não encerrou normalmente."


def verificar(pacote, pasta_dados):
    ambiente = {
        nome: valor
        for nome, valor in os.environ.items()
        if not nome.upper().startswith("OVE_") and nome.upper() != "NO_COLOR"
    }
    sistema = Path(os.environ["SystemRoot"]) / "System32"
    ambiente.update(PATH=str(sistema), LOCALAPPDATA=str(pasta_dados), OVE_LANG="pt", OVE_ANIMACAO="0")
    bloco = "\0".join(f"{nome}={valor}" for nome, valor in sorted(ambiente.items())) + "\0"
    terminal = PTY(120, 35, backend=Backend.ConPTY)
    terminal.spawn(str(sistema / "cmd.exe"), cmdline=' /d /c "chcp 850 >nul & jogar.cmd"',
                   cwd=str(pacote), env=bloco)

    menu = esperar(terminal, "guia abre o Caderno SQL.")
    try:
        for trecho in (
            "Preparando o banco da vigília...",
            "'-m-m-'",
            "OVELHAS ELÉTRICAS SONHAM COM SQL?",
            "A estação de vigília",
            "Idioma / Language · Português",
        ):
            assert trecho in menu, f"{trecho!r} não apareceu corretamente no console:\n{menu}"
        terminal.write("COMEÇAR\r")
        esperar(terminal, "Enter para Normal ou voltar >")
        terminal.write("voltar\r")
        esperar(terminal, "estação>")
    finally:
        terminal.write("sair\r")
        sair(terminal)

    assert not (pasta_dados / "OvelhasEletricas" / "servidor").exists()
    print("Console do pacote OK (CP850 inicial, arte, acentos, entrada Unicode e limpeza).")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="ovelhas-console-") as pasta:
        verificar(Path(sys.argv[1]).resolve(), Path(pasta))
