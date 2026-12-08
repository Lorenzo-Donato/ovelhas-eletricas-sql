#!/usr/bin/env python3
"""Gera o painel de arquitetura e o painel de progresso das ovelhas.

Uso:
    python3 ferramentas/painel/gerar.py            # regenera docs/painel/*.html e o histórico
    python3 ferramentas/painel/gerar.py --checar   # fitness tests de arquitetura (sai 1 se falhar)
    python3 ferramentas/painel/gerar.py --apertar-catraca
        # grava em docs/painel/catraca.json os valores atuais dos excessos já conhecidos,
        # somente quando eles diminuíram (a catraca só aperta)

Depende de `lizard` (pip install lizard) para complexidade ciclomática e tamanho de funções.
Todo o resto é biblioteca padrão. O HTML gerado é autocontido (CSS e SVG embutidos, sem rede).
"""
from __future__ import annotations

import argparse
import datetime as dt
import html
import json
import re
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
SRC = RAIZ / "src"
ANDROID = RAIZ / "android"
PAINEL = RAIZ / "docs" / "painel"
REGISTRO = PAINEL / "registro.json"
HISTORICO = PAINEL / "historico.json"
CATRACA = PAINEL / "catraca.json"

# Limites dos fitness tests. Funções e arquivos que já passavam deles quando a catraca foi
# criada ficam em catraca.json com o valor da época: podem diminuir, nunca crescer.
LIMITE_CCN = 15          # complexidade ciclomática por função (McCabe/NIST: 10 a 15)
LIMITE_LINHAS = 80       # linhas por função que não seja tabela de dados
LIMITE_PARAMETROS = 6    # conascência de posição: acima disso, use um struct
LIMITE_ARQUIVO = 800     # linhas por arquivo-fonte
LIMITE_METODOS_CLASSE = 25  # acima disso a classe é candidata a god class

# ADR 0003: dependências permitidas entre as bibliotecas do CMake (sempre num só sentido).
# "nucleo" (ADR 0019) é a base: cabeçalhos de vocabulário, só com a biblioteca padrão.
CAMADAS = {
    "nucleo": set(),
    "idioma": {"nucleo"},
    "campanha": {"idioma", "nucleo"},
    "laboratorio_sql": {"idioma", "nucleo"},
    "terminal_sql": {"idioma", "nucleo"},
    "motor": {"campanha", "laboratorio_sql", "idioma", "nucleo"},
    "ovelhas": {"motor", "terminal_sql", "campanha", "laboratorio_sql", "idioma", "nucleo"},
}
PASTA_PARA_MODULO = {
    "nucleo": "nucleo",
    "i18n": "idioma",
    "campanha": "campanha",
    "sql": "laboratorio_sql",
    "terminal": "terminal_sql",
    "motor": "motor",
    "jogo": "ovelhas",
}
ORDEM_MODULOS = ["nucleo", "idioma", "campanha", "laboratorio_sql", "terminal_sql", "motor", "ovelhas"]


# --------------------------------------------------------------------------- coleta

def modulo_de(caminho: Path) -> str:
    rel = caminho.relative_to(SRC)
    if len(rel.parts) == 1:
        return "ovelhas"  # main.cpp e servidor_embutido.* pertencem ao executável
    return PASTA_PARA_MODULO.get(rel.parts[0], rel.parts[0])


def fontes_cpp() -> list[Path]:
    return sorted(p for p in SRC.rglob("*") if p.suffix in (".cpp", ".hpp"))


def fontes_kotlin() -> list[Path]:
    if not ANDROID.exists():
        return []
    return sorted(p for p in ANDROID.rglob("*.kt") if "/build/" not in str(p))


INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def grafo_de_inclusoes(arquivos: list[Path]) -> dict[Path, set[Path]]:
    conhecidos = set(arquivos)
    grafo: dict[Path, set[Path]] = {}
    for arq in arquivos:
        alvos = set()
        for alvo in INCLUDE.findall(arq.read_text(encoding="utf-8", errors="replace")):
            for candidato in (SRC / alvo, arq.parent / alvo):
                candidato = candidato.resolve()
                if candidato in conhecidos:
                    alvos.add(candidato)
                    break
        grafo[arq] = alvos
    return grafo


def analisar_funcoes(arquivos: list[Path]) -> list[dict]:
    try:
        import lizard  # type: ignore
    except ImportError:
        print("lizard não está instalado: rode `python3 -m pip install lizard`.", file=sys.stderr)
        sys.exit(77)  # o ctest trata 77 como teste pulado, e o CI recusa testes pulados
    funcoes = []
    for arq in arquivos:
        info = lizard.analyze_file(str(arq))
        for f in info.function_list:
            funcoes.append({
                "arquivo": str(arq.relative_to(RAIZ)),
                "nome": f.name,
                "assinatura": f.long_name,
                "linha": f.start_line,
                "ccn": f.cyclomatic_complexity,
                "nloc": f.nloc,
                "linhas": f.length,
                "parametros": f.parameter_count,
            })
    return funcoes


def eh_tabela_de_dados(f: dict) -> bool:
    """Funções que só devolvem uma tabela literal (missões, fichas): longas, mas sem lógica."""
    return f["ccn"] <= 3 and f["linhas"] > LIMITE_LINHAS


def chave(f: dict) -> str:
    return f"{f['arquivo']}::{f['nome']}"


def classe_de(nome: str) -> str | None:
    partes = nome.split("::")
    return "::".join(partes[:-1]) if len(partes) > 1 else None


def git(*args: str) -> str:
    try:
        return subprocess.run(["git", *args], cwd=RAIZ, capture_output=True, text=True,
                              check=True).stdout.strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return ""


# --------------------------------------------------------------------------- métricas

def calcular() -> dict:
    cpp = fontes_cpp()
    kt = fontes_kotlin()
    grafo = grafo_de_inclusoes(cpp)
    funcoes = analisar_funcoes(cpp + kt)

    linhas_arquivo = {str(p.relative_to(RAIZ)): sum(1 for _ in p.open(encoding="utf-8", errors="replace"))
                      for p in cpp + kt}

    # Acoplamento entre módulos (Robert C. Martin): Ca = quem depende de mim, Ce = de quem dependo.
    arestas = Counter()
    for origem, alvos in grafo.items():
        for alvo in alvos:
            mo, ma = modulo_de(origem), modulo_de(alvo)
            if mo != ma:
                arestas[(mo, ma)] += 1
    modulos = {}
    for m in ORDEM_MODULOS:
        ce = {b for (a, b) in arestas if a == m}
        ca = {a for (a, b) in arestas if b == m}
        arquivos_m = [p for p in cpp if modulo_de(p) == m]
        modulos[m] = {
            "ca": len(ca), "ce": len(ce),
            "instabilidade": round(len(ce) / (len(ca) + len(ce)), 2) if (ca or ce) else 0.0,
            "arquivos": len(arquivos_m),
            "linhas": sum(linhas_arquivo[str(p.relative_to(RAIZ))] for p in arquivos_m),
            "depende_de": sorted(ce), "usado_por": sorted(ca),
        }

    # Acoplamento por arquivo (fan-in / fan-out de #include).
    fan_in = Counter()
    for origem, alvos in grafo.items():
        for alvo in alvos:
            fan_in[alvo] += 1
    arquivos_acoplamento = sorted(
        ({"arquivo": str(p.relative_to(RAIZ)), "ca": fan_in[p], "ce": len(grafo[p])} for p in cpp),
        key=lambda d: d["ca"] + d["ce"], reverse=True)

    # Classes: soma de métodos por prefixo Classe::metodo (C++) ou por arquivo Kotlin.
    classes = defaultdict(lambda: {"metodos": 0, "nloc": 0, "arquivos": set()})
    for f in funcoes:
        cls = classe_de(f["nome"])
        if f["arquivo"].endswith(".kt"):
            cls = Path(f["arquivo"]).stem
        if cls:
            classes[cls]["metodos"] += 1
            classes[cls]["nloc"] += f["nloc"]
            classes[cls]["arquivos"].add(f["arquivo"])
    classes_lista = sorted(({"classe": c, "metodos": d["metodos"], "nloc": d["nloc"],
                             "arquivos": sorted(d["arquivos"])} for c, d in classes.items()),
                           key=lambda d: d["nloc"], reverse=True)

    # Conascência de significado: o mesmo literal de texto espalhado por vários arquivos de lógica.
    literal = re.compile(r'"([^"\\\n]{6,60})"')
    onde = defaultdict(set)
    for p in cpp:
        if modulo_de(p) in ("campanha", "idioma"):
            continue  # textos de conteúdo e tradução repetem por natureza
        for s in set(literal.findall(p.read_text(encoding="utf-8", errors="replace"))):
            if re.fullmatch(r"[\w./-]+", s) and not s.endswith((".hpp", ".h")):
                onde[s].add(str(p.relative_to(RAIZ)))
    literais = sorted(({"literal": s, "arquivos": sorted(a)} for s, a in onde.items() if len(a) >= 3),
                      key=lambda d: len(d["arquivos"]), reverse=True)

    return {
        "funcoes": funcoes, "modulos": modulos, "arestas": arestas, "grafo": grafo,
        "linhas_arquivo": linhas_arquivo, "arquivos_acoplamento": arquivos_acoplamento,
        "classes": classes_lista, "literais": literais,
        "kotlin": bool(kt),
    }


# --------------------------------------------------------------------------- fitness tests

def ciclos_entre_modulos(arestas: Counter) -> list[list[str]]:
    adj = defaultdict(set)
    for (a, b) in arestas:
        adj[a].add(b)
    ciclos, cor, pilha = [], {}, []

    def visitar(n):
        cor[n] = 1
        pilha.append(n)
        for v in adj[n]:
            if cor.get(v) == 1:
                ciclos.append(pilha[pilha.index(v):] + [v])
            elif not cor.get(v):
                visitar(v)
        pilha.pop()
        cor[n] = 2

    for n in list(adj):
        if not cor.get(n):
            visitar(n)
    return ciclos


def excessos(m: dict) -> dict[str, dict[str, int]]:
    """Tudo o que passa dos limites hoje, por regra."""
    r = {"ccn": {}, "linhas": {}, "parametros": {}, "arquivo": {}}
    for f in m["funcoes"]:
        k = chave(f)
        if f["ccn"] > LIMITE_CCN:
            r["ccn"][k] = max(r["ccn"].get(k, 0), f["ccn"])
        if f["linhas"] > LIMITE_LINHAS and not eh_tabela_de_dados(f):
            r["linhas"][k] = max(r["linhas"].get(k, 0), f["linhas"])
        if f["parametros"] > LIMITE_PARAMETROS:
            r["parametros"][k] = max(r["parametros"].get(k, 0), f["parametros"])
    for arq, n in m["linhas_arquivo"].items():
        if n > LIMITE_ARQUIVO:
            r["arquivo"][arq] = n
    return r


def fitness(m: dict) -> list[dict]:
    testes = []

    proibidas = [(a, b, n) for (a, b), n in m["arestas"].items()
                 if a in CAMADAS and b not in CAMADAS[a]]
    testes.append({
        "nome": "Camadas (ADR 0003 e ADR 0019)",
        "descricao": "Nenhuma biblioteca inclui cabeçalho de uma camada acima dela.",
        "ok": not proibidas,
        "detalhes": [f"{a} → {b} ({n} inclusões)" for a, b, n in proibidas],
    })

    ciclos = ciclos_entre_modulos(m["arestas"])
    testes.append({
        "nome": "Sem ciclos entre módulos (ADP)",
        "descricao": "Princípio das dependências acíclicas: o grafo de bibliotecas é um DAG.",
        "ok": not ciclos,
        "detalhes": [" → ".join(c) for c in ciclos],
    })

    sdp = []
    for (a, b) in m["arestas"]:
        ia, ib = m["modulos"][a]["instabilidade"], m["modulos"][b]["instabilidade"]
        if ib > ia:
            sdp.append(f"{a} (I={ia}) depende de {b} (I={ib}), que é mais instável")
    testes.append({
        "nome": "Dependências estáveis (SDP)",
        "descricao": "Cada módulo só depende de módulos mais estáveis que ele (I menor ou igual).",
        "ok": not sdp,
        "detalhes": sdp,
    })

    catraca = json.loads(CATRACA.read_text(encoding="utf-8")) if CATRACA.exists() else {}
    atuais = excessos(m)
    nomes = {
        "ccn": f"Complexidade ciclomática ≤ {LIMITE_CCN}",
        "linhas": f"Funções com até {LIMITE_LINHAS} linhas",
        "parametros": f"Até {LIMITE_PARAMETROS} parâmetros (conascência de posição)",
        "arquivo": f"Arquivos com até {LIMITE_ARQUIVO} linhas",
    }
    for regra, titulo in nomes.items():
        base = catraca.get(regra, {})
        piores = []
        for k, v in atuais[regra].items():
            if k not in base:
                piores.append(f"novo excesso: {k} = {v}")
            elif v > base[k]:
                piores.append(f"cresceu: {k} = {v} (catraca {base[k]})")
        testes.append({
            "nome": titulo,
            "descricao": "Catraca: o que já passava do limite pode diminuir, nunca crescer; nada novo passa.",
            "ok": not piores,
            "detalhes": piores,
            "conhecidos": len(atuais[regra]),
        })
    return testes


# --------------------------------------------------------------------------- SVG

def esc(s) -> str:
    return html.escape(str(s), quote=True)


def svg_barras(itens: list[tuple[str, float]], limite: float | None = None, largura=720,
               cor="var(--acento)", sufixo="") -> str:
    if not itens:
        return "<p class='vazio'>Nada a mostrar.</p>"
    alt_barra, rotulo = 22, 300
    maximo = max(v for _, v in itens) or 1
    if limite:
        maximo = max(maximo, limite)
    util = largura - rotulo - 60
    altura = alt_barra * len(itens) + 10
    partes = [f"<svg viewBox='0 0 {largura} {altura}' class='grafico' role='img'>"]
    for i, (nome, v) in enumerate(itens):
        y = i * alt_barra + 4
        w = max(2, util * v / maximo)
        c = "var(--ruim)" if limite and v > limite else cor
        curto = nome if len(nome) <= 46 else "…" + nome[-45:]
        partes.append(f"<text x='{rotulo - 8}' y='{y + 15}' text-anchor='end' class='rot'>{esc(curto)}</text>")
        partes.append(f"<rect x='{rotulo}' y='{y}' width='{w:.1f}' height='{alt_barra - 6}' rx='3' fill='{c}'>"
                      f"<title>{esc(nome)}: {v}{sufixo}</title></rect>")
        partes.append(f"<text x='{rotulo + w + 6}' y='{y + 15}' class='val'>{v:g}{sufixo}</text>")
    if limite:
        x = rotulo + util * limite / maximo
        partes.append(f"<line x1='{x:.1f}' y1='0' x2='{x:.1f}' y2='{altura}' class='limite'/>")
        partes.append(f"<text x='{x + 4:.1f}' y='{altura - 2}' class='rot limite-txt'>limite {limite:g}</text>")
    partes.append("</svg>")
    return "".join(partes)


def svg_histograma(valores: list[int], faixas: list[tuple[int, int, str]]) -> str:
    contagem = [sum(1 for v in valores if lo <= v <= hi) for lo, hi, _ in faixas]
    largura, altura, base = 720, 220, 180
    maximo = max(contagem) or 1
    w = (largura - 40) / len(faixas)
    partes = [f"<svg viewBox='0 0 {largura} {altura}' class='grafico' role='img'>"]
    for i, ((lo, hi, nome), n) in enumerate(zip(faixas, contagem)):
        h = (base - 20) * n / maximo
        x = 20 + i * w
        c = "var(--bom)" if hi <= 10 else ("var(--aviso)" if hi <= LIMITE_CCN else "var(--ruim)")
        partes.append(f"<rect x='{x + 6:.1f}' y='{base - h:.1f}' width='{w - 12:.1f}' height='{h:.1f}' rx='3' fill='{c}'>"
                      f"<title>CCN {nome}: {n} funções</title></rect>")
        partes.append(f"<text x='{x + w / 2:.1f}' y='{base - h - 5:.1f}' text-anchor='middle' class='val'>{n}</text>")
        partes.append(f"<text x='{x + w / 2:.1f}' y='{base + 18}' text-anchor='middle' class='rot'>{esc(nome)}</text>")
    partes.append("</svg>")
    return "".join(partes)


def svg_linhas(historico: list[dict], series: list[tuple[str, str, str]]) -> str:
    if len(historico) < 2:
        return ("<p class='vazio'>O histórico começa nesta geração. A cada regeneração do painel "
                "um ponto novo entra aqui.</p>")
    largura, altura, margem = 720, 240, 40
    partes = [f"<svg viewBox='0 0 {largura} {altura}' class='grafico' role='img'>"]
    n = len(historico)
    for chave_, nome, cor in series:
        vals = [h.get(chave_, 0) for h in historico]
        mx = max(vals) or 1
        pts = " ".join(f"{margem + (largura - 2 * margem) * i / (n - 1):.1f},"
                       f"{altura - margem - (altura - 2 * margem) * v / mx:.1f}" for i, v in enumerate(vals))
        partes.append(f"<polyline points='{pts}' fill='none' stroke='{cor}' stroke-width='2.5'/>")
    for i, h in enumerate(historico):
        if i in (0, n - 1) or n <= 8:
            x = margem + (largura - 2 * margem) * i / (n - 1)
            partes.append(f"<text x='{x:.1f}' y='{altura - 12}' text-anchor='middle' class='rot'>{esc(h['commit'])}</text>")
    partes.append("</svg>")
    legenda = "".join(f"<span><i style='background:{c}'></i>{esc(nm)} (último: {historico[-1].get(k, 0)})</span>"
                      for k, nm, c in series)
    return "".join(partes) + f"<div class='legenda'>{legenda}</div>"


def svg_dependencias(m: dict) -> str:
    pos = {
        "ovelhas": (360, 40), "motor": (200, 140), "terminal_sql": (560, 140),
        "campanha": (110, 250), "laboratorio_sql": (330, 250), "idioma": (360, 350),
        "nucleo": (360, 440),
    }
    largura, altura = 720, 480
    partes = [f"<svg viewBox='0 0 {largura} {altura}' class='grafico dep' role='img'>",
              "<defs><marker id='seta' viewBox='0 0 10 10' refX='10' refY='5' markerWidth='7' markerHeight='7' "
              "orient='auto-start-reverse'><path d='M0,0 L10,5 L0,10 z' fill='context-stroke'/></marker></defs>"]
    for (a, b), n in sorted(m["arestas"].items()):
        if a not in pos or b not in pos:
            continue
        (x1, y1), (x2, y2) = pos[a], pos[b]
        proibida = b not in CAMADAS.get(a, set())
        classe = "aresta proibida" if proibida else "aresta"
        dy = 18 if y2 > y1 else -18
        partes.append(f"<line x1='{x1}' y1='{y1 + dy}' x2='{x2}' y2='{y2 - dy}' class='{classe}' marker-end='url(#seta)'>"
                      f"<title>{a} → {b}: {n} inclusões</title></line>")
        partes.append(f"<text x='{(x1 + x2) / 2 + 6:.0f}' y='{(y1 + y2) / 2:.0f}' class='rot'>{n}</text>")
    for nome, (x, y) in pos.items():
        d = m["modulos"][nome]
        partes.append(f"<g><rect x='{x - 80}' y='{y - 18}' width='160' height='36' rx='8' class='no'/>"
                      f"<text x='{x}' y='{y - 2}' text-anchor='middle' class='no-txt'>{nome}</text>"
                      f"<text x='{x}' y='{y + 12}' text-anchor='middle' class='rot'>Ca {d['ca']} · Ce {d['ce']} · I {d['instabilidade']}</text></g>")
    partes.append("</svg>")
    return "".join(partes)


def svg_sequencia_principal(m: dict) -> str:
    """Instabilidade (I) por módulo. Sem abstrações explícitas em C++, A≈0 para todos."""
    itens = [(nome, m["modulos"][nome]["instabilidade"]) for nome in ORDEM_MODULOS]
    return svg_barras(itens, cor="var(--acento2)")


# --------------------------------------------------------------------------- HTML

CSS = """
:root{--fundo:#f7f7f4;--cartao:#fff;--texto:#1d1f21;--sutil:#666;--borda:#e2e2dc;
--acento:#3d6fd8;--acento2:#7b5cd6;--bom:#2f9e62;--aviso:#d99a1e;--ruim:#d2453a;}
@media (prefers-color-scheme:dark){:root{--fundo:#121417;--cartao:#1b1e22;--texto:#e7e7e3;
--sutil:#9a9a96;--borda:#2b2f35;--acento:#6c9cff;--acento2:#a68bff;--bom:#4cc283;--aviso:#f0b54a;--ruim:#ff6b5e;}}
*{box-sizing:border-box}body{margin:0;font:15px/1.55 system-ui,-apple-system,"Segoe UI",sans-serif;
background:var(--fundo);color:var(--texto)}
header{padding:28px 32px 8px}header h1{margin:0 0 4px;font-size:26px}header p{margin:0;color:var(--sutil)}
nav{position:sticky;top:0;background:var(--fundo);padding:8px 32px;border-bottom:1px solid var(--borda);
display:flex;gap:16px;flex-wrap:wrap;z-index:2}nav a{color:var(--acento);text-decoration:none;font-size:14px}
main{padding:16px 32px 48px;max-width:1180px}
section{background:var(--cartao);border:1px solid var(--borda);border-radius:12px;padding:20px 24px;margin:18px 0}
section h2{margin:0 0 12px;font-size:19px}section h3{font-size:15px;margin:18px 0 8px}
.kpis{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px}
.kpi{border:1px solid var(--borda);border-radius:10px;padding:12px 14px}
.kpi b{display:block;font-size:24px}.kpi span{color:var(--sutil);font-size:13px}
table{border-collapse:collapse;width:100%;font-size:14px}th,td{text-align:left;padding:6px 8px;
border-bottom:1px solid var(--borda);vertical-align:top}th{color:var(--sutil);font-weight:600}
td.n,th.n{text-align:right;font-variant-numeric:tabular-nums}
code{font:13px ui-monospace,SFMono-Regular,Menlo,monospace}
.ok{color:var(--bom);font-weight:600}.falha{color:var(--ruim);font-weight:600}.aviso{color:var(--aviso);font-weight:600}
.selo{display:inline-block;padding:1px 8px;border-radius:99px;font-size:12px;border:1px solid currentColor}
.grafico{width:100%;height:auto;max-width:760px}.grafico .rot{font-size:12px;fill:var(--sutil)}
.grafico .val{font-size:12px;fill:var(--texto)}.grafico .limite{stroke:var(--ruim);stroke-dasharray:4 3}
.grafico .limite-txt{fill:var(--ruim)}.dep .no{fill:var(--cartao);stroke:var(--acento);stroke-width:1.5}
.dep .no-txt{font-size:13px;font-weight:600;fill:var(--texto)}
.dep .aresta{stroke:var(--sutil);stroke-width:1.4}.dep .proibida{stroke:var(--ruim);stroke-width:2.4}
.legenda{display:flex;gap:16px;flex-wrap:wrap;font-size:13px;color:var(--sutil)}
.legenda i{display:inline-block;width:12px;height:12px;border-radius:3px;margin-right:6px;vertical-align:-1px}
.vazio{color:var(--sutil);font-style:italic}ul.limpa{padding-left:18px}ul.limpa li{margin:4px 0}
.data{color:var(--sutil);font-size:13px;white-space:nowrap}
.grade2{display:grid;grid-template-columns:repeat(auto-fit,minmax(320px,1fr));gap:18px}
footer{color:var(--sutil);font-size:13px;padding:0 32px 32px}
"""


def pagina(titulo: str, subtitulo: str, secoes: list[tuple[str, str, str]], rodape: str) -> str:
    nav = "".join(f"<a href='#{i}'>{esc(t)}</a>" for i, t, _ in secoes)
    corpo = "".join(f"<section id='{i}'><h2>{esc(t)}</h2>{c}</section>" for i, t, c in secoes)
    return (f"<!DOCTYPE html><html lang='pt-BR'><head><meta charset='utf-8'>"
            f"<meta name='viewport' content='width=device-width,initial-scale=1'>"
            f"<title>{esc(titulo)}</title><style>{CSS}</style></head><body>"
            f"<header><h1>{esc(titulo)}</h1><p>{subtitulo}</p></header><nav>{nav}</nav>"
            f"<main>{corpo}</main><footer>{rodape}</footer></body></html>\n")


def tabela(cabecalho: list[str], linhas: list[list], numericas: set[int] = frozenset()) -> str:
    if not linhas:
        return "<p class='vazio'>Nenhum item.</p>"
    th = "".join(f"<th class='{'n' if i in numericas else ''}'>{esc(c)}</th>" for i, c in enumerate(cabecalho))
    trs = []
    for linha in linhas:
        tds = "".join(f"<td class='{'n' if i in numericas else ''}'>{c}</td>" for i, c in enumerate(linha))
        trs.append(f"<tr>{tds}</tr>")
    return f"<table><thead><tr>{th}</tr></thead><tbody>{''.join(trs)}</tbody></table>"


def kpis(itens: list[tuple[str, str, str]]) -> str:
    return "<div class='kpis'>" + "".join(
        f"<div class='kpi'><b class='{c}'>{esc(v)}</b><span>{esc(r)}</span></div>" for v, r, c in itens) + "</div>"


def lista_registro(itens: list[dict]) -> str:
    if not itens:
        return "<p class='vazio'>Nada registrado ainda.</p>"
    lis = []
    for it in itens:
        data = f"<span class='data'>{esc(it.get('data', ''))}</span> " if it.get("data") else ""
        estado = f" <span class='selo'>{esc(it['estado'])}</span>" if it.get("estado") else ""
        detalhe = f"<br><span class='data'>{esc(it['detalhe'])}</span>" if it.get("detalhe") else ""
        lis.append(f"<li>{data}<b>{esc(it['titulo'])}</b>{estado}{detalhe}</li>")
    return "<ul class='limpa'>" + "".join(lis) + "</ul>"


def adrs() -> list[list]:
    linhas = []
    for p in sorted((RAIZ / "docs" / "adr").glob("[0-9]*.md")):
        if p.name.startswith("0000"):
            continue
        texto = p.read_text(encoding="utf-8")
        titulo = texto.splitlines()[0].lstrip("# ").strip()
        status = re.search(r"\*\*Status:\*\*\s*(.+)", texto)
        data = re.search(r"\*\*Data:\*\*\s*(.+)", texto)
        linhas.append([f"<a href='../adr/{esc(p.name)}'>{esc(titulo)}</a>",
                       esc(status.group(1).strip() if status else "?"),
                       f"<span class='data'>{esc(data.group(1).strip() if data else '')}</span>"])
    return linhas


def resumo_numerico(m: dict, fit: list[dict]) -> dict:
    fs = m["funcoes"]
    logica = [f for f in fs if not eh_tabela_de_dados(f)]
    exc = excessos(m)
    return {
        "funcoes": len(fs),
        "nloc": sum(f["nloc"] for f in fs),
        "ccn_medio": round(sum(f["ccn"] for f in logica) / max(1, len(logica)), 2),
        "ccn_max": max((f["ccn"] for f in fs), default=0),
        "acima_ccn": len(exc["ccn"]),
        "acima_linhas": len(exc["linhas"]),
        "acima_parametros": len(exc["parametros"]),
        "arquivos_grandes": len(exc["arquivo"]),
        "fitness_ok": sum(1 for t in fit if t["ok"]),
        "fitness_total": len(fit),
    }


def gerar_arquitetura(m: dict, fit: list[dict], registro: dict, historico: list[dict], carimbo: str) -> str:
    fs = m["funcoes"]
    r = resumo_numerico(m, fit)
    logica = [f for f in fs if not eh_tabela_de_dados(f)]

    topo_ccn = sorted(logica, key=lambda f: f["ccn"], reverse=True)[:15]
    topo_linhas = sorted(logica, key=lambda f: f["linhas"], reverse=True)[:15]
    tabelas_dados = sorted((f for f in fs if eh_tabela_de_dados(f)), key=lambda f: f["linhas"], reverse=True)

    def nome_curto(f):
        return f"{f['nome']} · {Path(f['arquivo']).name}"

    god_funcs = [f for f in logica if f["ccn"] > 25 or (f["linhas"] > 120 and f["ccn"] > 10)]
    god_classes = [c for c in m["classes"] if c["metodos"] > LIMITE_METODOS_CLASSE or c["nloc"] > 600]

    resumo = kpis([
        (f"{r['fitness_ok']}/{r['fitness_total']}", "fitness tests passando",
         "ok" if r["fitness_ok"] == r["fitness_total"] else "falha"),
        (f"{r['nloc']:,}".replace(",", "."), "linhas de código (NLOC)", ""),
        (str(r["funcoes"]), "funções analisadas", ""),
        (str(r["ccn_medio"]), "CCN médio (sem tabelas de dados)", "ok" if r["ccn_medio"] <= 5 else "aviso"),
        (str(r["ccn_max"]), "maior CCN", "falha" if r["ccn_max"] > LIMITE_CCN else "ok"),
        (str(len(god_funcs)), "god functions", "falha" if god_funcs else "ok"),
        (str(len(god_classes)), "god classes", "falha" if god_classes else "ok"),
        (str(r["acima_ccn"]), f"funções com CCN > {LIMITE_CCN}", "aviso" if r["acima_ccn"] else "ok"),
    ])

    fit_html = tabela(["Teste", "Resultado", "Detalhes"], [
        [f"<b>{esc(t['nome'])}</b><br><span class='data'>{esc(t['descricao'])}</span>",
         "<span class='ok'>passa</span>" if t["ok"] else "<span class='falha'>falha</span>",
         ("<br>".join(esc(d) for d in t["detalhes"][:12]) or
          (f"{t['conhecidos']} excesso(s) antigos dentro da catraca" if t.get("conhecidos") else "—"))]
        for t in fit])

    complexidade = (
        "<h3>Distribuição da complexidade ciclomática</h3>"
        + svg_histograma([f["ccn"] for f in logica],
                         [(1, 1, "1"), (2, 5, "2–5"), (6, 10, "6–10"), (11, 15, "11–15"),
                          (16, 25, "16–25"), (26, 50, "26–50"), (51, 10 ** 6, "51+")])
        + "<h3>Funções mais complexas</h3>"
        + svg_barras([(nome_curto(f), f["ccn"]) for f in topo_ccn], limite=LIMITE_CCN)
        + "<h3>Funções mais longas (linhas)</h3>"
        + svg_barras([(nome_curto(f), f["linhas"]) for f in topo_linhas], limite=LIMITE_LINHAS, cor="var(--acento2)")
    )

    god = (
        "<p>God function: CCN acima de 25, ou mais de 120 linhas com CCN acima de 10. "
        f"God class: mais de {LIMITE_METODOS_CLASSE} métodos ou mais de 600 NLOC.</p>"
        "<h3>God functions</h3>"
        + tabela(["Função", "Arquivo", "CCN", "Linhas", "Parâmetros"],
                 [[f"<code>{esc(f['nome'])}</code>", f"<code>{esc(f['arquivo'])}:{f['linha']}</code>",
                   f["ccn"], f["linhas"], f["parametros"]]
                  for f in sorted(god_funcs, key=lambda f: f["ccn"], reverse=True)], {2, 3, 4})
        + "<h3>God classes e classes grandes</h3>"
        + tabela(["Classe", "Métodos", "NLOC", "Arquivos"],
                 [[f"<code>{esc(c['classe'])}</code>", c["metodos"], c["nloc"],
                   "<br>".join(f"<code>{esc(a)}</code>" for a in c["arquivos"])]
                  for c in god_classes], {1, 2})
        + "<h3>Tabelas de dados longas (não contam como god function)</h3>"
        + "<p class='data'>Funções que só devolvem literais (missões, fichas). Crescem com o conteúdo; "
          "a lógica não mora nelas.</p>"
        + tabela(["Função", "Arquivo", "Linhas"],
                 [[f"<code>{esc(f['nome'])}</code>", f"<code>{esc(f['arquivo'])}</code>", f["linhas"]]
                  for f in tabelas_dados[:12]], {2})
    )

    acopl = (
        "<p>Ca (acoplamento aferente) conta os módulos que dependem deste; Ce (eferente), os módulos "
        "de que ele depende. Instabilidade I = Ce / (Ca + Ce): 0 é estável (muitos dependem, ele não "
        "depende de ninguém), 1 é instável. As setas contam inclusões de cabeçalho entre bibliotecas; "
        "vermelho é uma inclusão proibida pelos ADRs 0003 e 0019.</p>"
        + svg_dependencias(m)
        + "<div class='grade2'><div><h3>Instabilidade por módulo</h3>" + svg_sequencia_principal(m) + "</div><div>"
        + "<h3>Módulos</h3>"
        + tabela(["Módulo", "Arquivos", "Linhas", "Ca", "Ce", "I"],
                 [[f"<code>{n}</code>", d["arquivos"], d["linhas"], d["ca"], d["ce"], d["instabilidade"]]
                  for n, d in m["modulos"].items()], {1, 2, 3, 4, 5})
        + "</div></div><h3>Arquivos mais acoplados (#include)</h3>"
        + tabela(["Arquivo", "Ca (fan-in)", "Ce (fan-out)"],
                 [[f"<code>{esc(a['arquivo'])}</code>", a["ca"], a["ce"]]
                  for a in m["arquivos_acoplamento"][:15]], {1, 2})
    )

    exc = excessos(m)
    poucos_param = sorted(exc["parametros"].items(), key=lambda kv: kv[1], reverse=True)
    conasc = (
        "<p>A conascência mede quanto duas partes do código precisam mudar juntas. Este painel acompanha "
        "as formas que dá para detectar estaticamente:</p><ul class='limpa'>"
        f"<li><b>Posição (CoP):</b> funções com mais de {LIMITE_PARAMETROS} parâmetros obrigam quem chama a "
        "acertar a ordem. Troque por um struct com campos nomeados.</li>"
        "<li><b>Significado (CoM) e valor (CoV):</b> o mesmo literal mágico repetido em três ou mais arquivos "
        "de lógica. Troque por uma constante com nome num cabeçalho.</li>"
        "<li><b>Nome (CoN):</b> é a forma mais fraca e é a desejada; o objetivo é rebaixar as outras para ela.</li>"
        "</ul><h3>Conascência de posição</h3>"
        + tabela(["Função", "Parâmetros"], [[f"<code>{esc(k)}</code>", v] for k, v in poucos_param], {1})
        + "<h3>Literais repetidos em 3 ou mais arquivos de lógica</h3>"
        + tabela(["Literal", "Arquivos"],
                 [[f"<code>{esc(l['literal'])}</code>", "<br>".join(f"<code>{esc(a)}</code>" for a in l["arquivos"])]
                  for l in m["literais"][:20]])
    )

    hist = svg_linhas(historico, [
        ("acima_ccn", f"funções com CCN > {LIMITE_CCN}", "var(--ruim)"),
        ("acima_linhas", f"funções > {LIMITE_LINHAS} linhas", "var(--aviso)"),
        ("ccn_max", "maior CCN", "var(--acento2)"),
    ]) + svg_linhas(historico, [("nloc", "NLOC total", "var(--acento)")])

    solid = tabela(["Princípio", "Como está", "Direção"],
                   [[f"<b>{esc(s['principio'])}</b>", esc(s["estado"]), esc(s["direcao"])]
                    for s in registro.get("solid", [])])

    secoes = [
        ("resumo", "Resumo", resumo),
        ("fitness", "Fitness tests de arquitetura", fit_html +
         "<p class='data'>Rodam no CI pelo teste <code>arquitetura</code> do ctest "
         "(<code>python3 ferramentas/painel/gerar.py --checar</code>).</p>"),
        ("historico", "Evolução", hist),
        ("complexidade", "Complexidade ciclomática e tamanho", complexidade),
        ("god", "God functions e god classes", god),
        ("acoplamento", "Acoplamento aferente e eferente", acopl),
        ("conascencia", "Conascência", conasc),
        ("solid", "SOLID, coesão e acoplamento", solid),
        ("adr", "Decisões de arquitetura (ADRs)", tabela(["ADR", "Status", "Data"], adrs())),
        ("descobertas", "Grandes descobertas", lista_registro(registro.get("descobertas", []))),
        ("direcoes", "Direções", lista_registro(registro.get("direcoes", []))),
        ("politicas", "Políticas decididas", lista_registro(registro.get("politicas", []))),
    ]
    return pagina("Painel de arquitetura · Ovelhas Elétricas",
                  f"Gerado por <code>ferramentas/painel/gerar.py</code> · {esc(carimbo)}", secoes,
                  "Regenere com <code>python3 ferramentas/painel/gerar.py</code> depois de cada mudança relevante. "
                  "Descobertas, direções, políticas e SOLID vêm de <code>docs/painel/registro.json</code>.")


def inventario_campanha() -> list[list]:
    regioes = [("Pasto", "pasto"), ("Estação", "estacao"), ("Oficina", "oficina"), ("Arquivo", "arquivo"),
               ("Subsolo", "subsolo"), ("Farol", "farol")]
    linhas = []
    for nome, base in regioes:
        n = 0
        for sufixo in ("", "_ecos"):
            p = SRC / "campanha" / f"{base}{sufixo}.cpp"
            if p.exists():
                n += p.read_text(encoding="utf-8").count("Missao {")
        linhas.append([nome, n])
    return linhas


def gerar_ovelhas(m: dict, fit: list[dict], registro: dict, historico: list[dict], carimbo: str) -> str:
    ov = registro.get("ovelhas", {})
    tags = git("tag", "--sort=-creatordate").splitlines()
    branches = [b.strip().replace("origin/", "") for b in git("branch", "-r").splitlines()
                if "->" not in b]
    commits_total = git("rev-list", "--count", "HEAD") or "?"
    ultimos = git("log", "-12", "--format=%h\x1f%ad\x1f%s", "--date=short").splitlines()

    semanas = Counter()
    for d in git("log", "--since=16 weeks ago", "--format=%ad", "--date=short").splitlines():
        try:
            ano, sem, _ = dt.date.fromisoformat(d).isocalendar()
            semanas[f"{ano}-S{sem:02d}"] += 1
        except ValueError:
            pass

    formatos = sorted(set(re.findall(r'"(ovelhas-\d+)"', (SRC / "motor" / "formato.cpp").read_text(encoding="utf-8"))),
                      key=lambda s: int(s.split("-")[1]))
    testes_ctest = re.findall(r"add_test\(NAME\s+(\w+)", (RAIZ / "CMakeLists.txt").read_text(encoding="utf-8"))

    r = resumo_numerico(m, fit)
    topo = kpis([
        (ov.get("versao", tags[0] if tags else "?"), "versão atual", ""),
        (str(len(tags)), "tags publicadas", ""),
        (commits_total, "commits na branch", ""),
        (formatos[-1] if formatos else "?", "formato de save mais novo", ""),
        (str(len(testes_ctest)), "testes no ctest", ""),
        (f"{r['fitness_ok']}/{r['fitness_total']}", "fitness tests", "ok" if r["fitness_ok"] == r["fitness_total"] else "falha"),
    ])

    conteudo = (
        tabela(["Item", "Quantidade"], [[esc(k), esc(v)] for k, v in ov.get("conteudo", {}).items()], {1})
        + "<h3>Desafios declarados por região (contagem de <code>Missao {</code> no código)</h3>"
        + svg_barras([(n, q) for n, q in inventario_campanha()], cor="var(--bom)")
    )

    trabalho = tabela(["Item", "Estado", "Onde"],
                      [[esc(t["titulo"]), f"<span class='selo'>{esc(t['estado'])}</span>", esc(t.get("onde", ""))]
                       for t in ov.get("trabalho", [])])

    repo = (
        "<div class='grade2'><div><h3>Tags</h3><ul class='limpa'>"
        + "".join(f"<li><code>{esc(t)}</code></li>" for t in tags[:12])
        + "</ul></div><div><h3>Branches remotas</h3><ul class='limpa'>"
        + "".join(f"<li><code>{esc(b)}</code></li>" for b in branches)
        + "</ul></div></div><h3>Commits por semana (16 semanas)</h3>"
        + svg_barras(sorted(semanas.items()), cor="var(--acento)")
        + "<h3>Últimos commits</h3>"
        + tabela(["Commit", "Data", "Mensagem"],
                 [[f"<code>{esc(c.split(chr(31))[0])}</code>", f"<span class='data'>{esc(c.split(chr(31))[1])}</span>",
                   esc(c.split(chr(31))[2])] for c in ultimos if c.count(chr(31)) == 2])
    )

    secoes = [
        ("resumo", "Resumo", topo),
        ("trabalho", "Trabalho em andamento", trabalho),
        ("pendencias", "Pendências", lista_registro(ov.get("pendencias", []))),
        ("conteudo", "Conteúdo do jogo", conteudo),
        ("plataformas", "Plataformas e releases", lista_registro(ov.get("plataformas", []))),
        ("repo", "Repositório", repo),
        ("saves", "Formatos de save", "<p>" + " → ".join(f"<code>{esc(f)}</code>" for f in formatos) +
         "</p><p class='data'>Política: todo save antigo continua abrindo.</p>"),
        ("testes", "Testes registrados no ctest", "<ul class='limpa'>" +
         "".join(f"<li><code>{esc(t)}</code></li>" for t in testes_ctest) + "</ul>"),
        ("diario", "Diário de bordo", lista_registro(ov.get("diario", []))),
    ]
    return pagina("Ovelhas Elétricas · progresso",
                  f"Estado do jogo, do trabalho e das pendências · {esc(carimbo)} · "
                  "<a href='arquitetura.html'>painel de arquitetura</a>", secoes,
                  "Conteúdo manual em <code>docs/painel/registro.json</code> (chave <code>ovelhas</code>); "
                  "o resto é lido do repositório a cada geração.")


# --------------------------------------------------------------------------- principal

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--checar", action="store_true", help="só roda os fitness tests")
    ap.add_argument("--apertar-catraca", action="store_true", help="baixa a catraca para os valores atuais")
    ap.add_argument("--criar-catraca", action="store_true", help="cria a catraca do zero (só na primeira vez)")
    args = ap.parse_args()

    m = calcular()

    if args.criar_catraca or args.apertar_catraca:
        atuais = excessos(m)
        antiga = json.loads(CATRACA.read_text(encoding="utf-8")) if CATRACA.exists() else {}
        nova = {}
        for regra, itens in atuais.items():
            base = antiga.get(regra, {})
            nova[regra] = {k: (v if args.criar_catraca or k not in base else min(v, base[k]))
                           for k, v in sorted(itens.items()) if args.criar_catraca or k in base}
        CATRACA.write_text(json.dumps(nova, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(f"catraca gravada em {CATRACA.relative_to(RAIZ)}")
        return 0

    fit = fitness(m)
    if args.checar:
        falhas = [t for t in fit if not t["ok"]]
        for t in fit:
            print(("ok    " if t["ok"] else "FALHA ") + t["nome"])
            for d in t["detalhes"]:
                print("      " + d)
        return 1 if falhas else 0

    registro = json.loads(REGISTRO.read_text(encoding="utf-8")) if REGISTRO.exists() else {}
    historico = json.loads(HISTORICO.read_text(encoding="utf-8")) if HISTORICO.exists() else []
    commit = git("rev-parse", "--short", "HEAD") or "sem-git"
    hoje = dt.date.today().isoformat()
    ponto = {"data": hoje, "commit": commit, **resumo_numerico(m, fit)}
    historico = [h for h in historico if h.get("commit") != commit] + [ponto]  # um ponto por commit
    HISTORICO.write_text(json.dumps(historico, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")

    carimbo = f"{hoje} · commit {commit}"
    (PAINEL / "arquitetura.html").write_text(gerar_arquitetura(m, fit, registro, historico, carimbo), encoding="utf-8")
    (PAINEL / "ovelhas.html").write_text(gerar_ovelhas(m, fit, registro, historico, carimbo), encoding="utf-8")
    print(f"painel gerado em {PAINEL.relative_to(RAIZ)}: arquitetura.html e ovelhas.html")
    return 0


if __name__ == "__main__":
    sys.exit(main())
