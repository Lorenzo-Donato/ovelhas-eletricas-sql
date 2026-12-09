#!/usr/bin/env python3
"""Recorta os sprites brutos (pixellab) em tiras leves para o app Android.

Entrada: arte/sprites-brutos/{sheep-000,bosses/*}. Saída:
android/app/src/main/assets/sprites/<id>.png (tira horizontal de quadros do mesmo tamanho,
recortada no menor retângulo que cobre todos os quadros) e sprites.json com quadros e medidas.
O app desenha em escala inteira e sem filtro, então o pixel art não borra em nenhuma tela.

Uso: python3 ferramentas/sprites/preparar.py  (requer Pillow)
"""
import json
import sys
from pathlib import Path

from PIL import Image

RAIZ = Path(__file__).resolve().parents[2]
BRUTOS = RAIZ / "arte" / "sprites-brutos"
SAIDA = RAIZ / "android" / "app" / "src" / "main" / "assets" / "sprites"

# id no app -> (pasta relativa, animação, direção). Sem animação, usa a rotação "south".
FONTES = {
    "ovelha_leste": ("sheep-000", "Walking", "east"),
    "ovelha_sul": ("sheep-000", "Walking", "south"),
    "lobo_disfarce": ("bosses/wolf-sheep/pre-reveal", "Idle", "south"),
    "lobo": ("bosses/wolf-sheep/after-reveal", "Idle", "south"),
    "ovelha_anomala": ("bosses/anomalous-sheep", "Idle", "south"),
    "hidra": ("bosses/cartesian-hydra", "Idle", "south"),
    "cronos": ("bosses/cronos", "Idle", "south"),
    "deus_redundancia": ("bosses/god-of-redundancy", "Idle", "south"),
    "horizonte": ("bosses/horizon", "Idle", "south"),
    "leviata": ("bosses/leviathan", "Idle", "south"),
    "arquivista": ("bosses/the-archivist", "Idle", "south"),
    "deus_astronauta": ("bosses/the-astronaut-god", "Idle", "south"),
    "relojoeiro": ("bosses/the-clockmaker", "Idle", "south"),
    "pastor_corrompido": ("bosses/the-eternal-shepherd", "Idle", "south"),
    "arquivo_iris": ("bosses/the-iris-archive", "Idle", "south"),
    "tesoura_iris": ("bosses/the-iris-shears", "Idle", "south"),
    "devorador": ("bosses/the-millisecond-devourer", "Idle", "south"),
    "pastor_tres_cabecas": ("bosses/three-headed-shepherd", "Idle", "south"),
}


def personagem(pasta: Path) -> Path:
    for meta in sorted(pasta.glob("*/metadata.json")):
        return meta.parent
    raise SystemExit(f"sem metadata.json em {pasta}")


def quadros(pasta: Path, animacao: str, direcao: str) -> list[Image.Image]:
    base = personagem(pasta) / "Idle"
    anim = sorted((base / "animations" / animacao / direcao).glob("frame_*.png"))
    arquivos = anim or [base / "rotations" / f"{direcao}.png"]
    return [Image.open(a).convert("RGBA") for a in arquivos]


def tira(imagens: list[Image.Image]) -> Image.Image:
    caixas = [im.getbbox() for im in imagens if im.getbbox()]
    x0 = min(c[0] for c in caixas)
    y0 = min(c[1] for c in caixas)
    x1 = max(c[2] for c in caixas)
    y1 = max(c[3] for c in caixas)
    w, h = x1 - x0, y1 - y0
    saida = Image.new("RGBA", (w * len(imagens), h))
    for i, im in enumerate(imagens):
        saida.paste(im.crop((x0, y0, x1, y1)), (i * w, 0))
    return saida


def main() -> int:
    if not BRUTOS.is_dir():
        print(f"faltam os sprites brutos em {BRUTOS}", file=sys.stderr)
        return 1
    SAIDA.mkdir(parents=True, exist_ok=True)
    indice = {}
    for nome, (rel, animacao, direcao) in FONTES.items():
        imagens = quadros(BRUTOS / rel, animacao, direcao)
        img = tira(imagens)
        img.save(SAIDA / f"{nome}.png", optimize=True)
        indice[nome] = {"quadros": len(imagens), "largura": img.width // len(imagens), "altura": img.height}
    # O oeste bruto traz um pixel solto; o espelho do leste fica limpo e idêntico no passo.
    leste = Image.open(SAIDA / "ovelha_leste.png")
    q = indice["ovelha_leste"]
    oeste = Image.new("RGBA", leste.size)
    for i in range(q["quadros"]):
        quadro = leste.crop((i * q["largura"], 0, (i + 1) * q["largura"], q["altura"]))
        oeste.paste(quadro.transpose(Image.Transpose.FLIP_LEFT_RIGHT), (i * q["largura"], 0))
    oeste.save(SAIDA / "ovelha_oeste.png", optimize=True)
    indice["ovelha_oeste"] = dict(q)
    (SAIDA / "sprites.json").write_text(json.dumps(indice, indent=1, sort_keys=True) + "\n", encoding="utf-8")
    print(f"{len(indice)} sprites em {SAIDA.relative_to(RAIZ)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
