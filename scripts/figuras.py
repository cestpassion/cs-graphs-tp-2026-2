#!/usr/bin/env python3
"""Figuras e tabelas do relatório a partir de resultados/ (issue #9).

Uso, na raiz do repositório, depois de `make experimentos`:
    python3 scripts/figuras.py
Requer Pillow. Não roda nenhum método: só lê resultados/ e dados/, reduz os painéis
escolhidos e grava em relatorio/figuras/:
  - <imagem>_<modo>_<painel>.png: original (em cinza no modo cinza), fh (k = 300), cousty
    (o mapa de saliência, que resume a hierarquia), ift (sementes, f_max) e arborescencia
    (λ = 30, α = 0 e α = 1), todos na mesma largura;
  - arborescencia_camera_*.png: o par simétrico × assimétrico da #7 (camera, cinza,
    λ = 30 com α = 0 e λ = 60 com α = 1);
  - curva_cousty.dat: regiões × λ (λ = 0..255) de cada imagem e modo, para o pgfplots;
  - resultados.tex: macros \\Reg{imagem}{modo}{painel}, \\Seg{...} e \\Maior{...} com o
    número de regiões, o tempo de segmentação (ms) e a porcentagem dos pixels na maior região
    de cada painel, e \\LambdaCousty{imagem}{modo} (o λ do meio, perto de 100 regiões), para
    o texto e as legendas citarem os números dos dados. Regiões e tempo vêm de
    resultados/metricas.csv; a maior região é a cor mais frequente da figura de regiões
    (uma cor por região). Nas macros, o painel cousty é o corte desse λ, e coustyfino, o do
    menor λ (perto de 1000 regiões), da ordem da F&H com k = 300. \\Objeto{imagem}{modo}
    e \\Acuracia{imagem}{modo} dão, para a IFT com as sementes (f_max), a porcentagem dos
    pixels no rótulo 1 e, nas imagens com gabarito, a acurácia pela tabela de dados/README.md.
"""
import csv
import sys
from pathlib import Path

from PIL import Image

RAIZ = Path(__file__).resolve().parent.parent
RES = RAIZ / "resultados"
DADOS = RAIZ / "dados"
FIG = RAIZ / "relatorio" / "figuras"
LARGURA = 400  # pixels por painel; 3,5 cm a cerca de 290 dpi


def ler_metricas():
    with open(RES / "metricas.csv", newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def reduzir(origem, destino, cinza=False):
    img = Image.open(origem)
    img = img.convert("L").convert("RGB") if cinza else img.convert("RGB")
    largura, altura = img.size
    nova_altura = round(altura * LARGURA / largura)
    # Imagens pequenas (sintéticas de 96 px) são ampliadas sem suavizar os pixels.
    filtro = Image.NEAREST if largura < LARGURA else Image.LANCZOS
    img.resize((LARGURA, nova_altura), filtro).save(destino, optimize=True)


# Classe do gabarito (dados/gabaritos/) de cada rótulo de semente; ver dados/README.md.
GABARITO = {"formas_ruido": {1: 1, 2: 0}, "isoluminante": {1: 0, 2: 1}}


def rotulos_da_ift(figura, sementes):
    """Rótulo de cada pixel da figura de regiões da IFT, pela cor dos pixels-semente (o
    pixel de uma semente sempre fica com o rótulo dela). Devolve a lista de rótulos."""
    img = Image.open(figura).convert("RGB")
    cor_rotulo = {}
    with open(sementes, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            cor = img.getpixel((int(linha["x"]), int(linha["y"])))
            rotulo = int(linha["rotulo"])
            if cor_rotulo.setdefault(cor, rotulo) != rotulo:
                sys.exit(f"{figura}: duas sementes de rótulos diferentes com a mesma cor")
    pixels = list(img.getdata())
    if any(p not in cor_rotulo for p in pixels):
        sys.exit(f"{figura}: há região sem semente")
    return [cor_rotulo[p] for p in pixels]


def decimal(valor):
    """Porcentagem com uma casa e vírgula decimal, como no texto do relatório."""
    return f"{valor:.1f}".replace(".", ",")


def maior_regiao(caminho):
    """Porcentagem dos pixels na cor mais frequente da figura de regiões."""
    img = Image.open(caminho).convert("RGB")
    cores = img.getcolors(img.width * img.height)
    return 100.0 * max(n for n, _ in cores) / (img.width * img.height)


def main():
    if not (RES / "metricas.csv").exists():
        sys.exit("resultados/metricas.csv não existe: rode make experimentos antes")
    FIG.mkdir(parents=True, exist_ok=True)
    linhas = ler_metricas()

    def execucao(imagem, metodo, modo, parametros):
        achadas = [
            l
            for l in linhas
            if (l["imagem"], l["metodo"], l["modo"], l["parametros"])
            == (imagem, metodo, modo, parametros)
        ]
        if len(achadas) != 1:
            sys.exit(f"esperava 1 execução de {imagem} {metodo} {modo} {parametros}")
        return achadas[0]

    macros = [
        "% Gerado por scripts/figuras.py a partir de resultados/metricas.csv. Não editar.",
        "\\providecommand{\\Reg}[3]{\\csname reg@#1@#2@#3\\endcsname}",
        "\\providecommand{\\Seg}[3]{\\csname seg@#1@#2@#3\\endcsname}",
        "\\providecommand{\\Maior}[3]{\\csname maior@#1@#2@#3\\endcsname}",
        "\\providecommand{\\LambdaCousty}[2]{\\csname lambda@#1@#2\\endcsname}",
        "\\providecommand{\\Objeto}[2]{\\csname objeto@#1@#2\\endcsname}",
        "\\providecommand{\\Acuracia}[2]{\\csname acuracia@#1@#2\\endcsname}",
    ]

    def registrar(imagem, modo, painel, linha):
        regioes = int(linha["regioes"])
        ms = float(linha["ms_segmentacao"])
        figura = RES / imagem / linha["metodo"] / modo / f"{linha['parametros']}_regioes.png"
        maior = maior_regiao(figura)
        macros.append(
            f"\\expandafter\\def\\csname maior@{imagem}@{modo}@{painel}\\endcsname"
            f"{{{decimal(maior)}}}"
        )
        macros.append(
            f"\\expandafter\\def\\csname reg@{imagem}@{modo}@{painel}\\endcsname{{{regioes}}}"
        )
        macros.append(
            f"\\expandafter\\def\\csname seg@{imagem}@{modo}@{painel}\\endcsname{{{ms:.0f}}}"
        )

    imagens = sorted(p.stem for p in (DADOS / "imagens").glob("*.png"))
    for imagem in imagens:
        original = DADOS / "imagens" / f"{imagem}.png"
        csv_sementes = imagem.replace("_", "-")
        for modo in ("cinza", "cor"):
            pasta = RES / imagem
            # F&H com k = 300; em cor, a estratégia padrão (canais) quando a imagem tem 3 canais.
            fh = [
                l
                for l in linhas
                if l["imagem"] == imagem
                and l["metodo"] == "fh"
                and l["modo"] == modo
                and l["parametros"].startswith("k300-min20-s0.8-")
                and l["parametros"].endswith("-v8")
                and "-rgb-" not in l["parametros"]
            ]
            if len(fh) != 1:
                sys.exit(f"esperava 1 execução da F&H com k = 300 em {imagem} {modo}")
            # Cousty: o λ do meio dos escolhidos pela curva (perto de 100 regiões).
            cousty = sorted(
                (
                    l
                    for l in linhas
                    if l["imagem"] == imagem and l["metodo"] == "cousty" and l["modo"] == modo
                ),
                key=lambda l: float(l["parametros"][len("lambda") :].split("-")[0]),
            )
            meio = cousty[len(cousty) // 2]
            lam = meio["parametros"][len("lambda") :].split("-")[0]
            macros.append(f"\\expandafter\\def\\csname lambda@{imagem}@{modo}\\endcsname{{{lam}}}")

            paineis = {
                "fh": fh[0],
                "cousty": meio,
                "coustyfino": cousty[0],
                "ift": execucao(imagem, "ift", modo, f"{csv_sementes}-v8-fmax"),
                "iftsoma": execucao(imagem, "ift", modo, f"{csv_sementes}-v8-fsum"),
                "grade": execucao(imagem, "ift", modo, "grade3x3-v8-fmax"),
                "arb0": execucao(imagem, "arborescencia", modo, "lambda30-alfa0-v8"),
                "arb1": execucao(imagem, "arborescencia", modo, "lambda30-alfa1-v8"),
            }
            fhrgb = [
                l
                for l in linhas
                if (l["imagem"], l["metodo"], l["modo"]) == (imagem, "fh", modo)
                and l["parametros"] == "k300-min20-s0.8-rgb-v8"
            ]
            if fhrgb:
                paineis["fhrgb"] = fhrgb[0]

            # IFT com as sementes: porcentagem do rótulo 1 (objeto) e, com gabarito, acurácia.
            rotulos = rotulos_da_ift(
                pasta / "ift" / modo / f"{csv_sementes}-v8-fmax_regioes.png",
                DADOS / "sementes" / f"{imagem}.csv",
            )
            objeto = 100.0 * rotulos.count(1) / len(rotulos)
            macros.append(
                f"\\expandafter\\def\\csname objeto@{imagem}@{modo}\\endcsname{{{decimal(objeto)}}}"
            )
            if imagem in GABARITO:
                gabarito = list(Image.open(DADOS / "gabaritos" / f"{imagem}.png").getdata())
                classe = GABARITO[imagem]
                certos = sum(classe[r] == g for r, g in zip(rotulos, gabarito))
                acuracia = 100.0 * certos / len(rotulos)
                macros.append(
                    f"\\expandafter\\def\\csname acuracia@{imagem}@{modo}\\endcsname"
                    f"{{{decimal(acuracia)}}}"
                )

            reduzir(original, FIG / f"{imagem}_{modo}_original.png", cinza=modo == "cinza")
            for painel, linha in paineis.items():
                registrar(imagem, modo, painel, linha)
                if painel in ("iftsoma", "grade", "fhrgb", "coustyfino"):
                    continue
                metodo = linha["metodo"]
                if painel == "cousty":
                    figura = pasta / "cousty" / modo / "hierarquia-v8_saliencia.png"
                else:
                    figura = pasta / metodo / modo / f"{linha['parametros']}_regioes.png"
                reduzir(figura, FIG / f"{imagem}_{modo}_{painel}.png")

    # Par simétrico × assimétrico da #7.
    camera = RES / "camera" / "arborescencia" / "cinza"
    if camera.exists():
        reduzir(DADOS / "imagens" / "camera.png", FIG / "arborescencia_camera_original.png", True)
        for parametros, painel in (("lambda30-alfa0-v8", "sim"), ("lambda60-alfa1-v8", "assim")):
            reduzir(
                camera / f"{parametros}_regioes.png",
                FIG / f"arborescencia_camera_{painel}.png",
            )
            registrar("camera", "cinza", f"arb{painel}", execucao(
                "camera", "arborescencia", "cinza", parametros))

    # Curva regiões × λ: uma coluna por imagem e modo, sem mediana, vizinhança 8.
    with open(RES / "curva_cousty.csv", newline="", encoding="utf-8") as f:
        curva = [l for l in csv.DictReader(f) if l["vizinhanca"] == "8" and l["mediana"] == "0"]
    colunas = [(i, m) for i in imagens for m in ("cinza", "cor")]
    tabela = {(l["imagem"], l["modo"], int(l["lambda"])): l["regioes"] for l in curva}
    with open(FIG / "curva_cousty.dat", "w", encoding="utf-8") as f:
        f.write("lambda " + " ".join(f"{i}_{m}".replace("_", "") for i, m in colunas) + "\n")
        for lam in range(256):
            f.write(f"{lam} " + " ".join(tabela[(i, m, lam)] for i, m in colunas) + "\n")

    (FIG / "resultados.tex").write_text("\n".join(macros) + "\n", encoding="utf-8")
    print(f"Figuras e tabelas em {FIG.relative_to(RAIZ)}")


if __name__ == "__main__":
    main()
