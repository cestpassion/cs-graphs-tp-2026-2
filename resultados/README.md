# Resultados dos experimentos

> Este arquivo é **gerado** por `scripts/figuras.py` a partir de `metricas.csv`, `curva_cousty.csv` e das figuras desta pasta: não o edite à mão. Para regenerar tudo, rode `make experimentos` e depois `python3 scripts/figuras.py` (veja a seção [Experimentos](../README.md#experimentos) do README principal).

São 130 execuções do `grafoseg` (150 linhas em `metricas.csv`, porque o `cousty` grava uma por λ) sobre as 6 imagens de [`dados/imagens/`](../dados/imagens), com os quatro métodos: Felzenszwalb e Huttenlocher (F&H), Cousty et al., IFT e arborescência geradora mínima. Cada configuração roda em cinza e em cor, com vizinhança 8, com duas exceções: a `coffee` com vizinhança 4 e a `camera` com λ = 60 e α = 1, só em cinza. Os tempos são de uma única execução e variam com a máquina e a carga; o número de regiões e as figuras dependem só do código e dos dados.

**Sumário:** [organização da pasta](#organização-da-pasta) · [arquivos de métricas](#arquivos-de-métricas) · [imagens e parâmetros](#imagens-e-parâmetros) · [galeria](#galeria) · [F&H](#felzenszwalb-e-huttenlocher-fh) · [Cousty](#cousty-et-al) · [IFT](#ift) · [arborescência](#arborescência-geradora-mínima) · [tempo de segmentação](#tempo-de-segmentação) · [comparações extras](#comparações-extras) · [o que os resultados mostram](#o-que-os-resultados-mostram)

## Organização da pasta

Cada execução grava as suas figuras em `<imagem>/<método>/<modo>/<parâmetros>_<tipo>.png`, com o modo `cinza` ou `cor`. O caminho é montado num único lugar do código (`caminhoSaida`, em `src/app/Saidas.cpp`). Todas as figuras são PNG em RGB, sem canal alfa.

| Tipo | Métodos | Conteúdo |
| --- | --- | --- |
| `regioes` | todos | uma cor por região, reproduzível (semente fixa) |
| `media` | todos | cada região pintada com a média dos seus pixels originais |
| `contornos` | todos | a imagem (em cinza, no modo cinza) com as fronteiras entre regiões em preto ou branco, o que contrastar |
| `saliencia` | `cousty` | mapa de saliência: cada pixel recebe a maior saliência das suas arestas, na escala 255·√(s/s_máx); preto é o interior de uma zona plana |
| `custo` | `ift` | custo C(t) de cada pixel em tons de cinza: escuro perto das sementes por pixels parecidos, claro onde todo caminho cruza uma borda forte |
| `sementes` | `ift` | as sementes desenhadas como discos, uma cor por rótulo |

| Método | `<parâmetros>` | Exemplos |
| --- | --- | --- |
| `fh` | `k<k>-min<tamanho mínimo>-s<σ>-<estratégia>-v<vizinhança>`; a estratégia (`canais` ou `rgb`) só aparece no modo cor e em imagem de 3 canais | `k300-min20-s0.8-canais-v8`, `k300-min20-s0.8-v8` |
| `cousty` | `lambda<λ>-v<vizinhança>` em cada corte; `hierarquia-v<vizinhança>` no mapa de saliência | `lambda46-v8`, `hierarquia-v8` |
| `ift` | `<sementes>-v<vizinhança>-f<max ou sum>`, com o nome do CSV de sementes (`_` trocado por `-`), ou `grade<linhas>x<colunas>-v<vizinhança>-f…` | `formas-ruido-v8-fmax`, `grade3x3-v8-fmax` |
| `arborescencia` | `lambda<λ>-alfa<α>-v<vizinhança>` | `lambda30-alfa1-v8` |

Com `--mediana`, o nome termina em `-mediana` (ex.: `k300-min20-s0.8-v8-mediana`).

## Arquivos de métricas

[`metricas.csv`](metricas.csv) tem uma linha por execução (no `cousty`, uma por λ). Os tempos estão em milissegundos.

| Coluna | Significado |
| --- | --- |
| `imagem`, `largura`, `altura` | nome da imagem, sem extensão, e tamanho em pixels |
| `metodo`, `modo`, `parametros` | método, `cinza` ou `cor`, e os mesmos parâmetros do nome das figuras |
| `vizinhanca` | 4 ou 8 |
| `regioes` | número de regiões da partição |
| `ms_leitura` | leitura do arquivo |
| `ms_preproc` | conversão para cinza, mediana e, na F&H, a suavização gaussiana |
| `ms_grafo` | construção do grafo |
| `ms_segmentacao` | o método em si; é a coluna que compara métodos. No `cousty`, a MST mais o corte daquele λ |
| `ms_saida` | gravação das figuras |

[`curva_cousty.csv`](curva_cousty.csv) tem o número de regiões do corte λ do Cousty para λ = 0..255, por imagem, modo, vizinhança e mediana (0 ou 1). É dela que `scripts/experimentos.sh` escolhe os λ dos cortes.

## Imagens e parâmetros

| Imagem | Tamanho | Tipo |
| --- | --- | --- |
| `astronaut` | 512 × 512 | natural |
| `camera` | 512 × 512 | natural, em tons de cinza (1 canal) |
| `chelsea` | 451 × 300 | natural |
| `coffee` | 600 × 400 | natural |
| `formas_ruido` | 96 × 96 | sintética, com gabarito |
| `isoluminante` | 96 × 96 | sintética, com gabarito |

A origem, a licença e a descrição de cada imagem, das sementes e dos gabaritos estão em [`dados/README.md`](../dados/README.md). Numa imagem de 1 canal, o modo cor usa os mesmos pesos do modo cinza, e as partições dos dois modos coincidem. Os parâmetros são os de [`scripts/experimentos.sh`](../scripts/experimentos.sh):

- **F&H:** k ∈ {100, 300, 1000}, tamanho mínimo 20, σ = 0,8; em cor, as estratégias `canais` (uma execução por canal, como no artigo) e `rgb` (uma execução com o peso de cor).
- **Cousty:** a curva regiões × λ e, em cada imagem e modo, os cortes nos menores λ inteiros com no máximo 1000, 100 e 10 regiões, mais o mapa de saliência.
- **IFT:** as sementes de `dados/sementes/<imagem>.csv` com `f_max` (principal) e `f_sum`; a grade 3×3 com `f_max`, como comparação sem conhecimento do conteúdo.
- **Arborescência:** λ = 30 com α = 0 (pesos simétricos) e α = 1 (assimétricos).
- **Extras:** vizinhança 4 na `coffee` (F&H, k = 300); mediana na `formas_ruido` (F&H, k = 300, e IFT); `camera` em cinza com λ = 60 e α = 1.

## Galeria

Uma tabela por imagem, com cinza à esquerda e cor à direita. Abaixo de cada figura: número de regiões e porcentagem dos pixels na maior região. As figuras aparecem reduzidas; os arquivos estão no tamanho original nas pastas de cada imagem, junto com as demais saídas (`media`, `contornos`, outros k e λ).

### `astronaut`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/astronaut.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="astronaut/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>531 regiões; maior: 16,8%</sub></td><td><img src="astronaut/fh/cor/k300-min20-s0.8-canais-v8_regioes.png" width="260"><br><sub>1471 regiões; maior: 16,5%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="astronaut/cousty/cinza/lambda49-v8_regioes.png" width="260"><br><sub>λ = 49: 100 regiões; maior: 100,0%</sub></td><td><img src="astronaut/cousty/cor/lambda49-v8_regioes.png" width="260"><br><sub>λ = 49: 98 regiões; maior: 100,0%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="astronaut/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="astronaut/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="astronaut/ift/cinza/astronaut-v8-fmax_sementes.png" width="260"><br><sub>16 sementes</sub></td><td><img src="astronaut/ift/cor/astronaut-v8-fmax_sementes.png" width="260"><br><sub>16 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="astronaut/ift/cinza/astronaut-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 53,6%</sub></td><td><img src="astronaut/ift/cor/astronaut-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 54,3%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="astronaut/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>623 regiões; maior: 99,6%</sub></td><td><img src="astronaut/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>667 regiões; maior: 99,6%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="astronaut/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>1646 regiões; maior: 11,5%</sub></td><td><img src="astronaut/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>1802 regiões; maior: 11,5%</sub></td></tr>
</table>

### `camera`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/camera.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="camera/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>537 regiões; maior: 13,6%</sub></td><td><img src="camera/fh/cor/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>537 regiões; maior: 13,6%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="camera/cousty/cinza/lambda44-v8_regioes.png" width="260"><br><sub>λ = 44: 94 regiões; maior: 100,0%</sub></td><td><img src="camera/cousty/cor/lambda44-v8_regioes.png" width="260"><br><sub>λ = 44: 94 regiões; maior: 100,0%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="camera/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="camera/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="camera/ift/cinza/camera-v8-fmax_sementes.png" width="260"><br><sub>10 sementes</sub></td><td><img src="camera/ift/cor/camera-v8-fmax_sementes.png" width="260"><br><sub>10 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="camera/ift/cinza/camera-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 35,0%</sub></td><td><img src="camera/ift/cor/camera-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 35,0%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="camera/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>745 regiões; maior: 99,1%</sub></td><td><img src="camera/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>745 regiões; maior: 99,1%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="camera/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>2950 regiões; maior: 14,9%</sub></td><td><img src="camera/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>2950 regiões; maior: 14,9%</sub></td></tr>
</table>

### `chelsea`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/chelsea.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="chelsea/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>288 regiões; maior: 7,7%</sub></td><td><img src="chelsea/fh/cor/k300-min20-s0.8-canais-v8_regioes.png" width="260"><br><sub>915 regiões; maior: 7,0%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="chelsea/cousty/cinza/lambda16-v8_regioes.png" width="260"><br><sub>λ = 16: 92 regiões; maior: 99,9%</sub></td><td><img src="chelsea/cousty/cor/lambda17-v8_regioes.png" width="260"><br><sub>λ = 17: 83 regiões; maior: 99,9%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="chelsea/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="chelsea/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="chelsea/ift/cinza/chelsea-v8-fmax_sementes.png" width="260"><br><sub>14 sementes</sub></td><td><img src="chelsea/ift/cor/chelsea-v8-fmax_sementes.png" width="260"><br><sub>14 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="chelsea/ift/cinza/chelsea-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 70,9%</sub></td><td><img src="chelsea/ift/cor/chelsea-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 71,5%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="chelsea/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>4 regiões; maior: 100,0%</sub></td><td><img src="chelsea/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>6 regiões; maior: 100,0%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="chelsea/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>149 regiões; maior: 11,4%</sub></td><td><img src="chelsea/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>155 regiões; maior: 10,5%</sub></td></tr>
</table>

### `coffee`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/coffee.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="coffee/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>518 regiões; maior: 13,9%</sub></td><td><img src="coffee/fh/cor/k300-min20-s0.8-canais-v8_regioes.png" width="260"><br><sub>1940 regiões; maior: 3,6%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="coffee/cousty/cinza/lambda44-v8_regioes.png" width="260"><br><sub>λ = 44: 96 regiões; maior: 99,9%</sub></td><td><img src="coffee/cousty/cor/lambda46-v8_regioes.png" width="260"><br><sub>λ = 46: 97 regiões; maior: 99,9%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="coffee/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="coffee/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="coffee/ift/cinza/coffee-v8-fmax_sementes.png" width="260"><br><sub>14 sementes</sub></td><td><img src="coffee/ift/cor/coffee-v8-fmax_sementes.png" width="260"><br><sub>14 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="coffee/ift/cinza/coffee-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 46,6%</sub></td><td><img src="coffee/ift/cor/coffee-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 48,1%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="coffee/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>491 regiões; maior: 99,7%</sub></td><td><img src="coffee/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>591 regiões; maior: 99,6%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="coffee/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>2094 regiões; maior: 15,2%</sub></td><td><img src="coffee/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>2315 regiões; maior: 14,5%</sub></td></tr>
</table>

### `formas_ruido`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/formas_ruido.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="formas_ruido/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>7 regiões; maior: 97,0%</sub></td><td><img src="formas_ruido/fh/cor/k300-min20-s0.8-canais-v8_regioes.png" width="260"><br><sub>53 regiões; maior: 15,8%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="formas_ruido/cousty/cinza/lambda9-v8_regioes.png" width="260"><br><sub>λ = 9: 84 regiões; maior: 99,0%</sub></td><td><img src="formas_ruido/cousty/cor/lambda16-v8_regioes.png" width="260"><br><sub>λ = 16: 52 regiões; maior: 68,7%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="formas_ruido/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="formas_ruido/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="formas_ruido/ift/cinza/formas-ruido-v8-fmax_sementes.png" width="260"><br><sub>8 sementes</sub></td><td><img src="formas_ruido/ift/cor/formas-ruido-v8-fmax_sementes.png" width="260"><br><sub>8 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="formas_ruido/ift/cinza/formas-ruido-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 51,7%; acurácia: 70,9%</sub></td><td><img src="formas_ruido/ift/cor/formas-ruido-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 30,9%; acurácia: 100,0%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="formas_ruido/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>1 região; maior: 100,0%</sub></td><td><img src="formas_ruido/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>3 regiões; maior: 69,1%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="formas_ruido/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>3 regiões; maior: 100,0%</sub></td><td><img src="formas_ruido/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>20 regiões; maior: 36,0%</sub></td></tr>
</table>

### `isoluminante`

<table>
<tr><th></th><th>cinza</th><th>cor</th></tr>
<tr><td>original</td><td colspan="2"><img src="../dados/imagens/isoluminante.png" width="260"></td></tr>
<tr><td>F&amp;H, k = 300</td><td><img src="isoluminante/fh/cinza/k300-min20-s0.8-v8_regioes.png" width="260"><br><sub>1 região; maior: 100,0%</sub></td><td><img src="isoluminante/fh/cor/k300-min20-s0.8-canais-v8_regioes.png" width="260"><br><sub>6 regiões; maior: 47,9%</sub></td></tr>
<tr><td>Cousty, corte do meio (cerca de 100 regiões)</td><td><img src="isoluminante/cousty/cinza/lambda0-v8_regioes.png" width="260"><br><sub>λ = 0: 1 região; maior: 100,0%</sub></td><td><img src="isoluminante/cousty/cor/lambda0-v8_regioes.png" width="260"><br><sub>λ = 0: 2 regiões; maior: 50,0%</sub></td></tr>
<tr><td>Cousty, mapa de saliência</td><td><img src="isoluminante/cousty/cinza/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td><td><img src="isoluminante/cousty/cor/hierarquia-v8_saliencia.png" width="260"><br><sub>hierarquia inteira</sub></td></tr>
<tr><td>IFT, sementes</td><td><img src="isoluminante/ift/cinza/isoluminante-v8-fmax_sementes.png" width="260"><br><sub>6 sementes</sub></td><td><img src="isoluminante/ift/cor/isoluminante-v8-fmax_sementes.png" width="260"><br><sub>6 sementes</sub></td></tr>
<tr><td>IFT, f_max</td><td><img src="isoluminante/ift/cinza/isoluminante-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 50,9%; acurácia: 91,2%</sub></td><td><img src="isoluminante/ift/cor/isoluminante-v8-fmax_regioes.png" width="260"><br><sub>rótulo 1 (objeto): 50,0%; acurácia: 100,0%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 0</td><td><img src="isoluminante/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>1 região; maior: 100,0%</sub></td><td><img src="isoluminante/arborescencia/cor/lambda30-alfa0-v8_regioes.png" width="260"><br><sub>2 regiões; maior: 50,0%</sub></td></tr>
<tr><td>arborescência, λ = 30, α = 1</td><td><img src="isoluminante/arborescencia/cinza/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>1 região; maior: 100,0%</sub></td><td><img src="isoluminante/arborescencia/cor/lambda30-alfa1-v8_regioes.png" width="260"><br><sub>2 regiões; maior: 50,0%</sub></td></tr>
</table>

## Felzenszwalb e Huttenlocher (F&H)

Cada célula: regiões · porcentagem dos pixels na maior região · tempo de segmentação.

| Imagem | k | cinza | cor, canais | cor, rgb |
| --- | --- | --- | --- | --- |
| `astronaut` | 100 | 1215 · 11,3% · 131 ms | 2346 · 6,1% · 372 ms | 815 · 5,5% · 111 ms |
| `astronaut` | 300 | 531 · 16,8% · 105 ms | 1471 · 16,5% · 474 ms | 325 · 5,5% · 99 ms |
| `astronaut` | 1000 | 252 · 16,8% · 79 ms | 878 · 16,8% · 285 ms | 165 · 10,2% · 100 ms |
| `camera` | 100 | 1061 · 6,7% · 153 ms | 1061 · 6,7% · 106 ms | — |
| `camera` | 300 | 537 · 13,6% · 122 ms | 537 · 13,6% · 122 ms | — |
| `camera` | 1000 | 294 · 14,7% · 112 ms | 294 · 14,7% · 126 ms | — |
| `chelsea` | 100 | 580 · 4,9% · 49 ms | 1399 · 3,6% · 187 ms | 312 · 2,2% · 66 ms |
| `chelsea` | 300 | 288 · 7,7% · 50 ms | 915 · 7,0% · 197 ms | 166 · 5,8% · 59 ms |
| `chelsea` | 1000 | 153 · 8,7% · 44 ms | 603 · 6,9% · 171 ms | 90 · 13,4% · 50 ms |
| `coffee` | 100 | 1120 · 10,0% · 82 ms | 2739 · 3,1% · 345 ms | 638 · 3,6% · 124 ms |
| `coffee` | 300 | 518 · 13,9% · 92 ms | 1940 · 3,6% · 341 ms | 335 · 3,8% · 146 ms |
| `coffee` | 1000 | 271 · 16,1% · 96 ms | 1219 · 4,9% · 324 ms | 197 · 8,5% · 118 ms |
| `formas_ruido` | 100 | 7 · 97,2% · 2 ms | 143 · 4,6% · 10 ms | 26 · 19,5% · 3 ms |
| `formas_ruido` | 300 | 7 · 97,0% · 2 ms | 53 · 15,8% · 10 ms | 13 · 63,1% · 3 ms |
| `formas_ruido` | 1000 | 7 · 97,0% · 2 ms | 15 · 64,1% · 9 ms | 6 · 65,8% · 3 ms |
| `isoluminante` | 100 | 1 · 100,0% · 1 ms | 6 · 47,9% · 5 ms | 6 · 47,9% · 1 ms |
| `isoluminante` | 300 | 1 · 100,0% · 1 ms | 6 · 47,9% · 4 ms | 6 · 47,9% · 1 ms |
| `isoluminante` | 1000 | 1 · 100,0% · 1 ms | 6 · 47,9% · 3 ms | 6 · 47,9% · 1 ms |

A `camera` tem um só canal: em cor, a estratégia não se aplica, e a coluna `canais` mostra a execução única.

## Cousty et al.

Os três cortes escolhidos pela curva (menores λ com no máximo 1000, 100 e 10 regiões). Cada célula: λ, regiões e porcentagem dos pixels na maior região. O tempo é o da MST mais um corte.

| Imagem | Modo | fino | médio | grosso | tempo |
| --- | --- | --- | --- | --- | --- |
| `astronaut` | cinza | λ = 26: 912 · 99,3% | λ = 49: 100 · 100,0% | λ = 61: 10 · 100,0% | 90 ms |
| `astronaut` | cor | λ = 27: 924 · 99,3% | λ = 49: 98 · 100,0% | λ = 62: 10 · 100,0% | 139 ms |
| `camera` | cinza | λ = 27: 980 · 99,0% | λ = 44: 94 · 100,0% | λ = 63: 10 · 100,0% | 218 ms |
| `camera` | cor | λ = 27: 980 · 99,0% | λ = 44: 94 · 100,0% | λ = 63: 10 · 100,0% | 140 ms |
| `chelsea` | cinza | λ = 10: 990 · 98,3% | λ = 16: 92 · 99,9% | λ = 23: 9 · 100,0% | 61 ms |
| `chelsea` | cor | λ = 11: 854 · 98,6% | λ = 17: 83 · 99,9% | λ = 26: 9 · 100,0% | 65 ms |
| `coffee` | cinza | λ = 24: 948 · 99,3% | λ = 44: 96 · 99,9% | λ = 64: 9 · 100,0% | 109 ms |
| `coffee` | cor | λ = 26: 951 · 99,3% | λ = 46: 97 · 99,9% | λ = 70: 10 · 100,0% | 104 ms |
| `formas_ruido` | cinza | λ = 5: 612 · 90,1% | λ = 9: 84 · 99,0% | λ = 14: 8 · 99,9% | 2 ms |
| `formas_ruido` | cor | λ = 12: 798 · 61,0% | λ = 16: 52 · 68,7% | λ = 18: 10 · 69,0% | 3 ms |
| `isoluminante` | cinza | λ = 0: 1 · 100,0% | — | — | 1 ms |
| `isoluminante` | cor | λ = 0: 2 · 50,0% | — | — | 1 ms |

Quando o mesmo λ atende a mais de um alvo, ele aparece uma só vez: `isoluminante`. Na galeria, o corte do meio é então o único ou o do meio dos que existem.

Curva regiões × λ (trecho de `curva_cousty.csv`, vizinhança 8, sem mediana):

| Imagem | Modo | λ = 0 | λ = 1 | λ = 2 | λ = 5 | λ = 10 | λ = 20 | λ = 30 | λ = 50 | λ = 75 | λ = 100 | λ = 150 | λ = 255 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `astronaut` | cinza | 152190 | 76125 | 49305 | 20781 | 7826 | 1832 | 612 | 85 | 4 | 3 | 1 | 1 |
| `astronaut` | cor | 227523 | 173267 | 95628 | 29743 | 10540 | 2225 | 667 | 91 | 4 | 3 | 1 | 1 |
| `camera` | cinza | 134323 | 78603 | 56826 | 25216 | 8221 | 2014 | 736 | 39 | 2 | 1 | 1 | 1 |
| `camera` | cor | 134323 | 78603 | 56826 | 25216 | 8221 | 2014 | 736 | 39 | 2 | 1 | 1 | 1 |
| `chelsea` | cinza | 90862 | 47862 | 28246 | 7361 | 990 | 20 | 4 | 1 | 1 | 1 | 1 | 1 |
| `chelsea` | cor | 117335 | 87744 | 51294 | 10918 | 1282 | 29 | 6 | 1 | 1 | 1 | 1 | 1 |
| `coffee` | cinza | 150386 | 80319 | 53411 | 22249 | 7723 | 1618 | 482 | 53 | 5 | 1 | 1 | 1 |
| `coffee` | cor | 224233 | 164118 | 103462 | 36314 | 10672 | 2051 | 591 | 62 | 7 | 2 | 1 | 1 |
| `formas_ruido` | cinza | 7922 | 5565 | 3605 | 612 | 46 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| `formas_ruido` | cor | 9216 | 9196 | 9085 | 7696 | 2204 | 4 | 3 | 3 | 3 | 1 | 1 | 1 |
| `isoluminante` | cinza | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| `isoluminante` | cor | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 1 |

## IFT

Sementes de objeto (rótulo 1) e de fundo (rótulo 2). Rótulo 1: porcentagem dos pixels que ficam com o objeto. Diferença: porcentagem dos pixels com rótulo diferente entre `f_max` e `f_sum`. A acurácia compara com o gabarito das sintéticas, pela correspondência de `dados/README.md`.

| Imagem | Modo | Sementes (objeto + fundo) | Rótulo 1, f_max | Rótulo 1, f_sum | Diferença | Acurácia, f_max | Acurácia, f_sum | Grade 3×3 (regiões) | Tempo, f_max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `astronaut` | cinza | 8 + 8 | 53,6% | 45,9% | 7,9% | — | — | 9 | 86 ms |
| `astronaut` | cor | 8 + 8 | 54,3% | 49,0% | 5,6% | — | — | 9 | 104 ms |
| `camera` | cinza | 3 + 7 | 35,0% | 35,8% | 7,5% | — | — | 9 | 135 ms |
| `camera` | cor | 3 + 7 | 35,0% | 35,8% | 7,5% | — | — | 9 | 144 ms |
| `chelsea` | cinza | 8 + 6 | 70,9% | 66,7% | 11,9% | — | — | 9 | 75 ms |
| `chelsea` | cor | 8 + 6 | 71,5% | 67,1% | 12,2% | — | — | 9 | 78 ms |
| `coffee` | cinza | 6 + 8 | 46,6% | 51,0% | 5,6% | — | — | 9 | 104 ms |
| `coffee` | cor | 6 + 8 | 48,1% | 51,9% | 7,1% | — | — | 9 | 130 ms |
| `formas_ruido` | cinza | 4 + 4 | 51,7% | 57,7% | 15,7% | 70,9% | 70,7% | 9 | 3 ms |
| `formas_ruido` | cor | 4 + 4 | 30,9% | 47,3% | 16,3% | 100,0% | 83,7% | 9 | 3 ms |
| `isoluminante` | cinza | 3 + 3 | 50,9% | 50,9% | 0,0% | 91,2% | 91,2% | 9 | 1 ms |
| `isoluminante` | cor | 3 + 3 | 50,0% | 50,0% | 0,0% | 100,0% | 100,0% | 9 | 1 ms |

## Arborescência geradora mínima

Raiz virtual ligada a cada pixel por um arco de custo λ; peso `w(p→q) = d(p, q) + α·max(0, I(q) − I(p))`. Cada célula: regiões · maior região · tempo de segmentação.

| Imagem | Modo | λ = 30, α = 0 | λ = 30, α = 1 |
| --- | --- | --- | --- |
| `astronaut` | cinza | 623 · 99,6% · 597 ms | 1646 · 11,5% · 324 ms |
| `astronaut` | cor | 667 · 99,6% · 1116 ms | 1802 · 11,5% · 334 ms |
| `camera` | cinza | 745 · 99,1% · 883 ms | 2950 · 14,9% · 294 ms |
| `camera` | cor | 745 · 99,1% · 719 ms | 2950 · 14,9% · 285 ms |
| `chelsea` | cinza | 4 · 100,0% · 358 ms | 149 · 11,4% · 143 ms |
| `chelsea` | cor | 6 · 100,0% · 566 ms | 155 · 10,5% · 152 ms |
| `coffee` | cinza | 491 · 99,7% · 544 ms | 2094 · 15,2% · 215 ms |
| `coffee` | cor | 591 · 99,6% · 818 ms | 2315 · 14,5% · 218 ms |
| `formas_ruido` | cinza | 1 · 100,0% · 16 ms | 3 · 100,0% · 8 ms |
| `formas_ruido` | cor | 3 · 69,1% · 25 ms | 20 · 36,0% · 8 ms |
| `isoluminante` | cinza | 1 · 100,0% · 7 ms | 1 · 100,0% · 16 ms |
| `isoluminante` | cor | 2 · 50,0% · 7 ms | 2 · 50,0% · 8 ms |

Par da issue #7 (`camera`, cinza): em cinza, α = 0 com λ = 30 e α = 1 com λ = 60 têm a mesma simetrização por máximo, e a diferença vem só da direção dos arcos. Simétrica (λ = 30, α = 0, à esquerda): 745 regiões; maior: 99,1%; assimétrica (λ = 60, α = 1, à direita): 247 regiões; maior: 34,9%.

<img src="camera/arborescencia/cinza/lambda30-alfa0-v8_regioes.png" width="260"> <img src="camera/arborescencia/cinza/lambda60-alfa1-v8_regioes.png" width="260">

## Tempo de segmentação

Milissegundos de `ms_segmentacao`, em cinza / em cor, numa única execução. F&H com k = 300 (em cor, por canais: três execuções do método); Cousty com o corte médio; IFT com `f_max`.

| Imagem | Pixels | F&H | Cousty | IFT | Arborescência, α = 0 | Arborescência, α = 1 |
| --- | --- | --- | --- | --- | --- | --- |
| `astronaut` | 262.144 | 105 / 474 | 90 / 141 | 86 / 104 | 597 / 1116 | 324 / 334 |
| `camera` | 262.144 | 122 / 122 | 217 / 141 | 135 / 144 | 883 / 719 | 294 / 285 |
| `chelsea` | 135.300 | 50 / 197 | 60 / 65 | 75 / 78 | 358 / 566 | 143 / 152 |
| `coffee` | 240.000 | 92 / 341 | 109 / 104 | 104 / 130 | 544 / 818 | 215 / 218 |
| `formas_ruido` | 9.216 | 2 / 10 | 2 / 3 | 3 / 3 | 16 / 25 | 8 / 8 |
| `isoluminante` | 9.216 | 1 / 4 | 1 / 1 | 1 / 1 | 7 / 7 | 16 / 8 |

## Comparações extras

**Vizinhança 8 × 4** (`coffee`, F&H, k = 300):

| Modo | vizinhança 8 | vizinhança 4 |
| --- | --- | --- |
| cinza | 518 · 13,9% · 92 ms | 585 · 8,5% · 57 ms |
| cor | 1940 · 3,6% · 341 ms | 1915 · 4,8% · 167 ms |

**Sem × com mediana 3×3** (`formas_ruido`; F&H com k = 300 e acurácia da IFT):

| Modo | F&H sem mediana | F&H com mediana | acurácia da IFT sem mediana | acurácia da IFT com mediana |
| --- | --- | --- | --- | --- |
| cinza | 7 · 97,0% · 2 ms | 1 · 100,0% · 2 ms | 70,9% | 70,1% |
| cor | 53 · 15,8% · 10 ms | 78 · 23,1% · 8 ms | 100,0% | 100,0% |

## O que os resultados mostram

1. **O cinza perde a informação que separa as classes nas sintéticas.** Na `formas_ruido`, as formas e o fundo diferem quase só na cor (ver `dados/README.md`): a F&H deixa 97,0% dos pixels na maior região em cinza e 15,8% em cor, e a IFT, com as mesmas sementes, acerta 70,9% em cinza e 100,0% em cor. Na `isoluminante`, as metades têm a mesma luminância e todas as arestas pesam 0 em cinza: a F&H dá 1 região em cinza e 6 em cor, e a IFT acerta 91,2% em cinza, com a fronteira decidida pelo desempate, e 100,0% em cor.
2. **Em cor, a F&H por canais divide mais.** Nas imagens naturais coloridas, com os três valores de k, a estratégia `canais` dá mais regiões que o cinza, e o cinza mais que `rgb`, em todos os 9 casos: uma borda em qualquer canal separa os pixels, enquanto `rgb` usa um só peso.
3. **O limiar global do Cousty encadeia.** No corte mais fino, com 854 a 990 regiões, a maior região já tem 98,3% a 99,3% dos pixels nas imagens naturais: um caminho de passos pequenos liga quase toda a imagem, e as demais regiões são fragmentos isolados por bordas fortes. A F&H com k = 300, com 288 a 1940 regiões, tem a maior região com 3,6% a 16,8%: o predicado adaptativo evita o encadeamento. A hierarquia não se perde: o mapa de saliência guarda todos os níveis.
4. **A direção dos arcos muda a arborescência.** Com pesos simétricos (α = 0), ela reproduz o corte λ do Cousty, a menos de empates em w = λ, e também encadeia: a maior região tem 99,1% a 100,0% dos pixels nas imagens naturais. Com α = 1, subir para um pixel mais claro custa mais que descer, e a maior região cai para 10,5% a 15,2%.
5. **`f_max` × `f_sum`.** Com as mesmas sementes, os rótulos diferem em 0,0% a 16,3% dos pixels, conforme a imagem e o modo (tabela da IFT): `f_sum` acumula as pequenas diferenças ao longo do caminho e penaliza caminhos longos em regiões com ruído ou textura, enquanto `f_max` só vê o maior passo.
