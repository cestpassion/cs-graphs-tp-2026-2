# docs: enunciado, artigos e guia de estudo

Esta pasta reúne o material de referência do trabalho: o enunciado, os três artigos que ele indica e as perguntas prováveis na entrevista, com respostas curtas. Este README é o índice da pasta e, sobretudo, o ponto de partida para estudar o trabalho: ele diz como a documentação do repositório está organizada, em que ordem lê-la e, para cada parte (issue), o que ler no código, nos READMEs e nas perguntas antes da reunião e da entrevista. Quem acabou de chegar deve começar pela [Ordem de leitura sugerida](#ordem-de-leitura-sugerida); quem vai explicar uma parte específica, pelo [Guia de estudo](#guia-de-estudo-para-a-reunião-e-a-entrevista).

## Conteúdo da pasta

| Arquivo | O que é |
| --- | --- |
| [enunciado-tp-2026-2.pdf](enunciado-tp-2026-2.pdf) | O enunciado do trabalho (resumo abaixo) |
| [artigos/felzenszwalb-huttenlocher-2004.pdf](artigos/felzenszwalb-huttenlocher-2004.pdf) | Artigo da segmentação por MST com predicado adaptativo (método `fh`) |
| [artigos/cousty-najman-kenmochi-guimaraes-2018.pdf](artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) | Artigo da hierarquia de quasi-flat zones e do mapa de saliência (método `cousty`) |
| [artigos/falcao-stolfi-lotufo-2004.pdf](artigos/falcao-stolfi-lotufo-2004.pdf) | Artigo da Image Foresting Transform (método `ift`) |
| [perguntas-entrevista.md](perguntas-entrevista.md) | 87 perguntas prováveis na entrevista, com respostas curtas conferidas no código, nos testes, nos artigos e nos resultados, separadas por issue |
| README.md | Este índice e o guia de estudo |

## O enunciado

O [enunciado](enunciado-tp-2026-2.pdf) pede, em C++ e em equipe, a segmentação de imagens tratada como particionamento dos vértices de um grafo (pixels como vértices, relações de vizinhança como arestas) por três métodos:

- **(a)** árvore geradora mínima, segundo Felzenszwalb e Huttenlocher;
- **(b)** árvore geradora mínima, segundo Cousty, Najman, Kenmochi e Guimarães;
- **(c)** caminho mínimo, pela Image Foresting Transform de Falcão, Stolfi e Lotufo.

Além da implementação, pede três discussões: como as três metodologias se correlacionam (semelhanças e diferenças), como se comportam em imagens em níveis de cinza e coloridas, e como fica a árvore geradora mínima se o grafo for direcionado. A entrega é o código e um relatório de até 4 páginas no modelo JBCS, em PDF e com os fontes `.tex`, indicando as responsabilidades de cada integrante, no Canvas até 23:59 de 07/12/2026. A avaliação pesa a qualidade do código (20%), a do texto (30%) e a correção da solução (50%), e pode haver entrevistas individuais ou do grupo: todos precisam saber de tudo o que foi entregue. O resumo do escopo também está no [README principal](../README.md#escopo-do-trabalho).

## Artigos

| Arquivo | Referência | Embasa | Onde está no código e na documentação |
| --- | --- | --- | --- |
| [felzenszwalb-huttenlocher-2004.pdf](artigos/felzenszwalb-huttenlocher-2004.pdf) | P. F. Felzenszwalb e D. P. Huttenlocher. _Efficient graph-based image segmentation_. International Journal of Computer Vision 59(2):167–181, 2004. | Método `fh`: predicado de fronteira com `Int`, `MInt` e a tolerância `k/\|C\|` sobre o laço do Kruskal (Seções 3 e 4); gaussiana com σ = 0,8 e cor canal a canal com interseção (Seção 5) | [Felzenszwalb.cpp](../src/segmentacao/Felzenszwalb.cpp), [AppFH.cpp](../src/app/AppFH.cpp); [src/segmentacao/README.md](../src/segmentacao/README.md#felzenszwalb-e-huttenlocher) |
| [cousty-najman-kenmochi-guimaraes-2018.pdf](artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) | J. Cousty, L. Najman, Y. Kenmochi e S. J. F. Guimarães. _Hierarchical segmentations with graphs: quasi-flat zones, minimum spanning trees, and saliency maps_. Journal of Mathematical Imaging and Vision 60(4):479–502, 2018. | Método `cousty`: quasi-flat zones e hierarquia (Eq. 1 a 9), trabalhar só na MST (Teorema 4), árvore de partições pelo Kruskal (Seção 8.1) e mapa de saliência | [Cousty.cpp](../src/segmentacao/Cousty.cpp), [AppCousty.cpp](../src/app/AppCousty.cpp), [Kruskal.cpp](../src/grafo/Kruskal.cpp); [src/segmentacao/README.md](../src/segmentacao/README.md#cousty-et-al) |
| [falcao-stolfi-lotufo-2004.pdf](artigos/falcao-stolfi-lotufo-2004.pdf) | A. X. Falcão, J. Stolfi e R. A. Lotufo. _The image foresting transform: theory, algorithms, and applications_. IEEE Transactions on Pattern Analysis and Machine Intelligence 26(1):19–29, 2004. doi: 10.1109/TPAMI.2004.1261076. | Método `ift`: floresta de caminhos ótimos a partir de sementes, custo `f_max` (e `f_sum` para comparação, Eq. 1 e 2), algoritmo com fila de prioridade e desempate FIFO (Seções 3 a 5) | [IFT.cpp](../src/segmentacao/IFT.cpp), [AppIFT.cpp](../src/app/AppIFT.cpp), [FilaPrioridade.cpp](../src/grafo/FilaPrioridade.cpp); [src/segmentacao/README.md](../src/segmentacao/README.md#image-foresting-transform) |

O método `arborescencia`, que responde à pergunta do grafo direcionado, não tem artigo nesta pasta. Ele se apoia no algoritmo de Chu-Liu/Edmonds e na organização de Tarjan, citados nas [Referências do README principal](../README.md#referências) (Chu e Liu, 1965; Edmonds, 1967; Tarjan, 1977) e explicados em [src/segmentacao/README.md](../src/segmentacao/README.md#arborescência-geradora-mínima). A raiz virtual com custo λ e o peso assimétrico com α são modelagem do projeto.

Em [src/segmentacao/README.md](../src/segmentacao/README.md), cada método tem uma tabela "O que segue o artigo e o que é nosso" (na arborescência, "O que segue a literatura e o que é nosso"), que separa o que vem do artigo, o que vem da implementação pública dos autores e o que foi decisão do projeto. Antes da entrevista, vale conferir essas tabelas com o artigo aberto.

## Como a documentação está organizada

A documentação vai do geral para o específico. O [README principal](../README.md) dá a visão geral, as convenções e o uso; o [src/README.md](../src/README.md), a arquitetura; cada pasta tem um README que aprofunda o que o principal só resume, com links para o código e para os testes. As perguntas da entrevista cruzam tudo isso por issue.

```mermaid
flowchart TD
    R["README principal: escopo, abordagens, convencoes, passo a passo, uso"]
    D["docs/README.md: indice e guia de estudo"]
    S["src/README.md: arquitetura"]
    SI["src/imagem/README.md"]
    SG["src/grafo/README.md"]
    SS["src/segmentacao/README.md"]
    SA["src/app/README.md"]
    T["testes/README.md"]
    SC["scripts/README.md"]
    DA["dados/README.md"]
    RE["resultados/README.md, gerado"]
    P["docs/perguntas-entrevista.md"]
    A["docs/artigos"]
    R --> D
    R --> S
    S --> SI
    S --> SG
    S --> SS
    S --> SA
    R --> T
    R --> SC
    SC --> DA
    SC --> RE
    D --> P
    D --> A
    SS --> A
```

| Documento | Responde a |
| --- | --- |
| [README principal](../README.md) | O que é o trabalho, como cada método funciona em uma frase, as convenções comuns, o ambiente, o [passo a passo](../README.md#passo-a-passo) do clone ao relatório, as opções e os nomes das saídas |
| [src/README.md](../src/README.md) | Como as camadas se encaixam, o fluxo de uma execução, os tipos centrais, o tratamento de erros, o Makefile e as decisões de projeto |
| [src/imagem/README.md](../src/imagem/README.md) | Como a imagem é lida, gravada e convertida para cinza; como funcionam os filtros e cada figura de saída |
| [src/grafo/README.md](../src/grafo/README.md) | Como a imagem vira grafo, como são as estruturas de dados (conjuntos disjuntos, fila de prioridade), o Kruskal e o grafo direcionado |
| [src/segmentacao/README.md](../src/segmentacao/README.md) | Como cada método funciona, ligado ao artigo, com complexidade, casos de borda, testes e a relação entre os métodos |
| [src/app/README.md](../src/app/README.md) | Como a linha de comando é validada, como os nomes de saída e o CSV de métricas são montados, o que cada `App` encadeia |
| [testes/README.md](../testes/README.md) | Como rodar os testes e o que cada um verifica |
| [scripts/README.md](../scripts/README.md) | O que os experimentos rodam e por quê, como as figuras e as macros do relatório são geradas |
| [dados/README.md](../dados/README.md) | De onde vêm as imagens, como são as sintéticas e as sementes |
| [resultados/README.md](../resultados/README.md) | Os números e as figuras dos experimentos (gerado por `scripts/figuras.py`) |
| [perguntas-entrevista.md](perguntas-entrevista.md) | O que provavelmente será perguntado, com respostas curtas |

Regra que vale para todos: a fonte dos números de resultados é [resultados/README.md](../resultados/README.md) (e, a partir dele, o relatório e as perguntas); os outros READMEs apontam para lá e, quando citam algum número, copiam-no de lá com o link. A exceção é a [validação das sementes](../dados/README.md#validação-das-sementes) em dados/README.md, cujos números servem só para conferir as sementes.

## Ordem de leitura sugerida

Para quem chega agora e precisa entender o trabalho inteiro:

1. **[README principal](../README.md)**: Sobre, Escopo, Abordagens e Convenções. Dá o vocabulário comum (vértice, aresta, peso, `Rotulos`, modo cinza/cor, vizinhança 4/8).
2. **[Passo a passo](../README.md#passo-a-passo)**: compile, rode os testes e os exemplos de [Uso](../README.md#uso). Ver as figuras em `saida/` ajuda a ler o resto.
3. **[src/README.md](../src/README.md)**: as quatro camadas e o [fluxo de uma execução](../src/README.md#fluxo-de-uma-execução), seguindo `src/app/main.cpp` e `src/app/AppFH.cpp`.
4. **[src/grafo/README.md](../src/grafo/README.md)**: a modelagem, que é a base de todos os métodos.
5. **[src/segmentacao/README.md](../src/segmentacao/README.md)**: um método por vez, com o artigo correspondente aberto, terminando em [Como os métodos se relacionam](../src/segmentacao/README.md#como-os-métodos-se-relacionam), que é a pergunta central do enunciado.
6. **[resultados/README.md](../resultados/README.md)**: a galeria e [O que os resultados mostram](../resultados/README.md#o-que-os-resultados-mostram), com [scripts/README.md](../scripts/README.md) para entender de onde vêm os números.
7. **[perguntas-entrevista.md](perguntas-entrevista.md)**: todas as seções, como revisão. Cada integrante deve dominar as da sua parte e também as de modelagem, correlação e cinza × cor.

Os READMEs de [src/imagem](../src/imagem/README.md), [src/app](../src/app/README.md) e [testes](../testes/README.md) podem ser lidos sob demanda, quando a pergunta for sobre E/S, linha de comando ou testes.

## Guia de estudo para a reunião e a entrevista

Para cada parte do trabalho: o que ler na documentação, quais arquivos de código e de teste abrir e quais seções de [perguntas-entrevista.md](perguntas-entrevista.md) revisar. Os links levam direto à seção. Quem explica uma parte na reunião deve conseguir, com este material, dizer o que o código faz, por que foi feito assim e qual teste garante cada propriedade.

| Parte (issue) | Documentação | Código | Testes | Perguntas |
| --- | --- | --- | --- | --- |
| #1 Setup, CLI e CI | README principal: [Convenções](../README.md#convenções), [Ambiente](../README.md#ambiente), [Passo a passo](../README.md#passo-a-passo), [Uso](../README.md#uso). [src/README.md](../src/README.md): [Tratamento de erros](../src/README.md#tratamento-de-erros), [Compilação: Makefile e CI](../src/README.md#compilação-makefile-e-ci). [src/app/README.md](../src/app/README.md): [main.cpp](../src/app/README.md#maincpp-despacho-e-códigos-de-saída), [Opcoes](../src/app/README.md#opcoes-leitura-e-validação-dos-argumentos). [src/imagem/README.md](../src/imagem/README.md): [Leitura](../src/imagem/README.md#leitura-imagemcarregar), [Gravação](../src/imagem/README.md#gravação-imagemsalvar), [Conversão para cinza](../src/imagem/README.md#conversão-para-cinza-imagememcinza). [testes/README.md](../testes/README.md): [O que o CI faz](../testes/README.md#o-que-o-ci-faz) | [main.cpp](../src/app/main.cpp), [Opcoes.cpp](../src/app/Opcoes.cpp), [Imagem.cpp](../src/imagem/Imagem.cpp), [Makefile](../Makefile), [ci.yml](../.github/workflows/ci.yml), [stb/README.md](../stb/README.md) | [teste_opcoes.cpp](../testes/teste_opcoes.cpp), [teste_imagem.cpp](../testes/teste_imagem.cpp), [verifica.hpp](../testes/verifica.hpp) | [Programa, Makefile e CI (#1)](perguntas-entrevista.md#programa-makefile-e-ci-1) |
| #2 Grafo da imagem | [src/grafo/README.md](../src/grafo/README.md): [GrafoImagem](../src/grafo/README.md#grafoimagem-a-imagem-como-grafo) inteira (vértices, geração das arestas, pesos em cinza e cor, lista de adjacência). README principal: linhas Pixel → vértice e Pesos das [Convenções](../README.md#convenções). [src/README.md](../src/README.md): [Decisões de projeto](../src/README.md#decisões-de-projeto), itens 1 a 3 | [GrafoImagem.hpp](../src/grafo/GrafoImagem.hpp), [GrafoImagem.cpp](../src/grafo/GrafoImagem.cpp) | [teste_grafo.cpp](../testes/teste_grafo.cpp) ([o que verifica](../testes/README.md#teste_grafocpp)) | [Modelagem (#2)](perguntas-entrevista.md#modelagem-2) |
| #3 Estruturas de dados e MST | [src/grafo/README.md](../src/grafo/README.md): [ConjuntosDisjuntos](../src/grafo/README.md#conjuntosdisjuntos-union-find), [FilaPrioridade](../src/grafo/README.md#filaprioridade), [Kruskal](../src/grafo/README.md#kruskal-árvore-geradora-mínima), [Quem usa o quê](../src/grafo/README.md#quem-usa-o-quê) | [ConjuntosDisjuntos.cpp](../src/grafo/ConjuntosDisjuntos.cpp), [FilaPrioridade.cpp](../src/grafo/FilaPrioridade.cpp), [Kruskal.cpp](../src/grafo/Kruskal.cpp) | [teste_estruturas.cpp](../testes/teste_estruturas.cpp) ([o que verifica](../testes/README.md#teste_estruturascpp)) | [Estruturas e MST (#3)](perguntas-entrevista.md#estruturas-e-mst-3), [Complexidade](perguntas-entrevista.md#complexidade) |
| #4 Felzenszwalb-Huttenlocher | [src/segmentacao/README.md](../src/segmentacao/README.md): [Felzenszwalb e Huttenlocher](../src/segmentacao/README.md#felzenszwalb-e-huttenlocher) inteira. [src/app/README.md](../src/app/README.md): [AppFH](../src/app/README.md#appfh-felzenszwalb-e-huttenlocher). [src/imagem/README.md](../src/imagem/README.md): [Suavização gaussiana](../src/imagem/README.md#suavização-gaussiana-suavizacaogaussiana). Artigo, Seções 3 a 5 | [Felzenszwalb.hpp](../src/segmentacao/Felzenszwalb.hpp), [Felzenszwalb.cpp](../src/segmentacao/Felzenszwalb.cpp), [AppFH.cpp](../src/app/AppFH.cpp), [Filtros.cpp](../src/imagem/Filtros.cpp) | [teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp) ([o que verifica](../testes/README.md#teste_felzenszwalbcpp)) | [Felzenszwalb e Huttenlocher (#4)](perguntas-entrevista.md#felzenszwalb-e-huttenlocher-4) |
| #5 Cousty et al. | [src/segmentacao/README.md](../src/segmentacao/README.md): [Cousty et al.](../src/segmentacao/README.md#cousty-et-al) inteira, com a [convenção de λ](../src/segmentacao/README.md#convenção-de-λ-o-corte-do-programa-e-o-nível-do-artigo). [src/app/README.md](../src/app/README.md): [AppCousty](../src/app/README.md#appcousty-vários-λ-de-uma-mesma-mst). [src/grafo/README.md](../src/grafo/README.md): [Kruskal](../src/grafo/README.md#kruskal-árvore-geradora-mínima). [scripts/README.md](../scripts/README.md): [Escolha dos λ pela curva](../scripts/README.md#escolha-dos-λ-do-cousty-pela-curva). Artigo, Seções 3 a 8.1 | [Cousty.hpp](../src/segmentacao/Cousty.hpp), [Cousty.cpp](../src/segmentacao/Cousty.cpp), [AppCousty.cpp](../src/app/AppCousty.cpp), [Kruskal.cpp](../src/grafo/Kruskal.cpp) | [teste_cousty.cpp](../testes/teste_cousty.cpp) ([o que verifica](../testes/README.md#teste_coustycpp)) | [Cousty et al. (#5)](perguntas-entrevista.md#cousty-et-al-5) |
| #6 IFT | [src/segmentacao/README.md](../src/segmentacao/README.md): [Image Foresting Transform](../src/segmentacao/README.md#image-foresting-transform) inteira (desempate FIFO, `f_max` × `f_sum`, sementes). [src/app/README.md](../src/app/README.md): [AppIFT](../src/app/README.md#appift-sementes-grade-e-colisão-de-nomes). [src/grafo/README.md](../src/grafo/README.md): [FilaPrioridade](../src/grafo/README.md#filaprioridade). [dados/README.md](../dados/README.md): [Sementes para IFT](../dados/README.md#sementes-para-ift). Artigo, Seções 3 a 6.2 | [IFT.hpp](../src/segmentacao/IFT.hpp), [IFT.cpp](../src/segmentacao/IFT.cpp), [Semente.hpp](../src/segmentacao/Semente.hpp), [AppIFT.cpp](../src/app/AppIFT.cpp), [FilaPrioridade.cpp](../src/grafo/FilaPrioridade.cpp), [dados/sementes/](../dados/sementes/) | [teste_ift.cpp](../testes/teste_ift.cpp) ([o que verifica](../testes/README.md#teste_iftcpp)) | [IFT (#6)](perguntas-entrevista.md#ift-6) |
| #7 Grafo direcionado | [src/segmentacao/README.md](../src/segmentacao/README.md): [Arborescência geradora mínima](../src/segmentacao/README.md#arborescência-geradora-mínima) inteira (versão direta, versão de Tarjan, raiz virtual). [src/grafo/README.md](../src/grafo/README.md): [GrafoDirecionado](../src/grafo/README.md#grafodirecionado-arcos-com-pesos-assimétricos). [src/app/README.md](../src/app/README.md): [AppArborescencia](../src/app/README.md#apparborescencia-λ-da-raiz-virtual-e-α-da-assimetria). README principal: [Abordagens](../README.md#abordagens), parágrafo Grafos direcionados | [GrafoDirecionado.cpp](../src/grafo/GrafoDirecionado.cpp), [Arborescencia.hpp](../src/segmentacao/Arborescencia.hpp), [Arborescencia.cpp](../src/segmentacao/Arborescencia.cpp), [AppArborescencia.cpp](../src/app/AppArborescencia.cpp) | [teste_arborescencia.cpp](../testes/teste_arborescencia.cpp) ([o que verifica](../testes/README.md#teste_arborescenciacpp)) | [Grafo direcionado (#7)](perguntas-entrevista.md#grafo-direcionado-7) |
| #8 Filtros, visualizações e métricas | [src/imagem/README.md](../src/imagem/README.md): [Filtros](../src/imagem/README.md#filtros), [Visualizações](../src/imagem/README.md#visualizações). [src/app/README.md](../src/app/README.md): [Saidas](../src/app/README.md#saidas-nomes-de-arquivo-e-csv). [src/README.md](../src/README.md): [Onde cada tempo é medido](../src/README.md#onde-cada-tempo-é-medido). README principal: [Resultados](../README.md#resultados) (nomes das saídas e colunas do CSV) | [Filtros.cpp](../src/imagem/Filtros.cpp), [Visualizacao.hpp](../src/imagem/Visualizacao.hpp), [Visualizacao.cpp](../src/imagem/Visualizacao.cpp), [Saidas.hpp](../src/app/Saidas.hpp), [Saidas.cpp](../src/app/Saidas.cpp) | [teste_visualizacao.cpp](../testes/teste_visualizacao.cpp) ([o que verifica](../testes/README.md#teste_visualizacaocpp)) | [Saídas, filtros e métricas (#8)](perguntas-entrevista.md#saídas-filtros-e-métricas-8) |
| #9 Cinza × cor e experimentos | [scripts/README.md](../scripts/README.md) inteiro. README principal: [Experimentos](../README.md#experimentos). [dados/README.md](../dados/README.md) (imagens sintéticas e sementes). [resultados/README.md](../resultados/README.md): tabelas por método, [Tempo de segmentação](../resultados/README.md#tempo-de-segmentação), [Comparações extras](../resultados/README.md#comparações-extras), [O que os resultados mostram](../resultados/README.md#o-que-os-resultados-mostram) | [experimentos.sh](../scripts/experimentos.sh), [figuras.py](../scripts/figuras.py), [gerar_sinteticas.py](../scripts/gerar_sinteticas.py), [resultados/metricas.csv](../resultados/metricas.csv) | Sem testes automatizados próprios; o que protege os scripts está em [scripts/README.md](../scripts/README.md#testes-e-reprodutibilidade) | [Cinza × cor e experimentos (#9)](perguntas-entrevista.md#cinza--cor-e-experimentos-9) |
| #10 e #11 Relatório e correlação | [src/segmentacao/README.md](../src/segmentacao/README.md): [Como os métodos se relacionam](../src/segmentacao/README.md#como-os-métodos-se-relacionam). [resultados/README.md](../resultados/README.md): [O que os resultados mostram](../resultados/README.md#o-que-os-resultados-mostram). README principal: [Checklist de qualidade](../README.md#checklist-de-qualidade), [Ambiente](../README.md#ambiente) e passo 6 do [Passo a passo](../README.md#passo-a-passo) (compilar o relatório). [scripts/README.md](../scripts/README.md): [As macros de resultados.tex](../scripts/README.md#as-macros-de-resultadostex). Enunciado e os três artigos | O PDF em [relatorio/](../relatorio/) e os fontes no zip da mesma pasta (`main.tex`, `referencias.bib`, `figuras/`) | Os testes citados na correlação: `testeNaoECorteDaMstGlobal` e `testeCorrelacaoComCousty` ([teste_felzenszwalb.cpp](../testes/teste_felzenszwalb.cpp)), `testeLigacaoComFlorestaGeradoraMinima` ([teste_ift.cpp](../testes/teste_ift.cpp)), `testeRaizVirtualIgualCousty` ([teste_arborescencia.cpp](../testes/teste_arborescencia.cpp)) | [Correlação entre os métodos (#11)](perguntas-entrevista.md#correlação-entre-os-métodos-11), [Cinza × cor e experimentos (#9)](perguntas-entrevista.md#cinza--cor-e-experimentos-9), [Complexidade](perguntas-entrevista.md#complexidade) |
| Todos | README principal: [Sobre](../README.md#sobre), [Abordagens](../README.md#abordagens), [Convenções](../README.md#convenções). [src/README.md](../src/README.md): [As quatro camadas](../src/README.md#as-quatro-camadas), [Decisões de projeto](../src/README.md#decisões-de-projeto). [src/segmentacao/README.md](../src/segmentacao/README.md#como-os-métodos-se-relacionam): Como os métodos se relacionam | [main.cpp](../src/app/main.cpp), [AppFH.cpp](../src/app/AppFH.cpp) | [testes/README.md](../testes/README.md): [Como rodar](../testes/README.md#como-rodar) | [Modelagem (#2)](perguntas-entrevista.md#modelagem-2), [Correlação (#11)](perguntas-entrevista.md#correlação-entre-os-métodos-11), [Cinza × cor (#9)](perguntas-entrevista.md#cinza--cor-e-experimentos-9) |

Como estudar uma parte:

1. Leia a seção indicada do README da pasta e abra o código ao lado: os comentários dos `.hpp` trazem o contrato de cada função, e os READMEs citam o nome de cada função e arquivo.
2. Rode o teste da parte (`make teste-<nome>`, ver o [Passo a passo](../README.md#passo-a-passo)) e leia o que ele verifica em [testes/README.md](../testes/README.md). Saber qual teste garante cada propriedade é a melhor resposta para "como vocês sabem que está certo?".
3. Para os métodos, confira no artigo os itens da tabela "O que segue o artigo e o que é nosso" do [src/segmentacao/README.md](../src/segmentacao/README.md).
4. Responda às perguntas da seção sem olhar a resposta e só depois compare. Revise também as de modelagem, correlação e cinza × cor, que valem para todos.
5. Para números (regiões, tempos, acurácias), use só [resultados/README.md](../resultados/README.md) e o relatório.

## Onde aprofundar

- [README principal](../README.md): visão geral, [Documentação](../README.md#documentação) (lista dos READMEs), [Passo a passo](../README.md#passo-a-passo) e [Referências](../README.md#referências).
- [src/README.md](../src/README.md): arquitetura do programa, com links para [src/imagem](../src/imagem/README.md), [src/grafo](../src/grafo/README.md), [src/segmentacao](../src/segmentacao/README.md) e [src/app](../src/app/README.md).
- [testes/README.md](../testes/README.md), [scripts/README.md](../scripts/README.md), [dados/README.md](../dados/README.md) e [resultados/README.md](../resultados/README.md).
- [perguntas-entrevista.md](perguntas-entrevista.md): todas as seções, de [Programa, Makefile e CI (#1)](perguntas-entrevista.md#programa-makefile-e-ci-1) a [Complexidade](perguntas-entrevista.md#complexidade).
- Artigos: [Felzenszwalb e Huttenlocher](artigos/felzenszwalb-huttenlocher-2004.pdf), [Cousty et al.](artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) e [Falcão, Stolfi e Lotufo](artigos/falcao-stolfi-lotufo-2004.pdf). Enunciado: [enunciado-tp-2026-2.pdf](enunciado-tp-2026-2.pdf).
