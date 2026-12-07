#!/usr/bin/env python3
"""Figuras e tabelas do relatório a partir de resultados/ (issue #9).

Uso, na raiz do repositório, depois de `make experimentos`:
    python3 scripts/figuras.py
Requer Pillow. Não roda nenhum método: só lê resultados/ e dados/, reduz os painéis
escolhidos e grava em relatorio/figuras/ (não versionada: é a pasta figuras/ do projeto do
Overleaf, em relatorio/TP_de_Grafos___Segmentação_de_Imagens.zip):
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
Grava também resultados/README.md, que explica a pasta e mostra a galeria, as tabelas por
método e as observações, com todos os números calculados de resultados/ (escrever_readme).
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


LARGURA_GALERIA = 260  # pixels de cada figura na galeria de resultados/README.md
SINTETICAS = ("formas_ruido", "isoluminante")
LAMBDAS_CURVA = (0, 1, 2, 5, 10, 20, 30, 50, 75, 100, 150, 255)


def tabela(cabecalho, corpo):
    """Tabela em Markdown."""
    texto = ["| " + " | ".join(cabecalho) + " |", "|" + "|".join(" --- " for _ in cabecalho) + "|"]
    texto += ["| " + " | ".join(str(c) for c in linha) + " |" for linha in corpo]
    return "\n".join(texto)


def faixa(valores):
    """Porcentagem única ou faixa "a% a b%", com vírgula decimal."""
    a, b = decimal(min(valores)), decimal(max(valores))
    return f"{a}%" if a == b else f"{a}% a {b}%"


def contar_sementes(imagem):
    """Número de sementes de cada rótulo em dados/sementes/<imagem>.csv."""
    contagem = {}
    with open(DADOS / "sementes" / f"{imagem}.csv", newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            contagem[int(linha["rotulo"])] = contagem.get(int(linha["rotulo"]), 0) + 1
    return contagem


def escrever_readme(linhas, imagens):
    """Grava resultados/README.md: organização da pasta, galeria, tabelas e observações."""
    indice = {(l["imagem"], l["metodo"], l["modo"], l["parametros"]): l for l in linhas}
    naturais = [i for i in imagens if i not in SINTETICAS]
    maiores = {}

    def figura(l, tipo="regioes"):
        return f"{l['imagem']}/{l['metodo']}/{l['modo']}/{l['parametros']}_{tipo}.png"

    def maior(l):
        caminho = figura(l)
        if caminho not in maiores:
            maiores[caminho] = maior_regiao(RES / caminho)
        return maiores[caminho]

    def ms(l):
        return f"{float(l['ms_segmentacao']):.0f}"

    def celula(l):
        if l is None:
            return "—"
        return f"{l['regioes']} · {decimal(maior(l))}% · {ms(l)} ms"

    def fh(imagem, modo, k=300, estrategia="canais", sufixo="-v8"):
        base = f"k{k}-min20-s0.8"
        if modo == "cor":
            l = indice.get((imagem, "fh", modo, f"{base}-{estrategia}{sufixo}"))
            # Numa imagem de 1 canal (camera) a estratégia não se aplica nem entra no nome.
            if l is not None or estrategia == "rgb":
                return l
        return indice.get((imagem, "fh", modo, f"{base}{sufixo}"))

    def cortes(imagem, modo):
        return sorted(
            (l for l in linhas if (l["imagem"], l["metodo"], l["modo"]) == (imagem, "cousty", modo)),
            key=lambda l: float(l["parametros"][len("lambda") :].split("-")[0]),
        )

    def lam(l):
        return l["parametros"][len("lambda") :].split("-")[0]

    def ift(imagem, modo, custo="fmax", sufixo=""):
        return indice.get((imagem, "ift", modo, f"{imagem.replace('_', '-')}-v8-{custo}{sufixo}"))

    def arb(imagem, modo, parametros):
        return indice.get((imagem, "arborescencia", modo, parametros))

    rotulos_cache = {}

    def rotulos(l):
        if figura(l) not in rotulos_cache:
            rotulos_cache[figura(l)] = rotulos_da_ift(
                RES / figura(l), DADOS / "sementes" / f"{l['imagem']}.csv"
            )
        return rotulos_cache[figura(l)]

    def objeto(l):
        r = rotulos(l)
        return 100.0 * r.count(1) / len(r)

    def acuracia(l):
        if l is None or l["imagem"] not in GABARITO:
            return None
        gabarito = list(Image.open(DADOS / "gabaritos" / f"{l['imagem']}.png").getdata())
        classe = GABARITO[l["imagem"]]
        r = rotulos(l)
        return 100.0 * sum(classe[a] == g for a, g in zip(r, gabarito)) / len(r)

    def pct(valor):
        return "—" if valor is None else f"{decimal(valor)}%"

    def plural(n, singular, plural_):
        return f"{n} {singular if int(n) == 1 else plural_}"

    md = []
    escreve = md.append

    # Cabeçalho
    escreve("# Resultados dos experimentos\n")
    escreve(
        "> Este arquivo é **gerado** por `scripts/figuras.py` a partir de `metricas.csv`, "
        "`curva_cousty.csv` e das figuras desta pasta: não o edite à mão. Para regenerar tudo, "
        "rode `make experimentos` e depois `python3 scripts/figuras.py` (veja a seção "
        "[Experimentos](../README.md#experimentos) do README principal).\n"
    )
    # No cousty, uma execução grava uma linha por λ: sem o λ, sobra uma chave por execução.
    execucoes = len(
        {
            (l["imagem"], l["metodo"], l["modo"], l["parametros"].split("-", 1)[1])
            if l["metodo"] == "cousty"
            else (l["imagem"], l["metodo"], l["modo"], l["parametros"])
            for l in linhas
        }
    )
    escreve(
        f"São {execucoes} execuções do `grafoseg` ({len(linhas)} linhas em `metricas.csv`, "
        f"porque o `cousty` grava uma por λ) sobre as {len(imagens)} imagens de "
        "[`dados/imagens/`](../dados/imagens), com os quatro métodos: Felzenszwalb e "
        "Huttenlocher (F&H), Cousty et al., IFT e arborescência geradora mínima. Cada "
        "configuração roda em cinza e em cor, com vizinhança 8, com duas exceções: a `coffee` "
        "com vizinhança 4 e a `camera` com λ = 60 e α = 1, só em cinza. Os tempos são de uma "
        "única execução e variam com a máquina e a carga; o número de regiões e as figuras "
        "dependem só do código e dos dados.\n"
    )
    escreve(
        "**Sumário:** [organização da pasta](#organização-da-pasta) · "
        "[arquivos de métricas](#arquivos-de-métricas) · "
        "[imagens e parâmetros](#imagens-e-parâmetros) · [galeria](#galeria) · "
        "[F&H](#felzenszwalb-e-huttenlocher-fh) · [Cousty](#cousty-et-al) · [IFT](#ift) · "
        "[arborescência](#arborescência-geradora-mínima) · "
        "[tempo de segmentação](#tempo-de-segmentação) · "
        "[comparações extras](#comparações-extras) · "
        "[o que os resultados mostram](#o-que-os-resultados-mostram)\n"
    )

    # Organização
    escreve("## Organização da pasta\n")
    escreve(
        "Cada execução grava as suas figuras em "
        "`<imagem>/<método>/<modo>/<parâmetros>_<tipo>.png`, com o modo `cinza` ou `cor`. O "
        "caminho é montado num único lugar do código (`caminhoSaida`, em "
        "`src/app/Saidas.cpp`). Todas as figuras são PNG em RGB, sem canal alfa.\n"
    )
    escreve(
        tabela(
            ["Tipo", "Métodos", "Conteúdo"],
            [
                ["`regioes`", "todos", "uma cor por região, reproduzível (semente fixa)"],
                ["`media`", "todos", "cada região pintada com a média dos seus pixels originais"],
                [
                    "`contornos`",
                    "todos",
                    "a imagem (em cinza, no modo cinza) com as fronteiras entre regiões em "
                    "preto ou branco, o que contrastar",
                ],
                [
                    "`saliencia`",
                    "`cousty`",
                    "mapa de saliência: cada pixel recebe a maior saliência das suas arestas, "
                    "na escala 255·√(s/s_máx); preto é o interior de uma zona plana",
                ],
                [
                    "`custo`",
                    "`ift`",
                    "custo C(t) de cada pixel em tons de cinza: escuro perto das sementes por "
                    "pixels parecidos, claro onde todo caminho cruza uma borda forte",
                ],
                ["`sementes`", "`ift`", "as sementes desenhadas como discos, uma cor por rótulo"],
            ],
        )
        + "\n"
    )
    escreve(
        tabela(
            ["Método", "`<parâmetros>`", "Exemplos"],
            [
                [
                    "`fh`",
                    "`k<k>-min<tamanho mínimo>-s<σ>-<estratégia>-v<vizinhança>`; a estratégia "
                    "(`canais` ou `rgb`) só aparece no modo cor e em imagem de 3 canais",
                    "`k300-min20-s0.8-canais-v8`, `k300-min20-s0.8-v8`",
                ],
                [
                    "`cousty`",
                    "`lambda<λ>-v<vizinhança>` em cada corte; `hierarquia-v<vizinhança>` no "
                    "mapa de saliência",
                    "`lambda46-v8`, `hierarquia-v8`",
                ],
                [
                    "`ift`",
                    "`<sementes>-v<vizinhança>-f<max ou sum>`, com o nome do CSV de sementes "
                    "(`_` trocado por `-`), ou `grade<linhas>x<colunas>-v<vizinhança>-f…`",
                    "`formas-ruido-v8-fmax`, `grade3x3-v8-fmax`",
                ],
                [
                    "`arborescencia`",
                    "`lambda<λ>-alfa<α>-v<vizinhança>`",
                    "`lambda30-alfa1-v8`",
                ],
            ],
        )
        + "\n"
    )
    escreve("Com `--mediana`, o nome termina em `-mediana` (ex.: `k300-min20-s0.8-v8-mediana`).\n")

    # Métricas
    escreve("## Arquivos de métricas\n")
    escreve(
        "[`metricas.csv`](metricas.csv) tem uma linha por execução (no `cousty`, uma por λ). "
        "Os tempos estão em milissegundos.\n"
    )
    escreve(
        tabela(
            ["Coluna", "Significado"],
            [
                ["`imagem`, `largura`, `altura`", "nome da imagem, sem extensão, e tamanho em pixels"],
                [
                    "`metodo`, `modo`, `parametros`",
                    "método, `cinza` ou `cor`, e os mesmos parâmetros do nome das figuras",
                ],
                ["`vizinhanca`", "4 ou 8"],
                ["`regioes`", "número de regiões da partição"],
                ["`ms_leitura`", "leitura do arquivo"],
                [
                    "`ms_preproc`",
                    "conversão para cinza, mediana e, na F&H, a suavização gaussiana",
                ],
                ["`ms_grafo`", "construção do grafo"],
                [
                    "`ms_segmentacao`",
                    "o método em si; é a coluna que compara métodos. No `cousty`, a MST mais "
                    "o corte daquele λ",
                ],
                ["`ms_saida`", "gravação das figuras"],
            ],
        )
        + "\n"
    )
    escreve(
        "[`curva_cousty.csv`](curva_cousty.csv) tem o número de regiões do corte λ do Cousty "
        "para λ = 0..255, por imagem, modo, vizinhança e mediana (0 ou 1). É dela que "
        "`scripts/experimentos.sh` escolhe os λ dos cortes.\n"
    )

    # Imagens e parâmetros
    escreve("## Imagens e parâmetros\n")
    corpo = []
    for imagem in imagens:
        l = next(l for l in linhas if l["imagem"] == imagem)
        tipo = "sintética, com gabarito" if imagem in SINTETICAS else "natural"
        if Image.open(DADOS / "imagens" / f"{imagem}.png").mode in ("L", "LA", "I", "I;16"):
            tipo += ", em tons de cinza (1 canal)"
        corpo.append([f"`{imagem}`", f"{l['largura']} × {l['altura']}", tipo])
    escreve(tabela(["Imagem", "Tamanho", "Tipo"], corpo) + "\n")
    escreve(
        "A origem, a licença e a descrição de cada imagem, das sementes e dos gabaritos estão em "
        "[`dados/README.md`](../dados/README.md). Numa imagem de 1 canal, o modo cor usa os "
        "mesmos pesos do modo cinza, e as partições dos dois modos coincidem. Os parâmetros são "
        "os de [`scripts/experimentos.sh`](../scripts/experimentos.sh):\n"
    )
    escreve(
        "- **F&H:** k ∈ {100, 300, 1000}, tamanho mínimo 20, σ = 0,8; em cor, as estratégias "
        "`canais` (uma execução por canal, como no artigo) e `rgb` (uma execução com o peso de "
        "cor).\n"
        "- **Cousty:** a curva regiões × λ e, em cada imagem e modo, os cortes nos menores λ "
        "inteiros com no máximo 1000, 100 e 10 regiões, mais o mapa de saliência.\n"
        "- **IFT:** as sementes de `dados/sementes/<imagem>.csv` com `f_max` (principal) e "
        "`f_sum`; a grade 3×3 com `f_max`, como comparação sem conhecimento do conteúdo.\n"
        "- **Arborescência:** λ = 30 com α = 0 (pesos simétricos) e α = 1 (assimétricos).\n"
        "- **Extras:** vizinhança 4 na `coffee` (F&H, k = 300); mediana na `formas_ruido` "
        "(F&H, k = 300, e IFT); `camera` em cinza com λ = 60 e α = 1.\n"
    )

    # Galeria
    escreve("## Galeria\n")
    escreve(
        "Uma tabela por imagem, com cinza à esquerda e cor à direita. Abaixo de cada figura: "
        "número de regiões e porcentagem dos pixels na maior região. As figuras aparecem "
        "reduzidas; os arquivos estão no tamanho original nas pastas de cada imagem, junto com "
        "as demais saídas (`media`, `contornos`, outros k e λ).\n"
    )

    def img(caminho, legenda):
        return f'<img src="{caminho}" width="{LARGURA_GALERIA}"><br><sub>{legenda}</sub>'

    def legenda(l, extra=""):
        return f"{plural(l['regioes'], 'região', 'regiões')}; maior: {decimal(maior(l))}%{extra}"

    for imagem in imagens:
        escreve(f"### `{imagem}`\n")
        linhas_html = [
            "<table>",
            "<tr><th></th><th>cinza</th><th>cor</th></tr>",
            f'<tr><td>original</td><td colspan="2">'
            f'<img src="../dados/imagens/{imagem}.png" width="{LARGURA_GALERIA}"></td></tr>',
        ]

        def linha_html(titulo, celulas):
            linhas_html.append(
                f"<tr><td>{titulo}</td>" + "".join(f"<td>{c}</td>" for c in celulas) + "</tr>"
            )

        linha_html("F&amp;H, k = 300", [img(figura(fh(imagem, m)), legenda(fh(imagem, m))) for m in ("cinza", "cor")])
        meio = {m: cortes(imagem, m)[len(cortes(imagem, m)) // 2] for m in ("cinza", "cor")}
        linha_html(
            "Cousty, corte do meio (cerca de 100 regiões)",
            [img(figura(meio[m]), f"λ = {lam(meio[m])}: " + legenda(meio[m])) for m in ("cinza", "cor")],
        )
        linha_html(
            "Cousty, mapa de saliência",
            [img(f"{imagem}/cousty/{m}/hierarquia-v8_saliencia.png", "hierarquia inteira") for m in ("cinza", "cor")],
        )
        linha_html(
            "IFT, sementes",
            [img(figura(ift(imagem, m), "sementes"), plural(sum(contar_sementes(imagem).values()), "semente", "sementes")) for m in ("cinza", "cor")],
        )

        def legenda_ift(l):
            texto = f"rótulo 1 (objeto): {decimal(objeto(l))}%"
            a = acuracia(l)
            return texto + ("" if a is None else f"; acurácia: {decimal(a)}%")

        linha_html("IFT, f_max", [img(figura(ift(imagem, m)), legenda_ift(ift(imagem, m))) for m in ("cinza", "cor")])
        for alfa in ("0", "1"):
            linha_html(
                f"arborescência, λ = 30, α = {alfa}",
                [img(figura(arb(imagem, m, f"lambda30-alfa{alfa}-v8")), legenda(arb(imagem, m, f"lambda30-alfa{alfa}-v8"))) for m in ("cinza", "cor")],
            )
        linhas_html.append("</table>\n")
        escreve("\n".join(linhas_html))

    # Tabelas por método
    escreve("## Felzenszwalb e Huttenlocher (F&H)\n")
    escreve("Cada célula: regiões · porcentagem dos pixels na maior região · tempo de segmentação.\n")
    corpo = []
    for imagem in imagens:
        for k in (100, 300, 1000):
            corpo.append(
                [f"`{imagem}`", k, celula(fh(imagem, "cinza", k)), celula(fh(imagem, "cor", k)),
                 celula(fh(imagem, "cor", k, "rgb"))]
            )
    escreve(tabela(["Imagem", "k", "cinza", "cor, canais", "cor, rgb"], corpo) + "\n")
    escreve(
        "A `camera` tem um só canal: em cor, a estratégia não se aplica, e a coluna `canais` "
        "mostra a execução única.\n"
    )

    escreve("## Cousty et al.\n")
    escreve(
        "Os três cortes escolhidos pela curva (menores λ com no máximo 1000, 100 e 10 regiões). "
        "Cada célula: λ, regiões e porcentagem dos pixels na maior região. O tempo é o da MST "
        "mais um corte.\n"
    )
    corpo = []
    for imagem in imagens:
        for modo in ("cinza", "cor"):
            cs = cortes(imagem, modo)
            corpo.append(
                [f"`{imagem}`", modo]
                + [f"λ = {lam(l)}: {l['regioes']} · {decimal(maior(l))}%" for l in cs]
                + ["—"] * (3 - len(cs))
                + [f"{ms(cs[0])} ms"]
            )
    escreve(tabela(["Imagem", "Modo", "fino", "médio", "grosso", "tempo"], corpo) + "\n")
    unicos = sorted({i for i in imagens for m in ("cinza", "cor") if len(cortes(i, m)) < 3})
    if unicos:
        escreve(
            "Quando o mesmo λ atende a mais de um alvo, ele aparece uma só vez: "
            + ", ".join(f"`{i}`" for i in unicos)
            + ". Na galeria, o corte do meio é então o único ou o do meio dos que existem.\n"
        )
    escreve("Curva regiões × λ (trecho de `curva_cousty.csv`, vizinhança 8, sem mediana):\n")
    with open(RES / "curva_cousty.csv", newline="", encoding="utf-8") as f:
        curva = {
            (l["imagem"], l["modo"], int(l["lambda"])): l["regioes"]
            for l in csv.DictReader(f)
            if l["vizinhanca"] == "8" and l["mediana"] == "0"
        }
    corpo = [
        [f"`{imagem}`", modo] + [curva[(imagem, modo, x)] for x in LAMBDAS_CURVA]
        for imagem in imagens
        for modo in ("cinza", "cor")
    ]
    escreve(tabela(["Imagem", "Modo"] + [f"λ = {x}" for x in LAMBDAS_CURVA], corpo) + "\n")

    escreve("## IFT\n")
    escreve(
        "Sementes de objeto (rótulo 1) e de fundo (rótulo 2). Rótulo 1: porcentagem dos pixels "
        "que ficam com o objeto. Diferença: porcentagem dos pixels com rótulo diferente entre "
        "`f_max` e `f_sum`. A acurácia compara com o gabarito das sintéticas, pela "
        "correspondência de `dados/README.md`.\n"
    )
    corpo = []
    for imagem in imagens:
        n = contar_sementes(imagem)
        for modo in ("cinza", "cor"):
            fmax, fsum = ift(imagem, modo), ift(imagem, modo, "fsum")
            diferenca = 100.0 * sum(a != b for a, b in zip(rotulos(fmax), rotulos(fsum))) / len(rotulos(fmax))
            grade = indice.get((imagem, "ift", modo, "grade3x3-v8-fmax"))
            corpo.append(
                [f"`{imagem}`", modo, f"{n.get(1, 0)} + {n.get(2, 0)}",
                 pct(objeto(fmax)), pct(objeto(fsum)), pct(diferenca),
                 pct(acuracia(fmax)), pct(acuracia(fsum)),
                 grade["regioes"] if grade else "—", f"{ms(fmax)} ms"]
            )
    escreve(
        tabela(
            ["Imagem", "Modo", "Sementes (objeto + fundo)", "Rótulo 1, f_max", "Rótulo 1, f_sum",
             "Diferença", "Acurácia, f_max", "Acurácia, f_sum", "Grade 3×3 (regiões)",
             "Tempo, f_max"],
            corpo,
        )
        + "\n"
    )

    escreve("## Arborescência geradora mínima\n")
    escreve(
        "Raiz virtual ligada a cada pixel por um arco de custo λ; peso "
        "`w(p→q) = d(p, q) + α·max(0, I(q) − I(p))`. Cada célula: regiões · maior região · "
        "tempo de segmentação.\n"
    )
    corpo = [
        [f"`{imagem}`", modo, celula(arb(imagem, modo, "lambda30-alfa0-v8")),
         celula(arb(imagem, modo, "lambda30-alfa1-v8"))]
        for imagem in imagens
        for modo in ("cinza", "cor")
    ]
    escreve(tabela(["Imagem", "Modo", "λ = 30, α = 0", "λ = 30, α = 1"], corpo) + "\n")
    par = arb("camera", "cinza", "lambda60-alfa1-v8")
    if par is not None:
        sim = arb("camera", "cinza", "lambda30-alfa0-v8")
        escreve(
            "Par da issue #7 (`camera`, cinza): em cinza, α = 0 com λ = 30 e α = 1 com λ = 60 "
            "têm a mesma simetrização por máximo, e a diferença vem só da direção dos arcos. "
            f"Simétrica (λ = 30, α = 0, à esquerda): {legenda(sim)}; assimétrica (λ = 60, "
            f"α = 1, à direita): {legenda(par)}.\n"
        )
        escreve(
            f'<img src="{figura(sim)}" width="{LARGURA_GALERIA}"> '
            f'<img src="{figura(par)}" width="{LARGURA_GALERIA}">\n'
        )

    # Tempo
    escreve("## Tempo de segmentação\n")
    escreve(
        "Milissegundos de `ms_segmentacao`, em cinza / em cor, numa única execução. F&H com "
        "k = 300 (em cor, por canais: três execuções do método); Cousty com o corte médio; IFT "
        "com `f_max`.\n"
    )
    corpo = []
    for imagem in imagens:
        l0 = next(l for l in linhas if l["imagem"] == imagem)
        pixels = int(l0["largura"]) * int(l0["altura"])

        def par_ms(f):
            return " / ".join(ms(f(m)) for m in ("cinza", "cor"))

        corpo.append(
            [f"`{imagem}`", f"{pixels:,}".replace(",", "."),
             par_ms(lambda m: fh(imagem, m)),
             par_ms(lambda m: cortes(imagem, m)[len(cortes(imagem, m)) // 2]),
             par_ms(lambda m: ift(imagem, m)),
             par_ms(lambda m: arb(imagem, m, "lambda30-alfa0-v8")),
             par_ms(lambda m: arb(imagem, m, "lambda30-alfa1-v8"))]
        )
    escreve(
        tabela(["Imagem", "Pixels", "F&H", "Cousty", "IFT", "Arborescência, α = 0",
                "Arborescência, α = 1"], corpo)
        + "\n"
    )

    # Extras
    escreve("## Comparações extras\n")
    corpo = []
    for modo in ("cinza", "cor"):
        v8, v4 = fh("coffee", modo), fh("coffee", modo, sufixo="-v4")
        if v4 is not None:
            corpo.append([modo, celula(v8), celula(v4)])
    if corpo:
        escreve("**Vizinhança 8 × 4** (`coffee`, F&H, k = 300):\n")
        escreve(tabela(["Modo", "vizinhança 8", "vizinhança 4"], corpo) + "\n")
    corpo = []
    for modo in ("cinza", "cor"):
        sem, com = fh("formas_ruido", modo), fh("formas_ruido", modo, sufixo="-v8-mediana")
        isem, icom = ift("formas_ruido", modo), ift("formas_ruido", modo, sufixo="-mediana")
        if com is not None and icom is not None:
            corpo.append([modo, celula(sem), celula(com), pct(acuracia(isem)), pct(acuracia(icom))])
    if corpo:
        escreve("**Sem × com mediana 3×3** (`formas_ruido`; F&H com k = 300 e acurácia da IFT):\n")
        escreve(
            tabela(["Modo", "F&H sem mediana", "F&H com mediana", "acurácia da IFT sem mediana",
                    "acurácia da IFT com mediana"], corpo)
            + "\n"
        )

    # Observações, com os números calculados acima
    escreve("## O que os resultados mostram\n")
    obs = []
    if all(i in imagens for i in SINTETICAS):
        f, iso = "formas_ruido", "isoluminante"
        obs.append(
            "**O cinza perde a informação que separa as classes nas sintéticas.** Na "
            f"`{f}`, as formas e o fundo diferem quase só na cor (ver `dados/README.md`): a F&H "
            f"deixa {decimal(maior(fh(f, 'cinza')))}% dos pixels na maior região em cinza e "
            f"{decimal(maior(fh(f, 'cor')))}% em cor, e a IFT, com as mesmas sementes, acerta "
            f"{decimal(acuracia(ift(f, 'cinza')))}% em cinza e {decimal(acuracia(ift(f, 'cor')))}% "
            f"em cor. Na `{iso}`, as metades têm a mesma luminância e todas as arestas pesam 0 "
            f"em cinza: a F&H dá {plural(fh(iso, 'cinza')['regioes'], 'região', 'regiões')} em "
            f"cinza e {fh(iso, 'cor')['regioes']} em cor, e a IFT acerta "
            f"{decimal(acuracia(ift(iso, 'cinza')))}% em cinza, com a fronteira decidida pelo "
            f"desempate, e {decimal(acuracia(ift(iso, 'cor')))}% em cor."
        )
    casos = [
        (fh(i, "cinza", k), fh(i, "cor", k), fh(i, "cor", k, "rgb"))
        for i in naturais
        for k in (100, 300, 1000)
    ]
    casos = [c for c in casos if None not in c]
    if casos:
        ordem = sum(int(a["regioes"]) < int(b["regioes"]) and int(c["regioes"]) < int(a["regioes"]) for a, b, c in casos)
        quantos = f"em todos os {len(casos)} casos" if ordem == len(casos) else f"em {ordem} de {len(casos)} casos"
        obs.append(
            "**Em cor, a F&H por canais divide mais.** Nas imagens naturais coloridas, com os três "
            f"valores de k, a estratégia `canais` dá mais regiões que o cinza, e o cinza mais que "
            f"`rgb`, {quantos}: uma borda em qualquer canal separa os pixels, enquanto `rgb` usa um "
            "só peso."
        )
    finos = [cortes(i, m)[0] for i in naturais for m in ("cinza", "cor")]
    fh300 = [fh(i, m) for i in naturais for m in ("cinza", "cor")]
    if finos and all(fh300) and min(map(maior, finos)) > max(map(maior, fh300)):
        obs.append(
            "**O limiar global do Cousty encadeia.** No corte mais fino, com "
            f"{min(int(l['regioes']) for l in finos)} a {max(int(l['regioes']) for l in finos)} "
            f"regiões, a maior região já tem {faixa([maior(l) for l in finos])} dos pixels nas "
            "imagens naturais: um caminho de passos pequenos liga quase toda a imagem, e as "
            "demais regiões são fragmentos isolados por bordas fortes. A F&H com k = 300, com "
            f"{min(int(l['regioes']) for l in fh300)} a {max(int(l['regioes']) for l in fh300)} "
            f"regiões, tem a maior região com {faixa([maior(l) for l in fh300])}: o predicado "
            "adaptativo evita o encadeamento. A hierarquia não se perde: o mapa de saliência "
            "guarda todos os níveis."
        )
    a0 = [arb(i, m, "lambda30-alfa0-v8") for i in naturais for m in ("cinza", "cor")]
    a1 = [arb(i, m, "lambda30-alfa1-v8") for i in naturais for m in ("cinza", "cor")]
    if all(a0) and all(a1) and min(map(maior, a0)) > max(map(maior, a1)):
        obs.append(
            "**A direção dos arcos muda a arborescência.** Com pesos simétricos (α = 0), ela "
            "reproduz o corte λ do Cousty, a menos de empates em w = λ, e também encadeia: a "
            "maior região tem "
            f"{faixa([maior(l) for l in a0])} dos pixels nas imagens naturais. Com α = 1, subir "
            "para um pixel mais claro custa mais que descer, e a maior região cai para "
            f"{faixa([maior(l) for l in a1])}."
        )
    diferencas = []
    for i in imagens:
        for m in ("cinza", "cor"):
            a, b = rotulos(ift(i, m)), rotulos(ift(i, m, "fsum"))
            diferencas.append(100.0 * sum(x != y for x, y in zip(a, b)) / len(a))
    obs.append(
        "**`f_max` × `f_sum`.** Com as mesmas sementes, os rótulos diferem em "
        f"{faixa(diferencas)} dos pixels, conforme a imagem e o modo (tabela da IFT): `f_sum` "
        "acumula as pequenas diferenças ao longo do caminho e penaliza caminhos longos em "
        "regiões com ruído ou textura, enquanto `f_max` só vê o maior passo."
    )
    escreve("\n".join(f"{n}. {texto}" for n, texto in enumerate(obs, 1)) + "\n")

    (RES / "README.md").write_text("\n".join(md), encoding="utf-8")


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
    escrever_readme(linhas, imagens)
    print(f"Explicação dos resultados em {(RES / 'README.md').relative_to(RAIZ)}")


if __name__ == "__main__":
    main()
