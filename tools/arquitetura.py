#!/usr/bin/env python3
"""Painel de arquitetura das Ovelhas Elétricas.

Mede o código C++ (e o Kotlin do Android, quando existir) sem dependências externas:
complexidade ciclomática e tamanho por função, acoplamento aferente/eferente e
instabilidade por módulo, ciclos e violações de camada (ADR 0003), classes e
arquivos grandes, e sinais de conascência. Gera docs/arquitetura.html e
docs/arquitetura.json.

    python3 tools/arquitetura.py              # gera o painel
    python3 tools/arquitetura.py --verificar  # fitness tests (sai com 1 se algum falhar)
"""
from __future__ import annotations

import argparse
import datetime as dt
import html
import json
import re
import sys
from collections import Counter, defaultdict
from dataclasses import asdict, dataclass, field
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
SRC = RAIZ / "src"
ANDROID = RAIZ / "android"
LIMITES = RAIZ / "tools" / "arquitetura-limites.json"
HISTORICO = RAIZ / "docs" / "arquitetura-historico.json"
SAIDA_HTML = RAIZ / "docs" / "arquitetura.html"
SAIDA_JSON = RAIZ / "docs" / "arquitetura.json"

# ADR 0003: cada módulo só pode incluir os listados (além de si mesmo).
# nucleo é o núcleo compartilhado (só cabeçalhos, só a biblioteca padrão): modelo da
# missão, léxico SQL, resposta, limites e interrupção. Todos podem usá-lo.
BASE = {"nucleo"}
CAMADAS = {
    "nucleo": set(),
    "i18n": BASE,
    "campanha": BASE | {"i18n"},
    "sql": BASE | {"i18n"},
    "terminal": BASE | {"i18n"},
    "motor": BASE | {"i18n", "campanha", "sql"},
    "jogo": BASE | {"i18n", "campanha", "sql", "terminal", "motor", "app"},
    "app": BASE | {"i18n", "campanha", "sql", "terminal", "motor", "jogo"},
}
ORDEM_CAMADAS = [["nucleo"], ["i18n"], ["campanha", "sql", "terminal"], ["motor"], ["jogo"], ["app"]]

# Limites para entrar no radar; acima deles a função é tratada como "god function".
LIMITE_LINHAS = 80
LIMITE_CC = 20
LIMITE_PARAMETROS = 5
LIMITE_ARQUIVO = 900
# Funções longas de CC baixa são tabelas de conteúdo (falas, fichas, missões), não lógica.
CC_MINIMA_PARA_TAMANHO = 6


def eh_god_function(linhas: int, cc: int) -> bool:
    return cc > LIMITE_CC or (linhas > LIMITE_LINHAS and cc >= CC_MINIMA_PARA_TAMANHO)

PALAVRAS_DECISAO_CPP = re.compile(r"\b(if|for|while|case|catch)\b|&&|\|\||\?")
PALAVRAS_DECISAO_KT = re.compile(r"\b(if|for|while|catch)\b|&&|\|\||\?:|->")
NAO_FUNCAO = {"if", "for", "while", "switch", "catch", "return", "sizeof", "decltype", "alignof",
              "static_assert", "noexcept", "requires", "else", "do", "try"}


@dataclass
class Funcao:
    nome: str
    arquivo: str
    linha: int
    linhas: int
    cc: int
    parametros: int
    linguagem: str = "C++"

    @property
    def chave(self) -> str:
        return f"{self.arquivo}::{self.nome}"


@dataclass
class Classe:
    nome: str
    arquivo: str
    linha: int
    linhas: int
    metodos: int
    campos: int


@dataclass
class Modulo:
    nome: str
    arquivos: int = 0
    linhas: int = 0
    ca: int = 0
    ce: int = 0
    dependencias: dict = field(default_factory=dict)

    @property
    def instabilidade(self) -> float:
        total = self.ca + self.ce
        return round(self.ce / total, 2) if total else 0.0


# ---------------------------------------------------------------- leitura

def limpar_cpp(texto: str) -> str:
    """Troca comentários e literais por espaços, preservando quebras de linha."""
    saida, i, n = [], 0, len(texto)
    while i < n:
        c = texto[i]
        if texto.startswith("//", i):
            fim = texto.find("\n", i)
            fim = n if fim < 0 else fim
            saida.append(" " * (fim - i)); i = fim
        elif texto.startswith("/*", i):
            fim = texto.find("*/", i + 2)
            fim = n if fim < 0 else fim + 2
            saida.append(re.sub(r"[^\n]", " ", texto[i:fim])); i = fim
        elif c == "R" and texto.startswith('R"', i):
            m = re.match(r'R"([^(\s]*)\(', texto[i:])
            if not m:
                saida.append(c); i += 1; continue
            fecho = ")" + m.group(1) + '"'
            fim = texto.find(fecho, i + m.end())
            fim = n if fim < 0 else fim + len(fecho)
            saida.append('""' + re.sub(r"[^\n]", " ", texto[i + 2:fim])); i = fim
        elif c in "\"'":
            j = i + 1
            while j < n and texto[j] != c:
                j += 2 if texto[j] == "\\" else 1
            saida.append(c + re.sub(r"[^\n]", " ", texto[i + 1:j]) + c); i = j + 1
        else:
            saida.append(c); i += 1
    return "".join(saida)


def literais(texto: str) -> list[str]:
    return re.findall(r'"((?:[^"\\\n]|\\.){12,})"', texto)


def contar_parametros(assinatura: str) -> int:
    dentro = assinatura[assinatura.find("(") + 1:assinatura.rfind(")")].strip()
    if not dentro or dentro == "void":
        return 0
    nivel, total = 0, 1
    for c in dentro:
        if c in "(<[{":
            nivel += 1
        elif c in ")>]}":
            nivel -= 1
        elif c == "," and nivel == 0:
            total += 1
    return total


def cabecalho_do_bloco(texto: str, abre: int) -> str:
    inicio = max(texto.rfind(";", 0, abre), texto.rfind("}", 0, abre), texto.rfind("{", 0, abre)) + 1
    return texto[inicio:abre].strip()


def tipo_do_bloco(cabecalho: str) -> tuple[str, str]:
    """Classifica o bloco: namespace, classe, funcao ou outro, com o nome."""
    plano = re.sub(r"\s+", " ", cabecalho)
    if re.search(r"\bnamespace\b", plano) and "(" not in plano:
        return "namespace", ""
    m = re.search(r"\b(class|struct|union)\s+(\w+)[^()]*$", plano)
    if m and not plano.rstrip().endswith(")") and "=" not in plano:
        return "classe", m.group(2)
    if re.search(r"\benum\b", plano):
        return "outro", ""
    sem_cauda = re.sub(r"(\b(const|noexcept|override|final|mutable)\b|->\s*[\w:<>,\s*&]+)\s*$", "", plano).strip()
    sem_cauda = re.sub(r"(\b(const|noexcept|override|final|mutable)\b\s*)+$", "", sem_cauda).strip()
    if sem_cauda.endswith(")"):
        nivel, k = 0, len(sem_cauda) - 1
        while k >= 0:
            if sem_cauda[k] == ")":
                nivel += 1
            elif sem_cauda[k] == "(":
                nivel -= 1
                if nivel == 0:
                    break
            k -= 1
        antes = sem_cauda[:k].rstrip()
        if antes.endswith("]"):
            return "funcao", "lambda"
        m = re.search(r"([~\w:]+(?:<[^<>]*>)?|operator\s*\S+)\s*$", antes)
        if m:
            nome = m.group(1).split("<")[0]
            if nome.split("::")[-1] not in NAO_FUNCAO and not re.match(r"^\d", nome):
                # Um ")" de inicialização ({...} depois de chamada) tem "=" antes do nome.
                if not re.search(r"=\s*[\w:]*$", antes[:m.start()]):
                    return "funcao", nome
    return "outro", ""


def analisar_cpp(caminho: Path, rel: str, texto: str) -> tuple[list[Funcao], list[Classe]]:
    limpo = limpar_cpp(texto)
    funcoes, classes = [], []
    pilha: list[tuple[str, str, int, int]] = []  # tipo, nome, posição, linha
    em_funcao = 0
    linha_de = [0] * (len(limpo) + 1)
    atual = 1
    for i, c in enumerate(limpo):
        linha_de[i] = atual
        if c == "\n":
            atual += 1
    for i, c in enumerate(limpo):
        if c == "{":
            if em_funcao:
                pilha.append(("outro", "", i, linha_de[i]))
                continue
            cab = cabecalho_do_bloco(limpo, i)
            tipo, nome = tipo_do_bloco(cab)
            if tipo == "funcao":
                if nome == "lambda":
                    nome = f"lambda@{linha_de[i]}"
                dono = next((n for t, n, _, _ in reversed(pilha) if t == "classe"), "")
                if dono and "::" not in nome:
                    nome = f"{dono}::{nome}"
                em_funcao += 1
                pilha.append(("funcao", nome + "|" + cab, i, linha_de[i]))
            else:
                pilha.append((tipo, nome, i, linha_de[i]))
        elif c == "}" and pilha:
            tipo, nome, inicio, linha = pilha.pop()
            if tipo == "funcao":
                em_funcao -= 1
                nome, cab = nome.split("|", 1)
                corpo = limpo[inicio:i]
                cc = 1 + len(PALAVRAS_DECISAO_CPP.findall(corpo))
                funcoes.append(Funcao(nome, rel, linha, linha_de[i] - linha + 1, cc, contar_parametros(cab)))
            elif tipo == "classe":
                corpo = limpo[inicio + 1:i]
                raso = re.sub(r"\{[^{}]*\}", ";", corpo)
                while re.search(r"\{[^{}]*\}", raso):
                    raso = re.sub(r"\{[^{}]*\}", ";", raso)
                declaracoes = [d.strip() for d in raso.split(";") if d.strip()]
                metodos = sum(1 for d in declaracoes if "(" in d and not d.startswith(("using", "friend")))
                campos = sum(1 for d in declaracoes if "(" not in d and not d.startswith(("using", "public", "private",
                                                                                            "protected", "friend", "static constexpr")))
                classes.append(Classe(nome, rel, linha, linha_de[i] - linha + 1, metodos, campos))
    return funcoes, classes


def analisar_kotlin(rel: str, texto: str) -> tuple[list[Funcao], list[Classe]]:
    limpo = limpar_cpp(texto.replace('"""', '"'))
    funcoes, classes = [], []
    for m in re.finditer(r"\bfun\s+(?:<[^>]*>\s*)?(?:[\w.]+\.)?(\w+)\s*\(", limpo):
        abre = limpo.find("{", m.end())
        igual = limpo.find("=", m.end())
        if abre < 0 or (0 <= igual < abre and "\n" not in limpo[m.end():igual]):
            continue
        nivel, j = 0, abre
        while j < len(limpo):
            if limpo[j] == "{":
                nivel += 1
            elif limpo[j] == "}":
                nivel -= 1
                if nivel == 0:
                    break
            j += 1
        corpo = limpo[abre:j]
        linha = limpo.count("\n", 0, m.start()) + 1
        cab = limpo[m.start():abre]
        funcoes.append(Funcao(m.group(1), rel, linha, corpo.count("\n") + 1,
                              1 + len(PALAVRAS_DECISAO_KT.findall(corpo)), contar_parametros(cab), "Kotlin"))
    for m in re.finditer(r"\b(?:class|object)\s+(\w+)[^{\n]*\{", limpo):
        abre, nivel, j = m.end() - 1, 0, m.end() - 1
        while j < len(limpo):
            nivel += {"{": 1, "}": -1}.get(limpo[j], 0)
            if nivel == 0:
                break
            j += 1
        corpo = limpo[abre:j]
        linha = limpo.count("\n", 0, m.start()) + 1
        raso = corpo[1:]
        while re.search(r"\{[^{}]*\}", raso):
            raso = re.sub(r"\{[^{}]*\}", ";", raso)
        campos = len(re.findall(r"^\s*(?:(?:private|internal|protected|lateinit|override|@Volatile)\s+)*(?:val|var)\s", raso, re.M))
        classes.append(Classe(m.group(1), rel, linha, corpo.count("\n") + 1,
                              len(re.findall(r"\bfun\s", corpo)), campos))
    return funcoes, classes


def modulo_de(rel: str) -> str:
    partes = Path(rel).parts
    return partes[1] if len(partes) > 2 and partes[0] == "src" else "app"


def modulo_do_include(inc: str) -> str:
    return inc.split("/")[0] if "/" in inc else "app"


# ---------------------------------------------------------------- medição

def medir() -> dict:
    funcoes: list[Funcao] = []
    classes: list[Classe] = []
    modulos: dict[str, Modulo] = {}
    arquivos = []
    deps_arquivo: dict[str, set[str]] = defaultdict(set)
    literais_por_arquivo: dict[str, set[str]] = {}
    for caminho in sorted(SRC.rglob("*")):
        if caminho.suffix not in {".cpp", ".hpp"}:
            continue
        rel = caminho.relative_to(RAIZ).as_posix()
        texto = caminho.read_text(encoding="utf-8", errors="replace")
        mod = modulo_de(rel)
        modulos.setdefault(mod, Modulo(mod))
        modulos[mod].arquivos += 1
        n = texto.count("\n") + 1
        modulos[mod].linhas += n
        arquivos.append({"arquivo": rel, "linhas": n, "modulo": mod})
        for inc in re.findall(r'^\s*#include\s+"([^"]+)"', texto, re.M):
            alvo = modulo_do_include(inc)
            deps_arquivo[rel].add(inc)
            if alvo != mod:
                modulos[mod].dependencias[alvo] = modulos[mod].dependencias.get(alvo, 0) + 1
        if caminho.suffix == ".cpp" or True:
            f, c = analisar_cpp(caminho, rel, texto)
            funcoes += f
            classes += c
        literais_por_arquivo[rel] = set(literais(texto))
    if ANDROID.exists():
        for caminho in sorted(ANDROID.rglob("*.kt")):
            if "/test/" in caminho.as_posix():
                continue
            rel = caminho.relative_to(RAIZ).as_posix()
            texto = caminho.read_text(encoding="utf-8", errors="replace")
            arquivos.append({"arquivo": rel, "linhas": texto.count("\n") + 1, "modulo": "android"})
            f, c = analisar_kotlin(rel, texto)
            funcoes += f
            classes += c

    # Acoplamento por módulo: Ce = módulos de que depende; Ca = módulos que dependem dele.
    for mod in modulos.values():
        mod.ce = len(mod.dependencias)
    for mod in modulos.values():
        for alvo in mod.dependencias:
            if alvo in modulos:
                modulos[alvo].ca += 1

    violacoes = []
    for mod in modulos.values():
        permitidos = CAMADAS.get(mod.nome, set())
        for alvo, vezes in sorted(mod.dependencias.items()):
            if alvo not in permitidos:
                exemplos = sorted(a for a, incs in deps_arquivo.items() if modulo_de(a) == mod.nome
                                  and any(modulo_do_include(i) == alvo for i in incs))[:4]
                violacoes.append({"de": mod.nome, "para": alvo, "inclusoes": vezes, "exemplos": exemplos})

    ciclos = []
    grafo = {m.nome: set(m.dependencias) for m in modulos.values()}
    for a in grafo:
        for b in grafo[a]:
            if a < b and a in grafo.get(b, set()):
                ciclos.append([a, b])

    # Acoplamento por arquivo (cabeçalhos): fan-in/fan-out.
    fan_in: Counter = Counter()
    for incs in deps_arquivo.values():
        for inc in incs:
            fan_in["src/" + inc] += 1
    arquivos_acoplamento = sorted(
        ({"arquivo": a["arquivo"], "ca": fan_in.get(a["arquivo"], 0), "ce": len(deps_arquivo.get(a["arquivo"], ()))}
         for a in arquivos if a["arquivo"].startswith("src/")),
        key=lambda x: -(x["ca"] + x["ce"]))[:15]

    # Conascência de valor/significado: o mesmo literal longo repetido em módulos diferentes.
    onde: dict[str, set[str]] = defaultdict(set)
    for arq, lits in literais_por_arquivo.items():
        for lit in lits:
            onde[lit].add(arq)
    conascencia_valor = sorted(
        ({"literal": lit, "arquivos": sorted(arqs)} for lit, arqs in onde.items()
         if len({modulo_de(a) for a in arqs}) >= 2 and not lit.startswith(("\\n", " ")) and "%" not in lit),
        key=lambda x: -len(x["arquivos"]))[:15]
    conascencia_posicao = sorted((f for f in funcoes if f.parametros >= LIMITE_PARAMETROS and not f.nome.startswith("lambda")),
                                 key=lambda f: -f.parametros)[:15]

    nomes_repetidos = Counter(f.chave for f in funcoes)
    vistos: Counter = Counter()
    for f in funcoes:
        if nomes_repetidos[f.chave] > 1:
            vistos[f.chave] += 1
            f.nome = f"{f.nome}#{vistos[f.chave]}"

    cpp = [f for f in funcoes if f.linguagem == "C++"]
    total_linhas = sum(a["linhas"] for a in arquivos if a["arquivo"].startswith("src/"))
    return {
        "gerado_em": dt.datetime.now().strftime("%Y-%m-%d %H:%M"),
        "resumo": {
            "arquivos_cpp": sum(1 for a in arquivos if a["arquivo"].startswith("src/")),
            "linhas_cpp": total_linhas,
            "funcoes_cpp": len(cpp),
            "cc_media": round(sum(f.cc for f in cpp) / max(len(cpp), 1), 2),
            "god_functions": sum(1 for f in funcoes if eh_god_function(f.linhas, f.cc)),
            "violacoes_camada": len(violacoes),
            "ciclos": len(ciclos),
            "linhas_kotlin": sum(a["linhas"] for a in arquivos if a["modulo"] == "android"),
        },
        "funcoes": [asdict(f) | {"chave": f.chave} for f in funcoes],
        "classes": [asdict(c) for c in classes],
        "arquivos": arquivos,
        "modulos": [asdict(m) | {"instabilidade": m.instabilidade} for m in modulos.values()],
        "violacoes": violacoes,
        "ciclos": ciclos,
        "acoplamento_arquivos": arquivos_acoplamento,
        "conascencia_valor": conascencia_valor,
        "conascencia_posicao": [asdict(f) for f in conascencia_posicao],
    }


# ---------------------------------------------------------------- fitness tests

def fitness(m: dict, limites: dict) -> list[dict]:
    """Regras de arquitetura. As funções e arquivos já grandes ficam numa catraca:
    podem diminuir, nunca crescer, e nenhum novo pode passar do limite."""
    resultados = []

    def regra(nome, ok, detalhe):
        resultados.append({"regra": nome, "ok": ok, "detalhe": detalhe})

    regra("Camadas do ADR 0003", not m["violacoes"],
          "; ".join(f"{v['de']} → {v['para']} ({', '.join(v['exemplos'])})" for v in m["violacoes"]) or "nenhuma inclusão no sentido proibido")
    regra("Sem ciclos entre módulos", not m["ciclos"],
          "; ".join(" ↔ ".join(c) for c in m["ciclos"]) or "grafo de módulos acíclico")
    catraca = limites.get("funcoes", {})
    estouros = []
    for f in m["funcoes"]:
        grande = eh_god_function(f["linhas"], f["cc"])
        teto = catraca.get(f["chave"])
        if teto:
            if f["linhas"] > teto["linhas"] or f["cc"] > teto["cc"]:
                estouros.append(f"{f['chave']} cresceu para {f['linhas']} linhas / CC {f['cc']} (teto {teto['linhas']} / {teto['cc']})")
        elif grande:
            estouros.append(f"{f['chave']} nova acima do limite: {f['linhas']} linhas / CC {f['cc']}")
    regra(f"God functions na catraca (≤{LIMITE_LINHAS} linhas e CC ≤{LIMITE_CC} para código novo)", not estouros,
          "; ".join(estouros[:8]) or f"{len(catraca)} funções antigas na catraca, nenhuma cresceu")
    teto_arquivos = limites.get("arquivos", {})
    grandes = [a for a in m["arquivos"] if a["linhas"] > max(LIMITE_ARQUIVO, teto_arquivos.get(a["arquivo"], 0))]
    regra(f"Arquivos até {LIMITE_ARQUIVO} linhas (ou o teto da catraca)", not grandes,
          "; ".join(f"{a['arquivo']}: {a['linhas']}" for a in grandes) or "nenhum arquivo acima do limite")
    return resultados


def catraca_atual(m: dict) -> dict:
    return {
        "funcoes": {f["chave"]: {"linhas": f["linhas"], "cc": f["cc"]} for f in m["funcoes"]
                    if eh_god_function(f["linhas"], f["cc"])},
        "arquivos": {a["arquivo"]: a["linhas"] for a in m["arquivos"] if a["linhas"] > LIMITE_ARQUIVO},
    }


# ---------------------------------------------------------------- HTML

def esc(x) -> str:
    return html.escape(str(x))


def barras(itens: list[tuple[str, float, str]], maximo: float, cor: str, limite: float | None = None) -> str:
    altura = 22 * len(itens) + 10
    partes = [f'<svg viewBox="0 0 760 {altura}" class="grafico" role="img">']
    for k, (rotulo, valor, dica) in enumerate(itens):
        y = 5 + 22 * k
        largura = 0 if not maximo else 430 * valor / maximo
        partes.append(f'<text x="318" y="{y + 15}" text-anchor="end" class="rot">{esc(rotulo[:52])}</text>'
                      f'<rect x="325" y="{y + 3}" width="{largura:.1f}" height="15" rx="3" fill="{cor}"><title>{esc(dica)}</title></rect>'
                      f'<text x="{330 + largura:.1f}" y="{y + 15}" class="val">{valor:g}</text>')
    if limite and maximo:
        x = 325 + 430 * limite / maximo
        partes.append(f'<line x1="{x:.1f}" y1="0" x2="{x:.1f}" y2="{altura}" class="limite"/>')
    partes.append("</svg>")
    return "".join(partes)


def histograma(valores: list[int], faixas: list[tuple[int, int]], cor: str) -> str:
    contagem = [sum(1 for v in valores if a <= v <= b) for a, b in faixas]
    maximo = max(contagem) or 1
    partes = ['<svg viewBox="0 0 520 170" class="grafico" role="img">']
    largura = 480 / len(faixas)
    for k, ((a, b), n) in enumerate(zip(faixas, contagem)):
        h = 120 * n / maximo
        x = 30 + k * largura
        rotulo = f"{a}+" if b >= 10**6 else (f"{a}" if a == b else f"{a}–{b}")
        partes.append(f'<rect x="{x + 4:.1f}" y="{135 - h:.1f}" width="{largura - 8:.1f}" height="{h:.1f}" rx="3" fill="{cor}"/>'
                      f'<text x="{x + largura / 2:.1f}" y="{130 - h:.1f}" text-anchor="middle" class="val">{n}</text>'
                      f'<text x="{x + largura / 2:.1f}" y="155" text-anchor="middle" class="rot">{rotulo}</text>')
    partes.append("</svg>")
    return "".join(partes)


def diagrama_camadas(m: dict) -> str:
    pos = {}
    partes = ['<svg viewBox="0 0 760 390" class="grafico" role="img"><defs><marker id="seta" viewBox="0 0 10 10" refX="9" refY="5" '
              'markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" class="ponta"/></marker></defs>']
    mods = {x["nome"]: x for x in m["modulos"]}
    for nivel, grupo in enumerate(reversed(ORDEM_CAMADAS)):
        y = 20 + nivel * 62
        for k, nome in enumerate(grupo):
            x = 380 + (k - (len(grupo) - 1) / 2) * 220
            pos[nome] = (x, y)
    violadas = {(v["de"], v["para"]) for v in m["violacoes"]}
    for mod in m["modulos"]:
        for alvo in mod["dependencias"]:
            if mod["nome"] in pos and alvo in pos:
                (x1, y1), (x2, y2) = pos[mod["nome"]], pos[alvo]
                classe = "aresta ruim" if (mod["nome"], alvo) in violadas else "aresta"
                partes.append(f'<line x1="{x1:.0f}" y1="{y1 + 34}" x2="{x2:.0f}" y2="{y2}" class="{classe}" marker-end="url(#seta)"/>')
    for nome, (x, y) in pos.items():
        info = mods.get(nome, {"linhas": 0, "instabilidade": 0, "ca": 0, "ce": 0})
        partes.append(f'<rect x="{x - 90:.0f}" y="{y}" width="180" height="34" rx="8" class="caixa"/>'
                      f'<text x="{x:.0f}" y="{y + 15}" text-anchor="middle" class="nome">{esc(nome)}</text>'
                      f'<text x="{x:.0f}" y="{y + 28}" text-anchor="middle" class="rot">{info["linhas"]} linhas · I={info["instabilidade"]} · Ca {info["ca"]} / Ce {info["ce"]}</text>')
    partes.append("</svg>")
    return "".join(partes)


def tendencia(historico: list[dict], chave: str, cor: str) -> str:
    pontos = [h["resumo"].get(chave, 0) for h in historico][-30:]
    if len(pontos) < 2:
        return '<span class="mudo">sem histórico ainda</span>'
    maior, menor = max(pontos), min(pontos)
    faixa = (maior - menor) or 1
    coords = " ".join(f"{10 + k * 180 / (len(pontos) - 1):.1f},{40 - 30 * (v - menor) / faixa:.1f}" for k, v in enumerate(pontos))
    return f'<svg viewBox="0 0 200 50" class="mini"><polyline points="{coords}" fill="none" stroke="{cor}" stroke-width="2"/></svg>'


def gerar_html(m: dict, resultados: list[dict], historico: list[dict]) -> str:
    r = m["resumo"]
    funcoes = m["funcoes"]
    top_cc = sorted(funcoes, key=lambda f: -f["cc"])[:15]
    top_linhas = sorted((f for f in funcoes if f["cc"] >= CC_MINIMA_PARA_TAMANHO), key=lambda f: -f["linhas"])[:15]
    classes = sorted(m["classes"], key=lambda c: -(c["metodos"] * 3 + c["linhas"] / 20))[:12]
    arquivos = sorted(m["arquivos"], key=lambda a: -a["linhas"])[:12]
    ok = sum(1 for x in resultados if x["ok"])
    cards = [
        ("Linhas C++", r["linhas_cpp"], "linhas_cpp", "#5b8def"),
        ("Funções C++", r["funcoes_cpp"], "funcoes_cpp", "#5b8def"),
        ("CC média", r["cc_media"], "cc_media", "#e0a030"),
        ("God functions", r["god_functions"], "god_functions", "#e05050"),
        ("Violações de camada", r["violacoes_camada"], "violacoes_camada", "#e05050"),
        ("Linhas Kotlin", r["linhas_kotlin"], "linhas_kotlin", "#40b080"),
    ]
    cards_html = "".join(f'<div class="card"><div class="num">{esc(v)}</div><div class="leg">{esc(t)}</div>{tendencia(historico, k, c)}</div>'
                         for t, v, k, c in cards)
    fit = "".join(f'<tr class="{"ok" if x["ok"] else "falha"}"><td>{"✔" if x["ok"] else "✘"}</td><td>{esc(x["regra"])}</td><td>{esc(x["detalhe"])}</td></tr>'
                  for x in resultados)
    mods = "".join(f'<tr><td>{esc(x["nome"])}</td><td>{x["arquivos"]}</td><td>{x["linhas"]}</td><td>{x["ca"]}</td><td>{x["ce"]}</td>'
                   f'<td><div class="medidor"><span style="width:{x["instabilidade"] * 100:.0f}%"></span></div>{x["instabilidade"]}</td>'
                   f'<td>{esc(", ".join(f"{k} ({v})" for k, v in sorted(x["dependencias"].items())))}</td></tr>'
                   for x in sorted(m["modulos"], key=lambda x: x["instabilidade"]))
    arq_acop = "".join(f'<tr><td>{esc(a["arquivo"])}</td><td>{a["ca"]}</td><td>{a["ce"]}</td></tr>' for a in m["acoplamento_arquivos"])
    cls = "".join(f'<tr><td>{esc(c["nome"])}</td><td>{esc(c["arquivo"])}:{c["linha"]}</td><td>{c["linhas"]}</td><td>{c["metodos"]}</td><td>{c["campos"]}</td></tr>' for c in classes)
    arqs = barras([(a["arquivo"], a["linhas"], a["modulo"]) for a in arquivos], arquivos[0]["linhas"] if arquivos else 1, "#8a7bd8", LIMITE_ARQUIVO)
    pos = "".join(f'<tr><td>{esc(f["nome"])}</td><td>{esc(f["arquivo"])}:{f["linha"]}</td><td>{f["parametros"]}</td></tr>' for f in m["conascencia_posicao"])
    val = "".join(f'<tr><td><code>{esc(c["literal"][:70])}</code></td><td>{len(c["arquivos"])}</td><td>{esc(", ".join(c["arquivos"][:4]))}</td></tr>' for c in m["conascencia_valor"])
    todas = "".join(f'<tr data-busca="{esc((f["nome"] + " " + f["arquivo"]).lower())}"><td>{esc(f["nome"])}</td><td>{esc(f["arquivo"])}:{f["linha"]}</td>'
                    f'<td>{f["linhas"]}</td><td>{f["cc"]}</td><td>{f["parametros"]}</td><td>{f["linguagem"]}</td></tr>'
                    for f in sorted(funcoes, key=lambda f: -(f["cc"] * 4 + f["linhas"])))
    adrs = sorted((RAIZ / "docs" / "adr").glob("0*.md"))
    adr_html = "".join(f'<li><a href="adr/{a.name}">{esc(a.read_text(encoding="utf-8").splitlines()[0].lstrip("# "))}</a></li>' for a in adrs if not a.name.startswith("0000"))
    return f"""<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Ovelhas Elétricas · painel de arquitetura</title>
<style>
:root {{ --fundo:#0f1220; --painel:#181c2f; --texto:#e6e8f2; --mudo:#9aa0b8; --borda:#2a3050; --ok:#40b080; --ruim:#e05050; }}
@media (prefers-color-scheme: light) {{ :root {{ --fundo:#f5f6fb; --painel:#fff; --texto:#1b1e2c; --mudo:#5f6680; --borda:#dde0ee; }} }}
* {{ box-sizing:border-box }} body {{ margin:0; font:15px/1.5 system-ui,sans-serif; background:var(--fundo); color:var(--texto) }}
main {{ max-width:1100px; margin:0 auto; padding:28px 20px 60px }} h1 {{ margin:0 0 4px; font-size:26px }} h2 {{ margin:34px 0 10px; font-size:19px }}
.mudo, .sub {{ color:var(--mudo) }} section {{ background:var(--painel); border:1px solid var(--borda); border-radius:12px; padding:16px 18px; margin-top:16px }}
.cards {{ display:grid; grid-template-columns:repeat(auto-fit,minmax(160px,1fr)); gap:12px; margin-top:18px }}
.card {{ background:var(--painel); border:1px solid var(--borda); border-radius:12px; padding:12px 14px }} .num {{ font-size:26px; font-weight:700 }} .leg {{ color:var(--mudo); font-size:13px }}
table {{ width:100%; border-collapse:collapse; font-size:13.5px }} th, td {{ text-align:left; padding:6px 8px; border-bottom:1px solid var(--borda); vertical-align:top }}
th {{ color:var(--mudo); font-weight:600 }} tr.ok td:first-child {{ color:var(--ok); font-weight:700 }} tr.falha td {{ color:var(--ruim) }}
.grafico {{ width:100%; height:auto }} .grafico .rot {{ fill:var(--mudo); font-size:12px }} .grafico .val {{ fill:var(--texto); font-size:12px }}
.grafico .nome {{ fill:var(--texto); font-size:14px; font-weight:700 }} .caixa {{ fill:var(--fundo); stroke:var(--borda) }} .aresta {{ stroke:var(--mudo); stroke-width:1.3 }}
.aresta.ruim {{ stroke:var(--ruim); stroke-width:2.5 }} .ponta {{ fill:var(--mudo) }} .limite {{ stroke:var(--ruim); stroke-dasharray:4 4 }}
.mini {{ width:100%; height:34px }} .medidor {{ display:inline-block; width:70px; height:8px; background:var(--borda); border-radius:4px; margin-right:6px; vertical-align:middle }}
.medidor span {{ display:block; height:100%; background:#e0a030; border-radius:4px }} .duas {{ display:grid; grid-template-columns:1fr 1fr; gap:16px }}
@media (max-width:800px) {{ .duas {{ grid-template-columns:1fr }} }} input {{ width:100%; padding:8px 10px; border-radius:8px; border:1px solid var(--borda); background:var(--fundo); color:var(--texto) }}
.rolagem {{ max-height:420px; overflow:auto }} code {{ font-size:12.5px }} li {{ margin:3px 0 }}
</style></head><body><main>
<h1>Ovelhas Elétricas · painel de arquitetura</h1>
<div class="sub">Gerado por <code>tools/arquitetura.py</code> em {esc(m["gerado_em"])}. Fitness tests: <b>{ok}/{len(resultados)}</b> regras atendidas. Dados brutos em <code>arquitetura.json</code>.</div>
<div class="cards">{cards_html}</div>

<h2>Fitness tests de arquitetura</h2>
<section><table><tr><th></th><th>Regra</th><th>Resultado</th></tr>{fit}</table>
<p class="mudo">Rodam no <code>ctest</code> como <code>arquitetura</code>. Funções e arquivos que já passavam do limite ficam numa catraca (<code>tools/arquitetura-limites.json</code>): podem encolher, nunca crescer. Depois de quebrar uma god function, rode <code>python3 tools/arquitetura.py --catraca</code> para baixar o teto.</p></section>

<h2>Camadas e acoplamento entre módulos</h2>
<section>{diagrama_camadas(m)}
<p class="mudo">Seta = inclusão de cabeçalho de outro módulo. Vermelho = sentido proibido pelo ADR 0003. I = Ce/(Ca+Ce): perto de 0 é estável (muitos dependem dele), perto de 1 é instável (depende de muitos). Pelo princípio das dependências estáveis, as setas devem apontar para módulos com I menor.</p>
<table><tr><th>Módulo</th><th>Arquivos</th><th>Linhas</th><th>Ca</th><th>Ce</th><th>Instabilidade</th><th>Depende de (inclusões)</th></tr>{mods}</table></section>

<h2>Complexidade ciclomática</h2>
<section><b>Maiores CC</b> <span class="mudo">(linha tracejada = limite {LIMITE_CC})</span>
{barras([(f["nome"], f["cc"], f["arquivo"]) for f in top_cc], top_cc[0]["cc"] if top_cc else 1, "#e0a030", LIMITE_CC)}</section>
<section><b>Distribuição da CC (todas as funções)</b><div style="max-width:560px">{histograma([f["cc"] for f in funcoes], [(1, 1), (2, 5), (6, 10), (11, 20), (21, 40), (41, 10**7)], "#e0a030")}</div></section>

<h2>God functions (tamanho)</h2>
<section><span class="mudo">Só funções com lógica (CC ≥ {CC_MINIMA_PARA_TAMANHO}); tabelas de conteúdo longas ficam de fora.</span>{barras([(f["nome"], f["linhas"], f["arquivo"]) for f in top_linhas], top_linhas[0]["linhas"] if top_linhas else 1, "#e05050", LIMITE_LINHAS)}</section>

<h2>God classes e arquivos grandes</h2>
<div class="duas"><section><table><tr><th>Classe</th><th>Onde</th><th>Linhas</th><th>Métodos</th><th>Campos</th></tr>{cls}</table></section>
<section><b>Maiores arquivos</b>{arqs}</section></div>

<h2>Acoplamento por cabeçalho</h2>
<section><table><tr><th>Arquivo</th><th>Ca (quem inclui)</th><th>Ce (o que inclui)</th></tr>{arq_acop}</table></section>

<h2>Conascência</h2>
<div class="duas"><section><b>De posição</b> <span class="mudo">(≥{LIMITE_PARAMETROS} parâmetros: a ordem dos argumentos vira contrato; prefira um struct)</span>
<table><tr><th>Função</th><th>Onde</th><th>Parâmetros</th></tr>{pos}</table></section>
<section><b>De valor/significado</b> <span class="mudo">(o mesmo literal em módulos diferentes: mudar um exige mudar os outros)</span>
<table><tr><th>Literal</th><th>Arquivos</th><th>Exemplos</th></tr>{val}</table></section></div>

<h2>Todas as funções</h2>
<section><input id="busca" placeholder="Filtrar por nome ou arquivo…">
<div class="rolagem"><table id="todas"><tr><th>Função</th><th>Onde</th><th>Linhas</th><th>CC</th><th>Parâmetros</th><th>Linguagem</th></tr>{todas}</table></div></section>

<h2>Decisões de arquitetura (ADRs)</h2>
<section><ol>{adr_html}</ol></section>

<h2>Princípios e políticas</h2>
<section><ul>
<li><b>SRP / alta coesão:</b> cada arquivo de <code>src/jogo</code> cuida de uma cena; conteúdo fica em <code>campanha</code>, regras em <code>motor</code>, banco em <code>sql</code>.</li>
<li><b>OCP:</b> comandos de sala ficam em tabelas (ADR 0009); um comando novo é uma linha nova, não um <code>if</code> a mais.</li>
<li><b>DIP / baixo acoplamento:</b> dependências só descem nas camadas do ADR 0003; <code>motor</code> não conhece o terminal.</li>
<li><b>God functions:</b> código novo fica até {LIMITE_LINHAS} linhas e CC {LIMITE_CC}; as antigas só encolhem (catraca).</li>
<li><b>Conascência:</b> prefira conascência de nome à de posição ou de valor; com 5+ parâmetros, agrupe num struct.</li>
<li><b>Commits e PRs</b> no impessoal; o baralho Anki não entra no repositório.</li>
</ul></section>
</main>
<script>
document.getElementById('busca').addEventListener('input', e => {{
  const q = e.target.value.toLowerCase();
  for (const tr of document.querySelectorAll('#todas tr[data-busca]')) tr.style.display = tr.dataset.busca.includes(q) ? '' : 'none';
}});
</script></body></html>
"""


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--verificar", action="store_true", help="roda os fitness tests e falha se algum quebrar")
    parser.add_argument("--catraca", action="store_true", help="grava os tetos atuais em tools/arquitetura-limites.json")
    args = parser.parse_args()
    m = medir()
    if args.catraca or not LIMITES.exists():
        LIMITES.write_text(json.dumps(catraca_atual(m), indent=1, ensure_ascii=False, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
    limites = json.loads(LIMITES.read_text(encoding="utf-8"))
    resultados = fitness(m, limites)
    if args.verificar:
        for x in resultados:
            print(("ok    " if x["ok"] else "FALHA ") + x["regra"] + " · " + x["detalhe"])
        return 0 if all(x["ok"] for x in resultados) else 1
    historico = json.loads(HISTORICO.read_text(encoding="utf-8")) if HISTORICO.exists() else []
    historico.append({"data": m["gerado_em"], "resumo": m["resumo"]})
    HISTORICO.write_text(json.dumps(historico[-200:], indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    SAIDA_JSON.write_text(json.dumps(m, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    SAIDA_HTML.write_text(gerar_html(m, resultados, historico), encoding="utf-8", newline="\n")
    print(f"{SAIDA_HTML.relative_to(RAIZ)}: {m['resumo']} · fitness {sum(x['ok'] for x in resultados)}/{len(resultados)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
