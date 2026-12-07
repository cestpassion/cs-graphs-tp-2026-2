# Segmentação de Imagens por Particionamento de Grafos

[![CI](https://github.com/cestpassion/cs-graphs-tp-2026-2/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/cestpassion/cs-graphs-tp-2026-2/actions/workflows/ci.yml)

Trabalho Prático de Teoria de Grafos e Computabilidade, PUC Minas, 2026/2 (Prof. Silvio Jamil F. Guimarães).

## Sobre

Segmentar uma imagem é dividi-la em regiões cujos pixels se parecem entre si e se diferenciam das regiões vizinhas. Aqui o problema é tratado como **particionamento de vértices**:

- cada pixel é um vértice;
- cada par de pixels vizinhos é ligado por uma aresta cujo peso mede o quanto eles diferem;
- uma segmentação é uma partição desse grafo em subgrafos conexos.

O programa deste trabalho, `grafoseg`, implementa as três formas de obter essa partição estudadas nos artigos indicados no enunciado (`fh`, `cousty` e `ift`) e, para o caso do grafo direcionado, uma quarta, pela arborescência geradora mínima (`arborescencia`). Ele compara os métodos em imagens em níveis de cinza e coloridas.

## Escopo do trabalho

O enunciado está em [`docs/enunciado-tp-2026-2.pdf`](docs/enunciado-tp-2026-2.pdf). Em resumo:

- Implementar em **C++** a segmentação por:
  - **(a)** Árvore Geradora Mínima, segundo Felzenszwalb e Huttenlocher;
  - **(b)** Árvore Geradora Mínima hierárquica, segundo Cousty, Najman, Kenmochi e Guimarães;
  - **(c)** Caminho mínimo, pela _Image Foresting Transform_ de Falcão, Stolfi e Lotufo.
- Discutir como as **três** metodologias se correlacionam: semelhanças e diferenças.
- **Mostrar**, com figuras e números, o comportamento em imagens **em níveis de cinza e coloridas**.
- Responder: **se o grafo for direcionado, como fica a Árvore Geradora Mínima?**
- Relatório de até **4 páginas** no modelo **JBCS**, entregue em PDF **e** em `.tex`, com as **responsabilidades de cada integrante**.
- Entrega no Canvas até **23:59 de 07/12/2026**.

A avaliação considera qualidade do código (20%), qualidade do texto (30%) e correção da solução (50%). Pode haver entrevistas individuais, então todos precisam dominar o trabalho inteiro.

## Abordagens

**Felzenszwalb e Huttenlocher.** As arestas são examinadas em ordem crescente de peso, como no algoritmo de Kruskal. Duas regiões se fundem quando a aresta mais leve que as liga não é mais pesada que a variação interna de cada uma, somada a uma tolerância `k/|C|` que favorece regiões grandes. Do artigo, seguimos:

- a suavização gaussiana com σ = 0,8;
- a segmentação de imagens coloridas canal a canal, com interseção dos resultados (`--estrategia-cor canais`; a alternativa `rgb`, uma única execução com o peso de cor, é uma variação para comparar).

Da implementação pública dos autores, e não do texto do artigo, vem o tamanho mínimo de região (`--tam-min`): numa passada final, sem consultar o critério acima, cada região menor que o mínimo é unida a uma vizinha. Na estratégia `canais`, essa passada roda em cada canal e, por adaptação nossa, de novo depois da interseção, com o peso de cor.

**Cousty et al.** Para cada limiar λ, as _quasi-flat zones_ são as classes de pixels ligados por **algum** caminho cujas arestas pesam no máximo λ (o artigo usa "menos que λ"; com pesos inteiros, o corte λ do programa é o nível λ + 1 do artigo). Variando λ obtém-se uma hierarquia de partições encaixadas. O artigo mostra que toda essa hierarquia pode ser lida em uma Árvore Geradora Mínima e resumida, sem perda, no **mapa de saliência**, que atribui a cada aresta o menor λ em que suas extremidades passam a pertencer à mesma região (na convenção do programa; na Eq. 6 do artigo é esse mínimo − 1, com o mesmo valor).

**Image Foresting Transform.** A partir de sementes rotuladas (por exemplo, "objeto" e "fundo"), cada pixel recebe o rótulo da semente que o alcança pelo caminho de menor custo `f_max`, o peso da aresta mais pesada do caminho. Esse é o custo padrão da IFT e produz uma floresta de caminhos ótimos. Para comparação, a opção `--custo soma` usa `f_sum`, a soma dos pesos das arestas, pelo algoritmo clássico de Dijkstra; `--custo max` seleciona explicitamente o comportamento padrão.

A IFT é a única exceção à regra dos `Rotulos` contíguos: cada pixel guarda o rótulo da semente que o conquistou (o valor do CSV, por exemplo 1 = objeto e 2 = fundo) e −1 se nenhuma semente o alcança. As visualizações e a contagem de regiões compactam os rótulos.

**Grafos direcionados.** Com arcos em vez de arestas, a árvore geradora dá lugar à **arborescência geradora**: uma raiz, com exatamente um arco chegando a cada outro vértice. As estratégias gulosas de Kruskal e Prim deixam de ser corretas; o problema de custo mínimo é resolvido pelo algoritmo de **Chu-Liu/Edmonds**, que também implementamos. Para segmentar, uma raiz virtual ligada a todos os pixels com custo λ entra no grafo, e cada subárvore pendurada nela na arborescência mínima é uma região; α torna os pesos assimétricos, encarecendo a passagem de um pixel escuro para um claro.

## Organização do repositório

```txt
.
├── .github/              # modelo de pull request
│   └── workflows/        # integração contínua: compila e testa cada PR
├── dados/
│   ├── gabaritos/        # gabaritos das imagens sintéticas
│   ├── imagens/          # imagens de entrada (cinza e coloridas)
│   └── sementes/         # sementes da IFT, uma lista por imagem
├── docs/                 # enunciado e material de estudo
│   └── artigos/          # artigos de referência do enunciado
├── relatorio/            # relatório (modelo JBCS): o PDF final e o projeto LaTeX em zip, para o Overleaf
├── resultados/           # saídas oficiais dos experimentos e métricas
├── scripts/              # automação dos experimentos
├── src/
│   ├── app/              # linha de comando e orquestração
│   ├── grafo/            # grafo da imagem, estruturas de dados, MST e grafo direcionado
│   ├── imagem/           # leitura e escrita, filtros e visualizações
│   └── segmentacao/      # Felzenszwalb-Huttenlocher, Cousty et al., IFT e arborescência
├── stb/                  # bibliotecas de leitura/escrita de imagens
└── testes/               # testes de unidade
```

## Convenções

Valem para todo o código e são o que permite trabalhar em paralelo. Os contratos de cada módulo estão nas issues.

| Tema                   | Regra                                                                                                                                       |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------- |
| Linguagem              | C++17, sem warnings com `-Wall -Wextra`, formatado pelo [`.clang-format`](.clang-format)                                                    |
| Identificadores        | Em português, sem acentos (`construirGrafo`, `ConjuntosDisjuntos`)                                                                          |
| Pixel → vértice        | `indice = y * largura + x`, origem no canto superior esquerdo                                                                               |
| Imagens                | Sempre 1 canal (cinza) ou 3 canais (RGB); o canal alfa é descartado na leitura                                                              |
| Cinza                  | Luminância `0,299 R + 0,587 G + 0,114 B`, arredondada para o inteiro mais próximo |
| Pesos                  | Na mesma escala [0, 255] nos dois modos: `\|p − q\|` em cinza e `‖p − q‖ / √3` em cor. Assim `k` e `λ` significam o mesmo em cinza e em cor |
| Resultado de um método | `Rotulos`: um inteiro por pixel, contíguos de `0` a `R − 1` (exceção: a IFT, que mantém os rótulos das sementes e usa −1 em pixel inalcançável) |
| Entradas               | Recebidas por `const&`; nenhuma função altera o que recebe                                                                                  |
| Erros                  | Mensagem clara e código de saída diferente de 0                                                                                             |
| Testes                 | Um arquivo por módulo em `testes/`, executados por `make testes` e pelo CI                                                                  |

## Ambiente

- Compilador C++17: **GCC ≥ 9** ou Clang ≥ 10.
  - Windows: MinGW-w64 recente, via [MSYS2](https://www.msys2.org/) ou [WinLibs](https://winlibs.com/). Versões antigas do MinGW (GCC 6.x) não suportam C++17 completo.
- `make` (no Windows, `mingw32-make`).
- LaTeX com **XeLaTeX**, porque o modelo JBCS usa `fontspec`. Os fontes do relatório (`main.tex`, `referencias.bib`, `figuras/` e os arquivos do modelo) estão em `relatorio/TP_de_Grafos___Segmentação_de_Imagens.zip`. No Overleaf: _New Project → Upload Project_ com o zip e _Menu → Compiler → XeLaTeX_. Localmente: extraia o zip e rode `latexmk -xelatex main.tex`.

## Uso

Todos os métodos estão implementados: `copia`, `fh`, `cousty`, `ift` e `arborescencia`. `make experimentos` regenera `resultados/` (ver [Experimentos](#experimentos)). `--mediana` e `--metricas` valem para todos os métodos, exceto o `copia`.

```bash
make                    # compila build/grafoseg
make testes             # compila e roda todos os testes
make experimentos       # regenera resultados/ a partir de dados/

./build/grafoseg <método> <imagem> [opções]

# exemplos, com as saídas em saida/coffee/<método>/<modo>/
./build/grafoseg copia dados/imagens/coffee.png             # original_copia.png
./build/grafoseg fh dados/imagens/coffee.png --k 300        # k300-min20-s0.8-canais-v8_*.png
./build/grafoseg cousty dados/imagens/coffee.png --lambdas 40
#   lambda40-v8_*.png e hierarquia-v8_saliencia.png
./build/grafoseg ift dados/imagens/coffee.png --modo cinza --sementes dados/sementes/coffee.csv
#   coffee-v8-fmax_*.png
./build/grafoseg arborescencia dados/imagens/coffee.png --modo cinza --lambda 30 --alfa 1
#   lambda30-alfa1-v8_*.png
```

| Método          | Opções específicas (padrão)                                                              |
| --------------- | ---------------------------------------------------------------------------------------- |
| `fh`            | `--k 300`, `--tam-min 20`, `--sigma 0.8`, `--estrategia-cor canais\|rgb` (`canais`)      |
| `cousty`        | `--lambdas 10,20,40,80`; `--curva <arquivo.csv>` (nenhum): curva regiões × λ, ver abaixo |
| `ift`           | `--sementes <arquivo.csv>` ou `--grade LxC` (`3x3`, usada quando não há `--sementes`); `--custo max\|soma` (`max`) |
| `arborescencia` | `--lambda 30` (custo do arco da raiz virtual), `--alfa 1.0` (`0` = simétrico)            |
| `copia`         | nenhuma (só lê e grava; serve para testar a E/S)                                         |

Com `--curva <arquivo.csv>`, o `cousty` acrescenta ao arquivo, para λ = 0, 1, …, 255 (os pesos estão em [0, 255]), as colunas `imagem,modo,vizinhanca,mediana,lambda,regioes` (`mediana` é 0 ou 1), com `regioes` = n − #{arestas da MST com peso ≤ λ}, contadas na mesma MST dos cortes e sem gravar figuras.

Opções comuns:

| Opção                      | Efeito (padrão)                                                                  |
| -------------------------- | -------------------------------------------------------------------------------- |
| `--modo cinza\|cor`        | Segmentar em cinza ou em cor (`cor`)                                             |
| `--vizinhanca 4\|8`        | Vizinhança do grafo (`8`)                                                        |
| `--saida <pasta>`          | Pasta base das saídas (`saida`)                                                  |
| `--mediana`                | Filtro de mediana 3×3 antes de segmentar, como experimento adicional (desativado; não vale no `copia`) |
| `--metricas <arquivo.csv>` | Acrescenta tempos e número de regiões da execução (no `cousty`, uma linha por λ) (nenhum; não vale no `copia`) |
| `--ajuda`                  | Mostra a ajuda                                                                   |

## Resultados

Cada execução grava em `<pasta>/<imagem>/<método>/<cinza|cor>/<parâmetros>_<tipo>.png`, por exemplo `resultados/coffee/fh/cor/k300-min20-s0.8-canais-v8_regioes.png`, `resultados/coffee/cousty/cor/lambda46-v8_contornos.png`, `resultados/coffee/ift/cinza/coffee-v8-fmax_custo.png` ou `resultados/coffee/arborescencia/cinza/lambda30-alfa1-v8_media.png`. A estratégia de cor da `fh` só entra no nome em imagens de 3 canais (na `camera`, de 1 canal, `resultados/camera/fh/cor/k300-min20-s0.8-v8_regioes.png`). Dentro de `<parâmetros>` os termos são separados por `-` e nunca por `_`, que fica reservado para separar os parâmetros do `<tipo>`; nos métodos de segmentação, a vizinhança (`v4` ou `v8`) sempre entra no nome, para que uma execução não sobrescreva a outra. O `copia` grava `original_copia.png`.

Na IFT, `<parâmetros>` começa pela origem das sementes, o nome do CSV sem pasta nem extensão (com `_` trocado por `-`) ou a grade, e termina na vizinhança e na função de custo (`fmax` ou `fsum`), seguidas de `-mediana` quando há o filtro, por exemplo `resultados/coffee/ift/cinza/coffee-v8-fmax_custo.png`, `resultados/coffee/ift/cor/coffee-v8-fsum_regioes.png`, `resultados/coffee/ift/cor/grade3x3-v8-fmax_regioes.png` ou `resultados/formas_ruido/ift/cinza/formas-ruido-v8-fmax-mediana_contornos.png`. Dois CSVs com o mesmo nome (ou que só diferem em `_` × `-`), ou um CSV chamado `grade<L>x<C>.csv` e a grade `LxC` (inclusive a padrão, `3x3`), geram o mesmo `<parâmetros>`, e a segunda execução sobrescreve a primeira; o nome é conferido antes do cálculo.

| `<tipo>`    | Conteúdo                                         |
| ----------- | ------------------------------------------------ |
| `regioes`   | Uma cor arbitrária (e reprodutível) por região   |
| `media`     | Cada região pintada com a sua cor média          |
| `contornos` | Fronteiras entre regiões sobre a imagem original |
| `saliencia` | Mapa de saliência (Cousty)                       |
| `custo`     | Mapa de custos (IFT)                             |
| `sementes`  | Sementes desenhadas sobre a imagem (IFT)         |

O `cousty` grava, para cada λ, `lambda<λ>-v<4|8>[-mediana]_<tipo>.png` e, uma vez por execução, `hierarquia-v<4|8>[-mediana]_saliencia.png`, uma visualização do mapa de saliência em que cada pixel recebe a maior saliência das suas arestas (o mapa, nas arestas, determina a hierarquia; a figura pode perder informação).

O CSV de `--metricas` tem as colunas `imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,ms_leitura,ms_preproc,ms_grafo,ms_segmentacao,ms_saida`, com os tempos em milissegundos. No `cousty`, cada λ gera uma linha: `ms_leitura`, `ms_preproc` (conversão para cinza e mediana) e `ms_grafo` se repetem, porque são feitos uma vez; `ms_segmentacao` é o tempo da MST mais o do corte daquele λ, isto é, o tempo para obter aquela partição a partir do grafo, comparável ao da F&H; `ms_saida` é o das três figuras daquele λ. A árvore de partições, o mapa de saliência e a curva não entram no CSV; o tempo da MST, o de cada corte e o da saliência aparecem na saída padrão.

A pasta `resultados/` e o arquivo `resultados/metricas.csv` são produzidos **somente** por `make experimentos`, para que tudo o que o relatório mostra possa ser reproduzido.

### Experimentos

O que cada arquivo de `resultados/` contém, a galeria das segmentações, as tabelas por método e as principais observações estão em [`resultados/README.md`](resultados/README.md).

`make experimentos` compila o programa e roda `scripts/experimentos.sh`, que apaga e regenera `resultados/` a partir de `dados/` em menos de um minuto, preservando só o `resultados/README.md`. O script grava as figuras de cada execução, `resultados/metricas.csv`, com uma linha por execução (no `cousty`, uma por λ), e `resultados/curva_cousty.csv`, com as regiões × λ do Cousty para λ = 0..255. No Windows, ele precisa do `bash` do Git no `PATH`. Os parâmetros são fixos, escritos direto nos comandos do script e resumidos no comentário do início dele, sempre em cinza e em cor e com vizinhança 8:

| Método          | Parâmetros                                                                                     |
| --------------- | ---------------------------------------------------------------------------------------------- |
| `fh`            | `k` ∈ {100, 300, 1000}, tamanho mínimo 20, σ = 0,8; em cor, estratégias `canais` e `rgb` (na `camera`, de 1 canal, uma só execução) |
| `cousty`        | em cada imagem e modo, os menores λ inteiros da curva com no máximo 1000, 100 e 10 regiões     |
| `ift`           | sementes de `dados/sementes/` com `f_max` e `f_sum`; grade 3×3 com `f_max` como comparação      |
| `arborescencia` | λ = 30 com α = 0 (simétrica) e α = 1 (assimétrica)                                              |

Há também três comparações extras (sete execuções a mais) para comentar no relatório:

- vizinhança 4 × 8, com a `fh` e k = 300, na `coffee`;
- com e sem mediana, com a `fh` e a `ift`, na `formas_ruido`;
- o par simétrico × assimétrico da #7: `camera` em cinza, com λ = 30 e α = 0 e com λ = 60 e α = 1.

O script termina com erro se faltar saída em `cinza/` ou `cor/` de algum método ou se duas execuções tiverem o mesmo nome.

Depois, `python3 scripts/figuras.py` (requer Pillow) regenera `resultados/README.md`, com todos os números calculados dos resultados, e prepara o material do relatório em `relatorio/figuras/`, sem rodar nenhum método. Essa pasta não é versionada: é a pasta `figuras/` do projeto do Overleaf, e substitui a do zip quando os resultados mudam. Ela contém:

- os painéis usados, já reduzidos;
- a curva regiões × λ para o pgfplots;
- `resultados.tex`, com as macros `\Reg`, `\Seg`, `\Maior` e `\LambdaCousty`. Elas trazem o número de regiões, o tempo de segmentação e a porcentagem de pixels na maior região de cada painel, para o texto citar os números do CSV. `\Objeto` e `\Acuracia` trazem, para a IFT com as sementes, a porcentagem dos pixels no rótulo 1 e, nas imagens com gabarito, a acurácia pela correspondência de [dados/README.md](dados/README.md).

## Checklist de qualidade

Conferido em todo PR (pelo [template](.github/pull_request_template.md)) e novamente na entrega.

**Código**

- [ ] Compila sem warnings, `make testes` passa e o CI está verde.
- [ ] Contratos respeitados: `const&`, `Rotulos` contíguos (exceto a IFT, ver Convenções), saídas gravadas pelo caminho padrão e sem canal alfa, código de saída ≠ 0 em erro.
- [ ] Sem código morto nem saídas de depuração.

**Correção**

- [ ] Cada método segue o artigo; variações entram como opção extra e são comparadas.
- [ ] Definições conferidas no artigo original.
- [ ] Testes verificam propriedades dos métodos.

**Texto**

- [ ] Toda afirmação sobre resultados remete a uma figura ou tabela e confere com `resultados/metricas.csv`.
- [ ] Legendas trazem os parâmetros, o modo (cinza/cor) e o número de regiões.
- [ ] Texto inteiro em português e sem listagens de código.
- [ ] PDF com no máximo 4 páginas e tamanho em torno de 5 MB.

## Cronograma

Detalhes no marco [**Entrega TP 2026/2**](https://github.com/cestpassion/cs-graphs-tp-2026-2/milestones).

| Fase         | Período       | Issues                                                                                                                 |
| ------------ | ------------- | ---------------------------------------------------------------------------------------------------------------------- |
| Base         | 03/12 → 04/12 | #1 Setup, CLI e CI · #2 Grafo da imagem · #3 Estruturas de dados e MST                                                 |
| Métodos      | 04/12 → 05/12 | #4 Felzenszwalb-Huttenlocher · #5 Cousty et al. · #6 IFT · #7 Grafo direcionado · #8 Filtros, visualizações e métricas |
| Experimentos | 03/12 → 06/12 | #9 Cinza × cor e resultados                                                                                            |
| Relatório    | 04/12 → 06/12 | #10 Estrutura, revisão e contribuições · #11 Correlação entre os métodos                                               |
| Entrega      | 06/12 → 07/12 | #12 Revisão final, envio e entrevistas                                                                                 |

Cada issue de método inclui a escrita da subseção correspondente do relatório. Todo integrante é responsável por pelo menos uma issue.

## Como contribuir

1. Pegue a sua issue e crie a branch `feature/<nº>-<assunto>` a partir de `develop`.
2. Faça commits pequenos no padrão _Conventional Commits_ (`feat:`, `fix:`, `test:`, `docs:`, `refactor:`).
3. Abra o PR para `develop` preenchendo o template, com `Closes #<nº>`. Ele só entra com o CI verde e a revisão de um colega. Depois do merge, feche a issue à mão: o GitHub só fecha issues sozinho em PRs para a `main`.
4. Integre pelo menos uma vez por dia.

`main` é a branch padrão e recebe apenas a versão entregue; o desenvolvimento acontece em `develop`. **Code freeze em 07/12 às 18:00**: depois disso, só correções.

## Referências

Artigos em [`docs/artigos/`](docs/artigos/):

- P. F. Felzenszwalb e D. P. Huttenlocher. _Efficient graph-based image segmentation_. International Journal of Computer Vision 59(2):167–181, 2004.
- J. Cousty, L. Najman, Y. Kenmochi e S. J. F. Guimarães. _Hierarchical segmentations with graphs: quasi-flat zones, minimum spanning trees, and saliency maps_. Journal of Mathematical Imaging and Vision 60(4):479–502, 2018.
- A. X. Falcão, J. Stolfi e R. A. Lotufo. _The image foresting transform: theory, algorithms, and applications_. IEEE Transactions on Pattern Analysis and Machine Intelligence 26(1):19–29, 2004.

Grafos direcionados:

- Y. J. Chu e T. H. Liu. _On the shortest arborescence of a directed graph_. Scientia Sinica 14, 1965.
- J. Edmonds. _Optimum branchings_. Journal of Research of the National Bureau of Standards 71B, 1967.
- R. E. Tarjan. _Finding optimum branchings_. Networks 7(1), 1977.

## Equipe

<table width="700">
  <tr>
    <td align="center" width="140">
      <a href="https://github.com/artuh21" title="Arthur Campos">
        <img src="https://github.com/artuh21.png?size=100" width="100px;" alt="Foto de Arthur Campos"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Arthur%20Campos-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Arthur Campos">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/cestpassion" title="Bruna Furtado">
        <img src="https://github.com/cestpassion.png?size=100" width="100px;" alt="Foto de Bruna Furtado"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Bruna%20Furtado-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Bruna Furtado">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/danielalvesbr" title="Daniel Alves">
        <img src="https://github.com/danielalvesbr.png?size=100" width="100px;" alt="Foto de Daniel Alves"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Daniel%20Alves-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Daniel Alves">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/IzadoraGalarza" title="Izadora Galarza">
        <img src="https://github.com/IzadoraGalarza.png?size=100" width="100px;" alt="Foto de Izadora Galarza"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Izadora%20Galarza-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Izadora Galarza">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/JooaoPedro15" title="João Pedro Costa">
        <img src="https://github.com/JooaoPedro15.png?size=100" width="100px;" alt="Foto de João Pedro Costa"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Jo%C3%A3o%20Pedro%20Costa-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub João Pedro Costa">
        </sub>
      </a>
    </td>
  </tr>
</table>

<table width="560">
  <tr>
    <td align="center" width="140">
      <a href="https://github.com/LarissaVarella77" title="Larissa Varella">
        <img src="https://github.com/LarissaVarella77.png?size=100" width="100px;" alt="Foto de Larissa Varella"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Larissa%20Varella-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Larissa Varella">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/MariaClara-gs" title="Maria Clara">
        <img src="https://github.com/MariaClara-gs.png?size=100" width="100px;" alt="Foto de Maria Clara"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Maria%20Clara-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Maria Clara">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/marvnnn" title="Mateus Martins">
        <img src="https://github.com/marvnnn.png?size=100" width="100px;" alt="Foto de Mateus Martins"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Mateus%20Martins-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Mateus Martins">
        </sub>
      </a>
    </td>
    <td align="center" width="140">
      <a href="https://github.com/MiguelPessoaLF" title="Miguel Pessoa">
        <img src="https://github.com/MiguelPessoaLF.png?size=100" width="100px;" alt="Foto de Miguel Pessoa"/><br>
        <sub>
          <img src="https://img.shields.io/badge/-Miguel%20Pessoa-181717?style=flat-square&logo=github&logoColor=white" alt="GitHub Miguel Pessoa">
        </sub>
      </a>
    </td>
  </tr>
</table>

Licença: [MIT](LICENSE).
