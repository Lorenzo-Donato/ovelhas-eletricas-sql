from concurrent.futures import ThreadPoolExecutor
from itertools import product
import os
from pathlib import Path
import sys
import tempfile

from terminal_dificil import executar


CHEFES = (2, 3, 3, 3, 4, 5)
LOBOS = {8: 2, 10: 3, 12: 2, 14: 2, 16: 2, 18: 2}
MODELO = "/pastor solve\n"


def testar_vigilia(pasta, idioma, dificuldade, tunel):
    pt = idioma == "pt"
    abertura = "novo jogo" if pt else "new game"
    sair = "sair" if pt else "quit"
    proxima = "proxima" if pt else "next"
    casa = "tunel" if tunel else "crista"
    save = pasta / f"vigilia-{idioma}-{dificuldade}-{casa}"

    # Os primeiros objetivos usam SQL digitado e o percurso pode pular todos os graus extras.
    censo = "SELECT nome, carga FROM ovelhas;" if pt else "SELECT name, charge FROM sheep;"
    comandos = ["ctf\n", f"{abertura}\n{dificuldade + 1}\n3\ne\n", censo + "\n"]
    if not tunel:
        eco = ("SELECT DISTINCT setor_id FROM ovelhas;" if pt
               else "SELECT DISTINCT sector_id FROM sheep;")
        aurora = ("SELECT nome, carga, CASE WHEN carga>=80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;" if pt
                  else "SELECT name, charge, CASE WHEN charge>=80 THEN 'priority' ELSE 'routine' END FROM sheep;")
        comandos += [
            "ir A 4\ne\n/dados ovelhas\n/dica\n/dica\n/modelo\n" if pt
            else "go A 4\ne\n/data sheep\n/hint\n/hint\n/solution\n",
            eco + "\n",
            "ir A 5\ne\n" if pt else "go A 5\ne\n",
            aurora + "\n",
        ]

    # A partir de B, o comando de QA executa a própria solução SQL e passa pela validação comum.
    for salas in range(2, 19):
        comandos += [proxima + "\n", MODELO]
        if salas in LOBOS:
            comandos += ["lobo\n" if pt else "wolf\n", MODELO * LOBOS[salas]]
        if salas % 3 != 0:
            continue
        if salas in LOBOS:
            comandos += ["chefe\n" if pt else "boss\n"]
        if salas < 18:
            comandos += [MODELO * CHEFES[salas // 3 - 1]]
            continue
        if tunel:
            escolha = ("UPDATE controle_abrigo SET rota='tunel' WHERE id=1; "
                       "CREATE INDEX ON tendoes (peca) WHERE controlavel;\n/checar\n" if pt else
                       "UPDATE shelter_control SET plan='tunnel' WHERE id=1; "
                       "CREATE INDEX ON tendons (part) WHERE controllable;\n/check\n")
            comandos += [escolha, MODELO * 4, "1\n"]
        else:
            comandos += [MODELO * 5, "2\n"]
    comandos += ["ctf\n", sair + "\n"]

    saida = executar(save, "".join(comandos), qa=True, idioma=idioma, timeout=35)
    sinal = "Sinal restaurado" if pt else "Signal restored"
    chefe = "Chefe vencido" if pt else "Boss defeated"
    lobo = "Lobo desmascarado" if pt else "Wolf unmasked"
    assert saida.count(sinal) == (18 if tunel else 20), (save.name, saida[-7500:])
    assert saida.count(chefe) == 6 and saida.count(lobo) == 6, (save.name, saida[-7500:])
    assert ("Quadro de Bandeiras" if pt else "Flag Board") in saida, (save.name, saida[-2500:])

    cab, encontro = [linha.split() for linha in save.read_text().splitlines()[1:3]]
    assert cab[4:6] == [str(1 if tunel else 2), str(dificuldade)], (save.name, cab)
    assert cab[10:] == [str(2 if tunel else 1), *map(str, CHEFES)], (save.name, cab)
    assert encontro[2:] == list(map(str, LOBOS.values())), (save.name, encontro)
    if not tunel:
        licao = "DISTINCT logo depois de SELECT" if pt else "DISTINCT right after SELECT"
        caso = "CASE produz um valor" if pt else "CASE produces a value"
        if dificuldade == 0:
            assert licao in saida and caso in saida, (save.name, saida[:9000])
            eco_inicio = saida.index("Quem responde de cada setor" if pt else "Who answers from each sector")
            objetivo = "Seu objetivo" if pt else "Your objective"
            assert eco_inicio < saida.index(licao) < saida.index(objetivo, eco_inicio)
        elif dificuldade == 1:
            assert licao in saida and caso not in saida, (save.name, saida[:9000])
            assert ("1 dica conceitual" if pt else "1 conceptual hint") in saida, (save.name, saida[:9000])
            assert ("Indisponível no modo" if pt else "Unavailable in") in saida, (save.name, saida[:9000])
        else:
            assert licao not in saida and caso not in saida, (save.name, saida[:9000])
            assert ("Indisponível no modo" if pt else "Unavailable in") in saida, (save.name, saida[:9000])
    return save


def testar_coliseu(save, idioma):
    pt = idioma == "pt"
    # Exercita a reabertura do save depois de usar o atalho num rebanho já sem lobos.
    comandos = ["continue\nmap\npastor colosseum\ncolosseum\n"]
    for chefe, objetivos in enumerate(CHEFES, start=1):
        for grau in range(1, 4):
            if (chefe, grau) == (1, 3):
                comandos.append("1 3\nSELECT 1 WHERE false;\nSELECT 2 WHERE false;\nSELECT 3 WHERE false;\n")
            comandos.append(f"{chefe} {grau}\n")
            if (chefe, grau) == (1, 2):
                comandos.append("/dica\n" if pt else "/hint\n")
            comandos.append(MODELO * objetivos)
    comandos.append("quit\n")
    saida = executar(save, "".join(comandos), qa=True, idioma=idioma, timeout=90)
    vitoria = "Vitória no coliseu · grau " if pt else "Colosseum victory · grade "
    for grau in ("I", "II", "III"):
        assert sum(linha.endswith(vitoria + grau) for linha in saida.splitlines()) == 6, (grau, saida[-9000:])
    for trecho in (("Indisponível neste grau do coliseu.", "A última vida se apaga.") if pt else
                   ("Unavailable at this colosseum grade.", "Your last life goes out.")):
        assert trecho in saida, (trecho, saida[-12000:])
    primeiro = "Objetivo 1/2" if pt else "Objective 1/2"
    assert saida.count(primeiro) == 4, saida[-9000:]
    assert save.read_text().splitlines()[3].split() == ["3"] * 6


def testar_graus_extras(save, idioma, dificuldade):
    pt = idioma == "pt"
    ir = "ir" if pt else "go"
    comandos = ["continue\nmap\n"]
    for letra in "ABCDEFGHIJKLMNOPQR":
        for grau in (1, 2, 4, 5):
            comandos += [f"{ir} {letra} {grau}\ne\n", MODELO]
    comandos.append("quit\n")
    saida = executar(save, "".join(comandos), qa=True, idioma=idioma, timeout=90)
    assert saida.count("Sinal restaurado" if pt else "Signal restored") == 72, (save.name, saida[-7000:])
    final = "O Farol já recebeu todos os 90 sinais." if pt else "The Lighthouse has received all 90 campaign signals."
    assert final in saida, (save.name, saida[-7000:])
    licao = "A coluna ciclo é booleana" if pt else "is_cycle is Boolean"
    assert (licao in " ".join(saida.split())) == (dificuldade == 0), (save.name, saida[-7000:])


def testar_duas_trilhas(save, idioma, dificuldade):
    comandos = ["continue\nqueries\nQ8\nQ9\n"]
    for numero in range(1, 16):
        comandos.append(f"Q{numero}\ne\n")
        if numero in (2, 13):
            comandos.append("/dica\n" if idioma == "pt" else "/hint\n")
        comandos.append(MODELO)
    comandos.append("quit\n")
    saida = executar(save, "".join(comandos), qa=True, idioma=idioma, timeout=30)
    pt = idioma == "pt"
    for trecho in (("Resolva a consulta anterior primeiro.", "Casos do Farol concluídos",
                    "Bancada de Bolso concluída", "Todas as consultas do Farol foram validadas.") if pt else
                   ("Solve the previous query first.", "Lighthouse cases complete",
                    "Pocket Workshop complete", "All Lighthouse queries have been validated.")):
        assert trecho in saida, (trecho, saida[-7000:])
    assert saida.count("Sinal restaurado" if pt else "Signal restored") == 15, (save.name, saida[-7000:])
    exemplo = "A primeira posição diferente decide a ordem." if pt else "The first differing position decides the order."
    if dificuldade == 0:
        assert exemplo in saida.replace("\n", " "), (save.name, saida[:8000])


def testar_defesa_ctf(save, idioma):
    saida = executar(save, "continue\nctf\nC7\ne\n" + MODELO + "C8\ne\n" + MODELO
                     + "C9\ne\n" + MODELO + "quit\n", qa=True, idioma=idioma, timeout=20)
    pt = idioma == "pt"
    for trecho in ("C7 / CTF", "C8 / CTF", "C9 / CTF", "Quadro de Bandeiras · 3/9" if pt else "Flag Board · 3/9"):
        assert trecho in saida, (trecho, saida[-6500:])
    assert saida.count("Sinal restaurado" if pt else "Signal restored") == 3, saida[-6500:]


def testar_hidra_localizada(save, idioma):
    saida = executar(save, "continue\nmap\nbridges\n" + MODELO * 3 + "quit\n", qa=True, idioma=idioma)
    if idioma == "pt":
        assert "Hidra Cartesiana vencida" in saida and saida.count("Objetivo validado") == 3, saida[-6500:]
    else:
        assert "Cartesian Hydra defeated" in saida and saida.count("Objective cleared") == 3, saida[-6500:]


def executar_rota(args):
    pasta, idioma, dificuldade, tunel = args
    save = testar_vigilia(pasta, idioma, dificuldade, tunel)
    if not tunel:
        testar_graus_extras(save, idioma, dificuldade)
        testar_hidra_localizada(save, idioma)
        testar_duas_trilhas(save, idioma, dificuldade)
    if dificuldade == 0 and not tunel:
        testar_coliseu(save, idioma)
        testar_defesa_ctf(save, idioma)


if __name__ == "__main__":
    if not os.environ.get("OVE_TEST_DB"):
        print("OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.")
        sys.exit(77)
    with tempfile.TemporaryDirectory(prefix="ovelhas-rotas-") as temporario:
        pasta = Path(temporario)
        rotas = [(pasta, idioma, dificuldade, tunel)
                 for idioma, dificuldade, tunel in product(("pt", "en"), range(3), (False, True))]
        workers = max(1, min(4, os.cpu_count() or 2))
        with ThreadPoolExecutor(max_workers=workers) as pool:
            list(pool.map(executar_rota, rotas))
        print("12 Vigílias, seis jornadas de 90 sinais, QUERIES e Hidra, todos os chefes do Coliseu I–III e defesa CTF em PT/EN.")
