# src: arquitetura do programa

Esta pasta guarda todo o código C++ do `grafoseg`, dividido em quatro camadas, uma por subpasta: `imagem` (pixels, arquivos e figuras), `grafo` (a imagem como grafo e as estruturas de dados), `segmentacao` (os quatro métodos) e `app` (linha de comando e orquestração). Cada camada usa apenas as que ficam abaixo dela. A única exceção é pequena e está explicada em [Exceções: dependências que sobem](#exceções-dependências-que-sobem). Este README mostra como as peças se encaixam; o funcionamento interno de cada camada está no README da respectiva pasta. Para começar a ler o código, abra [app/main.cpp](app/main.cpp) (93 linhas), que percorre uma execução do início ao fim, e depois [app/AppFH.cpp](app/AppFH.cpp), o menor dos quatro `App<Metodo>.cpp`, que mostra a ordem das etapas e onde cada tempo é medido.

## As quatro camadas

| Camada | O que faz | Módulos | Depende de |
| --- | --- | --- | --- |
| [imagem/](imagem/) | Estrutura `Imagem`: leitura, gravação em PNG e conversão para cinza. Filtros (gaussiana e mediana 3×3) e visualizações que transformam `Rotulos` em figuras | `Imagem`, `Filtros`, `Visualizacao` | stb (só em `Imagem.cpp`); os tipos `Rotulos` e `Semente` |
| [grafo/](grafo/) | A imagem como grafo não direcionado ponderado (`GrafoImagem`) e como grafo direcionado (`GrafoDirecionado`), listas de adjacência, conjuntos disjuntos, fila de prioridade e Kruskal | `GrafoImagem`, `GrafoDirecionado`, `ConjuntosDisjuntos`, `FilaPrioridade`, `Kruskal` | imagem (só o tipo `Imagem`) |
| [segmentacao/](segmentacao/) | Os métodos: Felzenszwalb-Huttenlocher, Cousty et al., IFT e arborescência geradora mínima, além dos tipos de resultado `Rotulos` e `Semente` | `Felzenszwalb`, `Cousty`, `IFT`, `Arborescencia`, `Rotulos.hpp`, `Semente.hpp` | grafo, imagem |
| [app/](app/) | `main`, interpretação das opções, uma função `executar<Metodo>` por método (filtro, grafo, método, figuras, métricas), nomes das saídas e CSV | `main`, `Opcoes`, `Saidas`, `AppFH`, `AppCousty`, `AppIFT`, `AppArborescencia` | todas as outras |
| [../stb/](../stb/) | Dependência externa: `stb_image.h` 2.30 e `stb_image_write.h` 1.16, bibliotecas só de cabeçalho usadas **apenas** para decodificar e codificar arquivos de imagem | — | — |

A divisão segue uma regra simples: **só `app` conhece a linha de comando, os nomes de arquivo, o terminal e o CSV**. As três camadas de baixo recebem os dados por `const&`, devolvem o resultado por valor e não imprimem nada (nenhum `std::cout` ou `std::cerr` fora de `src/app`). Quando algo dá errado, elas avisam por exceção ou pelo valor de retorno, e quem decide a mensagem e o código de saída é `app` (ver [Tratamento de erros](#tratamento-de-erros)). A camada `segmentacao` nem inclui `app/Opcoes.hpp`: ela tem seus próprios tipos de parâmetro (`ParametrosFH`, `EstrategiaCor`, `FuncaoCustoIFT`), e a tradução do texto da linha de comando para esses tipos é feita em cada `App<Metodo>.cpp`. Com isso, um teste chama um método direto sobre uma imagem sintética montada na memória, sem arquivo nem linha de comando: é o que faz, por exemplo, `testeConstante`, em [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp), com `segmentarFH(imagemConstante(...), ...)`.

```mermaid
flowchart TD
    APP["src/app: linha de comando, orquestracao, nomes de saida, CSV"]
    SEG["src/segmentacao: FH, Cousty, IFT, arborescencia"]
    GRA["src/grafo: grafo da imagem, estruturas, Kruskal, grafo direcionado"]
    IMG["src/imagem: Imagem, filtros, visualizacoes"]
    STB["stb: stb_image.h e stb_image_write.h"]
    APP --> SEG
    APP --> GRA
    APP --> IMG
    SEG --> GRA
    SEG --> IMG
    GRA --> IMG
    IMG --> STB
    IMG -.->|"so Rotulos.hpp e Semente.hpp"| SEG
```

## Dependências entre os módulos

O grafo abaixo foi tirado dos `#include "..."` do código, com

```bash
grep -n '#include "' src/*/*.hpp src/*/*.cpp
```

Cada nó é um módulo (o par `.hpp`/`.cpp` de mesmo nome), e a seta `A --> B` quer dizer "A inclui B". A inclusão do próprio cabeçalho pelo `.cpp` foi omitida. Também foram deixados de fora as bibliotecas padrão e os módulos de `app`, que aparecem na tabela logo depois.

```mermaid
flowchart TD
    subgraph SEG["src/segmentacao"]
        FH["Felzenszwalb"]
        CO["Cousty"]
        IFT["IFT"]
        ARB["Arborescencia"]
        ROT["Rotulos.hpp"]
        SEM["Semente.hpp"]
    end
    subgraph GRA["src/grafo"]
        GD["GrafoDirecionado"]
        KR["Kruskal"]
        GI["GrafoImagem"]
        CD["ConjuntosDisjuntos"]
        FP["FilaPrioridade"]
    end
    subgraph IMGS["src/imagem"]
        VI["Visualizacao"]
        FI["Filtros"]
        IM["Imagem"]
    end
    STB["stb"]
    FH --> GI
    FH --> IM
    FH --> ROT
    FH --> CD
    FH --> FI
    FH --> VI
    CO --> GI
    CO --> KR
    CO --> IM
    CO --> ROT
    CO --> CD
    IFT --> GI
    IFT --> ROT
    IFT --> SEM
    IFT --> FP
    ARB --> GD
    ARB --> ROT
    ARB --> CD
    GD --> GI
    GD --> IM
    KR --> GI
    KR --> CD
    GI --> IM
    FI --> IM
    VI --> IM
    VI -.-> ROT
    VI -.-> SEM
    IM --> STB
```

Os módulos de `app` incluem:

| Módulo | Inclui (do projeto) | Para quê |
| --- | --- | --- |
| [main.cpp](app/main.cpp) | `AppFH`, `AppCousty`, `AppIFT`, `AppArborescencia`, `Opcoes`, `Saidas`, `Imagem`, `Visualizacao` | Despachar para o método. `Saidas` e `Visualizacao` só servem ao `copia` (`caminhoSaida` e `emRgb`) |
| [AppFH](app/AppFH.cpp) | `Opcoes`, `Imagem`, `Saidas`, `GrafoImagem`, `Filtros`, `Visualizacao`, `Felzenszwalb` | Executar a F&H |
| [AppCousty](app/AppCousty.cpp) | `Opcoes`, `Imagem`, `Saidas`, `GrafoImagem`, `Kruskal`, `Filtros`, `Visualizacao`, `Cousty`, `Rotulos` | Executar o Cousty (o app chama `kruskal` diretamente) |
| [AppIFT](app/AppIFT.cpp) | `Opcoes`, `Imagem`, `Saidas`, `GrafoImagem`, `Filtros`, `Visualizacao`, `IFT` | Executar a IFT |
| [AppArborescencia](app/AppArborescencia.cpp) | `Opcoes`, `Imagem`, `Saidas`, `GrafoDirecionado`, `GrafoImagem`, `Filtros`, `Visualizacao`, `Arborescencia`, `Rotulos` | Executar a arborescência |
| [Opcoes](app/Opcoes.cpp) | nenhum | Folha: só biblioteca padrão |
| [Saidas](app/Saidas.cpp) | nenhum | Folha: só biblioteca padrão |

O que o grafo mostra:

- **A dependência desce de `app` até `imagem`.** O `main` não inclui nada de `grafo` nem de `segmentacao`: ele lê a imagem, converte para cinza e entrega o resto ao `executar<Metodo>`.
- **`GrafoImagem` é a base da camada `grafo`.** `GrafoDirecionado` não refaz a vizinhança: `construirGrafoDirecionado` chama `construirGrafo` e transforma cada aresta em dois arcos ([GrafoDirecionado.cpp](grafo/GrafoDirecionado.cpp)).
- **Quem usa cada estrutura.** `ConjuntosDisjuntos` é usado por `Kruskal`, `Felzenszwalb`, `Cousty` e `Arborescencia`. `FilaPrioridade`, só pela `IFT`. `Kruskal`, só no caminho do Cousty: `AppCousty.cpp` chama `kruskal`, e `Cousty.hpp` usa o tipo `ArvoreGeradora`. A F&H não chama `kruskal`: ela repete o mesmo laço sobre as arestas ordenadas, mas só une dois componentes quando o predicado do artigo permite ([Felzenszwalb.cpp](segmentacao/Felzenszwalb.cpp), `segmentarGrafo`).
- **Não há ciclo entre arquivos.** Os únicos cabeçalhos para os quais uma seta sobe (`Rotulos.hpp` e `Semente.hpp`) não incluem nada do projeto.

### Exceções: dependências que sobem

1. **`imagem/Visualizacao.hpp` inclui `segmentacao/Rotulos.hpp` e `segmentacao/Semente.hpp`.** As visualizações recebem o resultado de uma segmentação: `compactarRotulos`, `contarRegioes`, `coresAleatorias`, `corMedia` e `contornos` recebem `Rotulos`, e `desenharSementes` recebe um `std::vector<Semente>` (`emRgb` e `mapaEmCinza` não usam nenhum dos dois). Os dois tipos moram em `segmentacao` porque são o contrato de saída dos métodos. Os dois arquivos são mínimos: [Rotulos.hpp](segmentacao/Rotulos.hpp) é só `using Rotulos = std::vector<int>;` e inclui apenas `<vector>`; [Semente.hpp](segmentacao/Semente.hpp) é uma `struct` com três `int` e não inclui nada. Nenhum dos dois tem `.cpp`. Por isso a seta para cima não cria ciclo de compilação nem de ligação: no nível das pastas, `imagem` e `segmentacao` se referenciam mutuamente, mas no nível dos arquivos o grafo é acíclico, e `Visualizacao.cpp` não usa código algum de `segmentacao`. O comentário de `Semente.hpp` diz por que o tipo tem cabeçalho próprio: para que a IFT e `desenharSementes` usem o mesmo tipo sem dependência circular. Se `Semente` ficasse em `IFT.hpp`, `Visualizacao.hpp` teria de incluir `IFT.hpp`, que inclui `GrafoImagem.hpp`, e a camada `imagem` passaria a depender de `grafo`.
2. **`segmentacao/Felzenszwalb.cpp` inclui `imagem/Filtros.hpp` e `imagem/Visualizacao.hpp`.** Essa dependência desce, mas merece nota, porque a F&H é o único método que pré-processa por conta própria: σ é parâmetro do método no artigo, e `segmentarFH` chama `suavizacaoGaussiana` antes de montar o grafo. De `Visualizacao`, ela usa só `compactarRotulos`, para entregar rótulos contíguos (função `rotulosDosConjuntos`).
3. **`app/Saidas.cpp` fica em `app`, mas é ligado a todos os testes.** Não é inversão de dependência, porque nenhum módulo de baixo o inclui. Ele está na lista `FONTES` do Makefile porque os testes usam `caminhoSaida` e `registrarMedicao` (ver [Compilação](#compilação-makefile-e-ci)).

Fora isso, nenhum arquivo de `imagem`, `grafo` ou `segmentacao` inclui algo de `app`.

## Fluxo de uma execução

### Visão geral

```mermaid
flowchart TD
    A["main: interpretarOpcoes"] --> B{"--ajuda?"}
    B -->|"sim"| B1["mostrarAjuda, codigo 0"]
    B -->|"nao"| C["Imagem::carregar - ms_leitura"]
    C --> D["emCinza se --modo cinza - ms_preproc"]
    D --> E{"metodo"}
    E -->|"copia"| CP["emRgb e Imagem::salvar de original_copia.png"]
    E -->|"fh, cousty, ift, arborescencia"| P["executar do metodo: valida o nome das saidas"]
    P --> M["filtroMediana3x3 se --mediana - ms_preproc"]
    M --> G["grafo - ms_grafo"]
    G --> S["metodo - ms_segmentacao"]
    S --> V["figuras e Imagem::salvar - ms_saida"]
    V --> T["resumo na saida padrao"]
    T --> CSV["registrarMedicao se --metricas"]
```

### O caminho completo, com a F&H

Exemplo: `./build/grafoseg fh dados/imagens/coffee.png --k 300 --metricas m.csv`.

1. **Opções.** O `main` ([main.cpp](app/main.cpp)) chama `interpretarOpcoes` ([Opcoes.cpp](app/Opcoes.cpp)), que devolve `std::optional<Opcoes>`. Em caso de erro, imprime `Erro: <mensagem>` e sai com 1; com `--ajuda`, chama `mostrarAjuda` e sai com 0. Antes de devolver, `interpretarOpcoes` já confere que a imagem existe e é um arquivo.
2. **Leitura.** `Imagem::carregar` ([Imagem.cpp](imagem/Imagem.cpp)) lê o arquivo com 1 canal (cinza ou cinza com alfa) ou 3 canais (RGB ou RGBA), descartando o alfa. O tempo dessa chamada, e só dele, é o `ms_leitura`.
3. **Modo.** Com `--modo cinza`, o `main` chama `emCinza`. O tempo vira `msConversao` e entra depois no `ms_preproc`. No modo `cor`, a imagem segue como foi lida: uma imagem de 1 canal continua com 1 canal.
4. **Despacho.** O `copia` é resolvido no próprio `main`. Os outros métodos vão para `executarFH`, `executarCousty`, `executarIFT` ou `executarArborescencia`, que recebem `Opcoes`, a imagem, `msLeitura` e `msConversao`, e devolvem o código de saída.
5. **Nome das saídas primeiro.** `executarFH` ([AppFH.cpp](app/AppFH.cpp)) monta `textoParametrosFH`, por exemplo `k300-min20-s0.8-canais-v8`, antes de qualquer cálculo. `numeroNoNome` ([Saidas.cpp](app/Saidas.cpp)) recusa um `k` ou um `sigma` que o nome não represente exatamente.
6. **Tradução das opções.** `Opcoes` vira `ParametrosFH`, `EstrategiaCor` e `Vizinhanca`.
7. **Mediana opcional.** Com `--mediana`, `filtroMediana3x3` ([Filtros.cpp](imagem/Filtros.cpp)) é aplicado à imagem, cronometrado e somado ao `ms_preproc`.
8. **Segmentação.** `segmentarFH` ([Felzenszwalb.cpp](segmentacao/Felzenszwalb.cpp)) preenche `TemposFH` em três etapas:
   - suaviza com `suavizacaoGaussiana` (`TemposFH::msPreproc`);
   - monta `construirGrafo` da imagem suavizada (`TemposFH::msGrafo`);
   - em 1 canal ou com `--estrategia-cor rgb`, roda `felzenszwalb` uma vez. Com `canais`, monta mais três grafos, um por canal (somados a `msGrafo`), roda `felzenszwalb` em cada um e faz a interseção com `ConjuntosDisjuntos` sobre as arestas do grafo de cor. Em seguida, roda `unirPequenas` de novo, com os pesos de cor. Tudo isso é `TemposFH::msSegmentacao`.
9. **Resultado.** `Rotulos` contíguos de 0 a R − 1. `contarRegioes` dá R.
10. **Figuras.** `coresAleatorias`, `corMedia` e `contornos` ([Visualizacao.cpp](imagem/Visualizacao.cpp)) desenham os rótulos sobre a imagem **lida**, e não sobre a filtrada. Cada figura é gravada por `Imagem::salvar` no caminho dado por `caminhoSaida`. Geração e gravação juntas são o `ms_saida`.
11. **Resumo e métricas.** O resumo vai para a saída padrão. Com `--metricas`, `registrarMedicao` acrescenta uma linha ao CSV. A função devolve 0, e o `main` devolve esse valor.

```mermaid
sequenceDiagram
    participant M as main.cpp
    participant O as Opcoes.cpp
    participant I as Imagem.cpp
    participant A as AppFH.cpp
    participant F as Felzenszwalb.cpp
    participant G as GrafoImagem.cpp
    participant V as Visualizacao.cpp
    participant S as Saidas.cpp
    M->>O: interpretarOpcoes
    O-->>M: Opcoes ou mensagem de erro
    Note over M,I: ms_leitura
    M->>I: Imagem::carregar
    I-->>M: Imagem com 1 ou 3 canais
    M->>I: emCinza se modo cinza, entra em ms_preproc
    M->>A: executarFH com msLeitura e msConversao
    A->>S: numeroNoNome para k e sigma, via textoParametrosFH
    Note over A: ms_preproc - filtroMediana3x3 opcional
    A->>F: segmentarFH
    Note over F: ms_preproc - suavizacaoGaussiana
    F->>G: construirGrafo, entra em ms_grafo
    Note over F: ms_segmentacao - felzenszwalb, intersecao e unirPequenas
    F-->>A: Rotulos e TemposFH
    Note over A,S: ms_saida
    A->>V: coresAleatorias, corMedia e contornos
    A->>S: caminhoSaida de cada figura
    A->>I: Imagem::salvar das tres figuras
    A->>S: registrarMedicao se --metricas
    A-->>M: codigo de saida 0 ou 1
```

### Onde cada tempo é medido

Todos os tempos usam `std::chrono::steady_clock`, que é monotônico, em milissegundos, numa única execução. O `main` mede a leitura e a conversão para cinza; o resto é medido no `App<Metodo>.cpp`, exceto na F&H, em que `segmentarFH` devolve os tempos internos em `TemposFH`. As colunas do CSV estão no [README principal](../README.md#resultados).

| Coluna | `fh` | `cousty` | `ift` | `arborescencia` |
| --- | --- | --- | --- | --- |
| `ms_leitura` | `Imagem::carregar`, no `main` | igual | igual | igual |
| `ms_preproc` | conversão para cinza + mediana + gaussiana (`TemposFH::msPreproc`) | conversão + mediana | conversão + mediana | conversão + mediana |
| `ms_grafo` | grafo da imagem suavizada; com `canais` em imagem de 3 canais, mais os três grafos por canal | `construirGrafo` | `construirGrafo` + `listaAdjacencia` | `construirGrafoDirecionado` (que chama `construirGrafo` e `emCinza` por dentro) |
| `ms_segmentacao` | `felzenszwalb` (ordenação, laço e `unirPequenas`) ou as três execuções + interseção + pós-processamento | `kruskal` + `zonasQuasePlanas` daquele λ | `ift` | `segmentarArborescencia` (raiz virtual, `chuLiuEdmondsTarjan` e rótulos) |
| `ms_saida` | geração e gravação de 3 figuras | as 3 figuras daquele λ | 5 figuras | 3 figuras |

Ficam fora do CSV:

- na IFT, a leitura das sementes (`lerSementes`) ou a geração da grade (`sementesEmGrade`), feitas antes de o cronômetro do pré-processamento começar;
- no Cousty, a árvore de partições e o mapa de saliência (o tempo deles sai na saída padrão), a figura `saliencia` e a curva de `--curva`;
- em todos os métodos, `contarRegioes` e a impressão do resumo.

### O que muda nos outros métodos

- **`cousty`** ([AppCousty.cpp](app/AppCousty.cpp)). `parametrosDosLambdas` monta e confere o nome de todos os λ antes de qualquer cálculo (λ repetido é erro). Depois vêm a mediana, `construirGrafo` e **um único** `kruskal`. Para cada λ, `zonasQuasePlanas` corta a MST, e o app grava as três figuras e guarda uma `Medicao` com `ms_segmentacao` = tempo da MST + tempo do corte. Depois do laço, `arvoreDeParticoes` e `mapaSaliencia` são calculados uma vez, e `imagemSaliencia` é gravada como `hierarquia-v<4|8>[-mediana]_saliencia.png`. Com `--curva`, `curvaRegioes` e `registrarCurva` acrescentam as 256 linhas da curva. As linhas de métricas só são gravadas no fim: se uma figura falhar no meio, nenhuma linha vai para o CSV.
- **`ift`** ([AppIFT.cpp](app/AppIFT.cpp)). `textoParametrosIFT` usa só o nome do CSV de sementes, sem pasta nem extensão, com `_` trocado por `-`, ou a grade. O nome é conferido com `caminhoSaida` antes de ler as sementes. Então o app lê o CSV com `lerSementes` ou gera a grade com `sementesEmGrade`, aplica a mediana, monta `listaAdjacencia(construirGrafo(...))` e roda `ift`. São cinco figuras: as três comuns, mais `custo` (`mapaEmCinza` sobre `FlorestaOtima::custo`) e `sementes` (`desenharSementes`). `contarRegioes` compacta os rótulos da IFT, que não são contíguos (ver [Tipos centrais](#tipos-centrais)).
- **`arborescencia`** ([AppArborescencia.cpp](app/AppArborescencia.cpp)). `textoParametrosArborescencia` valida λ e α no nome. A mediana, `construirGrafoDirecionado` (com α) e `segmentarArborescencia` (com λ) ficam dentro de um único `try`, cuja mensagem é `Erro na segmentacao por arborescencia: ...`. As figuras são as mesmas três da F&H.
- **`copia`** (no `main`). Monta o caminho com `caminhoSaida(..., "copia", <modo>, "original", "copia")` e grava `emRgb(imagem)`. Não aceita `--mediana` nem `--metricas`; `interpretarOpcoes` recusa os dois.

### Custo de cada etapa

Com n pixels e m arestas (m < 4n na vizinhança 8, porque cada pixel gera no máximo 4 arestas):

| Etapa | Custo | Por quê |
| --- | --- | --- |
| `carregar`, `emCinza`, `emRgb` | O(n) | Uma passada pelos pixels |
| `filtroMediana3x3` | O(n) | 9 valores por pixel e canal, com `std::nth_element` |
| `suavizacaoGaussiana` | O(n·r), r = ⌈4σ⌉ | Separável: 2·(2r + 1) produtos por pixel e canal |
| `construirGrafo`, `listaAdjacencia` | O(n + m) | Cada aresta é gerada e copiada um número constante de vezes |
| Métodos | ver [segmentacao/README.md](segmentacao/README.md) | A ordenação domina F&H e Kruskal (O(m log m)); a fila domina a IFT (O((n + m) log n)) |
| Figuras | O(n) esperado | `compactarRotulos` usa `std::unordered_map`; o resto é uma passada por pixel (mais, em `desenharSementes`, um disco de raio `raioDasSementes` por semente) |

## Tipos centrais

| Tipo | Onde | O que guarda | Invariantes e quem os garante |
| --- | --- | --- | --- |
| `Imagem` | [imagem/Imagem.hpp](imagem/Imagem.hpp) | `largura`, `altura`, `canais` e `dados` (`std::vector<std::uint8_t>`), linha a linha, com os canais intercalados: o canal c de (x, y) fica em `(y·largura + x)·canais + c` | `canais` ∈ {1, 3} e `dados.size() == largura·altura·canais`. `carregar` só produz imagens assim; `salvar`, `construirGrafo` e `emRgb` conferem e recusam o resto; `valor` e `definir` conferem os limites com `assert`, que fica ativo porque o Makefile não define `NDEBUG` |
| `Aresta`, `GrafoImagem` | [grafo/GrafoImagem.hpp](grafo/GrafoImagem.hpp) | `Aresta{a, b, peso}` não direcionada; `GrafoImagem{largura, altura, arestas}`, com `numVertices() = largura·altura` | Vértice do pixel (x, y) = `indice(x, y, largura)` = `y·largura + x`. Cada par de vizinhos aparece uma vez só, sem laços, sempre com `a < b`: cada pixel gera apenas as arestas para a direita, para baixo e, na vizinhança 8, para as duas diagonais de baixo (`gerarArestas`). A ordem das arestas é fixa, e `mapaSaliencia` devolve os valores nessa mesma ordem. Pesos em [0, 255] |
| `Vizinhanca` | idem | `enum class` com `Quatro = 4` e `Oito = 8` | Como `static_cast` aceita qualquer `int`, `validarVizinhanca` recusa os outros valores, para que nenhum vire vizinhança 4 sem aviso |
| `Vizinho`, `ListaAdjacencia` | idem | `std::vector<std::vector<Vizinho>>`, com `Vizinho{vertice, peso}` | Cada aresta aparece nas duas listas, então a soma dos graus é 2·\|E\|. Usada só pela IFT |
| `ArvoreGeradora` | [grafo/Kruskal.hpp](grafo/Kruskal.hpp) | `largura`, `altura`, `arestas` e `pesoTotal` | Arestas na ordem em que o Kruskal as aceitou, com pesos não decrescentes; n − 1 arestas se o grafo for conexo, menos se for uma floresta |
| `ConjuntosDisjuntos` | [grafo/ConjuntosDisjuntos.hpp](grafo/ConjuntosDisjuntos.hpp) | `pai_`, `tamanho_` e `numConjuntos_` | Uma raiz aponta para si mesma; `tamanho_` só vale nas raízes. União por tamanho e compressão de caminho iterativa |
| `FilaPrioridade` | [grafo/FilaPrioridade.hpp](grafo/FilaPrioridade.hpp) | Heap de `{custo, ordemInsercao, vertice}` | Sai o menor custo; nos empates, o que entrou primeiro (FIFO). Sem *decrease-key*: entradas desatualizadas são descartadas em `extrair` |
| `Arco`, `GrafoDirecionado` | [grafo/GrafoDirecionado.hpp](grafo/GrafoDirecionado.hpp) | `Arco{origem, destino, peso}`; `GrafoDirecionado{largura, altura, numVertices, arcos}` | Vindo de uma imagem: dois arcos por aresta de `construirGrafo`, na mesma ordem (p→q e depois q→p), e `numVertices = largura·altura`. Em grafo sem grade (testes), `largura = altura = 0`. Pesos finitos e ≥ 0, porque α ≥ 0 é exigido |
| `Rotulos` | [segmentacao/Rotulos.hpp](segmentacao/Rotulos.hpp) | `std::vector<int>`, um rótulo por pixel, na ordem de `indice` | Contíguos, de 0 a R − 1, numerados pela ordem da primeira aparição (`compactarRotulos` na F&H; o mesmo laço em `zonasQuasePlanas` e `segmentarArborescencia`). **Exceção: a IFT** (ver `FlorestaOtima`) |
| `Semente` | [segmentacao/Semente.hpp](segmentacao/Semente.hpp) | `x`, `y` e `rotulo` | Coordenadas começam em 0 e ficam dentro da imagem; `rotulo ≥ 0`. `lerSementes` e `ift` conferem as duas coisas; `desenharSementes` confere só as coordenadas |
| `ParametrosFH`, `EstrategiaCor`, `TemposFH` | [segmentacao/Felzenszwalb.hpp](segmentacao/Felzenszwalb.hpp) | `k`, `tamanhoMinimo`, `sigma` e `cor` (`Canais` ou `Rgb`); os três tempos internos da F&H | `k` finito e ≥ 0, `tamanhoMinimo` ≥ 1, `sigma` finito e ≥ 0, conferidos em `segmentarFH` |
| `ArvoreParticoes` | [segmentacao/Cousty.hpp](segmentacao/Cousty.hpp) | `pai` e `altitude` | Folhas 0..n−1 são os pixels; cada união do Kruskal cria um nó interno com altitude igual ao peso da aresta. O pai sempre tem índice maior que o filho, e a altitude não diminui do filho para o pai. Uma raiz por componente (`pai = -1`). Em `mapaSaliencia`, `validarArvore` confere a ordem dos pais e se o número de nós bate com o de pixels (2n − número de raízes); a altitude não é conferida |
| `FuncaoCustoIFT`, `FlorestaOtima` | [segmentacao/IFT.hpp](segmentacao/IFT.hpp) | `Maximo` (f_max) ou `Soma` (f_sum); `custo`, `predecessor` e `rotulo` por pixel | `custo` = 0 nas sementes e +∞ em pixel inalcançável; `predecessor` = −1 nas sementes e nos inalcançáveis; `rotulo` mantém o valor da semente (por exemplo, 1 = objeto e 2 = fundo) e usa −1 em pixel inalcançável, por isso **não** é contíguo |
| `Arborescencia` | [segmentacao/Arborescencia.hpp](segmentacao/Arborescencia.hpp) | `pai`, `custo` e `existe` | `pai[raiz] = -1`; cada `pai[v]` corresponde a um arco real do grafo. Com `existe = false` (vértice inalcançável), `pai` fica vazio e `custo` vale 0 |
| `Opcoes` | [app/Opcoes.hpp](app/Opcoes.hpp) | Método, imagem, opções comuns e opções de cada método, com os valores padrão do [README principal](../README.md#uso). Modo, estratégia de cor e custo da IFT são `std::string`; `gradeY` são as linhas e `gradeX` as colunas de `--grade LxC` | Só valem as garantias de quem a cria. `interpretarOpcoes` garante um dos cinco métodos, modo `cinza`/`cor`, vizinhança 4/8, reais decimais finitos ≥ 0, inteiros ≥ 1, opções só do método escolhido e arquivos existentes. Os testes montam `Opcoes` à mão, por isso os apps revalidam o que importa (`testeAppRecusaParametrosInvalidos`) |
| `Medicao` | [app/Saidas.hpp](app/Saidas.hpp) | Uma linha do CSV: imagem, método, modo, parâmetros, dimensões, vizinhança, regiões e os cinco tempos | `parametros` é exatamente o começo do nome das figuras, antes do `_` |

O caminho dos tipos numa execução é: `Imagem` → `GrafoImagem` ou `GrafoDirecionado` (no Cousty, ainda `ArvoreGeradora` e `ArvoreParticoes`) → `Rotulos` ou `FlorestaOtima` → `Imagem` das figuras → `Medicao`.

## Tratamento de erros

O programa só tem dois códigos de saída: **0** em sucesso (inclusive com `--ajuda`) e **1** em qualquer erro, com a mensagem em `stderr`. O `main` e os `executar<Metodo>` só devolvem 0 ou 1, e nenhum arquivo chama `exit`. As mensagens do programa são escritas sem acentos.

As camadas de baixo sinalizam o erro, e `app` o reporta:

| Onde | Mecanismo | Quem trata e como aparece |
| --- | --- | --- |
| `Imagem::carregar` | `std::nullopt` | `main`: `Erro ao carregar a imagem: <caminho>` |
| `Imagem::salvar` | `false`; o PNG é montado na memória e o arquivo parcial é apagado | cada app: `Erro ao salvar imagem: <caminho>` |
| `interpretarOpcoes` | `std::runtime_error` interno, convertido em `std::nullopt` + texto em `erro` | `main`: `Erro: <mensagem>` (por exemplo, `Erro: --k pertence ao metodo fh`) |
| `lerSementes` | `std::nullopt` + texto em `erro`, com o número da linha | `executarIFT`: `Erro ao ler as sementes: ...` |
| Pré-condições em `grafo`, `segmentacao` e `imagem` (`construirGrafo`, `construirGrafoDirecionado`, `suavizacaoGaussiana`, `felzenszwalb`, `segmentarFH`, `mapaSaliencia`, `imagemSaliencia`, `ift`, `sementesEmGrade`, `chuLiuEdmonds`, `chuLiuEdmondsTarjan`, `segmentarArborescencia`, visualizações) | `std::invalid_argument` (e `std::logic_error` em `sementesEmGrade`, para uma coordenada que não deveria sair da imagem) | Propagam até o `catch (const std::exception&)` do `main`: `Erro: <what()>`. A exceção é a arborescência: `executarArborescencia` captura o que sai da mediana, de `construirGrafoDirecionado` e de `segmentarArborescencia` e escreve `Erro na segmentacao por arborescencia: <what()>`. Exemplos do `main`: `--sigma 3000` termina com `Erro: sigma muito grande`; `--grade 200x2` numa imagem 96 × 96, com `Erro: Grade maior que a imagem.` |
| `numeroNoNome`, `caminhoSaida`, `textoNumero` | `std::invalid_argument` | Cada app captura antes de segmentar. F&H: `Erro nos parametros da fh: k 1e-07 nao cabe no nome das saidas ...`; arborescência: `Erro nos parametros da arborescencia: alfa 1e-07 nao cabe ...`; Cousty: `Erro: lambda repetido em --lambdas: 10`; IFT (nome conferido por `caminhoSaida`): `Erro: <mensagem>` |
| `acrescentarCsv` (por `registrarMedicao` e `registrarCurva`) | `std::runtime_error` se o arquivo tiver outro cabeçalho (nada é gravado) ou se a abertura ou a gravação falharem | cada app: `Erro ao registrar as metricas: ...` ou `Erro ao registrar a curva: ...` |
| `Imagem::valor`, `Imagem::definir` | `assert` | Erro de programação, e não de entrada: aborta o programa |

Três escolhas tornam os erros previsíveis:

- **Validar antes de calcular.** `interpretarOpcoes` confere os arquivos de entrada; cada app confere os nomes de saída antes de segmentar; `lerSementes` lê o CSV inteiro antes da IFT; `ift` confere todos os arcos antes de propagar; `acrescentarCsv` confere o cabeçalho antes de escrever. Assim, um parâmetro ruim falha em milissegundos, e não depois de segmentar a imagem toda.
- **Um único `catch` geral.** O `try` do `main` envolve a execução inteira. Qualquer `std::exception` que escape de um módulo vira `Erro: <mensagem>` e código 1, sem terminar com `std::terminate`.
- **Mensagem com contexto onde vale a pena.** Os apps capturam localmente só os erros cuja mensagem precisa dizer em que etapa aconteceram (parâmetros, sementes, gravação, CSV e, na arborescência, a segmentação). O resto chega ao `main` com a mensagem da própria exceção.

## Compilação: Makefile e CI

O [Makefile](../Makefile) compila cada alvo com **uma única chamada do `g++`** com todos os `.cpp` dele, sem arquivos `.o` intermediários. Cada alvo depende de todos os cabeçalhos (`CABECALHOS := $(wildcard src/*/*.hpp testes/*.hpp stb/*.h)`): qualquer mudança num `.hpp` recompila o alvo inteiro. É mais lento que a compilação separada, mas não há como um `.o` velho sobreviver a uma mudança de cabeçalho.

- **Flags.** `CXXFLAGS := -std=c++17 -Wall -Wextra -O2` e `CPPFLAGS := -Isrc -isystem stb`. O `-Isrc` faz os `#include` serem relativos a `src/` (`"grafo/Kruskal.hpp"`). O `-isystem stb` trata a stb como cabeçalho de sistema, e os warnings dela não aparecem; ver [stb/README.md](../stb/README.md).
- **`FLAGS_EXTRA`.** Vazio por padrão e somado às flags sem substituí-las. O CI usa `make FLAGS_EXTRA=-Werror`, e qualquer warning quebra o build.
- **`FONTES`.** Tudo de `imagem`, `grafo` e `segmentacao`, mais `src/app/Saidas.cpp`. Essas fontes entram no executável e em **todos** os testes.
- **`FONTES_APP`.** `main.cpp`, `Opcoes.cpp` e os quatro `App<Metodo>.cpp`. Só o executável usa a lista inteira. O `main.cpp` nunca entra num teste, porque cada teste tem o seu próprio `main`.

| Alvo | O que liga | Comando |
| --- | --- | --- |
| `build/grafoseg` | `FONTES_APP` + `FONTES` | `make` (alvo padrão; `all` precisa continuar sendo a primeira regra) |
| `build/teste_<modulo>` | `testes/teste_<modulo>.cpp` + `FONTES` + a dependência extra, se houver | `make teste-<modulo>` |
| todos os testes | os 9 acima | `make testes`, que roda `make -k`: uma falha não interrompe os demais, e o `make` termina com erro |
| `resultados/` | `all` e depois `bash scripts/experimentos.sh build/grafoseg` | `make experimentos` |
| — | remove `build/` | `make limpar` |

**Dependências extras dos testes.** A regra genérica `$(BUILD)/teste_%$(EXE): testes/teste_%.cpp $(FONTES) $(CABECALHOS)` liga `$(filter %.cpp,$^)`, isto é, todos os `.cpp` entre os pré-requisitos. O teste que precisa de um arquivo de `FONTES_APP` o acrescenta numa linha própria, sem receita:

| Teste | Fonte extra | Para testar |
| --- | --- | --- |
| `teste_felzenszwalb` | `src/app/AppFH.cpp` | `textoParametrosFH` |
| `teste_cousty` | `src/app/AppCousty.cpp` | nomes dos λ, curva e `executarCousty` |
| `teste_ift` | `src/app/AppIFT.cpp` | `textoParametrosIFT` e `executarIFT` |
| `teste_arborescencia` | `src/app/AppArborescencia.cpp` | nomes e `executarArborescencia` |
| `teste_opcoes` | `src/app/Opcoes.cpp` | `interpretarOpcoes` |

Os `App<Metodo>.cpp` ligam sem `Opcoes.cpp` porque só usam a `struct Opcoes`, que está inteira no cabeçalho, e não `interpretarOpcoes`.

**Windows × Linux.** O Makefile decide pelo `$(OS)`:

| | Windows (`OS=Windows_NT`, `mingw32-make`) | Linux (`make`) |
| --- | --- | --- |
| Shell das receitas | `cmd.exe`, mesmo com `sh` no `PATH` (Git Bash, MSYS2) | o padrão |
| Executáveis | sufixo `.exe`, ligados com `-static` (sem depender das DLLs do MinGW) | sem sufixo |
| Criar e remover `build/` | `if not exist ... mkdir` e `rmdir /S /Q` | `mkdir -p` e `rm -rf` |
| Rodar um teste | caminho com `\` (`$(subst /,\,$<)`) | `./build/teste_<modulo>` |
| `make experimentos` | precisa do `bash` do Git no `PATH` | direto |

A pasta `build/` é pré-requisito *order-only* (`| $(BUILD)`): ela é criada quando falta, mas mexer nela não força recompilação.

**CI.** O [.github/workflows/ci.yml](../.github/workflows/ci.yml) roda a cada push em `main` e `develop` e a cada pull request para elas, no `ubuntu-latest`. Ele baixa o código, mostra `g++ --version` e roda `make FLAGS_EXTRA=-Werror` e `make testes FLAGS_EXTRA=-Werror`. O CI não roda `make experimentos` nem confere a formatação com o [.clang-format](../.clang-format).

## Mapa de arquivos

Cada linha é um módulo (o par `.hpp`/`.cpp`) ou um arquivo isolado. Os testes ficam em [testes/](../testes/); como rodá-los está em [testes/README.md](../testes/README.md).

| Arquivo(s) | Responsabilidade | Teste que cobre |
| --- | --- | --- |
| [imagem/Imagem.hpp](imagem/Imagem.hpp), [Imagem.cpp](imagem/Imagem.cpp) | `Imagem`: leitura com a stb (alfa descartado), gravação em PNG, `emCinza`, `valor` e `definir`; único `.cpp` que compila a implementação da stb | [teste_imagem.cpp](../testes/teste_imagem.cpp) |
| [imagem/Filtros.hpp](imagem/Filtros.hpp), [Filtros.cpp](imagem/Filtros.cpp) | `suavizacaoGaussiana` (só a F&H usa) e `filtroMediana3x3` (`--mediana`) | [teste_visualizacao.cpp](../testes/teste_visualizacao.cpp) (`testeGaussianaIdentidade` e a mediana no `main` do teste); a gaussiana também por `segmentarFH` em [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp) |
| [imagem/Visualizacao.hpp](imagem/Visualizacao.hpp), [Visualizacao.cpp](imagem/Visualizacao.cpp) | `emRgb`, `compactarRotulos`, `contarRegioes` e as figuras `regioes`, `media`, `contornos`, `custo` e `sementes` | [teste_visualizacao.cpp](../testes/teste_visualizacao.cpp) (`testeEmRgb`, `testeMapaEmCinza`, `testeCoresDistintas`, `testeMarcadoresDasSementes`; `compactarRotulos`, `contarRegioes`, `contornos`, `corMedia` e a reprodutibilidade de `coresAleatorias` no `main` do teste) |
| [grafo/GrafoImagem.hpp](grafo/GrafoImagem.hpp), [GrafoImagem.cpp](grafo/GrafoImagem.cpp) | `construirGrafo` (pesos `pesoCinza` e `pesoCor`, vizinhança 4/8, ou peso dado por quem chama) e `listaAdjacencia` | [teste_grafo.cpp](../testes/teste_grafo.cpp) |
| [grafo/ConjuntosDisjuntos.hpp](grafo/ConjuntosDisjuntos.hpp), [ConjuntosDisjuntos.cpp](grafo/ConjuntosDisjuntos.cpp) | Union-find com união por tamanho e compressão de caminho | [teste_estruturas.cpp](../testes/teste_estruturas.cpp) (`testeConjuntosDisjuntos*`) |
| [grafo/FilaPrioridade.hpp](grafo/FilaPrioridade.hpp), [FilaPrioridade.cpp](grafo/FilaPrioridade.cpp) | Fila mínima com desempate FIFO e remoção preguiçosa | [teste_estruturas.cpp](../testes/teste_estruturas.cpp) (`testeFila*`) |
| [grafo/Kruskal.hpp](grafo/Kruskal.hpp), [Kruskal.cpp](grafo/Kruskal.cpp) | `kruskal`: MST (ou floresta) com `stable_sort` | [teste_estruturas.cpp](../testes/teste_estruturas.cpp) (`testeKruskal*`) |
| [grafo/GrafoDirecionado.hpp](grafo/GrafoDirecionado.hpp), [GrafoDirecionado.cpp](grafo/GrafoDirecionado.cpp) | `construirGrafoDirecionado`: dois arcos por par de vizinhos, `w(p→q) = d(p, q) + α·max(0, I(q) − I(p))` | [teste_arborescencia.cpp](../testes/teste_arborescencia.cpp) (`testePesosAssimetricosCinza`, `testePesosAssimetricosCor`, `testeArcosSeguemOGrafoDaImagem`) |
| [segmentacao/Felzenszwalb.hpp](segmentacao/Felzenszwalb.hpp), [Felzenszwalb.cpp](segmentacao/Felzenszwalb.cpp) | `felzenszwalb` (um grafo) e `segmentarFH` (gaussiana, grafo, canais ou RGB) | [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp) |
| [segmentacao/Cousty.hpp](segmentacao/Cousty.hpp), [Cousty.cpp](segmentacao/Cousty.cpp) | Cortes λ (`zonasQuasePlanas`), `numRegioes`, `curvaRegioes`, `arvoreDeParticoes`, `mapaSaliencia` e `imagemSaliencia` | [teste_cousty.cpp](../testes/teste_cousty.cpp) |
| [segmentacao/IFT.hpp](segmentacao/IFT.hpp), [IFT.cpp](segmentacao/IFT.cpp) | `ift` (f_max ou f_sum), `lerSementes` e `sementesEmGrade` | [teste_ift.cpp](../testes/teste_ift.cpp) |
| [segmentacao/Arborescencia.hpp](segmentacao/Arborescencia.hpp), [Arborescencia.cpp](segmentacao/Arborescencia.cpp) | `chuLiuEdmonds` (por rodadas), `chuLiuEdmondsTarjan` (heaps esquerdistas) e `segmentarArborescencia` (raiz virtual) | [teste_arborescencia.cpp](../testes/teste_arborescencia.cpp) |
| [segmentacao/Rotulos.hpp](segmentacao/Rotulos.hpp) | Alias `Rotulos` e o contrato dos rótulos contíguos | Sem teste próprio. A contiguidade é conferida em [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp) (`contiguos`), [teste_cousty.cpp](../testes/teste_cousty.cpp) (`testePropriedadesAleatorias`) e [teste_arborescencia.cpp](../testes/teste_arborescencia.cpp) (`testeRaizVirtualIgualCousty` compara rótulo a rótulo com `zonasQuasePlanas`) |
| [segmentacao/Semente.hpp](segmentacao/Semente.hpp) | `struct Semente`, compartilhada pela IFT e por `desenharSementes` | [teste_ift.cpp](../testes/teste_ift.cpp), [teste_visualizacao.cpp](../testes/teste_visualizacao.cpp) (`testeMarcadoresDasSementes`) |
| [app/main.cpp](app/main.cpp) | Ponto de entrada: opções, leitura, conversão, `copia` e despacho; `catch` geral | Sem teste de unidade (cada teste tem o seu próprio `main`); exercitado por `make experimentos` |
| [app/Opcoes.hpp](app/Opcoes.hpp), [Opcoes.cpp](app/Opcoes.cpp) | `Opcoes`, `interpretarOpcoes` e `mostrarAjuda` | [teste_opcoes.cpp](../testes/teste_opcoes.cpp) (`testeOpcaoCustoIFT`, `testeValidacoes`); `mostrarAjuda` não é testada |
| [app/Saidas.hpp](app/Saidas.hpp), [Saidas.cpp](app/Saidas.cpp) | `textoNumero`, `numeroNoNome`, `caminhoSaida`, `campoCsv`, `acrescentarCsv` e `registrarMedicao` | [teste_visualizacao.cpp](../testes/teste_visualizacao.cpp) (`testeTextoNumero`, `testeCaminhoSaida`, `testeMedicao`); [teste_cousty.cpp](../testes/teste_cousty.cpp) (`testeCurvaCsv`); `numeroNoNome` pelos `testeNomeParametros` dos métodos |
| [app/AppFH.hpp](app/AppFH.hpp), [AppFH.cpp](app/AppFH.cpp) | `textoParametrosFH` e `executarFH` | [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp) (`testeNomeParametros`); `executarFH` não é chamada por nenhum teste |
| [app/AppCousty.hpp](app/AppCousty.hpp), [AppCousty.cpp](app/AppCousty.cpp) | Nomes dos λ e da hierarquia, `lambdasDaCurva`, `registrarCurva` e `executarCousty` | [teste_cousty.cpp](../testes/teste_cousty.cpp) (`testeNomeParametros`, `testeCurvaCsv`, `testeExecutarCousty`) |
| [app/AppIFT.hpp](app/AppIFT.hpp), [AppIFT.cpp](app/AppIFT.cpp) | `textoParametrosIFT` e `executarIFT` | [teste_ift.cpp](../testes/teste_ift.cpp) (`testeTextoParametrosIFT`, `testeSaidasDoModoCinza`, `testeSaidasSeparadasPorFuncaoDeCusto`, `testeVisualizacoesSemMediana`) |
| [app/AppArborescencia.hpp](app/AppArborescencia.hpp), [AppArborescencia.cpp](app/AppArborescencia.cpp) | `textoParametrosArborescencia` e `executarArborescencia` | [teste_arborescencia.cpp](../testes/teste_arborescencia.cpp) (`testeNomeParametros`, `testeAppRecusaParametrosInvalidos`, `testeAppGravaSaidas`) |

## Decisões de projeto

Cada item diz o que foi feito, por que e onde conferir no código.

1. **Lista de arestas como representação principal; listas de adjacência só na IFT.** `GrafoImagem` guarda um `std::vector<Aresta>`. A F&H e o Kruskal só precisam ordenar e percorrer as arestas, e o mapa de saliência devolve um valor por aresta, na ordem de `g.arestas`. A IFT precisa dos vizinhos de cada pixel, por isso `executarIFT` monta `listaAdjacencia`, em O(V + E), contando os graus antes para reservar cada lista uma única vez. O grafo direcionado também é uma lista (`arcos`), que é o que o Chu-Liu/Edmonds percorre. Uma matriz de adjacências teria \|V\|² posições, quase todas vazias, porque o grafo tem menos de 4\|V\| arestas.
2. **Cada par de vizinhos gerado uma só vez.** `gerarArestas` ([GrafoImagem.cpp](grafo/GrafoImagem.cpp)) liga cada pixel só à direita, para baixo e, na vizinhança 8, às duas diagonais de baixo. O grafo sai simples, sem laços e sem arestas repetidas, nenhum vizinho sai da imagem, e o número de arestas é conhecido antes (`numArestas`), o que permite o `reserve` exato. O peso é um parâmetro de template, e não um `std::function`, para que `construirGrafo(img, viz)` não pague uma chamada indireta por aresta; só a sobrecarga que recebe o peso como `std::function` (testes e F&H canal a canal) aceita esse custo.
3. **Pesos na escala [0, 255] nos dois modos.** Cinza: `|p − q|`. Cor: `√(soma/3)`, a distância euclidiana em RGB dividida por √3 (`pesoCor`). Assim, `k` e `λ` significam o mesmo em cinza e em cor. A divisão fica dentro da raiz para que dois pixels cinza tenham exatamente o mesmo peso nos dois modos, sem o `d + ε` de `√soma/√3` (o comentário em [GrafoImagem.cpp](grafo/GrafoImagem.cpp) conta o caso). Ver as [Convenções](../README.md#convenções).
4. **Rótulos contíguos, com a exceção da IFT.** F&H, Cousty e arborescência devolvem `Rotulos` de 0 a R − 1 na ordem da primeira aparição, e o resultado é determinístico e comparável entre métodos (`testeRaizVirtualIgualCousty` compara com `==`). A IFT mantém o rótulo da semente (o valor do CSV) e −1 em pixel inalcançável, porque "objeto" e "fundo" precisam continuar identificáveis. Quem precisa de rótulos contíguos (`contarRegioes` e as figuras) chama `compactarRotulos` por conta própria.
5. **Nomes de saída sem ambiguidade.** O caminho é montado num único lugar, `caminhoSaida`: `<pasta>/<imagem>/<metodo>/<cinza|cor>/<parametros>_<tipo>.png`. O `_` separa os parâmetros do tipo e por isso é proibido dentro deles, assim como `/` e `\`, que criariam pastas. Os termos dos parâmetros são separados por `-`; nos quatro métodos de segmentação a vizinhança entra sempre, e `-mediana` entra quando há o filtro (o `copia` usa o texto fixo `original`). `numeroNoNome` recusa um número que o texto não represente exatamente ou que passe de 20 caracteres (`alfa 1e-7` viraria `alfa0`); `parametrosDosLambdas` recusa λ repetidos; a IFT usa só o nome do arquivo de sementes, sem a pasta, para que a mesma execução gere o mesmo nome em qualquer máquina. A coluna `parametros` do CSV é exatamente o começo do nome da figura. Detalhes e exemplos em [Resultados, no README principal](../README.md#resultados).
6. **Sem estado global.** O código de `src/` não tem variável global mutável; as únicas constantes de arquivo são `constexpr` (`maxCaracteresNumero` em `Saidas.cpp` e `sementeCoresSementes` em `Visualizacao.cpp`). Tudo o que uma função usa chega por parâmetro, e o resultado volta por valor. Por isso os testes chamam as funções em qualquer ordem, na mesma execução, sem efeito de uma sobre a outra. A única coisa compartilhada entre execuções são os arquivos: `acrescentarCsv` avisa que não deve ser chamada por dois processos ao mesmo tempo no mesmo CSV. O contador de falhas de [testes/verifica.hpp](../testes/verifica.hpp) é estático, mas pertence só aos testes.
7. **Entradas por `const&`, nenhuma alterada.** As funções públicas recebem imagem, grafo, MST e sementes por `const&`. As exceções são explícitas: parâmetros de saída (`std::string& erro` em `interpretarOpcoes` e `lerSementes`, `TemposFH* tempos` em `segmentarFH`) e métodos de classes com estado (`ConjuntosDisjuntos::raiz` faz a compressão de caminho; `FilaPrioridade::extrair` remove do heap). Testes como `testeKruskalNaoAlteraEntrada` e `testeGrafoNaoMuda` conferem isso.
8. **Determinismo.** As ordenações de arestas usam `std::stable_sort` (`kruskal`, `ordemCrescente` na F&H, `arestasOrdenadas` no Cousty), e os empates de peso seguem a ordem do grafo em qualquer compilador. A `FilaPrioridade` desempata por ordem de inserção. `menorEntrada`, no Chu-Liu/Edmonds por rodadas, fica com o primeiro arco nos empates. As cores de `coresAleatorias` são função fixa do rótulo e da semente 2026, sem `rand`. `emCinza` arredonda em aritmética inteira. A mesma entrada dá sempre as mesmas figuras.
9. **Só `app` fala com o usuário; os métodos não conhecem a linha de comando.** As opções chegam como texto validado em `Opcoes` (`modo`, `estrategiaCor` e `custoIFT` são `std::string`) e viram `Vizinhanca`, `EstrategiaCor` e `FuncaoCustoIFT` dentro de cada `App<Metodo>.cpp`. Uma opção nova mexe em `Opcoes.hpp`, `Opcoes.cpp` e no app correspondente, não no algoritmo; um método novo pede, além do seu módulo em `segmentacao`, um `App<Metodo>.cpp`, o despacho no `main` e as fontes no Makefile.
10. **As figuras usam a imagem lida, não a filtrada.** A mediana e a gaussiana mudam o grafo e, portanto, os rótulos, mas `media`, `contornos` e `sementes` são desenhadas sobre a imagem no modo pedido, sem filtro. Isso está em cada `App<Metodo>.cpp` e é conferido por `testeVisualizacoesSemMediana` ([teste_ift.cpp](../testes/teste_ift.cpp)) e `testeAppGravaSaidas` ([teste_arborescencia.cpp](../testes/teste_arborescencia.cpp)).
11. **Uma única MST para todos os λ do Cousty.** `executarCousty` chama `kruskal` uma vez, e cada corte percorre só as n − 1 arestas da MST. Isso segue o Teorema 4 do artigo: a MST tem a mesma hierarquia de quasi-flat zones que o grafo. A saída padrão mostra o tempo de cada corte em porcentagem do tempo do Kruskal.
12. **Duas versões do Chu-Liu/Edmonds, uma em uso.** `segmentarArborescencia` usa `chuLiuEdmondsTarjan`, O(E log E). A versão por rodadas, `chuLiuEdmonds`, O(V·E), mais próxima da descrição clássica, não é chamada pelo programa: ela serve de referência nos testes (`testeTarjanIgualDireto` compara as duas), e as duas são conferidas contra a força bruta em grafos pequenos (`testeForcaBruta`).
13. **Toda saída em PNG RGB, sem alfa, com falha de gravação detectada.** As visualizações devolvem 3 canais, e o `copia` passa por `emRgb`. `Imagem::salvar` codifica o PNG na memória com `stbi_write_png_to_func` e grava com `std::ofstream`, conferindo o erro no fechamento, porque `stbi_write_png` ignora falhas de `fwrite`. Um arquivo truncado é apagado.
14. **stb isolada.** Só `Imagem.cpp` inclui a stb e define `STB_IMAGE_IMPLEMENTATION` e `STB_IMAGE_WRITE_IMPLEMENTATION`. O resto do programa só vê `Imagem`. Trocar a biblioteca de E/S mexeria em um arquivo.

## Onde aprofundar

- READMEs das camadas: [src/imagem/README.md](imagem/README.md) (leitura, filtros, visualizações), [src/grafo/README.md](grafo/README.md) (modelagem, estruturas, Kruskal, grafo direcionado), [src/segmentacao/README.md](segmentacao/README.md) (os métodos, ligados aos artigos) e [src/app/README.md](app/README.md) (linha de comando, nomes de saída e métricas).
- [testes/README.md](../testes/README.md): organização dos testes e o que cada um verifica. [scripts/README.md](../scripts/README.md): `experimentos.sh`, `figuras.py` e `gerar_sinteticas.py`.
- [README principal](../README.md): [Convenções](../README.md#convenções), [Ambiente](../README.md#ambiente), [Uso](../README.md#uso) e [Resultados](../README.md#resultados). [dados/README.md](../dados/README.md): imagens e sementes. [resultados/README.md](../resultados/README.md): figuras e números dos experimentos. [stb/README.md](../stb/README.md): versões e licença da stb.
- Artigos em [docs/artigos/](../docs/artigos/): [Felzenszwalb e Huttenlocher](../docs/artigos/felzenszwalb-huttenlocher-2004.pdf), [Cousty et al.](../docs/artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) e [Falcão, Stolfi e Lotufo](../docs/artigos/falcao-stolfi-lotufo-2004.pdf). Enunciado: [docs/enunciado-tp-2026-2.pdf](../docs/enunciado-tp-2026-2.pdf).
- [Perguntas da entrevista](../docs/perguntas-entrevista.md): seções [Programa, Makefile e CI](../docs/perguntas-entrevista.md#programa-makefile-e-ci-1), [Modelagem](../docs/perguntas-entrevista.md#modelagem-2), [Estruturas e MST](../docs/perguntas-entrevista.md#estruturas-e-mst-3), [Saídas, filtros e métricas](../docs/perguntas-entrevista.md#saídas-filtros-e-métricas-8) e [Complexidade](../docs/perguntas-entrevista.md#complexidade).
- [docs/README.md](../docs/README.md): índice da documentação e guia de estudo.
