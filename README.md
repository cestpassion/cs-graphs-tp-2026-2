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

A IFT é a única exceção à regra dos `Rotulos` contíguos: cada pixel guarda o rótulo da semente que o conquistou (o valor do CSV, por exemplo 1 = objeto e 2 = fundo) e −1 se nenhuma semente o alcança. As visualizações e a contagem de regiões compactam os rótulos. Por isso, na IFT uma região é um rótulo, que pode reunir partes desconexas: na `formas_ruido`, as sementes das duas formas têm o rótulo 1 ([dados/README.md](dados/README.md#sementes-para-ift)).

**Grafos direcionados.** Com arcos em vez de arestas, a árvore geradora dá lugar à **arborescência geradora**: uma raiz, com exatamente um arco chegando a cada outro vértice. As estratégias gulosas de Kruskal e Prim deixam de ser corretas; o problema de custo mínimo é resolvido pelo algoritmo de **Chu-Liu/Edmonds**, que implementamos em duas versões: a direta, por rodadas, em O(V·E), que serve de referência nos testes, e a organização de Tarjan (1977), em O(E log E), que é a usada na segmentação. Para segmentar, uma raiz virtual ligada a todos os pixels com custo λ entra no grafo, e cada subárvore pendurada nela na arborescência mínima é uma região; α torna os pesos assimétricos, encarecendo a passagem de um pixel escuro para um claro.

## Documentação

Este README dá a visão geral, as convenções e o uso. Cada pasta tem o seu README, que explica o que ela faz, como e por quê, com links para o código e para os testes:

| Documento | Conteúdo |
| --- | --- |
| [docs/README.md](docs/README.md) | Índice de `docs/` (enunciado e artigos) e guia de estudo para a reunião e a entrevista, parte por parte |
| [src/README.md](src/README.md) | Arquitetura: as quatro camadas, dependências entre módulos, fluxo de uma execução, tipos centrais, tratamento de erros, Makefile e CI, decisões de projeto |
| [src/imagem/README.md](src/imagem/README.md) | Estrutura `Imagem`, leitura e gravação, conversão para cinza, filtros (gaussiana e mediana) e as figuras de saída |
| [src/grafo/README.md](src/grafo/README.md) | A imagem como grafo (vértices, arestas, pesos em cinza e cor), conjuntos disjuntos, fila de prioridade, Kruskal e o grafo direcionado |
| [src/segmentacao/README.md](src/segmentacao/README.md) | Os quatro métodos ligados aos artigos, com pseudocódigo, complexidade, o que segue o artigo e o que é nosso, e como os métodos se relacionam |
| [src/app/README.md](src/app/README.md) | Linha de comando: leitura e validação das opções, nomes das saídas, CSV de métricas e o encadeamento de cada método |
| [testes/README.md](testes/README.md) | Como rodar os testes, o que o CI faz e o que cada teste verifica |
| [scripts/README.md](scripts/README.md) | `experimentos.sh`, `figuras.py` e `gerar_sinteticas.py`: o que rodam, com quais parâmetros e por quê |
| [dados/README.md](dados/README.md) | Origem e licença das imagens, sintéticas, gabaritos e sementes da IFT |
| [stb/README.md](stb/README.md) | Versões, licença e forma de inclusão das bibliotecas de leitura e escrita de imagens |
| [resultados/README.md](resultados/README.md) | Galeria, tabelas e observações dos experimentos (gerado por `scripts/figuras.py`; não se edita à mão) |
| [docs/perguntas-entrevista.md](docs/perguntas-entrevista.md) | Perguntas prováveis na entrevista, com respostas curtas conferidas no código, separadas por issue |

## Organização do repositório

Cada pasta marcada com `(README)` tem o seu próprio README (ver [Documentação](#documentação)).

```txt
.
├── .github/              # modelo de pull request
│   └── workflows/        # integração contínua: compila e testa cada PR
├── dados/                # (README)
│   ├── gabaritos/        # gabaritos das imagens sintéticas
│   ├── imagens/          # imagens de entrada (cinza e coloridas)
│   └── sementes/         # sementes da IFT, uma lista por imagem
├── docs/                 # (README) enunciado, perguntas-entrevista.md e guia de estudo
│   └── artigos/          # artigos de referência do enunciado
├── relatorio/            # relatório (modelo JBCS): o PDF final e o projeto LaTeX em zip, para o Overleaf
├── resultados/           # (README) saídas oficiais dos experimentos e métricas
├── scripts/              # (README) experimentos.sh, figuras.py e gerar_sinteticas.py
├── src/                  # (README) arquitetura do programa
│   ├── app/              # (README) linha de comando e orquestração
│   ├── grafo/            # (README) grafo da imagem, estruturas de dados, MST e grafo direcionado
│   ├── imagem/           # (README) leitura e escrita, filtros e visualizações
│   └── segmentacao/      # (README) Felzenszwalb-Huttenlocher, Cousty et al., IFT e arborescência
├── stb/                  # (README) bibliotecas de leitura/escrita de imagens
└── testes/               # (README) testes de unidade
```

Pastas geradas e ignoradas pelo git: `build/` (executável e testes, criada pelo `make`), `saida/` (pasta padrão de `--saida`, criada pelos exemplos de [Uso](#uso)) e `relatorio/figuras/` (criada por `scripts/figuras.py`). Também são ignorados os arquivos extraídos do zip dentro de uma subpasta de `relatorio/`, como `relatorio/projeto/` do [Passo a passo](#passo-a-passo).

## Convenções

Valem para todo o código e são o que permite trabalhar em paralelo. Os contratos de cada módulo estão nos comentários dos cabeçalhos (`.hpp`) e nos READMEs de [src/](src/README.md); o histórico da discussão, nas issues.

| Tema                   | Regra                                                                                                                                       |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------- |
| Linguagem              | C++17, sem warnings com `-Wall -Wextra` (o CI compila com `-Werror`; os warnings da `stb/` ficam de fora por `-isystem`), formatado pelo [`.clang-format`](.clang-format) |
| Identificadores        | Em português, sem acentos (`construirGrafo`, `ConjuntosDisjuntos`)                                                                          |
| Pixel → vértice        | `indice = y * largura + x`, origem no canto superior esquerdo                                                                               |
| Imagens                | Sempre 1 canal (cinza) ou 3 canais (RGB); o canal alfa é descartado na leitura                                                              |
| Cinza                  | Luminância `0,299 R + 0,587 G + 0,114 B`, arredondada para o inteiro mais próximo |
| Pesos                  | Na mesma escala [0, 255] nos dois modos: `\|p − q\|` em cinza e `‖p − q‖ / √3` em cor. Assim `k` e `λ` significam o mesmo em cinza e em cor. No grafo direcionado da arborescência, a parcela `α·max(0, I(q) − I(p))` soma-se a esse peso, que então pode passar de 255 |
| Resultado de um método | `Rotulos`: um inteiro por pixel, contíguos de `0` a `R − 1` (exceção: a IFT, que mantém os rótulos das sementes e usa −1 em pixel inalcançável) |
| Entradas               | Recebidas por `const&`; nenhuma função altera o que recebe. Parâmetros de saída são explícitos na assinatura (`std::string& erro` em `interpretarOpcoes` e `lerSementes`, `TemposFH* tempos` em `segmentarFH`) |
| Erros                  | Mensagem clara e código de saída diferente de 0                                                                                             |
| Testes                 | Um arquivo por área em `testes/` (`teste_<nome>.cpp`, que pode cobrir mais de um módulo), executados por `make testes`, pelo CI e, um a um, por `make teste-<nome>` ([testes/README.md](testes/README.md)) |

## Ambiente

O que cada etapa precisa. O caminho completo, conferido no Linux, está no [Passo a passo](#passo-a-passo).

- Compilador C++17: **GCC ≥ 9** ou Clang ≥ 10. O Makefile chama `g++` (variável `CXX`). Conferido com g++ 13.3 no Ubuntu 24.04; no Ubuntu, o pacote `build-essential` traz o `g++` e o `make`.
  - Windows: MinGW-w64 recente (GCC ≥ 9), via [MSYS2](https://www.msys2.org/) ou [WinLibs](https://winlibs.com/), ou então um Linux no [WSL](https://learn.microsoft.com/windows/wsl/), seguindo os passos do Linux. O **MinGW.org com GCC 6.3 não compila**: ele aceita `-std=c++17` sem aviso, mas não tem `<optional>` nem `<filesystem>`, e a compilação para em `fatal error: optional: No such file or directory` (ou `filesystem: No such file or directory`). Se isso aparecer, confira `g++ --version` e, no `cmd`, `where g++`: o `bin` do GCC novo precisa vir antes do antigo no `PATH`.
  - Rota conferida no Windows 11: o WinLibs pelo `winget`, sem permissão de administrador e sem mexer em outro MinGW instalado. Ele traz o GCC 16.2 e o `mingw32-make` 4.4.1:

    ```powershell
    winget install BrechtSanders.WinLibs.POSIX.UCRT     # uma vez
    ```

    Em cada terminal novo, ponha o `bin` dele na frente do `PATH` (necessário quando já existe um MinGW antigo no `PATH` do sistema, que viria antes) e confira com `g++ --version`:

    ```powershell
    $env:Path = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;" + $env:Path
    ```

    No Git Bash, a linha equivalente é:

    ```bash
    export PATH="$(cygpath "$LOCALAPPDATA")/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin:$PATH"
    ```

    As rotas com MSYS2 e WSL não foram testadas.
- `make` (no Windows, `mingw32-make`).
- `bash` e as ferramentas POSIX que `scripts/experimentos.sh` usa (`awk`, `find`, `sort`, `mktemp` etc.), só para `make experimentos`. No Windows, o `bash` do Git for Windows (Git Bash); ver o passo 5.
- **Python 3 com Pillow**, só para `scripts/figuras.py` e `scripts/gerar_sinteticas.py`. No Ubuntu, instale o pacote `python3-pil` (`sudo apt install python3-pil`): a partir do Ubuntu 23.04, o Python do sistema é marcado como gerenciado externamente, e `python3 -m pip install Pillow` é recusado fora de um ambiente virtual. Nos outros sistemas, `python3 -m pip install Pillow`. No Windows, o comando é `python` (ou `py`), e não `python3`, que costuma ser só o atalho da Microsoft Store e não roda nada. Conferido com Python 3.12 e Pillow 10.2 (Linux) e 11.0 (Windows).
- LaTeX com **XeLaTeX**, porque o modelo JBCS usa `fontspec`. Os fontes do relatório (`main.tex`, `referencias.bib`, `figuras/` e os arquivos do modelo) estão em `relatorio/TP_de_Grafos___Segmentação_de_Imagens.zip`. No Overleaf: _New Project → Upload Project_ com o zip e _Menu → Compiler → XeLaTeX_. Localmente: extraia o zip e rode `latexmk -xelatex main.tex` (passo 6). Para compilar localmente:
  - a classe `sbc2023.cls` usa a fonte **Times New Roman** (`\setmainfont{Times New Roman}`), que não vem no Linux. Sem ela, o `fontspec` aborta com `The font "Times New Roman" cannot be found` e nenhum PDF é gerado. Instale a fonte no sistema, por exemplo copiando os arquivos `times*.ttf` para uma pasta de fontes (`~/.fonts` ou `/usr/local/share/fonts/`) e rodando `fc-cache -f`;
  - o relatório compilou com o TeX Live 2023 e os pacotes do Ubuntu `texlive-xetex`, `texlive-latex-extra`, `texlive-fonts-extra`, `texlive-lang-portuguese`, `texlive-pictures` e `texlive-fonts-recommended`, mais `latexmk`. Não foi testado se esse é o conjunto mínimo;
  - no Windows, o Overleaf é o caminho mais simples. O `latexmk` depende de Perl, que o TeX Live já traz e o MiKTeX não (rota não testada).
- Opcional: `clang-format` (conferido com a versão 18) para formatar o código pelo [`.clang-format`](.clang-format).

## Passo a passo

Do clone ao relatório, na ordem. Os comandos foram executados num Ubuntu 24.04 (g++ 13.3, GNU Make 4.3, Python 3.12); em macOS e no WSL os comandos são os mesmos, mas não foram conferidos. As diferenças do Windows vêm no fim de cada passo; onde o Windows não foi testado com sucesso, o texto diz o que é preciso. Rode tudo na raiz do repositório.

1. **Clonar.**

   ```bash
   git clone https://github.com/cestpassion/cs-graphs-tp-2026-2.git
   cd cs-graphs-tp-2026-2
   ```

2. **Compilar.**

   ```bash
   make                       # gera build/grafoseg
   ```

   O `make` faz uma única chamada do `g++` com todos os `.cpp` e termina sem warnings. Rodado de novo sem mudanças, responde `Nothing to be done for 'all'`. Como é um comando só, `-j` não acelera esse passo.

   _Windows:_ `mingw32-make`, que gera `build\grafoseg.exe`, ligado com `-static`. Exige o GCC ≥ 9 do [Ambiente](#ambiente); com o MinGW.org 6.3 a compilação falha com `fatal error: optional: No such file or directory`. Com o WinLibs no `PATH`, conferido no PowerShell: compila sem warnings em cerca de 30 s.

3. **Rodar os testes.**

   ```bash
   make testes                       # compila e roda os 9 testes, um depois do outro
   make -j9 testes                   # os mesmos 9, em paralelo
   make teste-cousty                 # um teste só
   make limpar && make testes FLAGS_EXTRA=-Werror   # como o CI: qualquer warning vira erro
   ```

   Os alvos de um teste só são `teste-imagem`, `teste-grafo`, `teste-estruturas`, `teste-visualizacao`, `teste-felzenszwalb`, `teste-cousty`, `teste-ift`, `teste-opcoes` e `teste-arborescencia` (com hífen; o executável usa sublinhado: `build/teste_cousty`). Um nome errado dá `No rule to make target`.

   Cada teste recompila todas as fontes. Em série, `make testes` leva de um a alguns minutos, conforme a máquina e a carga; com `make -j9 testes`, partindo de `build/` vazia, levou cerca de 30 s na máquina usada (16 núcleos). O `make` só recompila quando uma fonte muda, não quando as flags mudam: com `build/` já compilada, `make testes FLAGS_EXTRA=-Werror` apenas roda os executáveis antigos, sem `-Werror`. Por isso o `make limpar` antes; o CI não precisa dele, porque parte de um checkout limpo.

   **Quando passa**, cada teste imprime a linha que o executa (`./build/teste_<nome>`), às vezes linhas de medição, e `Todos os testes passaram`, e o `make` termina com código 0. Duas funções de teste têm limite de tempo: `testeKruskalDesempenho`, em `teste-estruturas` (Kruskal numa grade 800 × 600 com vizinhança 8 em menos de 2000 ms), e `testeDesempenho`, em `teste-arborescencia` (menos de 1 s em cada um dos três casos 100 × 100 da versão de Tarjan e menos de 5 s na versão direta, numa imagem plana 40 × 40); numa máquina muito lenta, elas podem falhar só por tempo. **Quando falha**, o teste escreve em `stderr` uma linha por verificação que não passou, com arquivo e linha (`<arquivo>:<linha>: falhou: <condição>` no `VERIFICA`; `<a> == <b> falhou (<valor> vs <valor>)` no `VERIFICA_IGUAL`, e o análogo com `~` no `VERIFICA_PERTO`), e termina com `N verificacao(oes) falhou(aram)` e código 1. Como `make testes` usa `make -k`, os outros testes continuam rodando, e o `make` termina com erro no fim. A saída completa de uma execução está em [testes/README.md](testes/README.md#saída-real).

   O CI não confere a formatação. Para conferir à mão: `clang-format --dry-run -Werror src/*/*.cpp src/*/*.hpp testes/*.cpp testes/*.hpp` (nenhuma saída e código 0 quando está tudo formatado).

   _Windows:_ `mingw32-make testes` e `mingw32-make teste-cousty`. O Makefile roda as receitas no `cmd.exe` e executa `build\teste_<nome>.exe`. Exige o mesmo GCC ≥ 9 do passo 2. Com o WinLibs, conferido no PowerShell: `mingw32-make -j8 testes FLAGS_EXTRA=-Werror` passa nos 9 testes em cerca de 50 s.

4. **Executar os exemplos.** Os comandos e as saídas esperadas estão em [Uso](#uso). Comece por `./build/grafoseg --ajuda`, que lista os métodos, as opções e os padrões.

   _Windows:_ no PowerShell e no Git Bash, `./build/grafoseg` funciona como está (o PowerShell completa o `.exe`); no `cmd`, use `build\grafoseg` ou `.\build\grafoseg.exe`, porque `./build/grafoseg` dá `'.' não é reconhecido como um comando interno`. Os caminhos dos argumentos podem continuar com `/`.

5. **Reproduzir os experimentos e regenerar as figuras.**

   ```bash
   make experimentos          # compila e regenera resultados/ (cerca de 30 s a 1 min)
   python3 scripts/figuras.py # regenera resultados/README.md e relatorio/figuras/ (segundos)
   ```

   `make experimentos` **apaga e regrava** `resultados/` (menos o `resultados/README.md`), que é versionada; o `figuras.py` regrava o `resultados/README.md`. Figuras, contagens de regiões e a curva saem idênticas às versionadas, byte a byte; os tempos mudam a cada execução. Por isso, depois desses dois comandos o git mostra `resultados/metricas.csv` e `resultados/README.md` modificados. Se a intenção era só conferir, descarte as mudanças com o git (por exemplo, `git restore resultados`). Detalhes em [Experimentos](#experimentos) e em [scripts/README.md](scripts/README.md).

   _Windows:_ rode `mingw32-make experimentos` **a partir do Git Bash**. No `cmd` e no PowerShell, o `bash` encontrado costuma ser `C:\Windows\System32\bash.exe`, o lançador do WSL, e não o do Git (no `cmd`, `where bash` mostra qual vem primeiro); como `System32` vem antes no `PATH`, acrescentar o Git ao fim dele não resolve. No PowerShell, outra saída é chamar o script direto: `& "C:\Program Files\Git\bin\bash.exe" scripts/experimentos.sh build/grafoseg.exe`. Com o WinLibs, conferido no Git Bash (depois da linha `export PATH=...` do [Ambiente](#ambiente)): `mingw32-make experimentos` leva cerca de 35 s e reproduz as 538 figuras, as contagens de regiões e a curva idênticas às versionadas. Para as figuras, `python scripts/figuras.py` (conferido: regenera `resultados/README.md` igual ao versionado). O script não tem opções: qualquer argumento, até `--help`, é ignorado, e ele roda inteiro.

6. **Compilar o relatório.** No Overleaf, como no [Ambiente](#ambiente). Localmente, com a Times New Roman e os pacotes do Ambiente instalados:

   ```bash
   python3 -m zipfile -e "relatorio/TP_de_Grafos___Segmentação_de_Imagens.zip" relatorio/projeto
   cd relatorio/projeto
   latexmk -xelatex main.tex
   ```

   O `latexmk` roda o XeLaTeX e o BibTeX quantas vezes for preciso e gera `main.pdf`, de 4 páginas, com o mesmo texto do PDF versionado. O `python3 -m zipfile -e` faz o papel do `unzip`, que nem sempre está instalado; as aspas são necessárias por causa dos acentos no nome. A pasta `relatorio/projeto/` é ignorada pelo git; já um `main.pdf` extraído direto em `relatorio/` não seria. Para usar figuras novas do passo 5, troque `relatorio/projeto/figuras/` pela `relatorio/figuras/` gerada e compile de novo; os números de tempo citados no texto (macro `\Seg`) mudam junto.

   _Windows:_ prefira o Overleaf; a compilação local não foi testada.

7. **Limpar.**

   ```bash
   make limpar                # apaga build/
   ```

   Apaga só `build/`. Ficam `saida/` (dos exemplos), `relatorio/figuras/`, `relatorio/projeto/` e os `resultados/` regenerados; as três primeiras são ignoradas pelo git e podem ser apagadas à mão.

   _Windows:_ `mingw32-make limpar` (conferido no PowerShell, no `cmd` e no Git Bash).

## Uso

Todos os métodos estão implementados: `copia`, `fh`, `cousty`, `ift` e `arborescencia`. `make experimentos` regenera `resultados/` (ver [Experimentos](#experimentos)). `--mediana` e `--metricas` valem para todos os métodos, exceto o `copia`. Como compilar está no [Passo a passo](#passo-a-passo).

```bash
./build/grafoseg --ajuda    # métodos, opções e padrões (também: grafoseg <método> --ajuda)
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

No Windows, o executável é `build\grafoseg.exe`: os comandos acima valem no PowerShell e no Git Bash, mas no `cmd` a chamada é `build\grafoseg` (passo 4 do [Passo a passo](#passo-a-passo)).

| Método          | Opções específicas (padrão)                                                              |
| --------------- | ---------------------------------------------------------------------------------------- |
| `fh`            | `--k 300`, `--tam-min 20`, `--sigma 0.8`, `--estrategia-cor canais\|rgb` (`canais`)      |
| `cousty`        | `--lambdas 10,20,40,80`; `--curva <arquivo.csv>` (nenhum): curva regiões × λ, ver abaixo |
| `ift`           | `--sementes <arquivo.csv>` (cabeçalho `x,y,rotulo`; ver [dados/README.md](dados/README.md#sementes-para-ift)) ou `--grade LxC` (L linhas e C colunas; `3x3`, usada quando não há `--sementes`); `--custo max\|soma` (`max`) |
| `arborescencia` | `--lambda 30` (custo do arco da raiz virtual), `--alfa 1.0` (`0` = simétrico)            |
| `copia`         | nenhuma (só lê e grava; serve para testar a E/S)                                         |

Com `--curva <arquivo.csv>`, o `cousty` acrescenta ao arquivo, para λ = 0, 1, …, 255 (os pesos estão em [0, 255]), as colunas `imagem,modo,vizinhanca,mediana,lambda,regioes` (`mediana` é 0 ou 1), com `regioes` = n − #{arestas da MST com peso ≤ λ}, contadas na mesma MST dos cortes. A curva não gera figuras próprias, mas a execução continua gravando as figuras dos λ de `--lambdas` (padrão `10,20,40,80`) e o mapa de saliência; para descartá-las, use uma `--saida` temporária, como faz `scripts/experimentos.sh`.

Opções comuns:

| Opção                      | Efeito (padrão)                                                                  |
| -------------------------- | -------------------------------------------------------------------------------- |
| `--modo cinza\|cor`        | Segmentar em cinza ou em cor (`cor`)                                             |
| `--vizinhanca 4\|8`        | Vizinhança do grafo (`8`)                                                        |
| `--saida <pasta>`          | Pasta base das saídas (`saida`)                                                  |
| `--mediana`                | Filtro de mediana 3×3 antes de segmentar, como experimento adicional (desativado; não vale no `copia`) |
| `--metricas <arquivo.csv>` | Acrescenta tempos e número de regiões da execução (no `cousty`, uma linha por λ) (nenhum; não vale no `copia`) |
| `--ajuda`                  | Mostra a ajuda                                                                   |

Validação: as opções vêm depois de `<método> <imagem>`, e uma opção de outro método é erro (`--k pertence ao metodo fh`). `--k`, `--sigma`, `--lambda`, `--alfa` e cada item de `--lambdas` são reais decimais ≥ 0 (hexadecimal é recusado); `--sigma 0` desliga a gaussiana. `--tam-min` e as duas partes de `--grade` são inteiros ≥ 1 (`--tam-min 1` desliga a união das regiões pequenas), e a grade usa `x` minúsculo. `--lambdas` é uma lista separada por vírgulas (`10,20,40`), sem itens vazios nem valores repetidos. `--sementes` e `--grade` não podem vir juntas. Os valores de `--modo`, `--estrategia-cor` e `--custo` são exatamente os da tabela, em minúsculas. A ajuda é `--ajuda` (não há `-h` nem `--help`). Todo erro termina com mensagem em `stderr` e código 1. As regras completas e as mensagens estão em [src/app/README.md](src/app/README.md#opcoes-leitura-e-validação-dos-argumentos).

Entrada e saída: a imagem pode estar em qualquer formato que a `stb_image` lê (o uso previsto, segundo [stb/README.md](stb/README.md), é PNG, JPEG e BMP; a lista completa, com as restrições de cada formato, está no início de `stb/stb_image.h`), e é lida com 1 canal (cinza, com ou sem alfa) ou 3 canais (RGB ou RGBA), com o alfa descartado; as saídas são sempre PNG RGB. O `<imagem>` dos nomes de saída é o nome do arquivo sem pasta e sem extensão, então `foto.jpg` e `foto.png`, ou duas imagens de mesmo nome em pastas diferentes, gravam na mesma pasta e se sobrescrevem sem aviso.

## Resultados

Cada execução grava em `<pasta>/<imagem>/<método>/<cinza|cor>/<parâmetros>_<tipo>.png`, por exemplo `resultados/coffee/fh/cor/k300-min20-s0.8-canais-v8_regioes.png`, `resultados/coffee/cousty/cor/lambda46-v8_contornos.png`, `resultados/coffee/ift/cinza/coffee-v8-fmax_custo.png` ou `resultados/coffee/arborescencia/cinza/lambda30-alfa1-v8_media.png`. A estratégia de cor da `fh` só entra no nome no modo cor e em imagens de 3 canais. No modo cinza, ou numa imagem de 1 canal como a `camera`, ela não se aplica e fica fora do nome (`resultados/camera/fh/cor/k300-min20-s0.8-v8_regioes.png`); por isso `--modo cinza --estrategia-cor rgb` grava por cima da execução com `canais`. Dentro de `<parâmetros>` os termos são separados por `-` e nunca por `_`, que fica reservado para separar os parâmetros do `<tipo>`; nos métodos de segmentação, a vizinhança (`v4` ou `v8`) sempre entra no nome, para que uma execução não sobrescreva a outra. O `copia` grava `original_copia.png`.

Na `fh`, `<parâmetros>` é `k<k>-min<tam-min>-s<σ>[-canais|-rgb]-v<4|8>[-mediana]`; na arborescência, `lambda<λ>-alfa<α>-v<4|8>[-mediana]` (por exemplo `resultados/formas_ruido/fh/cinza/k300-min20-s0.8-v8-mediana_regioes.png`). Os números são escritos com até 6 casas decimais, sem zeros à direita (`--alfa 1.0` vira `alfa1`, `--sigma 0.8` vira `s0.8`). Um valor que exigiria mais de 6 casas ou mais de 20 caracteres é recusado antes de segmentar, para que dois valores diferentes nunca gerem o mesmo nome ([src/app/README.md](src/app/README.md#saidas-nomes-de-arquivo-e-csv)).

Na IFT, `<parâmetros>` começa pela origem das sementes, o nome do CSV sem pasta nem extensão (com `_` trocado por `-`) ou a grade, e termina na vizinhança e na função de custo (`fmax` ou `fsum`), seguidas de `-mediana` quando há o filtro, por exemplo `resultados/coffee/ift/cinza/coffee-v8-fmax_custo.png`, `resultados/coffee/ift/cor/coffee-v8-fsum_regioes.png`, `resultados/coffee/ift/cor/grade3x3-v8-fmax_regioes.png` ou `resultados/formas_ruido/ift/cinza/formas-ruido-v8-fmax-mediana_contornos.png`. Dois CSVs com o mesmo nome (ou que só diferem em `_` × `-`), ou um CSV chamado `grade<L>x<C>.csv` e a grade `LxC` (inclusive a padrão, `3x3`), geram o mesmo `<parâmetros>`, e a segunda execução sobrescreve a primeira sem aviso. Antes do cálculo, o programa só confere se o nome pode virar arquivo: `caminhoSaida` recusa `/` e `\` (por exemplo, um CSV com `\` no nome, no Linux); colisões não são detectadas.

| `<tipo>`    | Conteúdo                                         |
| ----------- | ------------------------------------------------ |
| `regioes`   | Uma cor arbitrária (e reprodutível) por região   |
| `media`     | Cada região pintada com a sua cor média          |
| `contornos` | Fronteiras entre regiões sobre a imagem de entrada |
| `saliencia` | Mapa de saliência (Cousty)                       |
| `custo`     | Mapa de custos (IFT)                             |
| `sementes`  | Sementes desenhadas sobre a imagem (IFT)         |
| `copia`     | A imagem lida (em cinza no modo cinza), regravada em RGB (método `copia`) |

As figuras `media`, `contornos` e `sementes` usam a imagem lida no modo pedido (em cinza no modo cinza), sem a mediana nem a gaussiana: os filtros só mudam o grafo.

O `cousty` grava, para cada λ, `lambda<λ>-v<4|8>[-mediana]_<tipo>.png` e, uma vez por execução, `hierarquia-v<4|8>[-mediana]_saliencia.png`, uma visualização do mapa de saliência em que cada pixel recebe a maior saliência das suas arestas (o mapa, nas arestas, determina a hierarquia; a figura pode perder informação).

O CSV de `--metricas` tem as colunas `imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,ms_leitura,ms_preproc,ms_grafo,ms_segmentacao,ms_saida`, com os tempos em milissegundos. Em resumo, `ms_leitura` é a leitura do arquivo; `ms_preproc`, a conversão para cinza e a mediana (na `fh`, também a gaussiana); `ms_grafo`, a construção do grafo (na `fh` com `canais`, também os três grafos por canal; na IFT, também a lista de adjacência; na arborescência, o grafo direcionado); `ms_segmentacao`, o algoritmo; `ms_saida`, a geração e a gravação das figuras (5 na IFT, 3 nos demais). A tabela completa, com a função medida em cada caso, está em [src/README.md](src/README.md#onde-cada-tempo-é-medido). No `cousty`, cada λ gera uma linha: `ms_leitura`, `ms_preproc` (conversão para cinza e mediana) e `ms_grafo` se repetem, porque são feitos uma vez; `ms_segmentacao` é o tempo da MST mais o do corte daquele λ, isto é, o tempo para obter aquela partição a partir do grafo, comparável ao da F&H; `ms_saida` é o das três figuras daquele λ. A árvore de partições, o mapa de saliência e a curva não entram no CSV; o tempo da MST, o de cada corte e o da saliência aparecem na saída padrão.

As figuras de `resultados/`, `resultados/metricas.csv` e `resultados/curva_cousty.csv` são produzidos **somente** por `make experimentos`, e o `resultados/README.md`, **somente** por `scripts/figuras.py`, para que tudo o que o relatório mostra possa ser reproduzido. Numa nova rodada, as figuras, as contagens de regiões e a curva saem idênticas; só os tempos (as colunas `ms_*` e as tabelas de tempo) variam com a máquina.

### Experimentos

O que cada arquivo de `resultados/` contém, a galeria das segmentações, as tabelas por método e as principais observações estão em [`resultados/README.md`](resultados/README.md).

`make experimentos` compila o programa e roda `scripts/experimentos.sh`, que apaga e regenera `resultados/` a partir de `dados/` em menos de um minuto numa máquina sem outra carga (nas execuções conferidas, de 30 s a pouco mais de 1 min, conforme a carga), preservando só o `resultados/README.md`. O script grava as figuras de cada execução, `resultados/metricas.csv`, com uma linha por execução (no `cousty`, uma por λ), e `resultados/curva_cousty.csv`, com as regiões × λ do Cousty para λ = 0..255. No Windows, ele precisa do `bash` do Git: rode `mingw32-make experimentos` a partir do Git Bash (ver o passo 5 do [Passo a passo](#passo-a-passo)). Os parâmetros são fixos, escritos direto nos comandos do script e resumidos no comentário do início dele, sempre em cinza e em cor e com vizinhança 8:

| Método          | Parâmetros                                                                                     |
| --------------- | ---------------------------------------------------------------------------------------------- |
| `fh`            | `k` ∈ {100, 300, 1000}, tamanho mínimo 20, σ = 0,8; em cor, estratégias `canais` e `rgb` (na `camera`, de 1 canal, uma só execução) |
| `cousty`        | em cada imagem e modo, os menores λ inteiros da curva com no máximo 1000, 100 e 10 regiões, sem repetição (na `isoluminante`, em que λ = 0 já atende aos três alvos, só λ = 0), além do mapa de saliência |
| `ift`           | sementes de `dados/sementes/` com `f_max` e `f_sum`; grade 3×3 com `f_max` como comparação      |
| `arborescencia` | λ = 30 com α = 0 (simétrica) e α = 1 (assimétrica)                                              |

Há também três comparações extras (sete execuções a mais) para comentar no relatório:

- vizinhança 4 × 8, com a `fh` e k = 300, na `coffee`;
- com e sem mediana, com a `fh` e a `ift`, na `formas_ruido`;
- o par simétrico × assimétrico da #7: `camera` em cinza, com λ = 30 e α = 0 e com λ = 60 e α = 1.

O script termina com erro se faltar saída em `cinza/` ou `cor/` de algum método ou se duas execuções tiverem o mesmo nome.

Depois, `python3 scripts/figuras.py` (no Windows, `python scripts/figuras.py`; requer Pillow) regenera `resultados/README.md`, com todos os números calculados dos resultados, e prepara o material do relatório em `relatorio/figuras/`, sem rodar nenhum método. Essa pasta não é versionada: é a pasta `figuras/` do projeto do Overleaf, e substitui a do zip quando os resultados mudam. Ela contém:

- os painéis usados, já reduzidos;
- a curva regiões × λ para o pgfplots;
- `resultados.tex`, com as macros `\Reg`, `\Seg`, `\Maior` e `\LambdaCousty`. As três primeiras trazem o número de regiões, o tempo de segmentação e a porcentagem de pixels na maior região de cada painel, para o texto citar os números do CSV; `\LambdaCousty` traz o λ do corte do Cousty usado no texto (o do meio, perto de 100 regiões). Os painéis e as macros estão em [scripts/README.md](scripts/README.md#as-macros-de-resultadostex). `\Objeto` e `\Acuracia` trazem, para a IFT com as sementes, a porcentagem dos pixels no rótulo 1 e, nas imagens com gabarito, a acurácia pela correspondência de [dados/README.md](dados/README.md).

## Checklist de qualidade

Conferido em todo PR (o [template](.github/pull_request_template.md) cobre código, testes, contratos e, quando o PR mexe no relatório, parte do texto; o envio não) e por completo na entrega.

**Código**

- [ ] Compila sem warnings, `make testes` passa e o CI está verde.
- [ ] Contratos respeitados: `const&`, `Rotulos` contíguos (exceto a IFT, ver Convenções), saídas gravadas pelo caminho padrão e sem canal alfa, código de saída ≠ 0 em erro.
- [ ] Sem código morto nem saídas de depuração.
- [ ] Formatado com o `.clang-format`; README atualizado se a linha de comando ou a forma de uso mudou.

**Correção**

- [ ] Cada método segue o artigo; variações entram como opção extra e são comparadas.
- [ ] Definições conferidas no artigo original.
- [ ] Testes verificam propriedades dos métodos.

**Texto**

- [ ] Toda afirmação sobre resultados remete a uma figura ou tabela e confere com `resultados/metricas.csv`.
- [ ] Legendas trazem os parâmetros, o modo (cinza/cor) e o número de regiões.
- [ ] Texto inteiro em português e sem listagens de código.
- [ ] PDF com no máximo 4 páginas (modelo JBCS) e zip com os fontes `.tex` compilando com XeLaTeX.
- [ ] Responsabilidades de cada integrante no relatório.
- [ ] PDF e fontes enviados no Canvas até 23:59 de 07/12.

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

1. Pegue a sua issue e crie a branch `feature/<nº>-<assunto>` (código) ou `docs/<nº>-<assunto>` (documentação) a partir de `develop`.
2. Faça commits pequenos no padrão _Conventional Commits_ (`feat:`, `fix:`, `test:`, `docs:`, `refactor:`, `style:`, `build:`, `ci:`, `chore:`; escopo opcional, por exemplo `docs(relatorio):`).
3. Abra o PR para `develop` preenchendo o template, com `Closes #<nº>`. Ele só entra com o CI verde e a revisão de um colega. Depois do merge, feche a issue à mão: o GitHub só fecha issues sozinho quando o PR, ou um commit com `Closes #<nº>`, chega à `main`.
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
