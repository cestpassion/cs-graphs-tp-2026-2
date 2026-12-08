# src/grafo: grafo da imagem e estruturas de dados

Esta pasta transforma a imagem em grafo e reúne as estruturas de dados que os métodos de segmentação compartilham: o grafo não direcionado da imagem (`GrafoImagem`), os conjuntos disjuntos (`ConjuntosDisjuntos`), a fila de prioridade (`FilaPrioridade`), a árvore geradora mínima pelo algoritmo de Kruskal (`kruskal`) e o grafo direcionado com pesos assimétricos (`GrafoDirecionado`). Nada aqui segmenta: os algoritmos ficam em [src/segmentacao](../segmentacao/README.md), que usa estas peças. Para começar, leia [GrafoImagem.hpp](GrafoImagem.hpp), que fixa a modelagem usada por todo o resto, e depois a seção [Quem usa o quê](#quem-usa-o-quê), que liga cada estrutura ao método que depende dela.

## Arquivos e dependências

| Arquivo | Conteúdo |
| --- | --- |
| [GrafoImagem.hpp](GrafoImagem.hpp) / [.cpp](GrafoImagem.cpp) | `Aresta`, `Vizinhanca`, `GrafoImagem`, `indice`, `pesoCinza`, `pesoCor`, as duas sobrecargas de `construirGrafo`, `Vizinho`, `ListaAdjacencia` e `listaAdjacencia` |
| [ConjuntosDisjuntos.hpp](ConjuntosDisjuntos.hpp) / [.cpp](ConjuntosDisjuntos.cpp) | union-find com união por tamanho e compressão de caminho |
| [FilaPrioridade.hpp](FilaPrioridade.hpp) / [.cpp](FilaPrioridade.cpp) | heap de mínimo com desempate FIFO e remoção preguiçosa |
| [Kruskal.hpp](Kruskal.hpp) / [.cpp](Kruskal.cpp) | `ArvoreGeradora` e `kruskal` |
| [GrafoDirecionado.hpp](GrafoDirecionado.hpp) / [.cpp](GrafoDirecionado.cpp) | `Arco`, `GrafoDirecionado` e `construirGrafoDirecionado` |

O diagrama mostra quem inclui quem dentro da pasta e quais módulos de [src/segmentacao](../segmentacao/README.md) consomem cada estrutura.

```mermaid
flowchart LR
  subgraph grafo["src/grafo"]
    gi["GrafoImagem"]
    cd["ConjuntosDisjuntos"]
    fp["FilaPrioridade"]
    kr["Kruskal"]
    gd["GrafoDirecionado"]
  end
  img["imagem/Imagem"] --> gi
  gi --> kr
  cd --> kr
  gi --> gd
  gi --> fh["Felzenszwalb"]
  cd --> fh
  kr --> co["Cousty"]
  gi --> co
  cd --> co
  gi -->|"listaAdjacencia"| ift["IFT"]
  fp --> ift
  gd --> arb["Arborescencia"]
  cd --> arb
```

Todos os `.cpp` desta pasta entram na variável `FONTES` do [Makefile](../../Makefile), ligada ao executável e a todos os testes.

## GrafoImagem: a imagem como grafo

O comentário de abertura de [GrafoImagem.hpp](GrafoImagem.hpp) resume a modelagem: a imagem vira um grafo **simples, não direcionado e ponderado** $G = (V, E, w)$, em que cada pixel é um vértice, cada par de pixels vizinhos é ligado por uma aresta e $w : E \to [0, 255]$ mede o quanto os dois pixels diferem.

### Pixel vira vértice

Não existe uma estrutura "vértice": o vértice é só um inteiro. O pixel `(x, y)` vira o vértice `indice(x, y, largura) = y * largura + x`, numerando os pixels linha a linha a partir do canto superior esquerdo, a mesma convenção do [README principal](../../README.md#convenções) e da ordem dos bytes em `Imagem::dados`. Por isso `GrafoImagem` guarda apenas `largura`, `altura` e o vetor `arestas`, e `numVertices()` é calculado como `largura * altura`. A volta, de vértice para pixel, é `x = v % largura` e `y = v / largura` (é o que `somenteVizinhos`, em [teste_grafo.cpp](../../testes/teste_grafo.cpp), usa para conferir as arestas).

Essa escolha tem duas consequências práticas: qualquer vetor indexado por vértice (`Rotulos`, custos da IFT, `pai_` dos conjuntos disjuntos) é também um vetor indexado por pixel, sem tabela de conversão; e o mesmo `GrafoImagem` serve para grafos que não vêm de imagem, bastando pôr `altura = 1` e `largura = n` (os testes de [teste_estruturas.cpp](../../testes/teste_estruturas.cpp) fazem isso em `criarGrafo`).

### Geração das arestas sem duplicatas

A vizinhança é o `enum class Vizinhanca { Quatro = 4, Oito = 8 }`. A geração fica na função `gerarArestas`, interna a [GrafoImagem.cpp](GrafoImagem.cpp). Em vez de olhar os 4 ou 8 vizinhos de cada pixel, o que criaria cada aresta duas vezes, cada pixel liga-se só aos vizinhos que vêm **depois** dele na ordem de leitura:

```text
para y de 0 a altura-1:
  para x de 0 a largura-1:
    p = y*largura + x
    se x+1 < largura:              aresta {p, p+1}               (direita)
    se y+1 < altura:
      aresta {p, p+largura}                                     (baixo)
      se Oito e x+1 < largura:     aresta {p, p+largura+1}       (diagonal baixo-direita)
      se Oito e x > 0:             aresta {p, p+largura-1}       (diagonal baixo-esquerda)
```

Cada par não ordenado é gerado uma única vez, pelo extremo de menor índice (portanto sempre `a < b` em cada `Aresta`), não há laços, e os testes de borda (`x+1 < largura`, `x > 0`, `y+1 < altura`) impedem que uma aresta saia da imagem ou passe do fim de uma linha para o começo da seguinte. Exemplo numa imagem 3 × 2, na vizinhança 8:

```text
     x=0 x=1 x=2
y=0   0   1   2
y=1   3   4   5

ordem gerada: {0,1} {0,3} {0,4} | {1,2} {1,4} {1,5} {1,3} | {2,5} {2,4} | {3,4} | {4,5}
```

Essa ordem importa: ela é a ordem original que o Kruskal e a F&H preservam nos empates de peso (ver [Kruskal](#kruskal-árvore-geradora-mínima)).

**Contagem.** Cada uma das `A` linhas tem `L − 1` arestas horizontais e cada uma das `L` colunas tem `A − 1` verticais. Cada um dos `(L − 1)(A − 1)` quadrados 2 × 2 contribui com duas diagonais. Com `L = largura` e `A = altura`:

$$|E_4| = (L-1)A + L(A-1), \qquad |E_8| = |E_4| + 2(L-1)(A-1) = 4LA - 3L - 3A + 2 < 4|V|.$$

No exemplo 3 × 2: `|E₄| = 4 + 3 = 7` e `|E₈| = 7 + 4 = 11`. A mesma fórmula está em `numArestas` ([GrafoImagem.cpp](GrafoImagem.cpp)), que devolve 0 direto quando a largura ou a altura é 0 (a fórmula, em `std::size_t`, daria valor sem sentido) e serve para reservar o vetor `arestas` com o tamanho exato antes do laço, sem realocações. Imagens 1 × N e N × 1 são caminhos (a vizinhança 8 não acrescenta nada), e 0 × 0 ou 1 × 1 não têm arestas.

### Pesos em cinza e em cor

`construirGrafo(img, viz)` escolhe o peso pelo número de canais da imagem que recebe. O modo cinza/cor é decidido antes, em [main.cpp](../app/main.cpp): no modo cinza a imagem é convertida com `Imagem::emCinza()` e chega com 1 canal; no modo cor chega com 3.

- **Cinza** (`pesoCinza`): $w(p, q) = |I(p) - I(q)|$, em $[0, 255]$.
- **Cor** (`pesoCor`): a distância euclidiana em RGB dividida por $\sqrt{3}$, $w(p, q) = \sqrt{\tfrac{1}{3}\sum_{c=1}^{3} (p_c - q_c)^2}$.

**Por que dividir por √3.** A maior distância euclidiana entre duas cores RGB é a de preto a branco, $\sqrt{3 \cdot 255^2} = 255\sqrt{3}$. Dividindo por $\sqrt{3}$, o peso de cor também fica em $[0, 255]$, a mesma escala do cinza. Isso faz com que os parâmetros que comparam pesos, `k` da F&H e `λ` do Cousty e da arborescência, signifiquem o mesmo nos dois modos; sem ela, os pesos de cor iriam até $255\sqrt{3}$ e seria preciso calibrar `k` e `λ` separadamente para cada modo.

**Por que a divisão fica dentro da raiz.** O código calcula `std::sqrt(soma / 3.0)`, e não `std::sqrt(soma) / std::sqrt(3.0)`. Entre dois pixels cinza à distância `d`, `soma = 3d²`, `soma / 3 = d²` é exato em ponto flutuante e a raiz devolve exatamente `d`: o peso de cor coincide bit a bit com o de cinza, e preto–branco dá exatamente 255. O comentário de `pesoCor` registra que a outra forma errava para 96 dos 256 valores de `d` (preto–branco dava 255,00000000000003), e um corte em `λ` inteiro separava em cor pixels que o mesmo corte une em cinza. O teste `testePesos` confere os 256 casos com `==`.

Há uma segunda sobrecarga, `construirGrafo(largura, altura, viz, peso)`, que recebe o peso como `std::function<double(int, int)>` aplicada a cada par `{a, b}`. Ela é usada pela F&H na estratégia `canais` (um grafo por canal, com `pesoCinza` sobre o canal `c` da imagem suavizada, em `segmentarFH`, [Felzenszwalb.cpp](../segmentacao/Felzenszwalb.cpp)) e pelos testes para montar grades com pesos controlados. As duas sobrecargas chamam o mesmo `gerarArestas`, que é um template sobre o tipo do peso: no caminho da imagem, a lambda é chamada diretamente, sem o custo de um `std::function` por aresta.

### Validação

`construirGrafo(img, viz)` lança `std::invalid_argument`, nesta ordem, se a largura ou a altura for negativa, se `viz` não for `Quatro` nem `Oito` (um `static_cast<Vizinhanca>(6)` compila, e sem a verificação viraria vizinhança 4 em silêncio), se `img.canais` não for 1 nem 3, ou se `img.dados.size()` diferir de `largura × altura × canais`. A sobrecarga com peso faz as duas primeiras verificações. A ordem é testada: com vários erros ao mesmo tempo, a mensagem aponta o primeiro.

### Lista de arestas e listas de adjacências

O grafo é guardado como **lista de arestas** (`std::vector<Aresta>`, com `Aresta { int a, b; double peso; }`), porque é disso que a F&H, o Kruskal e o mapa de saliência do Cousty precisam: a F&H e o Kruskal ordenam as arestas por peso e as percorrem nessa ordem; `mapaSaliencia` percorre `g.arestas` e devolve um valor por aresta, na mesma ordem.

A IFT precisa de outra coisa: dado um pixel, os seus vizinhos. Para ela existe `listaAdjacencia(g)`, que devolve uma `ListaAdjacencia = std::vector<std::vector<Vizinho>>`, com `Vizinho { int vertice; double peso; }`. Cada aresta `{a, b}` aparece em `adj[a]` e em `adj[b]`, então a soma dos graus é `2|E|`. A função conta os graus numa primeira passada para reservar cada lista uma única vez e preenche numa segunda, em $O(|V| + |E|)$. Quem chama é [AppIFT.cpp](../app/AppIFT.cpp), com `listaAdjacencia(construirGrafo(entrada, viz))`.

Uma matriz de adjacências não foi usada: teria $|V|^2$ posições, quase todas vazias, já que cada vértice tem no máximo 8 vizinhos.

### Complexidade e memória

- Tempo de `construirGrafo`: $O(|V| + |E|)$, um passo constante por pixel e por aresta; como $|E| < 4|V|$, é linear no número de pixels.
- Memória da lista de arestas: `sizeof(Aresta)` é 16 bytes com g++ em 64 bits (dois `int` e um `double`), logo $16|E|$ bytes, menos de 64 bytes por pixel na vizinhança 8.
- Memória das listas de adjacências: $2|E|$ entradas `Vizinho` de 16 bytes, mais o cabeçalho de um `std::vector` (24 bytes) por vértice, ou seja, $O(|V| + |E|)$. É mais que o dobro da lista de arestas: em imagens grandes, cerca de $32 \cdot 4 + 24 = 152$ bytes por pixel na vizinhança 8 (contra 64) e $32 \cdot 2 + 24 = 88$ na vizinhança 4 (contra 32), sem contar a alocação dinâmica de cada lista.

### Testes

[teste_grafo.cpp](../../testes/teste_grafo.cpp) (`make teste-grafo`):

- `testeContagemEEstrutura`: a contagem bate com a fórmula em vários tamanhos, nas duas vizinhanças; o grafo é simples (sem laços nem pares repetidos) e toda aresta liga pixels a distância de Manhattan 1 (vizinhança 4) ou de Chebyshev 1 (vizinhança 8).
- `testeCasosPequenos`: 1 × 1, 0 × 0, 1 × 6 e 6 × 1.
- `testePesos`: valores de `pesoCinza` e `pesoCor`, máximo 255 e igualdade exata entre cor e cinza para os 256 cinzas.
- `testeGrafoDeImagem`: pesos de uma imagem cinza 2 × 2 e de uma colorida 2 × 1.
- `testeEntradasInvalidas`: as quatro validações e a ordem em que são feitas.
- `testeListaAdjacencia`: soma dos graus `2|E|`, cada aresta nos dois sentidos com o mesmo peso, grau de pixel interno e de canto.

## ConjuntosDisjuntos: union-find

[ConjuntosDisjuntos.hpp](ConjuntosDisjuntos.hpp) mantém uma partição dos elementos `0..n−1` numa floresta: `pai_[x]` é o pai de `x`, a raiz aponta para si mesma e representa o conjunto. É a estrutura que responde rápido "estes dois pixels já estão na mesma região?" e "junte estas duas regiões", o par de operações de todos os métodos baseados em MST.

| Operação | O que faz |
| --- | --- |
| `ConjuntosDisjuntos(n)` | cria `n` conjuntos unitários `{0}, …, {n−1}` |
| `raiz(x)` | devolve o representante do conjunto de `x`, com compressão de caminho |
| `unir(a, b)` | une os dois conjuntos e devolve a raiz resultante; se já estão juntos, nada muda e devolve a raiz comum |
| `tamanho(x)` | número de elementos do conjunto de `x` |
| `numConjuntos()` | quantos conjuntos existem agora |

**União por tamanho.** Em `unir`, a raiz do conjunto menor passa a apontar para a do maior, e `tamanho_` (válido só nas raízes) é somado. Um elemento só desce um nível quando o seu conjunto entra embaixo de outro pelo menos do mesmo tamanho, isto é, quando o tamanho do seu conjunto pelo menos dobra; logo a profundidade nunca passa de $\log_2 n$.

**Compressão de caminho.** `raiz(x)` é iterativa, em duas passadas: a primeira sobe até a raiz; a segunda refaz o caminho fazendo cada elemento apontar direto para ela. Enquanto essa raiz não for unida a outra, as consultas seguintes sobre esses elementos custam $O(1)$.

**Custo.** Com as duas técnicas juntas, `m` operações sobre `n` elementos custam $O(m\,\alpha(n))$, em que $\alpha$ é a inversa da função de Ackermann (na prática, no máximo 4): custo amortizado $O(\alpha(n))$ por operação. Uma operação isolada pode custar até $O(\log n)$, a altura máxima. Memória: dois vetores de `n` inteiros. O artigo da F&H usa união por posto (*rank*) com compressão de caminho (seção de implementação, [felzenszwalb-huttenlocher-2004.pdf](../../docs/artigos/felzenszwalb-huttenlocher-2004.pdf)), que tem a mesma garantia; a união por tamanho foi preferida porque o tamanho do componente é exatamente o $|C|$ que a F&H precisa para $\tau(C) = k/|C|$.

**Por que `unir` devolve a raiz.** Quem usa a estrutura costuma guardar informação extra por conjunto num vetor indexado pela raiz, e precisa saber qual raiz sobreviveu à união: a F&H atualiza `limiar[r]`, o Cousty atualiza `no[r]` (o nó da árvore de partições do conjunto) e a arborescência de Tarjan atualiza `heapDe[representante]`.

**Quem usa:**

- `kruskal` ([Kruskal.cpp](Kruskal.cpp)): detecta se uma aresta fecharia ciclo e para quando resta um conjunto.
- F&H ([Felzenszwalb.cpp](../segmentacao/Felzenszwalb.cpp)): os componentes da segmentação em `segmentarGrafo`, a junção de regiões pequenas em `unirPequenas`, a interseção dos canais em `segmentarFH` e os rótulos finais em `rotulosDosConjuntos`.
- Cousty ([Cousty.cpp](../segmentacao/Cousty.cpp)): `arvoreDeParticoes` (cada união cria um nó da árvore) e `zonasQuasePlanas` (o corte λ).
- Arborescência ([Arborescencia.cpp](../segmentacao/Arborescencia.cpp)): em `chuLiuEdmondsTarjan`, os grupos de vértices já contraídos em ciclos.

**Testes**, em [teste_estruturas.cpp](../../testes/teste_estruturas.cpp) (`make teste-estruturas`): `testeConjuntosDisjuntos` (operações e `numConjuntos`), `testeConjuntosDisjuntosUniaoPorTamanho` (o menor entra no maior, em qualquer ordem de argumentos) e `testeConjuntosDisjuntosArvoreMaisFunda`, que monta o pior caso da união por tamanho, uma árvore binomial com $2^{20}$ elementos e profundidade 20, e confere que todos chegam à mesma raiz. A estrutura também é exercitada indiretamente por todos os testes do Kruskal, da F&H, do Cousty e da arborescência.

## FilaPrioridade

[FilaPrioridade.hpp](FilaPrioridade.hpp) é uma fila de prioridade **mínima** sobre pares (custo, vértice), implementada com `std::priority_queue` (heap binário) e um comparador invertido, `TemMenorPrioridade`.

| Operação | O que faz |
| --- | --- |
| `inserir(custo, vertice)` | insere uma entrada, em $O(\log k)$ para `k` entradas na fila |
| `vazia()` | verdadeiro se não há entrada nenhuma, inclusive desatualizada |
| `extrair(custoAtual)` | descarta as entradas desatualizadas e devolve `{custo, vertice}` da melhor válida, ou `{infinito, -1}` se não sobrar nenhuma |

**Desempate FIFO.** Cada entrada guarda `ordemInsercao`, um contador crescente. Entre custos iguais sai primeiro quem foi inserido antes. Isso torna o resultado determinístico e é o desempate que o artigo da IFT recomenda (Seção 5 de [falcao-stolfi-lotufo-2004.pdf](../../docs/artigos/falcao-stolfi-lotufo-2004.pdf), citado em [IFT.hpp](../segmentacao/IFT.hpp)): num platô de custo igual, as sementes avançam alternadamente, um pixel por vez.

**Remoção preguiçosa (*lazy deletion*).** O `std::priority_queue` não tem *decrease-key*. Quando o custo de um vértice melhora, quem chama atualiza o seu vetor de custos e insere o vértice de novo; a entrada antiga fica na fila com custo maior que o atual. `extrair` recebe o vetor `custoAtual` e descarta toda entrada cujo custo é maior que `custoAtual[vertice]`. Por isso `vazia()` pode ser falso e `extrair` ainda assim devolver `-1`: só havia entradas velhas. A fila não sabe se um vértice já foi finalizado; quem a usa mantém essa marca (`finalizado` em `ift`, `naArvore` no Prim dos testes).

**Custo.** Cada `inserir` e cada entrada descartada ou extraída custa $O(\log k)$. Na IFT há no máximo uma inserção por semente e uma por arco que melhora um custo, então $k \le |V| + 2|E|$ e $\log k = O(\log |V|)$, o que dá o $O((n + m)\log n)$ documentado em [IFT.hpp](../segmentacao/IFT.hpp).

**Quem usa.** No programa, só a IFT (`ift`, em [IFT.cpp](../segmentacao/IFT.cpp)), tanto com `f_max` quanto com `f_sum` (Dijkstra). Nos testes, também o Prim de referência `pesoTotalPrim`, em [teste_estruturas.cpp](../../testes/teste_estruturas.cpp), que valida o Kruskal. A arborescência de Tarjan não a usa: tem heaps fundíveis próprios (`HeapsDeArcos`, em [Arborescencia.cpp](../segmentacao/Arborescencia.cpp)), porque precisa fundir heaps e somar uma constante a todos os pesos de um heap, o que um heap binário não faz de forma eficiente.

**Testes:** `testeFilaOrdemCrescente`, `testeFilaEmpateFifo` e `testeFilaIgnoraEntradasDesatualizadas`, em [teste_estruturas.cpp](../../testes/teste_estruturas.cpp); o efeito do FIFO na segmentação é conferido por `testeDesempateFifoNoPlato`, em [teste_ift.cpp](../../testes/teste_ift.cpp).

## Kruskal: árvore geradora mínima

`kruskal(g)` ([Kruskal.cpp](Kruskal.cpp)) devolve uma árvore geradora mínima (MST) de `g` ou, se `g` for desconexo, a floresta geradora mínima. O grafo de uma imagem com `L, A ≥ 1` é sempre conexo; o caso desconexo aparece nos testes.

```text
ordem <- índices 0..m-1 das arestas, ordenados por peso com stable_sort
CD    <- ConjuntosDisjuntos(n)
para cada índice i em ordem, enquanto CD.numConjuntos() > 1:
  ra <- CD.raiz(a_i);  rb <- CD.raiz(b_i)
  se ra != rb:                       (senão a aresta fecharia um ciclo)
    CD.unir(ra, rb)
    acrescenta a aresta i à árvore e soma o peso
```

Detalhes da implementação:

- **Não altera o grafo.** Ordena um vetor de **índices** das arestas (`ordemDasArestas`), não o vetor `g.arestas`, seguindo a convenção de entradas por `const&` do [README principal](../../README.md#convenções).
- **Ordenação estável e desempate.** Com pesos repetidos pode haver várias MSTs de mesmo peso, e qual delas sai depende da ordem dos empates. O `std::sort` não garante ordem nenhuma entre elementos iguais, e ela pode mudar de uma biblioteca padrão para outra. O `std::stable_sort` mantém, entre arestas de mesmo peso, a ordem original de `g.arestas`, que no grafo da imagem é a ordem de geração descrita [acima](#geração-das-arestas-sem-duplicatas). A árvore escolhida fica bem definida e é a mesma em qualquer compilador.
- **Parada antecipada.** O laço termina quando sobra um conjunto, isto é, quando a árvore já tem `n − 1` arestas; as arestas restantes, as mais pesadas, nem são examinadas.
- **`unir` recebe as raízes já encontradas**, então não percorre os caminhos de novo.

**Retorno.** `ArvoreGeradora` traz `largura` e `altura` (copiadas de `g`, para que quem recebe só a árvore saiba quantos pixels há), `arestas` **na ordem em que foram aceitas**, portanto em pesos não decrescentes, e `pesoTotal`.

**Complexidade.** $O(m \log m)$, dominada pela ordenação das $m = |E|$ arestas; o laço faz no máximo $2m$ chamadas a `raiz` e $n-1$ a `unir`, em $O(m\,\alpha(n))$. Memória extra: o vetor de $m$ índices e as $n - 1$ arestas da árvore.

**Uso no Cousty.** É o único método que chama `kruskal` no programa. [AppCousty.cpp](../app/AppCousty.cpp) monta o grafo e a MST **uma única vez** e dela tira todos os níveis da hierarquia: `zonasQuasePlanas` (corte λ) para cada λ pedido, `arvoreDeParticoes` e, junto com o grafo, `mapaSaliencia`, e `curvaRegioes` para a curva regiões × λ ([Cousty.hpp](../segmentacao/Cousty.hpp)). Isso é correto porque, pelo Teorema 4 do artigo de Cousty et al., uma MST tem a mesma hierarquia de quasi-flat zones que o grafo; assim, cada corte percorre só as `n − 1` arestas da MST. `arvoreDeParticoes` volta a ordenar as arestas da MST de forma estável (`arestasOrdenadas`), embora o Kruskal já as entregue em ordem, para garantir a propriedade da qual a árvore de partições depende. `numRegioes` (usada nos testes de [teste_cousty.cpp](../../testes/teste_cousty.cpp), não pelo app) e `curvaRegioes` usam o fato de a MST ser uma floresta: regiões = `n − #{arestas da MST com w ≤ λ}`.

**A F&H não chama `kruskal`.** Ela repete o mesmo esquema (índices ordenados com `stable_sort`, em `ordemCrescente`, e conjuntos disjuntos), mas só une dois componentes quando o predicado $w \le \min(\mathrm{Int}(C_1) + k/|C_1|,\ \mathrm{Int}(C_2) + k/|C_2|)$ permite. Detalhes em [src/segmentacao](../segmentacao/README.md).

**Testes**, em [teste_estruturas.cpp](../../testes/teste_estruturas.cpp):

- `testeKruskalExemploManual`: grafo de 5 vértices com MST calculada à mão.
- `testeKruskalContraPrim`: 300 grafos aleatórios, conexos e desconexos, com pesos de 0 a 9 para haver muitos empates; o peso total tem de bater com o do Prim de referência.
- `testeKruskalNaoAlteraEntrada`, `testeKruskalGrafoDesconexo` (floresta) e `testeKruskalDesempateEstavel` (as arestas aceitas seguem a ordem original nos empates).
- `testeKruskalImagemConstante`: todos os pesos 0, `n − 1` arestas de peso 0.
- `testeKruskalDesempenho`: grade 800 × 600 na vizinhança 8 em menos de 2 s; o tempo medido sai no log de `make testes`.

O Kruskal também serve de referência em outros testes: `testeSimetricoIgualKruskal`, `testeImagemSimetricaIgualKruskal` e `testeRaizVirtualIgualCousty`, em [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp); `testeLigacaoComFlorestaGeradoraMinima`, em [teste_ift.cpp](../../testes/teste_ift.cpp); `testeNaoECorteDaMstGlobal` e `testeCorrelacaoComCousty`, em [teste_felzenszwalb.cpp](../../testes/teste_felzenszwalb.cpp); e vários testes de [teste_cousty.cpp](../../testes/teste_cousty.cpp).

## GrafoDirecionado: arcos com pesos assimétricos

[GrafoDirecionado.hpp](GrafoDirecionado.hpp) responde à pergunta do enunciado sobre o grafo direcionado. A estrutura é uma lista de arcos, `Arco { int origem, destino; double peso; }`, mais `largura`, `altura` e `numVertices`. Ao contrário de `GrafoImagem`, aqui `numVertices` é um campo próprio, e não `largura × altura`: é assim que `segmentarArborescencia` acrescenta a raiz virtual (`numVertices = n + 1`) sem mudar a grade, e que os testes montam grafos sem grade (`largura = altura = 0`).

**Construção a partir da imagem.** `construirGrafoDirecionado(img, viz, alfa)` monta primeiro o grafo não direcionado com `construirGrafo(img, viz)`, que valida a imagem e já traz a dissimilaridade $d(p, q)$ (`pesoCinza` ou `pesoCor`, em $[0, 255]$), e calcula a intensidade $I$ com `img.emCinza()`, a luminância arredondada, **também no modo cor**. Cada aresta `{a, b}` vira dois arcos, na mesma ordem das arestas: `arcos[2i]` é `a → b` e `arcos[2i + 1]` é `b → a`. O peso é

$$w(p \to q) = d(p, q) + \alpha \cdot \max\bigl(0,\ I(q) - I(p)\bigr).$$

Só o sentido que **sobe** de intensidade, de um pixel escuro para um claro, paga o termo extra; o que desce custa só $d$. Com $\alpha = 0$ os dois sentidos pesam o mesmo e o grafo é a versão simétrica do grafo da imagem. Exemplo de `testePesosAssimetricosCinza`: na linha de intensidades `100, 0, 100` com $\alpha = 0{,}5$, os arcos que descem para o pixel escuro pesam 100 e os que sobem dele pesam $100 + 0{,}5 \cdot 100 = 150$.

**Por que assim.** Na arborescência, cada arco escolhido `p → q` faz de `p` o pai de `q`. Pendurar um pixel mais claro embaixo de um mais escuro fica caro, então as árvores tendem a crescer no sentido em que a intensidade desce. É isso que torna a arborescência diferente de uma MST: com pesos simétricos a arborescência geradora mínima tem o mesmo custo que a MST (ver os testes abaixo), e o $\alpha$ é o que introduz a direção. A definição de arborescência geradora mínima e o algoritmo de Chu-Liu/Edmonds estão em [src/segmentacao](../segmentacao/README.md).

**Validação.** Lança `std::invalid_argument` se `alfa` não for finito e $\ge 0$, e herda de `construirGrafo` as verificações da imagem (dimensões, vizinhança, canais e tamanho dos dados).

**Uso na arborescência.** [AppArborescencia.cpp](../app/AppArborescencia.cpp) chama `construirGrafoDirecionado(entrada, viz, op.alfa)` e passa o resultado a `segmentarArborescencia` ([Arborescencia.cpp](../segmentacao/Arborescencia.cpp)), que copia o grafo, acrescenta a raiz virtual `r* = numVertices` com um arco `r* → v` de peso `λ` para cada pixel e resolve a arborescência geradora mínima com `chuLiuEdmondsTarjan`. Como os algoritmos de Chu-Liu/Edmonds trabalham escolhendo, para cada vértice, o arco de **entrada** mais barato, a lista de arcos basta: a versão de Tarjan agrupa os arcos por destino em heaps, e a direta percorre a lista a cada rodada.

**Complexidade.** Tempo $O(|V| + |E|)$; memória de $2|E|$ arcos de 16 bytes, mais, durante a construção, o grafo não direcionado e a cópia em cinza da imagem, descartados ao fim. Na segmentação, a cópia com a raiz virtual tem $|V| + 1$ vértices e $2|E| + |V|$ arcos.

**Testes**, em [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp) (`make teste-arborescencia`): `testePesosAssimetricosCinza` e `testePesosAssimetricosCor` (pesos exatos, incluindo a luminância no modo cor), `testeArcosSeguemOGrafoDaImagem` (em imagens aleatórias, cinza e cor, vizinhança 4 e 8: os arcos seguem as arestas de `construirGrafo`, o mais leve de cada par pesa $d$ e a diferença é $\alpha\,|\Delta I|$) e `testeEntradasInvalidas` (na parte de `construirGrafoDirecionado`: `alfa` negativo, infinito ou NaN, imagem de 2 canais e dados incompletos). A ligação com o Kruskal é conferida por `testeSimetricoIgualKruskal` (grafos aleatórios simetrizados) e `testeImagemSimetricaIgualKruskal` (imagens com $\alpha = 0$): o custo da arborescência mínima é o peso da MST. A ligação com o Cousty é conferida por `testeRaizVirtualIgualCousty`: com pesos simétricos e nenhum arco de peso igual a λ, `segmentarArborescencia` dá a mesma partição que `zonasQuasePlanas`.

## Quem usa o quê

| Estrutura | F&H | Cousty | IFT | Arborescência |
| --- | --- | --- | --- | --- |
| `GrafoImagem` (lista de arestas) | sim | sim | via `listaAdjacencia` | via `construirGrafoDirecionado` |
| `ConjuntosDisjuntos` | sim | sim | não | sim (versão de Tarjan) |
| `FilaPrioridade` | não | não | sim | não |
| `kruskal` | não (mesmo laço, com o predicado) | sim, uma vez | não | não (só nos testes, como referência) |
| `GrafoDirecionado` | não | não | não | sim |

A ligação entre os métodos passa por estas estruturas: a F&H e o Cousty percorrem as arestas na mesma ordem estável com os mesmos conjuntos disjuntos; a IFT com `f_max` e o corte do Cousty dependem ambos de gargalos de caminho, que a MST preserva; e a arborescência com pesos simétricos ($\alpha = 0$) e raiz virtual reproduz o corte λ do Cousty quando nenhum arco pesa exatamente λ (com empates em λ pode haver mais de uma arborescência mínima, e a partição é a de uma delas, como documenta [Arborescencia.hpp](../segmentacao/Arborescencia.hpp)). A discussão completa está em [src/segmentacao](../segmentacao/README.md) e na seção de correlação das [perguntas da entrevista](../../docs/perguntas-entrevista.md#correlação-entre-os-métodos-11).

## Onde aprofundar

- [README principal](../../README.md): [Abordagens](../../README.md#abordagens) e [Convenções](../../README.md#convenções) (índice do pixel, conversão para cinza, escala dos pesos).
- [src/README.md](../README.md): arquitetura geral e o fluxo entre os módulos.
- [src/imagem/README.md](../imagem/README.md): a estrutura `Imagem`, `emCinza` e os filtros aplicados antes do grafo.
- [src/segmentacao/README.md](../segmentacao/README.md): os métodos que usam estas estruturas.
- [src/app/README.md](../app/README.md): como `--vizinhanca`, `--modo` e `--alfa` chegam a `construirGrafo` e `construirGrafoDirecionado`.
- [testes/README.md](../../testes/README.md): como rodar e organizar os testes.
- [docs/README.md](../../docs/README.md): índice da documentação e guia de estudo.
- Artigos: [Felzenszwalb e Huttenlocher](../../docs/artigos/felzenszwalb-huttenlocher-2004.pdf) (union-find e ordenação das arestas, seção de implementação), [Cousty et al.](../../docs/artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) (por que a MST basta para a hierarquia) e [Falcão, Stolfi e Lotufo](../../docs/artigos/falcao-stolfi-lotufo-2004.pdf) (fila de prioridade e desempate FIFO).
- Perguntas da entrevista: [Modelagem](../../docs/perguntas-entrevista.md#modelagem-2), [Estruturas e MST](../../docs/perguntas-entrevista.md#estruturas-e-mst-3), [Grafo direcionado](../../docs/perguntas-entrevista.md#grafo-direcionado-7) e [Complexidade](../../docs/perguntas-entrevista.md#complexidade).
