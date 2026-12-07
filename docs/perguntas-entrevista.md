# Perguntas prováveis na entrevista

O enunciado avisa que pode haver entrevistas individuais ou do grupo e que todos precisam saber de tudo o que foi entregue. Este arquivo reúne perguntas prováveis com respostas curtas. Cada resposta foi conferida com o código (`src/`), os testes (`testes/`), os artigos (`docs/artigos/`), os resultados (`resultados/metricas.csv`) e o relatório. Os números são da vizinhança 8, salvo indicação.

Cada integrante deve conseguir responder às perguntas da sua parte e também às de modelagem, correlação e cinza × cor.

Seções: [Programa, Makefile e CI (#1)](#programa-makefile-e-ci-1) · [Modelagem (#2)](#modelagem-2) · [Estruturas e MST (#3)](#estruturas-e-mst-3) · [Felzenszwalb e Huttenlocher (#4)](#felzenszwalb-e-huttenlocher-4) · [Cousty et al. (#5)](#cousty-et-al-5) · [IFT (#6)](#ift-6) · [Grafo direcionado (#7)](#grafo-direcionado-7) · [Saídas, filtros e métricas (#8)](#saídas-filtros-e-métricas-8) · [Cinza × cor e experimentos (#9)](#cinza--cor-e-experimentos-9) · [Correlação entre os métodos (#11)](#correlação-entre-os-métodos-11) · [Complexidade](#complexidade)

## Programa, Makefile e CI (#1)

**O que o `main` faz?**
Chama `interpretarOpcoes` e, com `--ajuda`, mostra a ajuda e sai. Depois lê a imagem com `Imagem::carregar` e, se o modo for `cinza`, converte com `emCinza`. Em seguida passa a imagem ao método: o `copia` é resolvido no próprio `main`, e os outros vão para `executarFH`, `executarCousty`, `executarIFT` ou `executarArborescencia`, nos arquivos `src/app/App<Metodo>.cpp`. Só `src/app` escreve na tela. Os módulos de imagem, grafo e segmentação avisam os erros por exceção ou pelo valor de retorno.

**Como a linha de comando é interpretada?**
O formato é `grafoseg <metodo> <imagem> [opções]`. A função `interpretarOpcoes`, em `src/app/Opcoes.cpp`, lê o método (um dos cinco) e a imagem e depois percorre as opções. Cada valor é lido por `proximoValor`, que recusa valor ausente ou começado por `--`. Os reais têm de ser decimais finitos `≥ 0` (`--k 0x10` é recusado) e os inteiros, `≥ 1`. Uma opção de outro método também é erro (`--lambda pertence ao metodo arborescencia`). No fim, a função confere que o `copia` não recebeu `--mediana` nem `--metricas`, que a imagem existe e é um arquivo, que `--sementes` e `--grade` não vieram juntas e que o arquivo de sementes existe.

**Como os erros são tratados? Quais são os códigos de saída?**
Só há dois: 0 em sucesso (e com `--ajuda`) e 1 em qualquer erro, com a mensagem em `stderr`. Isso vale para argumento inválido, imagem que não abre, falha ao gravar uma figura ou o CSV e parâmetro que não cabe no nome das saídas. As exceções dos módulos também viram código 1, pelo `try/catch` do `main`: `--sigma 3000`, por exemplo, termina com `Erro: sigma muito grande`.

**Como a imagem é lida e gravada?**
Com a `stb_image` 2.30 e a `stb_image_write` 1.16, bibliotecas só de cabeçalho usadas apenas para entrada e saída.
- Leitura: `stbi_info` diz quantos canais o arquivo tem. Cinza e cinza com alfa viram 1 canal, RGB e RGBA viram 3, e o alfa é descartado (teste `testeRgbaViraTresCanais`).
- Gravação: o PNG é montado em memória e escrito com `ofstream`, e o erro é conferido no fechamento, porque a `stbi_write_png` ignora falhas de `fwrite`. Um arquivo parcial é apagado.

Toda saída é RGB: as visualizações têm 3 canais, e o `copia` passa por `emRgb`. Por isso até a `camera`, de 1 canal, sai em RGB.

**Como é feita a conversão para cinza?**
No `main`, antes do método, por `Imagem::emCinza`. A luminância é calculada em inteiros, em milésimos: `(299R + 587G + 114B + 500) / 1000`. Assim o arredondamento vai para o inteiro mais próximo, com empate para cima, sem o erro de representação do `double` (teste `testeLuminanciaEmpates`). O tempo da conversão entra em `ms_preproc`.

**Como o Makefile compila o programa e os testes?**
- `FONTES`: imagem, grafo, segmentação e `src/app/Saidas.cpp`, que entram no executável e em todos os testes. O `Saidas.cpp` fica nessa lista porque os testes também usam `caminhoSaida` e `registrarMedicao`.
- `FONTES_APP`: `main.cpp`, `Opcoes.cpp` e os `App<Metodo>.cpp`, que só o executável usa.

Cada alvo é compilado por um único `g++` com todos os seus `.cpp`, sem arquivos `.o`, e depende de todos os cabeçalhos: qualquer mudança num desses arquivos recompila o alvo inteiro. O teste `testes/teste_<modulo>.cpp` vira `build/teste_<modulo>` e roda com `make teste-<modulo>`. Um teste que precisa de um arquivo do app o declara como pré-requisito extra: `teste_felzenszwalb` liga o `AppFH.cpp`, `teste_cousty` o `AppCousty.cpp`, `teste_ift` o `AppIFT.cpp`, `teste_arborescencia` o `AppArborescencia.cpp` e `teste_opcoes` o `Opcoes.cpp`. O `main.cpp` nunca entra num teste, porque cada teste tem o seu próprio `main`.

**O que acontece em `make testes` se um teste falhar?**
São 9 testes, um por módulo. Todos usam as macros de `testes/verifica.hpp` (`VERIFICA`, `VERIFICA_IGUAL` e, em alguns, `VERIFICA_PERTO`), que contam as falhas sem parar o teste, e cada um devolve 1 se alguma falhou. O `make testes` roda os 9 com `make -k`: os outros continuam, e o `make` termina com erro. O `teste_imagem` cobre:
- luminância, com os empates;
- `valor` e `definir`;
- leitura e gravação;
- dados incoerentes;
- falha de gravação;
- RGBA.

Na linha de comando, o `teste_opcoes` cobre a opção `--custo` (valores válidos, valor inválido e uso fora da IFT) e, em `testeValidacoes`, os valores aceitos e recusados de `--k`, `--sigma`, `--vizinhanca` e `--tam-min`, o `copia` com `--mediana` ou `--metricas` e uma pasta no lugar da imagem ou das sementes.

**O que o CI faz?**
O `.github/workflows/ci.yml` roda a cada push em `main` e `develop` e a cada pull request para elas, no `ubuntu-latest`. Ele baixa o código, mostra a versão do `g++` e roda `make FLAGS_EXTRA=-Werror` e `make testes FLAGS_EXTRA=-Werror`. O `FLAGS_EXTRA` soma flags a `-std=c++17 -Wall -Wextra -O2` sem substituí-las, então qualquer warning quebra o CI. A pasta `stb` entra com `-isystem` para que os warnings das bibliotecas não contem: com `-I`, só o `Imagem.cpp` dá 24 warnings no g++ 13. O CI não roda `make experimentos`, não confere a formatação com `clang-format` e não compila o relatório.

## Modelagem (#2)

**Como a imagem vira grafo?**
Cada pixel `(x, y)` é um vértice, de número `y·L + x` (função `indice`). Cada par de pixels vizinhos vira uma aresta não direcionada, e o peso dela é a dissimilaridade entre os dois pixels. O grafo é simples, sem laços e sem arestas repetidas, porque cada pixel gera só as arestas para a direita, para baixo e, na vizinhança 8, para as duas diagonais de baixo. Nenhuma aresta sai da imagem nem passa do fim de uma linha para o começo da seguinte (teste `testeContagemEEstrutura`).

**Quantas arestas com vizinhança 4 e 8?**
- Vizinhança 4: `|E| = (L−1)·A + L·(A−1)`.
- Vizinhança 8: somam-se as `2·(L−1)·(A−1)` diagonais.

A coffee (600 × 400) tem 240.000 vértices, 479.000 arestas na vizinhança 4 e 957.002 na 8. Na vizinhança 8, `|E| = 4LA − 3L − 3A + 2 < 4|V|`, então o grafo é esparso.

**Como o grafo é guardado?**
Numa lista de arestas (`arestas`, em `GrafoImagem`), porque a F&H e o Kruskal só precisam ordenar e percorrer as arestas. A IFT precisa dos vizinhos de cada pixel e usa listas de adjacências (`listaAdjacencia`), montadas em `O(|V| + |E|)`. Uma matriz de adjacências teria `|V|²` posições, quase 58 bilhões na coffee, e quase todas ficariam vazias.

**Qual é o peso em cinza e em cor? Por que dividir por √3?**
- Cinza: `|I(p) − I(q)|`, com a luminância `I = 0,299R + 0,587G + 0,114B` arredondada para o inteiro mais próximo.
- Cor: a distância euclidiana em RGB dividida por √3.

A maior distância RGB é `255·√3`, de preto a branco. Com a divisão por √3, os dois pesos ficam em `[0, 255]`, e `k` e `λ` querem dizer a mesma coisa nos dois modos. A divisão é feita dentro da raiz, `√(soma/3)`. Assim, entre dois pixels cinza, o peso de cor é exatamente igual ao de cinza (teste `testePesos`).

**Por que vizinhança 8 nos experimentos?**
É a vizinhança que o artigo da F&H usa (Seção 5). A vizinhança 4 também está implementada (`--vizinhanca 4`): na coffee em cinza, a F&H com `k = 300` dá 518 regiões na vizinhança 8 e 585 na 4.

## Estruturas e MST (#3)

**Como o Kruskal foi implementado?**
Ordena os índices das arestas por peso com `std::stable_sort`, sem mexer no grafo, e usa conjuntos disjuntos. Uma aresta entra na árvore quando liga dois conjuntos diferentes; se ligasse dois pixels do mesmo conjunto, fecharia um ciclo. O laço para quando sobra um conjunto só, e num grafo desconexo o resultado é a floresta geradora mínima. O custo é `O(m log m)`, e quem domina é a ordenação.

**Por que `stable_sort`?**
Quando há pesos repetidos, pode haver várias MSTs com o mesmo peso, e qual delas sai depende da ordem dos empates. O `std::sort` não garante nenhuma ordem entre arestas de mesmo peso, e essa ordem pode mudar de uma biblioteca para outra. A ordenação estável mantém a ordem original nos empates, então a árvore escolhida fica bem definida e é a mesma em qualquer compilador (teste `testeKruskalDesempateEstavel`).

**Como o Kruskal foi testado?**
Em 300 grafos aleatórios, conexos e desconexos, o peso total bate com o do Prim (`testeKruskalContraPrim`). Os pesos vão de 0 a 9 justamente para haver muitos empates. Também há um exemplo feito à mão e a MST de uma grade 800 × 600 na vizinhança 8, que precisa sair em menos de 2 s (`testeKruskalDesempenho`).

**Onde cada estrutura é usada?**
- Conjuntos disjuntos: no Kruskal, na F&H, no Cousty (árvore de partições e cortes) e na arborescência de Tarjan.
- Kruskal: no Cousty, que tira a hierarquia de uma única MST.
- Fila de prioridade: só na IFT.

A F&H não chama `kruskal`. Ela repete o mesmo laço, com a mesma ordenação estável e os mesmos conjuntos disjuntos, mas só une dois componentes quando o predicado permite.

**Por que união por tamanho e compressão de caminho?**
- União por tamanho: o conjunto menor fica embaixo da raiz do maior. Um elemento só desce um nível quando o tamanho do conjunto dele pelo menos dobra, então a altura nunca passa de `log₂ n`. O teste `testeConjuntosDisjuntosArvoreMaisFunda` monta o pior caso, com 2²⁰ elementos e altura 20.
- Compressão de caminho: cada chamada de `raiz(x)` faz todos os elementos do caminho apontarem direto para a raiz.

As duas juntas dão custo amortizado `O(α(n))` por operação. O artigo usa união por posto, que tem a mesma garantia. Guardar o tamanho tem outra vantagem: a F&H precisa de `|C|` para calcular `τ = k/|C|`, e esse valor já está na raiz.

**O que é `α(n)` e o que quer dizer "amortizado"?**
`α` é a inversa da função de Ackermann. Ela cresce tão devagar que vale no máximo 4 para qualquer `n` usado na prática. "Amortizado" quer dizer que uma operação sozinha pode custar mais, até `O(log n)`, mas `m` operações custam `O(m·α(n))` no total. Na F&H, o laço sobre as arestas custa `O(m·α(n))` (o artigo escreve `α(m)`, Seção 4.1), e o total fica dominado pela ordenação.

**Para que serve a fila de prioridade?**
É a fila da IFT: um `std::priority_queue` (heap binário), com `O(log n)` por operação. Sai primeiro o menor custo e, em caso de empate, quem entrou antes (FIFO), controlado por um contador de inserção (teste `testeFilaEmpateFifo`). Não existe *decrease-key*. Quando o custo de um pixel melhora, ele é inserido de novo, e a entrada antiga é jogada fora na hora de extrair (remoção preguiçosa, teste `testeFilaIgnoraEntradasDesatualizadas`). A arborescência de Tarjan não usa essa fila: ela tem heaps esquerdistas próprios.

## Felzenszwalb e Huttenlocher (#4)

**Qual é o critério?**
Há fronteira entre `C1` e `C2` se `Dif(C1, C2) > MInt(C1, C2) = min(Int(C1) + k/|C1|, Int(C2) + k/|C2|)` (Eq. 1 a 5 do artigo). Aqui:
- `Dif` é o menor peso de aresta entre os dois componentes, e vale ∞ se não há aresta entre eles;
- `Int(C)` é o maior peso da MST de `C`.

O algoritmo percorre as arestas em ordem não decrescente de peso. Quando `w(e) ≤ MInt`, ou seja, quando não há fronteira, ele une os componentes das duas pontas da aresta.

**O que `k` controla?**
A escala de observação, pelo termo `τ(C) = k/|C|`: quanto menor o componente, mais evidência é preciso para mantê-lo separado. `k` maior dá regiões maiores. Na coffee em cinza, `k` = 100, 300 e 1000 dão 1120, 518 e 271 regiões. Mas `k` não é um tamanho mínimo: uma região pequena com borda forte continua separada.

**E com `k = 0`?**
Nesse caso `Int(C) + k/|C|` vale sempre 0, e só as arestas de peso 0 unem componentes. O resultado são as zonas planas, isto é, os componentes ligados por arestas de peso 0. É o mesmo que o corte `λ = 0` de `zonasQuasePlanas` no Cousty, e o teste `testeCorrelacaoComCousty` confere isso com tamanho mínimo 1. Um `k` negativo é recusado.

**Por que ordenar as arestas?**
Porque é isso que garante o Lema 1. Se uma aresta é recusada pelo limiar de `C`, todas as seguintes pesam pelo menos o mesmo, então `C` não muda mais. Com isso, cada união usa a aresta mais leve entre os dois componentes, e essa aresta é também a mais pesada da MST do componente novo. Por isso o código não precisa montar a MST. Ele guarda na raiz o limiar `Int(C) + k/|C|`, que começa em `k` e, a cada união pela aresta `e`, passa a valer `w(e) + k/|C|`. Pelo Teorema 3, a ordem entre arestas de mesmo peso não muda o resultado do algoritmo.

**Por que se diz que a F&H está "contida na MST"?**
Pelo Lema 1, antes da passada de tamanho mínimo, as arestas de união são exatamente as que o Kruskal escolheria para a MST **de cada região** (artigo, p. 12). Mas a partição, em geral, **não é** um corte da MST da imagem inteira. O teste `testeNaoECorteDaMstGlobal` mostra isso, com `k = 30`:
- uma região uniforme C, de 4 pixels, toca os pixels A e B por arestas de peso 10, e a aresta A–B pesa 20;
- como `k/|C| = 7,5 < 10`, as arestas A–C e C–B são recusadas, e a A–B é aceita (20 ≤ 30).

A MST global tem A–C e C–B e não tem A–B. Então a região {A, B} não sai de nenhum corte dela.

**Que garantias o algoritmo dá, mesmo sendo guloso?**
Pelos Teoremas 1 e 2 do artigo, a segmentação não é fina demais: entre duas regiões vizinhas sempre há evidência de fronteira. Ela também não é grossa demais: não dá para dividir as regiões e ainda ter evidência de fronteira entre todos os pares. Pelo Teorema 3, ela não depende da ordem das arestas de mesmo peso. Tudo isso vale para o algoritmo do artigo, antes da passada de tamanho mínimo.

**`Dif` usa só a aresta mais leve. Isso não é frágil?**
O artigo reconhece essa limitação, mas diz que na prática funciona bem. Ele também mostra que, se o mínimo for trocado pela mediana ou por outro quantil, achar uma boa segmentação vira um problema NP-difícil (Seção 3.1 e Apêndice).

**Para que serve a suavização gaussiana? Por que σ = 0,8?**
O artigo suaviza a imagem antes de calcular os pesos, para compensar artefatos de digitalização. Ele usa sempre `σ = 0,8`, que não causa mudança visível na imagem (Seção 5), e mantivemos esse valor. O núcleo é separável, com raio `⌈4σ⌉ = 4` e bordas replicadas, e o resultado é arredondado para 8 bits. `--sigma 0` desliga a suavização.

**A gaussiana tem efeito colateral?**
Tem, na isoluminante em cor. A borda entre o vermelho e o verde vira uma rampa de 4 colunas com cores intermediárias. Cada coluna tem 96 pixels, mais que o tamanho mínimo 20, e por isso fica como uma faixa estreita separada. O resultado é que a F&H dá 6 regiões com `σ = 0,8` e 2 com `σ = 0`.

**E a cor?**
- **canais** (padrão, como no artigo): roda a F&H em R, G e B separados e só mantém dois vizinhos juntos se eles estão juntos nos três canais. As regiões são os componentes conexos dessa interseção. A passada de tamanho mínimo roda em cada canal e, numa adaptação nossa, roda de novo depois da interseção, com o peso de cor.
- **rgb** (variação): roda uma vez só, com o peso de cor.

Na coffee, com `k = 300`, foram 518 regiões em cinza, 1940 com canais e 335 com rgb. Com canais sai mais, porque uma borda em qualquer um dos três canais já separa os pixels.

**E o tamanho mínimo?**
É uma passada final pelas arestas ordenadas. Ela une os componentes das duas pontas quando algum dos dois tem menos de `--tam-min` pixels (20 por padrão), sem olhar o predicado. Vem do código público dos autores, não do texto do artigo. `--tam-min 1` desliga essa passada.

**Qual é a complexidade da F&H?**
`O(m log m)` para ordenar as arestas, mais `O(m·α(n))` para o laço com os conjuntos disjuntos. Na grade, `m = O(n)`, e o total fica `O(n log n)` (artigo, Seções 4.1 e 5). O artigo lembra que pesos inteiros podem ser ordenados em tempo linear, com counting sort. O `stable_sort` funciona com qualquer peso, inclusive o de cor, que não é inteiro. A estratégia canais roda três vezes e ainda faz a interseção: na coffee em cor, com `k = 300`, a segmentação levou 341 ms com canais, contra 146 ms com rgb (coluna `ms_segmentacao`).

## Cousty et al. (#5)

**Qual é a definição exata de λ-quasi-flat zone?**
No artigo, o conjunto de nível λ é formado pelas arestas de peso menor que λ, `w_λ = {u ∈ E | w(u) < λ}` (Eq. 1). Os componentes conexos do grafo de nível `(V, w_λ)` (Eq. 2) formam a partição de nível λ, que o artigo chama de *λ-level partition*. As regiões dessa partição são as λ-quasi-flat zones. Ou seja, `x` e `y` estão na mesma zona se **existe** um caminho entre eles com **todas** as arestas de peso `< λ`, mesmo que outros caminhos passem por arestas pesadas. Aumentar λ só acrescenta arestas, então as partições são encaixadas e formam a hierarquia `QFZ(G, w)` (Eq. 3), que vai dos singletons (λ = 0) até uma região só.

**Por que basta a MST?**
Pelo Teorema 4, um subgrafo tem a mesma hierarquia de quasi-flat zones que `G`, e é mínimo com essa propriedade, se e somente se é uma MST. A intuição é que o caminho entre `x` e `y` na MST é minimax: o seu maior peso é o menor possível entre todos os caminhos de `G`. Se algum caminho tem todas as arestas abaixo de λ, o da MST também tem. Então cada nível é a MST sem as arestas de peso `≥ λ`: o programa monta a MST uma vez, e cada corte só percorre as suas `n − 1` arestas. O teste `testePropriedadesAleatorias` confere, em 40 grafos aleatórios, que o corte da MST é igual aos componentes do grafo inteiro achados por busca em largura.

**Onde o mapa de saliência é definido?**
Nas **arestas**. Pela Eq. 5, a aresta `u = {x, y}` recebe o maior nível λ em que `u` está no corte da partição, isto é, em que `x` e `y` ainda estão em regiões diferentes. Esse valor é o maior peso do caminho de `x` a `y` na MST. Pelo Teorema 1, o mapa de saliência e a hierarquia se determinam um ao outro, e a inversa é `QFZ(G, w)`. No programa, `mapaSaliencia` devolve um valor por aresta de `G`. A figura `hierarquia-v8_saliencia.png` dá a cada pixel a maior saliência das suas arestas, com realce por raiz quadrada. Ela é só uma visualização e perde informação.

**A saliência de uma aresta é o seu peso?**
Nas arestas da MST, sim. Nas demais, a saliência é o maior peso do caminho na MST. Esse valor nunca passa do peso da aresta e pode ser menor: `Ψ(w) ≤ w` (Propriedade 3). O teste `testeSalienciaMenorQueOPeso` monta um quadrado 2×2 em que a aresta `{0, 2}` pesa 9 e tem saliência 3. Com empates, os dois valores podem coincidir mesmo fora da MST: numa região plana, todas as arestas têm peso 0 e saliência 0.

**O código usa `w ≤ λ`. Isso bate com o artigo?**
Bate, com um deslocamento de 1. Com pesos inteiros, `w ≤ λ` é o mesmo que `w < λ + 1`. Então o corte λ do programa é o nível λ + 1 do artigo: o λ = 0 do programa dá as zonas planas, que no artigo são o nível 1. A saliência coincide por causa do `−1` da Eq. 6. No artigo, `x` e `y` se juntam no nível `m + 1`, em que `m` é o maior peso do caminho na MST, e a saliência é `m + 1 − 1 = m`. No programa, eles se juntam em λ = `m`. Em cor, os pesos são reais, e o artigo os troca pelos seus postos (Seção 3). Mesmo assim, cada corte do programa é um nível dessa hierarquia, e a saliência guarda o peso original no lugar do posto.

**Como a saliência é calculada?**
`arvoreDeParticoes` percorre as arestas da MST em ordem crescente e, a cada união, cria um nó com altitude igual ao peso da aresta. O resultado é a árvore de partições binária, com `n` folhas e `2n − 1` nós. A saliência de `{x, y}` é a altitude do ancestral comum mais baixo de `x` e `y`, que é o maior peso do caminho entre eles na MST. O ancestral é achado por *binary lifting* (classe `AncestralComum`, em `Cousty.cpp`), com preparo `O(n log n)` e consulta `O(log n)`. Como há uma consulta por aresta de `G`, o total é `O((n + m) log n)`. O Algoritmo 1 do artigo usa um ancestral comum com consulta `O(1)` e fica linear depois de montada a árvore. Aqui, a saliência tem a mesma ordem do Kruskal, `O(m log n)`, e na prática as duas etapas levam tempos parecidos. Na coffee, a árvore com a saliência levou um pouco mais que o Kruskal.

**Como o programa conta as regiões de um corte?**
Nos cortes pedidos em `--lambdas`, `contarRegioes` conta os rótulos devolvidos por `zonasQuasePlanas`. Na curva, o programa não monta rótulos. Uma floresta com `n` vértices e `k` arestas tem `n − k` componentes, então o corte λ tem `n − #{arestas da MST com w ≤ λ}` regiões. `curvaRegioes` ordena os pesos da MST uma vez e faz uma busca binária para cada λ de 0 a 255. A função `numRegioes` aplica a mesma fórmula a um λ só. O programa não a usa, mas os testes conferem que ela, a curva e os rótulos dão o mesmo número.

**Como os λ foram escolhidos?**
Pela curva regiões × λ, com λ inteiro de 0 a 255, gravada em `resultados/curva_cousty.csv`. Em cada imagem e modo, o `scripts/experimentos.sh` escolhe os menores λ com no máximo 1000, 100 e 10 regiões, na vizinhança 8. Na coffee em cinza, foram λ = 24, 44 e 64, com 948, 96 e 9 regiões. Na isoluminante, λ = 0 já atende aos três alvos, com 1 região em cinza e 2 em cor, e sobra um único corte.

**O que é o encadeamento?**
Com um limiar global, um caminho de passos pequenos, todos `≤ λ`, liga regiões bem diferentes, mesmo que a variação acumulada seja grande. Nas imagens naturais, o corte mais fino tem de 854 a 990 regiões, e a maior delas já tem de 98,3% a 99,3% dos pixels. As demais são fragmentos isolados por bordas fortes. Na F&H com k = 300, em cinza e em cor por canais, há de 288 a 1940 regiões, e a maior fica entre 3,6% e 16,8%: o predicado adaptativo evita o encadeamento. A hierarquia não se perde, porque o mapa de saliência guarda todos os níveis.

## IFT (#6)

**O que é `f_max`?**
É o custo de caminho da Eq. 2 do artigo da IFT: `f_max(π·⟨s, t⟩) = max(f_max(π), w(s, t))`. Em outras palavras, um caminho custa o peso da sua aresta mais pesada. O caminho trivial custa 0 numa semente e +∞ nos demais pixels. Como os pesos são `≥ 0`, nenhum caminho custa menos que 0, e por isso toda semente é raiz da sua árvore e fica com o próprio rótulo.

**Por que a IFT se parece com Dijkstra?**
O artigo diz que o algoritmo é essencialmente o de Dijkstra, com várias fontes (as sementes) e funções de custo mais gerais (Seção 4). Aqui a soma vira `max`. Funciona porque `f_max` é monotônica incremental: estender um caminho nunca o barateia (`max(x, w) ≥ x`) e não inverte a ordem entre custos (`x ≤ x'` implica `max(x, w) ≤ max(x', w)`). Assim, o pixel que sai da fila com o menor custo já está ótimo. O artigo prova isso para funções suaves (Teorema 1), e toda função monotônica incremental é suave. Com `--custo soma` (`f_sum`), é o Dijkstra clássico. O custo é `O((n + m) log n)`.

**O que a IFT devolve?**
Uma `FlorestaOtima`, com três valores por pixel:
- o custo `C(t)`;
- o predecessor `P(t)`, que vale −1 nas sementes;
- o rótulo `L(t)`, que é o da semente que conquistou o pixel. Ele não é compactado e mantém os valores do CSV.

Um pixel que nenhuma semente alcança fica com custo +∞, predecessor −1 e rótulo −1.

**Como a fila trata a queda de custo de um pixel?**
A `FilaPrioridade` é um heap binário (`std::priority_queue`), e esse heap não tem *decrease-key*. Quando o custo de um pixel cai, ele é inserido de novo, e a entrada antiga fica na fila. `FilaPrioridade::extrair` descarta as entradas com custo maior que o atual, e a IFT ignora os pixels já finalizados. Cada melhora faz uma inserção só, então são no máximo `n + m` inserções, e daí vem o `O((n + m) log n)`.

**O que acontece nos empates?**
Um pixel só troca de predecessor por um caminho estritamente mais barato, e por isso fica com o primeiro caminho ótimo encontrado. Entre pixels de mesmo custo, sai da fila o que entrou primeiro (FIFO, pelo campo `ordemInsercao` de cada entrada), como na Seção 5 do artigo. Num platô, as sementes avançam alternadamente e dividem a região (`testeDesempateFifoNoPlato`). Na isoluminante em cinza, todos os pesos são 0, e é o desempate que decide a fronteira. O desempate também deixa a chelsea instável: em cinza, 82,8% dos pixels empatam entre objeto e fundo, e mover a semente da orelha esquerda 2 pixels faz o rótulo 1 cair de 70,9% para 37,0%.

**Qual é a relação com a floresta geradora mínima?**
Ligue todas as sementes a uma raiz virtual com arestas de peso 0. Então `C(t)` é o maior peso no caminho de `t` até a raiz numa floresta geradora mínima enraizada nas sementes, porque, numa MST, o caminho entre dois vértices tem o menor gargalo possível. Os rótulos das duas florestas só diferem em empates. O `testeLigacaoComFlorestaGeradoraMinima` confere isso em 800 configurações aleatórias: 400 imagens pequenas, em cinza e em cor, com vizinhança 4 e 8, e 400 grafos quaisquer. O custo bate nos 8795 pixels, e os 198 rótulos diferentes são todos empates de custo. É o mesmo gargalo da saliência de Cousty, medido a partir das sementes. É também a segmentação por marcadores com floresta geradora mínima descrita na Seção 8.1 do artigo de Cousty et al.: quando os marcadores são os mínimos regionais, ela dá os *watershed cuts*.

**Por que `f_max` e não `f_sum`?**
`f_max` só vê o maior degrau do caminho, e por isso um caminho longo dentro de uma região uniforme não fica mais caro. É a família do watershed por marcadores: o artigo mostra que o watershed é um caso particular de `f_max` (Seção 6.2). Lá, o custo é o maior valor de pixel no caminho numa imagem de gradiente (`f_peak`), e aqui é o maior peso de aresta. Já `f_sum` acumula as pequenas diferenças e penaliza caminhos longos em regiões com ruído ou textura. Com as mesmas sementes, os rótulos das duas diferem em 0,0% a 16,3% dos pixels. Na formas_ruido em cor, `f_max` acerta 100,0%, e `f_sum`, 83,7%.

**Como as sementes foram escolhidas?**
À mão, olhando cada imagem, com pontos longe das bordas difusas entre objeto e fundo. Cada `dados/sementes/<imagem>.csv` tem as colunas `x,y,rotulo`: o rótulo 1 é objeto e o 2 é fundo, e na isoluminante há um rótulo por metade. São de 6 a 16 sementes por imagem, as mesmas em cinza e em cor. O `dados/README.md` valida as sementes: visualmente nas fotos e pela acurácia com o gabarito nas sintéticas. Ele mostra também que deslocar uma semente 2 pixels muda o rótulo 1 em no máximo 4,1 pontos percentuais nas outras fotos, e em até 33,9 na chelsea. A grade 3×3 (`--grade 3x3`, `sementesEmGrade`) é a comparação sem conhecimento do conteúdo: uma semente por célula, com rótulos distintos, e por isso sempre 9 regiões.

## Grafo direcionado (#7)

**O que substitui a MST?**
A arborescência geradora mínima enraizada em `r`. Nela, cada vértice `v ≠ r` recebe exatamente um arco, `r` não recebe nenhum, e todos são alcançáveis a partir de `r`. O objetivo continua sendo a menor soma de pesos. O problema também se chama *optimum branching*.

**Como fica o grafo direcionado da imagem?**
Cada par de vizinhos vira dois arcos, `p→q` e `q→p` (`construirGrafoDirecionado`), com peso `w(p→q) = d(p, q) + α·max(0, I(q) − I(p))`. Aqui `d` é o peso de cinza ou de cor da modelagem, e `I` é a luminância, também no modo cor. Com `α = 0`, os dois sentidos pesam o mesmo.

**Por que Kruskal e Prim falham?**
Com os arcos `r→a (3)`, `r→b (4)` e `b→a (1)`, o ótimo é `r→b + b→a = 5` (`testeContraexemplo`).
- Prim, a partir de `r`, escolhe `r→a` e depois `r→b`, com custo 7. Ele fixa o pai de `a` antes de ver que `b→a` sairia mais barato.
- Kruskal ignora o sentido: escolhe `b→a` e `r→a` e descarta `r→b`. Assim, `a` recebe dois arcos e `b` fica inalcançável a partir de `r`, e o resultado nem é uma arborescência.

O guloso garante o ótimo, para quaisquer pesos, sobre um matroide. Os *branchings* são os conjuntos independentes comuns a dois matroides: o gráfico (sem ciclo no grafo subjacente) e o de partição (grau de entrada ≤ 1). Sobre eles, o guloso deixa de ser garantido.

**Como funciona o Chu-Liu/Edmonds?**
1. Cada `v ≠ r` escolhe o arco de entrada mais barato, `e_v`.
2. Sem ciclo, essa é a solução.
3. Com ciclo `C`, contrai-se `C` num vértice, e cada arco `u→v` que entra nele passa a custar `w(u→v) − w(e_v)`.
4. Resolve-se o grafo contraído e expande-se `C`, tirando o `e_v` do vértice em que entra o arco escolhido.

**Por que a reponderação `w(u→v) − w(e_v)` funciona?**
Toda arborescência tem exatamente um arco entrando em `v`. Por isso, subtrair `w(e_v)` de todos os arcos que entram em `v` muda o custo de toda arborescência pelo mesmo valor, e o ótimo continua o mesmo. Depois disso, os arcos do ciclo custam 0, e entrar no ciclo por `u→v` custa exatamente o preço de trocar `e_v` por esse arco.

**Qual é a diferença entre a versão direta e a de Tarjan?**
- `chuLiuEdmonds` (direta): em cada rodada, escolhe as entradas, contrai todos os ciclos e repondera os arcos. São até V rodadas de `O(E)`, o que dá `O(VE)`. O pior caso aparece em regiões planas, em que um ciclo absorve um vértice por rodada.
- `chuLiuEdmondsTarjan`: contrai cada ciclo assim que ele fecha. Os arcos que entram em cada grupo ficam num heap esquerdista com soma preguiçosa (`HeapsDeArcos`), que repondera em `O(1)` e funde dois heaps em `O(log E)`. Os grupos ficam em `ConjuntosDisjuntos`. O custo é `O(E log E)`, que é `O(E log V)` sem arcos paralelos, e é essa a versão usada na segmentação.

As duas dão o mesmo custo. Os testes comparam as duas com a força bruta em 3000 grafos de até 7 vértices, e uma com a outra em 1500 grafos de até 60 vértices.

**Como segmentar com ela? Por que a raiz virtual?**
Uma raiz virtual `r*` liga-se a cada pixel por um arco `r*→v` de custo `λ` (`segmentarArborescencia`), e cada subárvore pendurada em `r*` é uma região. Sem `r*`, a arborescência teria uma raiz só e cobriria a imagem inteira com uma única árvore. Com `r*`, cada região paga `λ` para existir, e a arborescência sempre existe, porque `r*` alcança todos os pixels. A segmentação usa a versão de Tarjan, que levou de 285 a 1116 ms nas fotos de 512 × 512, numa única execução.

**O que `λ` e `α` fazem?**
- `λ` é o preço de abrir uma região: o custo total é `λ` vezes o número de regiões, mais a soma dos arcos internos. Nenhum arco de peso maior que `λ` entra, porque trocá-lo por `r*→v` sai mais barato. Com `λ` maior, há menos regiões: com `λ = 0` e pesos positivos, cada pixel é uma região, e com `λ` alto a imagem inteira é uma só (`testeLambdaExtremos`).
- `α` torna subir de intensidade mais caro que descer, e as regiões passam a crescer sobretudo no sentido da descida. Com `λ = 30`, a maior região das fotos cai de 99,1% a 100,0% dos pixels com `α = 0` para 10,5% a 15,2% com `α = 1`. Para isolar o efeito da direção, usamos a camera em cinza. Lá, com `α = 1`, o arco que sobe pesa `2|ΔI|` e o que desce pesa `|ΔI|`, e o máximo dos dois sentidos é o dobro do peso com `α = 0`. Então `α = 1` com `λ = 60` tem a mesma simetrização por máximo que `α = 0` com `λ = 30`, só que multiplicada por 2, e a diferença vem da direção dos arcos: 247 regiões e 34,9% na maior, contra 745 regiões e 99,1%.

**O que acontece com pesos simétricos?**
Com `w(u→v) = w(v→u)`, as arborescências são as árvores geradoras orientadas a partir da raiz, e a mínima custa o peso da MST (`testeSimetricoIgualKruskal`). Com a raiz virtual e nenhum peso igual a `λ`, ela é uma MST do grafo com `r*`, em que cada componente das arestas de peso `< λ` se liga a `r*` por um único arco `λ`. Por isso a partição é o corte λ de Cousty (`testeRaizVirtualIgualCousty`), e também encadeia. Com pesos iguais a `λ`, a aresta empata com o arco de `r*`: na camera em cinza, `λ = 30` deu 745 regiões, entre as 805 e as 736 dos cortes do Cousty com `λ = 29` e `λ = 30`.

**A IFT funciona em grafo direcionado?**
Funciona: o artigo define a adjacência como uma relação irreflexiva que não precisa ser simétrica (Seção 3). A função `ift` trata cada entrada de `adj[s]` como um arco `(s, t)`, e o `testeGrafoDirecionado` a confere em 200 grafos direcionados aleatórios contra o minimax por força bruta. O programa, porém, só roda a IFT no grafo não direcionado. O que deixa de valer é a ponte com a MST. No grafo não direcionado, a MST minimiza a soma e, ao mesmo tempo, dá o menor gargalo entre quaisquer dois vértices. No direcionado, a arborescência mínima só minimiza a soma. No exemplo acima, a IFT a partir de `r` dá `C(a) = 3`, pelo arco `r→a`, mas a arborescência mínima pendura `a` em `b`, e o caminho `r→b→a` tem gargalo 4.

**E a F&H e o Cousty num grafo direcionado?**
Os dois dependem de componentes conexos e de uma MST não direcionada, e o artigo de Cousty et al. define o grafo como não direcionado. Com pesos assimétricos, há dois caminhos. Um é simetrizar o peso, com o máximo, o mínimo ou a média dos dois sentidos. O outro é trocar a MST pela arborescência mínima, que é o que a raiz virtual faz.

## Saídas, filtros e métricas (#8)

**Como o caminho das saídas é montado?**
Pela função `caminhoSaida`, em `src/app/Saidas.cpp`: `<pasta>/<imagem>/<metodo>/<cinza|cor>/<parametros>_<tipo>.png`. A pasta vem de `--saida` (padrão `saida`), e a imagem é o nome do arquivo sem extensão. Por exemplo: `resultados/coffee/fh/cor/k300-min20-s0.8-canais-v8_regioes.png`. A vizinhança sempre entra nos parâmetros, para que v4 e v8 não se sobrescrevam, e `-mediana` entra quando há o filtro. O `copia` grava `original_copia.png`.

**Por que o `_` é reservado?**
Porque ele separa os parâmetros do tipo. Dentro dos parâmetros, os termos são separados por `-`. A `caminhoSaida` lança exceção se os parâmetros ou o tipo forem vazios ou tiverem `_`, `/` ou `\`, o que também impede criar subpastas. Assim, a coluna `parametros` do CSV é exatamente o começo do nome do arquivo, e o `scripts/figuras.py` acha a figura de cada linha por `<parametros>_regioes.png`.
- Na IFT, o `_` do nome do CSV de sementes vira `-`: `formas_ruido.csv` dá `formas-ruido-v8-fmax`.
- Na F&H, no Cousty e na arborescência, `numeroNoNome` recusa, antes de segmentar, um número que o nome não representa exatamente ou que passa de 20 caracteres. Sem isso, `--alfa 0.0000001` viraria `alfa0` e sobrescreveria outra saída.

**Quais figuras são gravadas e como são feitas?**
- `regioes`: uma cor por região (ver a próxima pergunta).
- `media`: cada região pintada com a média dos seus pixels, canal a canal, arredondada.
- `contornos`: um pixel é borda quando o vizinho da direita ou o de baixo tem outro rótulo. Ele vira preto se for claro (luminância > 127) e branco se for escuro.
- `custo` (IFT): os custos finitos levados linearmente de `[mín, máx]` para `[0, 255]`, com +∞ em branco.
- `sementes` (IFT): um disco de raio `max(2, min(L, A)/100)` na cor do rótulo, com contorno preto ou branco.
- `saliencia` (Cousty, uma vez por execução): cada pixel recebe a maior saliência das suas arestas, mostrada como `255·√(s/máx)`. A raiz só realça e mantém a ordem.

Todas têm 3 canais. As que mostram a imagem (`media`, `contornos` e `sementes`) usam a imagem lida (em cinza no modo cinza), sem mediana nem gaussiana. O teste `testeVisualizacoesSemMediana` confere isso na IFT com `--mediana`.

**Como as cores aleatórias são reprodutíveis?**
Não há `rand`: a cor é uma função fixa do rótulo. `coresAleatorias` numera as regiões pela ordem em que aparecem. A matiz avança `1/φ` de volta por rótulo (cerca de 222,5°, o mesmo que andar o ângulo áureo de 137,5° no outro sentido), e a saturação e o brilho saem da mistura splitmix64 do rótulo com a semente fixa 2026. A mesma partição dá sempre a mesma figura: rodando `make experimentos` de novo, as 538 figuras de `resultados/` saíram idênticas byte a byte. O teste `testeCoresDistintas` confere que os rótulos 0 a 9 têm cores a pelo menos 40 de distância em RGB. Mas a cor única não é garantida: os rótulos 1920 e 2907 têm a mesma cor. Nos resultados, isso só acontece na `camera` com a arborescência (λ = 30, α = 1, 2950 regiões, nos modos cinza e cor), em duas regiões de 1 pixel.

**Como é o filtro de mediana 3×3?**
É o `filtroMediana3x3`, em `src/imagem/Filtros.cpp`. Para cada pixel e cada canal, ele junta os 9 valores da janela 3×3, com a borda replicada, e pega o 5º menor com `std::nth_element`. É opcional (`--mediana`), vale nos quatro métodos de segmentação e é aplicado no `App<Metodo>.cpp` antes do grafo; na F&H, antes da gaussiana. Como o filtro trabalha canal a canal, em cor o resultado pode ser uma combinação de R, G e B que não existe na janela. No teste, um pixel 255 no meio de uma imagem de valor 42 volta a 42.

**E a gaussiana, onde fica?**
A `suavizacaoGaussiana` também fica em `Filtros.cpp` e é chamada só pela F&H, dentro de `segmentarFH`. Cousty, IFT e arborescência não suavizam. A gaussiana é separável (horizontal e depois vertical) e roda em cada canal, com núcleo normalizado de raio `⌈4σ⌉` e borda replicada. Com σ = 0,8, o raio é 4, e o núcleo tem 9 coeficientes. O resultado é arredondado para 8 bits, enquanto o código dos autores mantém a imagem em `float`. σ = 0 desliga a suavização, e σ não finito ou acima de 2500 é erro.

**O que tem no CSV de métricas?**
Com `--metricas <arquivo>`, cada execução acrescenta uma linha (no Cousty, uma por λ) com as colunas `imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,ms_leitura,ms_preproc,ms_grafo,ms_segmentacao,ms_saida`. `regioes` é o número de rótulos distintos. Os textos vão entre aspas, e os tempos têm 3 casas. O cabeçalho é escrito quando o arquivo não existe ou está vazio. Se o arquivo já tiver outro cabeçalho, o programa não grava a linha e sai com 1. O `resultados/metricas.csv` tem 150 linhas, além do cabeçalho: 55 da F&H, 32 do Cousty, 38 da IFT e 25 da arborescência.

**Como os tempos são medidos?**
Com `std::chrono::steady_clock`, que é monotônico, em milissegundos e numa única execução:
- `ms_leitura`: leitura e decodificação do arquivo;
- `ms_preproc`: conversão para cinza, mediana e, na F&H, gaussiana;
- `ms_grafo`: montagem do grafo (na IFT, também a lista de adjacências; na F&H por canais, 4 grafos);
- `ms_segmentacao`: o algoritmo; no Cousty, a MST mais o corte daquele λ;
- `ms_saida`: geração e gravação das figuras.

No Cousty, `ms_leitura`, `ms_preproc` e `ms_grafo` se repetem nas linhas dos λ, e a saliência fica fora do CSV. Na coffee em cor, o `ms_segmentacao` foi de cerca de 104 ms no Cousty, 130,4 ms na IFT com as sementes e `fmax` e 341,2 ms na F&H por canais com k = 300.

## Cinza × cor e experimentos (#9)

**O que muda entre cinza e cor?**
O grafo é o mesmo, com os mesmos vértices e arestas: só muda o peso. No modo cinza, o programa converte a imagem para a luminância `I = 0,299R + 0,587G + 0,114B`, arredondada para inteiro, e o peso é `|I(p) − I(q)|`. No modo cor, o peso é a distância euclidiana em RGB dividida por √3. A F&H em cor, por padrão, roda uma vez em cada canal, com `|R(p) − R(q)|` e assim por diante, e intersecta as três partições. As sementes da IFT são as mesmas nos dois modos.

**Por que a imagem isoluminante não se separa em cinza?**
As metades são `(255, 0, 0)` e `(0, 130, 0)`, com luminâncias 76,245 e 76,31, e as duas arredondam para 76. Em cinza, a imagem fica constante e todas as arestas pesam 0: não há borda para nenhum método achar.
- A F&H, o Cousty (em todo λ ≥ 0) e a arborescência dão 1 região.
- A IFT dá 2 regiões só porque recebeu 2 rótulos. Com todos os custos 0, a fila FIFO vira uma busca em largura a partir das sementes, e cada pixel fica com a semente mais próxima em passos (nos empates, decide a ordem da fila). A fronteira segue a posição das sementes, e não a imagem: 91,2% de acurácia, contra 100% em cor.

O artigo da IFT discute esse caso extremo na Seção 5: quando todo caminho tem o mesmo custo, quem decide é o desempate.

**E em cor, a isoluminante se separa?**
Sim. Dentro de cada metade as arestas pesam 0, e na borda, cerca de 165 (`√((255² + 130²)/3)`).
- O Cousty dá 2 regiões em todo λ até 165, e a arborescência, com λ = 30, também dá 2.
- A IFT acerta 100%.
- A F&H dá 6 regiões nos três valores de `k`: as duas metades e quatro faixas de uma coluna na borda (colunas 46 a 49). A gaussiana transforma o salto numa rampa de colunas de cor constante, e o predicado não as une. Entre duas colunas da rampa, o salto passa de `k/96` (no máximo 10,4). Entre a rampa e uma metade, o salto é pequeno, mas passa de `k/4416` (no máximo 0,23). E cada coluna, com 96 pixels, passa do tamanho mínimo 20 e sobrevive.

**E a `formas_ruido`?**
As cores-base das formas e do fundo têm luminâncias 100,7 e 93,3. A diferença, 7,3, é do tamanho do desvio-padrão do ruído na luminância, 7,1, e em cinza o salto na borda se confunde com o ruído dentro de cada classe.
- Em cinza, a F&H com k = 300 põe 97,0% dos pixels numa região, e a IFT acerta 70,9%.
- Em cor, as cores-base diferem em 145, 40 e 110 nos canais R, G e B, cerca de 108 no peso de cor, muito acima do ruído: a maior região da F&H cai para 15,8%, e a IFT acerta 100%.

**A mediana não resolveria a `formas_ruido` em cinza?**
Não. Com a mediana 3×3, a F&H em cinza junta tudo em 1 região, e a IFT acerta 70,1%, contra 70,9% sem ela. Em cor, a IFT continua com 100%. Tirar o ruído não basta: a mediana roda depois da conversão para cinza, quando o contraste entre as classes já caiu de cerca de 108 para 7,3.

**E nas fotos?**
Não há gabarito: comparamos o número de regiões e a maior região, e conferimos as figuras.
- Na F&H, nas três fotos coloridas e com os três valores de `k`, a estratégia `canais` dá mais regiões que o cinza, e o cinza dá mais que `rgb` (coffee com k = 300: 1940, 518 e 335). Uma borda em qualquer canal basta para separar os pixels.
- Na IFT com `f_max`, a porcentagem dos pixels no objeto muda no máximo 1,5 ponto entre os modos (coffee: 46,6% em cinza e 48,1% em cor). Com `f_sum`, a diferença chega a 3,0 pontos, na astronaut.
- O Cousty encadeia nos dois modos: no corte mais fino, a maior região tem mais de 98% dos pixels em cinza e em cor.

**Quais imagens vocês usaram?**
Usamos quatro fotos do scikit-image (astronaut, camera, chelsea e coffee) e duas sintéticas de 96×96, com gabarito, geradas por `scripts/gerar_sinteticas.py` com semente fixa. As sintéticas isolam o efeito da cor: na `formas_ruido`, o contraste é quase só de cor; na `isoluminante`, ele some na luminância. Só nelas há acurácia, que é a fração dos pixels em que o rótulo da IFT corresponde à classe do gabarito. A `camera` tem 1 canal, e nela os dois modos coincidem.

**Quais parâmetros os experimentos usam?**
Todos rodam em cinza e em cor, com vizinhança 8, e os parâmetros ficam fixos em `scripts/experimentos.sh`:
- F&H: `k` ∈ {100, 300, 1000}, tamanho mínimo 20 e `σ = 0,8` (os padrões do programa); em cor, as estratégias `canais` e `rgb`;
- Cousty: os menores λ inteiros com no máximo 1000, 100 e 10 regiões, escolhidos pela curva regiões × λ, mais o mapa de saliência;
- IFT: as sementes de `dados/sementes/` com `f_max` e `f_sum`, e a grade 3×3 com `f_max`;
- arborescência: λ = 30, com α = 0 e α = 1.

Há ainda três extras: vizinhança 4 na coffee (F&H com k = 300), mediana na `formas_ruido` (F&H com k = 300 e IFT) e a camera, só em cinza, com λ = 60 e α = 1.

**Como reproduzir os resultados?**
`make experimentos` compila o programa e roda `scripts/experimentos.sh`. O script apaga e regenera `resultados/` a partir de `dados/`, preservando só o `README.md`, em menos de um minuto. Ele grava as figuras, a curva `resultados/curva_cousty.csv` e as 150 linhas de `resultados/metricas.csv`: uma por execução e, no Cousty, uma por λ. Depois, `python3 scripts/figuras.py` regenera `resultados/README.md` e prepara em `relatorio/figuras/` os painéis e as macros com os números do relatório, sem rodar nenhum método. O número de regiões e as figuras dependem só do código e dos dados; os tempos variam com a máquina.

## Correlação entre os métodos (#11)

**O que os três métodos têm em comum?**
Os três particionam o mesmo grafo `G = (V, E, w)`: pixels como vértices, vizinhança 8 e o peso da modelagem. As diferenças ficam na F&H: ela calcula os pesos depois da gaussiana e, em cor, por padrão, usa um grafo por canal. E os três se ligam à MST:
- o Cousty corta uma MST global por um limiar λ;
- a F&H é o laço do Kruskal com um predicado adaptativo, e, antes do pós-processamento de tamanho mínimo, as arestas de união formam uma MST de cada região (Lema 1 do artigo);
- a IFT com `f_max` calcula o gargalo, o mesmo de uma floresta geradora mínima enraizada nas sementes.

Os três produzem uma floresta geradora. Na F&H e no Cousty, cada árvore é uma região. Na IFT, cada árvore nasce numa semente, e a região é a união das árvores de mesmo rótulo.

**A F&H e o Cousty percorrem as arestas na mesma ordem. O que muda?**
Os dois seguem a ordem do Kruskal, mas o Cousty une toda aresta da MST com peso até λ: um limiar global, o mesmo na imagem inteira. A F&H decide cada aresta pelo predicado `Dif(C1, C2) > min(Int(C1) + k/|C1|, Int(C2) + k/|C2|)`, que depende das regiões já formadas. No caso extremo, os dois coincidem: com `k = 0`, sem gaussiana e sem tamanho mínimo, a F&H só une arestas de peso 0 e dá o corte λ = 0 do programa, que são as zonas planas (teste `testeCorrelacaoComCousty`). Fora desse caso, o limiar global encadeia: no corte mais fino do Cousty, com até 1000 regiões, a maior região tem de 98,3% a 99,3% dos pixels nas fotos; na F&H com k = 300, no máximo 16,8%.

**A partição da F&H é um corte da MST global?**
Em geral, não. Pense no exemplo do relatório: duas regiões texturizadas, A e B, tocam uma região C uniforme e grande, com A–C e C–B de peso 10 e A–B de peso 20. Como `Int(C) = 0` e `k/|C| < 10`, A–C e C–B são recusadas. Depois, A–B é aceita, porque `Int + k/|C|` de A e de B é pelo menos 20. A MST global contém A–C e C–B, mas não A–B: A ∪ B nem é conexa na MST, então não sai de nenhum corte dela. O teste `testeNaoECorteDaMstGlobal` monta esse caso numa grade 3×2, na vizinhança 4, com k = 30: A e B são um pixel cada, e C são os outros quatro.

**Variando `k`, a F&H dá uma hierarquia, como o Cousty?**
Não. Os cortes do Cousty são encaixados porque saem todos da mesma MST: subir λ só une regiões, e o teste `testePropriedadesAleatorias` confere esse encaixe. Na F&H, mudar `k` muda as uniões desde o começo, e nada garante o encaixe. Nos nossos resultados ele falha: na coffee em cinza, 505 das 1120 regiões com k = 100 ficam divididas entre regiões diferentes com k = 300.

**Onde o Cousty e a IFT se encontram?**
No gargalo, que é o custo minimax: entre todos os caminhos, o menor valor possível do maior peso. A saliência da aresta `{x, y}` é o maior peso no caminho de x a y na MST, que é o minimax entre x e y. A IFT com `f_max` dá a cada pixel o minimax até as sementes. Se ligamos as sementes a uma raiz virtual por arestas de peso 0, `C(t)` é o maior peso no caminho de t até a raiz na MST desse grafo, e os rótulos das duas florestas só diferem em empates. O teste `testeLigacaoComFlorestaGeradoraMinima` confere isso em 800 configurações aleatórias: o custo coincide em todos os 8795 pixels, e os 198 rótulos diferentes são todos empates.

**Qual é a diferença de supervisão?**
A F&H e o Cousty só recebem a imagem e um parâmetro de escala, `k` ou λ. As regiões emergem desse parâmetro, sem que ninguém diga onde está o objeto. A IFT recebe sementes rotuladas: as regiões são os rótulos, e cada pixel fica com o rótulo que o alcança com menor custo. Por isso, a IFT dá sempre 2 regiões com as sementes de objeto e fundo, e 9 com a grade 3×3, que tem um rótulo por semente. As saídas também diferem: a F&H dá uma partição; o Cousty, a hierarquia inteira, resumida no mapa de saliência; e a IFT, o rótulo, o custo e o predecessor de cada pixel.

**Por que a `camera` dá os mesmos números em cinza e em cor?**
Porque ela tem um só canal. O programa a lê com 1 canal, `emCinza` devolve uma cópia, e `construirGrafo` usa `pesoCinza` nos dois modos. Na F&H, a estratégia de cor não se aplica, e o método roda uma vez só. Todos os métodos, inclusive a arborescência, veem o mesmo grafo nos dois modos e dão a mesma partição, e as figuras dos dois modos são idênticas byte a byte. Só os tempos mudam, porque vêm de uma única execução.

**E num grafo direcionado?**
A F&H e o Cousty dependem de componentes conexos e de uma MST não direcionada. É preciso simetrizar o peso (máximo, mínimo ou média) ou trocar a MST pela arborescência mínima. A IFT aceita arcos diretamente, e o teste `testeGrafoDirecionado` confere o minimax nos caminhos orientados. Mas a ponte com a MST deixa de valer, porque a arborescência mínima minimiza a soma dos arcos, e não o gargalo.

## Complexidade

**Qual é a complexidade de cada método?**
Com `n` pixels e `m` arestas (`m < 4n` na vizinhança 8), montar o grafo custa `O(n + m)`.

| Método | Custo |
| --- | --- |
| F&H | `O(m log m)`: a ordenação das arestas domina, e as uniões com conjuntos disjuntos são quase lineares |
| Cousty | MST `O(m log m)`, uma vez só; cada corte `O(n·α(n))`, só nas `n − 1` arestas da MST; árvore de partições `O(n log n)`; saliência `O((n + m) log n)` |
| IFT | `O((n + m) log n)`: a fila, com remoção preguiçosa, recebe no máximo uma entrada por semente e uma por arco, e cada operação custa `O(log n)` |
| Arborescência | versão direta `O(V·E)`; versão de Tarjan `O(E log E)`, que é `O(E log V)`; na segmentação, só a de Tarjan, com `V = n + 1` e `E = 2m + n` (dois arcos por par de vizinhos e um arco da raiz virtual para cada pixel) |

**Por que vários λ custam pouco no Cousty?**
Porque a MST é montada uma vez só. Cada corte percorre as `n − 1` arestas da MST e une as de `w ≤ λ`, em tempo quase linear em `n`, sem voltar ao grafo nem reordenar. O programa mostra isso no terminal, na coluna `corte/MST`, que dá o tempo de cada corte em porcentagem do tempo do Kruskal. Na coffee, cada corte levou cerca de 5% do tempo do Kruskal.
