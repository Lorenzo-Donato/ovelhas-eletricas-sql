"""Exercita o console do pacote com a mesma rota do duplo clique no Windows."""

import os
from pathlib import Path
import shutil
import sys
import tempfile
import time
from uuid import uuid4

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
        if "Pressione Enter para fechar." in saida:
            break
        time.sleep(0.05)
    raise AssertionError(f"{marcador!r} não apareceu no console:\n{saida}")


def aguardar_saida(terminal):
    limite = time.monotonic() + 15
    while terminal.isalive() and time.monotonic() < limite:
        try:
            terminal.read(False)
        except EOFError:
            break
        time.sleep(0.05)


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

    try:
        boas_vindas = esperar(terminal, "perfil>")
        assert "[1] Nunca usei um terminal." in boas_vindas, boas_vindas
        terminal.write("3\r")
        menu = esperar(terminal, "guia abre o Caderno SQL.")
        for trecho in (
            "Preparando o banco da vigília...",
            "'-m-m-'",
            "OVELHAS ELÉTRICAS SONHAM COM SQL?",
            "A estação de vigília",
            "Idioma / Language · Português",
        ):
            assert trecho in (boas_vindas + menu), f"{trecho!r} não apareceu corretamente no console:\n{boas_vindas + menu}"
        terminal.write("COMEÇAR\r")
        esperar(terminal, "Enter para Normal ou voltar >")
        terminal.write("voltar\r")
        esperar(terminal, "estação>")
    except AssertionError as erro:
        log = pasta_dados / "OvelhasEletricas" / "servidor.log"
        if log.is_file():
            erro.add_note(log.read_text(encoding="utf-8", errors="replace"))
        raise
    finally:
        if terminal.isalive():
            terminal.write("sair\r")
            aguardar_saida(terminal)

    assert terminal.get_exitstatus() == 0, "O pacote não encerrou normalmente."
    assert not (pasta_dados / "OvelhasEletricas" / "servidor").exists()
    print("Console do pacote OK (CP850 inicial, arte, acentos, entrada Unicode e limpeza).")


if __name__ == "__main__":
    # O initdb usa um token restrito no runner Windows. O diretório precisa
    # herdar as permissões da pasta temporária do runner.
    base = Path(os.environ.get("RUNNER_TEMP") or tempfile.gettempdir()).resolve()
    pasta = base / f"ovelhas-console-{uuid4().hex}"
    pasta.mkdir()
    try:
        verificar(Path(sys.argv[1]).resolve(), pasta)
    finally:
        if pasta.resolve() == pasta:
            shutil.rmtree(pasta)
