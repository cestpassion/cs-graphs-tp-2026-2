# scripts: experimentos e figuras

Esta pasta tem os três scripts que transformam o programa `grafoseg` em resultados reproduzíveis e no material do relatório. [`experimentos.sh`](experimentos.sh) roda todos os métodos sobre as imagens de [`dados/`](../dados/README.md) e regenera [`resultados/`](../resultados/README.md); [`figuras.py`](figuras.py) lê esses resultados, sem rodar nenhum método, e gera `resultados/README.md` e a pasta `relatorio/figuras/`; [`gerar_sinteticas.py`](gerar_sinteticas.py) gera as duas imagens sintéticas e os seus gabaritos. Para entender o conjunto, comece pelo [fluxo](#fluxo-completo) e depois leia `experimentos.sh`, que é o script que decide o que é medido. A seção [Experimentos](../README.md#experimentos) do README principal resume os parâmetros; aqui está o funcionamento e o porquê de cada escolha.

## Fluxo completo

```mermaid
flowchart TD
    G["scripts/gerar_sinteticas.py"] --> D["dados/imagens e dados/gabaritos"]
    F["fotos do scikit-image"] --> D
    S["dados/sementes/*.csv"] --> E
    D --> E["make experimentos: compila build/grafoseg e roda scripts/experimentos.sh"]
    E --> R["resultados/: figuras PNG, metricas.csv, curva_cousty.csv"]
    R --> P["scripts/figuras.py"]
    D --> P
    S --> P
    P --> RM["resultados/README.md"]
    P --> FIG["relatorio/figuras/: paineis, curva_cousty.dat, resultados.tex"]
    FIG --> Z["pasta figuras/ do projeto LaTeX do zip"]
    Z --> X["XeLaTeX no Overleaf ou latexmk"]
    X --> PDF["relatorio/*.pdf"]
    Z --> ZIP["relatorio/*.zip"]
```

Na prática, na raiz do repositório:

```text
python3 scripts/gerar_sinteticas.py   # só se as sintéticas mudarem; já estão versionadas
make experimentos                     # no Windows: mingw32-make experimentos
python3 scripts/figuras.py            # no Windows: python scripts/figuras.py
```

O que é versionado e o que não é:

- `dados/` e `resultados/` são versionados. `resultados/` só é produzida por `make experimentos` (regra do [README principal](../README.md#resultados)), e `resultados/README.md` só por `figuras.py`: nenhum dos dois se edita à mão.
- `relatorio/figuras/` **não** é versionada (o [`.gitignore`](../.gitignore) ignora tudo em `relatorio/` menos `*.pdf` e `*.zip`). Ela é a pasta `figuras/` do projeto LaTeX que está em `relatorio/TP_de_Grafos___Segmentação_de_Imagens.zip`: o `main.tex` do zip usa `\graphicspath{{figuras/}}` e `\input{figuras/resultados}`. Quando os resultados mudam, a pasta gerada substitui a `figuras/` do projeto, o relatório é recompilado com XeLaTeX (ver [Ambiente](../README.md#ambiente)), e o PDF e o zip atualizados voltam para `relatorio/`.

Os três scripts usam caminhos relativos à raiz do repositório, calculados a partir da posição do próprio script (`cd "$(dirname "$0")/.."` no bash, `Path(__file__).resolve().parent.parent` em `figuras.py` e `Path(__file__).resolve().parents[1]` em `gerar_sinteticas.py`); por isso funcionam chamados de qualquer pasta.

## `experimentos.sh`

Uso: `make experimentos`, que primeiro compila `build/grafoseg` (alvo `all`) e depois chama `bash scripts/experimentos.sh build/grafoseg` ([Makefile](../Makefile), alvo `experimentos`). Também dá para chamar `bash scripts/experimentos.sh [executável]` direto; sem argumento, o script usa `build/grafoseg`. Se o caminho dado (ou o padrão) não for um executável, ele tenta o mesmo caminho com `.exe`, o que cobre o Windows. Sem executável, termina com código 1 e a mensagem `Executável não encontrado: <caminho> (rode make antes)`. Também termina com erro se `dados/imagens/` não tiver nenhum PNG.

O script usa `set -euo pipefail`: qualquer execução do `grafoseg` que termine com erro interrompe tudo, e `resultados/` fica incompleta em vez de silenciosamente errada.

### O que apaga e o que grava

1. Apaga tudo o que está diretamente dentro de `resultados/`, **menos** `resultados/README.md` (`find ... ! -name README.md -exec rm -rf`). O README fica porque é gerado por `figuras.py` a partir dos resultados, e não pelo programa.
2. Cria uma pasta temporária (`mktemp -d`), apagada no fim por `trap ... EXIT`, para o que não deve ir para `resultados/`: a saída padrão da última execução (`ultima.txt`) e as figuras descartáveis da execução que calcula a curva do Cousty.
3. Cada execução passa pela função `roda`, que acrescenta `--saida resultados --metricas resultados/metricas.csv` aos argumentos. Assim, todas as figuras caem em `resultados/<imagem>/<método>/<modo>/` (nomes no [README principal](../README.md#resultados)) e todas as medições, num único CSV. O CSV é aberto em modo de acréscimo, o cabeçalho só é escrito quando o arquivo não existe ou está vazio, e um arquivo que já começa com outro cabeçalho é recusado com erro, para não misturar colunas (`acrescentarCsv`, em [`src/app/Saidas.cpp`](../src/app/Saidas.cpp)).
4. A curva do Cousty vai para `resultados/curva_cousty.csv`, com as colunas `imagem,modo,vizinhanca,mediana,lambda,regioes` (`registrarCurva`, em [`src/app/AppCousty.cpp`](../src/app/AppCousty.cpp)).

### Execuções e parâmetros

Para cada imagem de `dados/imagens/*.png` e para cada modo (`cinza` e `cor`), o laço principal faz, sempre com vizinhança 8 (o padrão do programa, que é a vizinhança usada no artigo da F&H):

```text
para cada imagem em dados/imagens/*.png:
    para cada modo em {cinza, cor}:
        fh: k em {100, 300, 1000}
            cinza: uma execução
            cor:   --estrategia-cor canais; se a imagem tem 3 canais, também rgb
        cousty: execução só para a curva (lambda 0..255), figuras descartadas
                lambdas = menores λ da curva com no máximo 1000, 100 e 10 regiões
                execução com --lambdas <lambdas>  (cortes + mapa de saliência)
        ift: se existe dados/sementes/<imagem>.csv: --custo max e --custo soma
             --grade 3x3 --custo max
        arborescencia: --lambda 30 --alfa 0  e  --lambda 30 --alfa 1
```

Por que esses parâmetros:

- **F&H.** Três valores de `k` mostram o efeito da escala de observação (`k` maior, regiões maiores). Tamanho mínimo 20 e σ = 0,8 são os padrões do programa ([`Opcoes.hpp`](../src/app/Opcoes.hpp)) e não aparecem no comando. Em cor, `canais` é a estratégia do artigo (uma segmentação por canal, depois a interseção), e `rgb` é a alternativa com um só peso de cor; rodar as duas permite compará-las com o cinza.
- **A exceção da `camera`.** Ela tem 1 canal, e em imagem de 1 canal a estratégia de cor não se aplica nem entra no nome da saída. Uma execução com `rgb` gravaria as mesmas figuras com o mesmo nome. Por isso o script olha a saída padrão da execução com `canais` (`grep -q -- '-canais-'` em `ultima.txt`, em que a `fh` imprime a linha `Imagem ...: <parametros>`, com os mesmos parâmetros do nome das figuras; ver `executarFH` em [`src/app/AppFH.cpp`](../src/app/AppFH.cpp)) e só roda `rgb` quando os parâmetros têm `-canais-`.
- **Cousty.** O λ é um limiar absoluto de peso, e o mesmo λ dá números de regiões muito diferentes conforme a imagem e o modo. Escolher o λ pelo número de regiões ([próxima seção](#escolha-dos-λ-do-cousty-pela-curva)) deixa os cortes comparáveis entre imagens e com a F&H. A execução com `--lambdas` também grava o mapa de saliência, que resume a hierarquia inteira.
- **IFT.** As sementes de [`dados/sementes/`](../dados/README.md#sementes-para-ift) são as mesmas nos dois modos. `f_max` é a função de custo principal; `f_sum` (opção `--custo soma`, nome `fsum`) serve para comparar. A grade 3×3 com `f_max` é a comparação sem conhecimento do conteúdo: as sementes ficam numa grade regular, uma por célula e cada uma com o seu rótulo (`sementesEmGrade`, em [`src/segmentacao/IFT.hpp`](../src/segmentacao/IFT.hpp)), e não sobre o objeto. Sem CSV de sementes, o script avisa e roda só a grade.
- **Arborescência.** λ = 30 é o custo do arco da raiz virtual a cada pixel. Com α = 0 os pesos são simétricos, e com α = 1 subir para um pixel mais claro custa mais que descer; o par mostra o efeito da direção dos arcos.

### Escolha dos λ do Cousty pela curva

A curva é calculada pelo próprio programa, numa execução `cousty` com `--curva resultados/curva_cousty.csv` (com `--lambdas 0` e `--saida` na pasta temporária, porque essa execução também gravaria figuras). O programa monta a MST uma vez e conta, para cada λ inteiro de 0 a 255 (`lambdasDaCurva`), o número de regiões do corte λ:

$$R(\lambda) = n - \lvert\{e \in \text{MST} : w(e) \le \lambda\}\rvert$$

sem montar rótulos (`curvaRegioes`, em [`src/segmentacao/Cousty.cpp`](../src/segmentacao/Cousty.cpp)). Ela ordena os $n-1$ pesos da MST e faz uma busca binária por λ, em $O(n \log n + 256 \log n)$. Como os pesos estão em [0, 255] nos dois modos ([Convenções](../README.md#convenções)), λ = 255 junta todas as arestas, e a curva sempre chega a 1 região.

Depois, a função `lambdaPara` do script lê a curva com `awk` e devolve o **menor λ inteiro** com no máximo 1000, 100 e 10 regiões, filtrando a imagem, o modo, a vizinhança 8 e as linhas sem mediana (`mediana = 0`). Como a curva sempre chega a 1 região, o λ existe para os três alvos. Os três valores passam por `sort -n -u` e viram a lista de `--lambdas`. Quando o mesmo λ atende a mais de um alvo, ele aparece uma vez só, e a execução tem menos de três cortes (é o que acontece na `isoluminante`, em que λ = 0 já atende aos três alvos). Os alvos 1000, 100 e 10 dão um corte fino, um médio e um grosso; o fino fica da ordem do número de regiões da F&H com `k` = 300 (tabelas da F&H e do Cousty em [resultados/README.md](../resultados/README.md#cousty-et-al)), o que permite comparar os dois métodos no mesmo nível de detalhe.

### Comparações extras

Depois do laço principal, sete execuções a mais, que existem para responder a perguntas específicas no relatório:

| Comparação | Execuções | Pergunta |
| --- | --- | --- |
| vizinhança 4 × 8 | `fh` na `coffee`, `k` = 300, `--vizinhanca 4`, cinza e cor | quanto a vizinhança muda a F&H (a vizinhança 8 já está no laço) |
| mediana | `fh` (`k` = 300) e `ift` (sementes, `f_max`) na `formas_ruido`, com `--mediana`, cinza e cor | filtrar o ruído resolve o cinza nessa imagem? |
| simétrica × assimétrica | `arborescencia` na `camera`, cinza, λ = 60 e α = 1 | a diferença vem só da direção dos arcos? |

O último par precisa de uma linha de justificativa. Em cinza, com $d = |I(p) - I(q)|$, o peso assimétrico com α = 1 é $w(p \to q) = d + \max(0, I(q) - I(p))$; num sentido ele vale $2d$ e no outro $d$, e a simetrização por máximo dá $2d$. Dividindo pesos e λ por $1 + \alpha = 2$, a versão simétrica dessa configuração é α = 0 com λ = 30, que já está no laço principal. Comparar λ = 30, α = 0 com λ = 60, α = 1 isola o efeito da direção.

Cada comparação extra só roda se a imagem correspondente existir em `dados/imagens/`.

### Verificações do fim

Antes de terminar, o script confere duas coisas e sai com código 1 se alguma falhar:

1. **Saídas em `cinza/` e `cor/`.** Para cada imagem, cada um dos quatro métodos (`fh`, `cousty`, `ift`, `arborescencia`) e cada modo, a pasta `resultados/<imagem>/<método>/<modo>/` tem de existir e não estar vazia.
2. **Nomes repetidos.** Duas linhas de `metricas.csv` com a mesma imagem, método, modo e parâmetros (colunas 1, 4, 5 e 6) indicariam que a segunda execução sobrescreveu as figuras da primeira, já que o nome das figuras é exatamente `<parametros>_<tipo>.png`. O script procura essas linhas com `awk | sort | uniq -d` e as lista.

Se tudo passar, imprime o número de linhas de `metricas.csv` e lembra de rodar `figuras.py`.

### Quantas execuções e quanto tempo

Com as seis imagens atuais (cinco com 3 canais, a `camera` com 1), uma execução completa conferida numa cópia do repositório faz:

| | Quantidade | Conta |
| --- | --- | --- |
| execuções da `fh` | 55 | cinza 6 × 3; cor 5 × 6 + 3 (`camera`); mais 4 extras |
| execuções do `cousty` com cortes | 12 | 6 imagens × 2 modos |
| execuções do `cousty` só para a curva | 12 | não entram em `metricas.csv` |
| execuções da `ift` | 38 | 12 × 3; mais 2 extras |
| execuções da `arborescencia` | 25 | 12 × 2; mais 1 extra |
| **chamadas do `grafoseg`** | **142** | 130 medidas mais as 12 da curva |
| linhas de `metricas.csv` | 150 | 130 execuções, mas o `cousty` grava uma linha por λ: 10 execuções com 3 cortes e as 2 da `isoluminante` com 1 |
| linhas de `curva_cousty.csv` | 3072 | 6 imagens × 2 modos × 256 valores de λ |
| figuras PNG em `resultados/` | 538 | |

O tempo é dominado pelas próprias execuções do programa, e a soma das colunas de tempo de `metricas.csv` fica perto do tempo total. Com os tempos registrados no `metricas.csv` versionado, a rodada inteira fica abaixo de um minuto (é o "menos de um minuto" do README principal); numa máquina mais lenta, pode passar disso. O número de regiões, a curva e as figuras não dependem da máquina: rodando de novo, as 538 figuras, a curva e as colunas de `metricas.csv` até `regioes` saíram idênticas às versionadas, e só os tempos mudaram.

### Requisitos

- `bash` e as ferramentas POSIX usadas pelo script (`awk`, `find`, `grep`, `sort`, `uniq`, `paste`, `mktemp`, `ls`, `wc`, `basename`, `dirname`). No Linux, as do sistema. No Windows, o `bash` do Git (Git Bash) precisa estar no `PATH`, porque o `Makefile` roda as receitas no `cmd.exe` e chama `bash scripts/experimentos.sh build/grafoseg.exe`.
- O [`.gitattributes`](../.gitattributes) força fim de linha LF em `*.sh`: com CRLF, o bash falharia com `\r: command not found`. Também força LF em `*.csv` (as sementes), para que um checkout no Windows não deixe `\r` nos campos; o leitor de sementes do programa (`lerSementes`, em [`src/segmentacao/IFT.hpp`](../src/segmentacao/IFT.hpp)) aceita `\n` e `\r\n` de qualquer forma.

## `figuras.py`

Uso, **depois** de `make experimentos`: `python3 scripts/figuras.py` (no Windows, `python scripts/figuras.py`). Como os caminhos vêm da posição do script, ele pode ser chamado de qualquer pasta. O script **não roda nenhum método**: só lê arquivos, reduz figuras e escreve texto. Se `resultados/metricas.csv` não existir, sai com a mensagem `resultados/metricas.csv não existe: rode make experimentos antes`. Leva poucos segundos. No fim, imprime onde gravou as figuras (`relatorio/figuras`) e o `resultados/README.md`.

### O que lê

- `resultados/metricas.csv`: regiões e tempo de segmentação de cada execução, e a lista de execuções.
- `resultados/curva_cousty.csv`: a curva regiões × λ.
- As figuras `<parametros>_regioes.png` de `resultados/`, achadas pela coluna `parametros` do CSV (o nome do arquivo é exatamente `<parametros>_<tipo>.png`, garantido por `caminhoSaida` em [`Saidas.cpp`](../src/app/Saidas.cpp)), e os mapas de saliência `hierarquia-v8_saliencia.png`.
- `dados/imagens/`, `dados/sementes/` e `dados/gabaritos/`.

### O que grava em `relatorio/figuras/`

A função `main` escolhe, para cada imagem e modo, os painéis do relatório e os reduz para 400 pixels de largura (`reduzir`): as fotos com filtro LANCZOS, e as sintéticas de 96 px, que são ampliadas, com NEAREST, para não borrar os pixels. Com as seis imagens atuais, são 77 arquivos:

| Arquivo | Conteúdo |
| --- | --- |
| `<imagem>_<modo>_original.png` | a imagem de entrada; no modo cinza, convertida para cinza |
| `<imagem>_<modo>_fh.png` | F&H com `k` = 300 (em cor, a estratégia `canais` quando a imagem tem 3 canais) |
| `<imagem>_<modo>_cousty.png` | o mapa de saliência do Cousty, que resume a hierarquia inteira |
| `<imagem>_<modo>_ift.png` | IFT com as sementes e `f_max` |
| `<imagem>_<modo>_arb0.png`, `..._arb1.png` | arborescência com λ = 30 e α = 0 ou α = 1 |
| `arborescencia_camera_original.png`, `..._sim.png`, `..._assim.png` | o par simétrico × assimétrico da `camera` em cinza |
| `curva_cousty.dat` | a curva regiões × λ (vizinhança 8, sem mediana) como tabela separada por espaços, no formato que o pgfplots lê: uma coluna `lambda` (0 a 255) e uma por imagem e modo, com o nome sem `_` (`coffeecinza`, `formasruidocor`) |
| `resultados.tex` | as macros com os números do texto (abaixo) |

São 6 imagens × 2 modos × 6 painéis, mais os 3 da `camera`, mais os dois arquivos de texto.

### As macros de `resultados.tex`

O relatório não digita nenhum número de resultado: o texto e as legendas usam macros definidas em `resultados.tex`, e uma nova rodada dos experimentos atualiza tudo de uma vez. Cada macro é um `\providecommand` que monta o nome de um comando interno com `\csname` (por exemplo, `\Reg{coffee}{cor}{fh}` expande para o comando `reg@coffee@cor@fh`), e cada valor é um `\expandafter\def\csname ...\endcsname{...}`. As porcentagens saem com uma casa e vírgula decimal (`decimal`).

| Macro | Valor |
| --- | --- |
| `\Reg{imagem}{modo}{painel}` | número de regiões, da coluna `regioes` |
| `\Seg{imagem}{modo}{painel}` | tempo de segmentação em ms, de `ms_segmentacao`, arredondado |
| `\Maior{imagem}{modo}{painel}` | porcentagem dos pixels na maior região |
| `\LambdaCousty{imagem}{modo}` | o λ do corte do meio do Cousty |
| `\Objeto{imagem}{modo}` | porcentagem dos pixels no rótulo 1 (objeto) na IFT com as sementes e `f_max` |
| `\Acuracia{imagem}{modo}` | acurácia dessa mesma IFT, só nas imagens com gabarito |

Os painéis das três primeiras macros são `fh`, `fhrgb` (quando existe), `cousty` (o corte do meio), `coustyfino` (o corte de menor λ), `ift`, `iftsoma`, `grade`, `arb0` e `arb1`, mais `arbsim` e `arbassim` para a `camera` em cinza. O corte do meio é o elemento central da lista de cortes ordenada por λ: com três cortes, o de cerca de 100 regiões; com um só, ele mesmo.

A **maior região** é calculada na figura de regiões, que tem uma cor por região: é a cor mais frequente (`maior_regiao`, com `Image.getcolors`). A cor de cada região é uma função fixa do rótulo, e duas regiões só recebem a mesma cor em casos raros; nos resultados atuais isso acontece apenas com duas regiões de 1 pixel (ver as [perguntas da entrevista](../docs/perguntas-entrevista.md#saídas-filtros-e-métricas-8)), o que não muda a maior região.

### Acurácia com gabarito

Só as imagens sintéticas têm gabarito: PNG de um canal com classes 0 e 1 ([`dados/README.md`](../dados/README.md#imagens-sintéticas)). A acurácia é calculada para a IFT, a partir das figuras, sem rodar o método de novo:

1. `rotulos_da_ift` abre a figura de regiões da IFT e lê, nas coordenadas de cada semente do CSV, a cor do pixel. Como o pixel de uma semente sempre fica com o rótulo dela, isso dá a correspondência cor → rótulo. O script para com erro se duas sementes de rótulos diferentes tiverem a mesma cor ou se sobrar alguma cor sem semente.
2. O dicionário `GABARITO` traduz rótulo em classe, pela tabela de [`dados/README.md`](../dados/README.md#sementes-para-ift): na `formas_ruido`, rótulo 1 → classe 1 e rótulo 2 → classe 0; na `isoluminante`, rótulo 1 → classe 0 e rótulo 2 → classe 1.
3. A acurácia é a fração dos pixels em que a classe do rótulo coincide com o gabarito:

$$\text{acurácia} = \frac{100}{|V|} \sum_{p \in V} [\, c(\ell(p)) = g(p) \,]$$

em que $\ell(p)$ é o rótulo da IFT, $c$ a tradução rótulo → classe e $g(p)$ a classe no gabarito.

O mesmo cálculo dá `\Objeto` (a fração dos pixels com rótulo 1, em todas as imagens) e as colunas de acurácia e de diferença entre `f_max` e `f_sum` em `resultados/README.md`.

### `resultados/README.md`

A função `escrever_readme` grava `resultados/README.md` inteiro: organização da pasta, colunas dos CSVs, imagens e parâmetros, galeria (com caminhos relativos para as figuras de `resultados/`), uma tabela por método, tempos, comparações extras e as observações. Todo número desse arquivo é calculado ali, dos mesmos dados. As observações dependem dos números: algumas só são escritas quando eles confirmam a afirmação (a de que o Cousty encadeia só aparece se a menor "maior região" dos cortes finos das fotos superar a maior "maior região" da F&H com `k` = 300, e a da direção dos arcos, se, nas fotos, toda arborescência com α = 0 tiver maior região maior que toda com α = 1), e a da F&H por canais diz "em todos os casos" ou "em N de M casos", conforme a contagem. Por isso o arquivo não deve ser editado à mão: a próxima rodada o sobrescreveria.

### Requisitos e acoplamento com o `experimentos.sh`

- Python 3 e Pillow (no Windows, o comando é `python`).
- O script espera exatamente as execuções que o `experimentos.sh` faz: a função `execucao`, dentro de `main`, para com erro (`esperava 1 execução de ...`) se não achar exatamente uma linha para um painel da IFT ou da arborescência (por exemplo, `coffee-v8-fmax`, `grade3x3-v8-fmax`, `lambda30-alfa0-v8`), e a F&H tem uma conferência própria, que exige uma só linha `k300-min20-s0.8-...-v8` sem `-rgb-` por imagem e modo (`esperava 1 execução da F&H com k = 300 em ...`). Mudar um parâmetro em `experimentos.sh` exige conferir `figuras.py` e as macros usadas no `main.tex` do relatório.

## `gerar_sinteticas.py`

Gera as duas imagens sintéticas de 96 × 96 e os seus gabaritos em `dados/imagens/` e `dados/gabaritos/`, e não toca em mais nada. Uso: `python3 scripts/gerar_sinteticas.py` (no Windows, `python`), com Pillow. As imagens já estão versionadas; o script existe para mostrar como foram feitas e permitir refazê-las.

- **`formas_ruido`**: um retângulo e uma elipse (classe 1) sobre um fundo (classe 0). As cores-base são `(190, 65, 50)` nas formas e `(45, 105, 160)` no fundo, com ruído uniforme inteiro em [−18, 18] somado a cada canal e limitado a [0, 255]. As cores-base quase não diferem em luminância, então o contraste é quase só de cor.
- **`isoluminante`**: metade esquerda `(255, 0, 0)` (classe 0) e metade direita `(0, 130, 0)` (classe 1), sem ruído. As duas luminâncias arredondam para 76, e em cinza a imagem fica constante.

O ruído vem de `random.Random(2026)`, uma semente fixa: rodar de novo dá os mesmos pixels (conferido; os bytes do PNG podem mudar com a versão do Pillow, mas o conteúdo não). Os gabaritos são PNG de 1 canal com valores 0 e 1. O porquê de cada imagem e as luminâncias exatas estão em [`dados/README.md`](../dados/README.md#imagens-sintéticas).

## Testes e reprodutibilidade

Os scripts não têm testes automatizados próprios, e o CI não roda `make experimentos` (ver [testes/README.md](../testes/README.md)). O que os protege:

- as verificações do fim do `experimentos.sh` (saídas nos dois modos e nomes sem repetição) e o `set -euo pipefail`;
- as verificações do `figuras.py` (exatamente uma execução por painel, toda região da IFT com semente);
- os testes das funções do programa que os scripts usam: `curvaRegioes` (`testeCurvaRegioes`, que a compara com `numRegioes` e com o número de rótulos de `zonasQuasePlanas`), `lambdasDaCurva` e `registrarCurva` (`testeCurvaCsv`, que confere os 256 λ, as linhas do CSV e a recusa de misturar curva e métricas no mesmo arquivo) em [`testes/teste_cousty.cpp`](../testes/teste_cousty.cpp), e `caminhoSaida` (`testeCaminhoSaida`, nomes das saídas) e `registrarMedicao` (`testeMedicao`, linha do CSV de métricas) em [`testes/teste_visualizacao.cpp`](../testes/teste_visualizacao.cpp);
- o determinismo: as figuras e as contagens dependem só do código e dos dados, e uma nova rodada pode ser comparada com a versionada pelo `git diff` (só as colunas de tempo e os números de tempo de `resultados/README.md` devem mudar).

## Onde aprofundar

- [README principal](../README.md#experimentos): resumo dos experimentos e [nomes das saídas](../README.md#resultados).
- [resultados/README.md](../resultados/README.md): a galeria, as tabelas e as observações geradas por `figuras.py`.
- [dados/README.md](../dados/README.md): origem das imagens, sementes, gabaritos e a correspondência rótulo → classe.
- [src/app/README.md](../src/app/README.md): as opções de linha de comando usadas pelos scripts (`--metricas`, `--curva`, `--lambdas`, `--grade`, `--mediana`) e a gravação das saídas.
- [src/segmentacao/README.md](../src/segmentacao/README.md): os métodos, a curva regiões × λ e o mapa de saliência do Cousty.
- [testes/README.md](../testes/README.md) e [docs/README.md](../docs/README.md): testes e guia de estudo.
- [Perguntas da entrevista](../docs/perguntas-entrevista.md#cinza--cor-e-experimentos-9), seção "Cinza × cor e experimentos": por que esses parâmetros, como reproduzir e o que os resultados mostram.
- Artigos em [docs/artigos/](../docs/artigos/): a F&H para a vizinhança 8 e a estratégia por canais; o de Cousty et al. para os cortes λ e o mapa de saliência.
