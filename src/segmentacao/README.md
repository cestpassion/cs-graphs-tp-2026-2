# src/segmentacao: os métodos de segmentação

Esta pasta transforma o grafo da imagem numa partição dos pixels. Cada arquivo implementa um método: [Felzenszwalb.cpp](Felzenszwalb.cpp) (F&H, predicado adaptativo sobre o laço de Kruskal), [Cousty.cpp](Cousty.cpp) (hierarquia de quasi-flat zones, cortes de uma MST e mapa de saliência), [IFT.cpp](IFT.cpp) (floresta de caminhos ótimos a partir de sementes) e [Arborescencia.cpp](Arborescencia.cpp) (arborescência geradora mínima por Chu-Liu/Edmonds, para o grafo direcionado). Os cabeçalhos `.hpp` trazem o contrato de cada função em comentário, e os `.cpp`, a implementação. Para estudar, comece pelo [contrato de saída](#o-contrato-de-saída-rotulos-e-semente), siga pela F&H (é o laço do Kruskal com um teste a mais), depois Cousty, IFT e arborescência, e termine em [Como os métodos se relacionam](#como-os-métodos-se-relacionam), que é a pergunta central do enunciado. O grafo, as estruturas de dados e o Kruskal estão em [src/grafo](../grafo/README.md); a linha de comando que chama cada método, em [src/app](../app/README.md).

## Arquivos e dependências

| Arquivo | O que define | Quem usa |
| --- | --- | --- |
| [Rotulos.hpp](Rotulos.hpp) | o tipo `Rotulos` | todos os métodos, as visualizações e o app |
| [Semente.hpp](Semente.hpp) | a struct `Semente` | [IFT.hpp](IFT.hpp), `desenharSementes` ([Visualizacao.hpp](../imagem/Visualizacao.hpp)) e [AppIFT.cpp](../app/AppIFT.cpp) |
| [Felzenszwalb.hpp](Felzenszwalb.hpp) / [.cpp](Felzenszwalb.cpp) | `felzenszwalb`, `segmentarFH`, `ParametrosFH`, `EstrategiaCor`, `TemposFH` | [AppFH.cpp](../app/AppFH.cpp) |
| [Cousty.hpp](Cousty.hpp) / [.cpp](Cousty.cpp) | `ArvoreParticoes`, `arvoreDeParticoes`, `zonasQuasePlanas`, `numRegioes`, `curvaRegioes`, `mapaSaliencia`, `imagemSaliencia` | [AppCousty.cpp](../app/AppCousty.cpp) |
| [IFT.hpp](IFT.hpp) / [.cpp](IFT.cpp) | `FuncaoCustoIFT`, `FlorestaOtima`, `ift`, `lerSementes`, `sementesEmGrade` | [AppIFT.cpp](../app/AppIFT.cpp) |
| [Arborescencia.hpp](Arborescencia.hpp) / [.cpp](Arborescencia.cpp) | `Arborescencia`, `chuLiuEdmonds`, `chuLiuEdmondsTarjan`, `segmentarArborescencia` | [AppArborescencia.cpp](../app/AppArborescencia.cpp) |

Dependências de cada método (os `#include` diretos de outros módulos, no `.hpp` e no `.cpp`):

```mermaid
flowchart LR
  subgraph grafo["src/grafo"]
    GI["GrafoImagem"]
    GD["GrafoDirecionado"]
    CD["ConjuntosDisjuntos"]
    KR["Kruskal"]
    FP["FilaPrioridade"]
  end
  subgraph imagem["src/imagem"]
    IM["Imagem"]
    FI["Filtros: suavizacaoGaussiana"]
    VI["Visualizacao: compactarRotulos"]
  end
  FH["Felzenszwalb"] --> GI
  FH --> CD
  FH --> IM
  FH --> FI
  FH --> VI
  CO["Cousty"] --> GI
  CO --> KR
  CO --> CD
  CO --> IM
  IF["IFT"] --> GI
  IF --> FP
  AR["Arborescencia"] --> GD
  AR --> CD
```

Regras comuns, que vêm das [convenções do README principal](../../README.md#convenções): as entradas chegam por `const&` e não são alteradas; nenhuma função desta pasta escreve na tela; os erros de entrada viram `std::invalid_argument` (ou, em `lerSementes`, um `std::nullopt` com a mensagem, e, em `chuLiuEdmonds` e `chuLiuEdmondsTarjan`, quando não há arborescência, `Arborescencia::existe = false`). É o app que transforma essas falhas em mensagem e código de saída 1.

## O contrato de saída: `Rotulos` e `Semente`

**`Rotulos`** ([Rotulos.hpp](Rotulos.hpp)) é um `std::vector<int>` com um rótulo por pixel, na posição `indice(x, y, largura) = y·largura + x`. Nos métodos não guiados (F&H, Cousty e arborescência), os rótulos são **contíguos**, de 0 a R − 1, numerados pela ordem em que cada região aparece varrendo a imagem linha a linha:

- a F&H chama `compactarRotulos` ([Visualizacao.hpp](../imagem/Visualizacao.hpp)) sobre as raízes dos conjuntos disjuntos (`rotulosDosConjuntos`);
- `zonasQuasePlanas` e `segmentarArborescencia` fazem a mesma numeração num laço próprio (`rotuloDaRaiz`, `rotuloDoTopo`).

Por que isso importa: com a mesma regra de numeração, **a mesma partição dá o mesmo vetor**. Assim os testes comparam dois métodos com `==` (`testeCorrelacaoComCousty`, `testeRaizVirtualIgualCousty`), o número de regiões é o maior rótulo + 1, e as visualizações não precisam de mapa auxiliar.

**A exceção é a IFT.** `FlorestaOtima::rotulo` guarda o rótulo da semente que conquistou o pixel, exatamente como veio do CSV (por exemplo, 1 = objeto e 2 = fundo), e −1 em pixel que nenhuma semente alcança. Assim "objeto" e "fundo" mantêm o significado do arquivo de sementes. Como −1 é reservado, os rótulos de semente precisam ser ≥ 0 (`ift` e `lerSementes` recusam rótulo negativo). Quem precisa de rótulos contíguos compacta por conta própria: `contarRegioes`, `coresAleatorias` e `corMedia` chamam `compactarRotulos` ([Visualizacao.cpp](../imagem/Visualizacao.cpp)); `contornos` só compara o rótulo de pixels vizinhos e funciona com quaisquer valores. No programa o grafo da grade é conexo e os pesos são finitos, então todo pixel é alcançado e o −1 só aparece em grafos montados à mão (testes) ou com arcos de peso +∞.

**`Semente`** ([Semente.hpp](Semente.hpp)) é `struct { int x, y, rotulo; }`, com coordenadas a partir de zero e origem no canto superior esquerdo. Fica num cabeçalho próprio para que a IFT e `desenharSementes` usem o mesmo tipo sem que [IFT.hpp](IFT.hpp) e [Visualizacao.hpp](../imagem/Visualizacao.hpp) dependam um do outro. O formato do CSV e da grade está na seção [Sementes: CSV e grade](#sementes-csv-e-grade).

## Felzenszwalb e Huttenlocher

Artigo: [felzenszwalb-huttenlocher-2004.pdf](../../docs/artigos/felzenszwalb-huttenlocher-2004.pdf). Código: [Felzenszwalb.hpp](Felzenszwalb.hpp), [Felzenszwalb.cpp](Felzenszwalb.cpp). Testes: [teste_felzenszwalb.cpp](../../testes/teste_felzenszwalb.cpp).

### A ideia e a definição do artigo

O método decide se dois componentes vizinhos devem ficar separados comparando a diferença **entre** eles com a variação **dentro** de cada um (Seção 3 do artigo):

$$\mathrm{Int}(C) = \max_{e \in \mathrm{MST}(C)} w(e) \quad\text{(Eq. 1)}\qquad \mathrm{Dif}(C_1, C_2) = \min_{v_i \in C_1,\, v_j \in C_2,\, (v_i, v_j) \in E} w(v_i, v_j) \quad\text{(Eq. 2)}$$

$$D(C_1, C_2) = \big[\,\mathrm{Dif}(C_1, C_2) > \mathrm{MInt}(C_1, C_2)\,\big],\qquad \mathrm{MInt}(C_1, C_2) = \min\big(\mathrm{Int}(C_1) + \tau(C_1),\ \mathrm{Int}(C_2) + \tau(C_2)\big),\qquad \tau(C) = \frac{k}{|C|}$$

(Eq. 3, 4 e 5; `Dif` = ∞ se não há aresta entre os dois.) `Int(C)` mede quanta variação o componente já tolera: ele só fica conexo quando se admitem arestas de peso até `Int(C)`. Para componentes pequenos, `Int` não é uma boa estimativa (num pixel só, vale 0), e o termo `τ(C) = k/|C|` dá a eles uma folga: quanto menor o componente, mais evidência é preciso para mantê-lo separado. Por isso o predicado é **local e adaptativo**: o limiar de cada aresta depende das regiões que ela liga, e não de um valor global. O próprio artigo frisa que `k` não é um tamanho mínimo: uma região pequena com borda forte sobrevive.

O Algoritmo 1 do artigo ordena as arestas em ordem não decrescente de peso, começa com cada vértice num componente e, para cada aresta `(vi, vj)` em ordem, une os componentes das pontas se forem diferentes e `w ≤ MInt`. As garantias, todas para esse algoritmo antes de qualquer pós-processamento:

- **Lema 1**: se uma aresta entre dois componentes é recusada, um deles já é final (as arestas seguintes pesam pelo menos o mesmo). Consequência: cada união usa a aresta mais leve entre os dois componentes, e as arestas de união são exatamente as que o Kruskal escolheria para a MST **de cada componente**.
- **Teoremas 1 e 2**: a segmentação não é fina demais (entre duas regiões vizinhas sempre há evidência de fronteira) nem grossa demais (não dá para dividir uma região e manter evidência de fronteira entre todos os pares).
- **Teorema 3**: o resultado não depende da ordem entre arestas de mesmo peso.

### O algoritmo como está implementado

`felzenszwalb(g, k, tamanhoMinimo)` faz uma execução sobre um grafo pronto. O caminho no código é `validar` → `ordemCrescente` → `felzenszwalbOrdenado`, que chama `segmentarGrafo`, `unirPequenas` e `rotulosDosConjuntos`:

```text
ordem ← índices das arestas por peso não decrescente (stable_sort)          ordemCrescente
cada pixel v começa sozinho; limiar[v] ← k                                  Int = 0 e |C| = 1
para cada aresta e = (a, b) na ordem:                                       segmentarGrafo
    A ← raiz(a); B ← raiz(b)
    se A ≠ B e w(e) ≤ limiar[A] e w(e) ≤ limiar[B]:                        w(e) ≤ MInt(A, B)
        R ← unir(A, B)
        limiar[R] ← w(e) + k / |R|                                          Int(R) = w(e), pelo Lema 1
para cada aresta e = (a, b) na mesma ordem:                                 unirPequenas
    se raiz(a) ≠ raiz(b) e (|C(a)| < tamanhoMinimo ou |C(b)| < tamanhoMinimo):
        unir                                                                ignora o predicado
devolve compactarRotulos(raiz de cada pixel)                                rotulosDosConjuntos
```

Três detalhes explicam por que o código é tão curto:

- **`Dif` não é calculado.** Como as arestas vêm em ordem crescente, a primeira aresta examinada entre dois componentes é a mais leve entre eles, isto é, o próprio `Dif`.
- **A MST de cada componente não é montada.** O vetor `limiar`, indexado pela raiz, guarda direto `Int(C) + k/|C|`. Na união pela aresta `e`, `Int` do componente novo é `w(e)`: pelo Lema 1, `e` é a aresta mais leve entre os dois, e, como a ordem é crescente, pesa pelo menos tanto quanto qualquer aresta unida antes dentro deles; logo é a mais pesada da MST do componente novo (é o que a Seção 4.1 do artigo descreve).
- **`|C|` vem de graça.** `ConjuntosDisjuntos` faz união por tamanho e guarda o tamanho na raiz; `unir` devolve a raiz nova, onde o limiar é gravado.

O teste `w(e) ≤ limiar[A] && w(e) ≤ limiar[B]` é exatamente `w(e) ≤ MInt(A, B)`: o mínimo dos dois limiares é ≥ `w(e)` se e só se os dois são. O pós-processamento `unirPequenas` reaproveita a mesma `ordem`, então a ordenação é feita uma vez.

**Garantia do tamanho mínimo.** Num grafo conexo com pelo menos `tamanhoMinimo` pixels, toda região final tem pelo menos `tamanhoMinimo` pixels. Justificativa: se uma região final X fosse menor, alguma aresta de X para fora dela teria sido examinada em `unirPequenas` com as pontas em componentes diferentes e o lado de X (contido em X) menor que o mínimo, e então teria sido unida. `testePropriedadesGerais` confere essa propriedade.

### `segmentarFH`: suavização e cor

`segmentarFH(img, viz, p, tempos)` é o ponto de entrada do app. Ela valida `k`, `tamanhoMinimo` e `sigma`, exige 1 ou 3 canais e mede os tempos de cada etapa em `TemposFH`:

```mermaid
flowchart TD
  A["Imagem de 1 ou 3 canais"] --> B["suavizacaoGaussiana com sigma"]
  B --> C["construirGrafo: pesoCinza ou pesoCor"]
  C --> D{"1 canal ou estrategia Rgb?"}
  D -->|"sim"| E["felzenszwalb uma vez no grafo da imagem"]
  D -->|"nao: Canais"| F["felzenszwalb em R, G e B, um grafo por canal"]
  F --> G["intersecao: une vizinhos com a mesma tripla de rotulos"]
  G --> H["unirPequenas com a ordem do grafo de cor"]
  E --> I["Rotulos contiguos"]
  H --> I
```

1. **Suavização.** `suavizacaoGaussiana` ([Filtros.cpp](../imagem/Filtros.cpp)) aplica uma gaussiana separável em cada canal, com raio `⌈4σ⌉`, borda replicada e resultado arredondado para 8 bits. `σ = 0` devolve a imagem sem mudança; `σ > 2500` é erro (`sigma muito grande`).
2. **Grafo da imagem suavizada** (`gImagem`), com `pesoCinza` em 1 canal e `pesoCor` em 3 ([src/grafo](../grafo/README.md)).
3. **Execução única** se a imagem tem 1 canal ou se `p.cor == EstrategiaCor::Rgb`.
4. **Estratégia `Canais`** (padrão) em imagem de 3 canais:
   - para cada canal `c`, monta um grafo com `construirGrafo(largura, altura, viz, peso)`, em que o peso é `pesoCinza` aplicado só ao canal `c`, e roda `felzenszwalb` (já com o tamanho mínimo);
   - **interseção**: percorre as arestas de `gImagem` e une as pontas quando os três rótulos coincidem. As regiões são os **componentes conexos** dessa relação. Dois pixels com a mesma tripla de rótulos, mas sem um caminho de vizinhos com essa tripla, ficam em regiões diferentes (`testeCanaisMesmaTriplaDistante`);
   - a interseção pode criar regiões pequenas, por isso `unirPequenas` roda de novo, na ordem das arestas de `gImagem`, isto é, pelo peso de cor.

No modo cinza o `main` já converteu a imagem para 1 canal, então a estratégia de cor não tem efeito (e não entra no nome das saídas). O mesmo vale para uma imagem que já é de 1 canal, como a `camera`.

### Parâmetros e efeito de cada um

`ParametrosFH` tem os padrões do programa; as opções correspondentes estão no [README principal](../../README.md#uso).

| Campo (opção) | Padrão | Efeito |
| --- | --- | --- |
| `k` (`--k`) | 300 | Escala de observação: `k` maior dá folga maior aos componentes e, portanto, regiões maiores e em menor número. Com `k = 0` o limiar é sempre 0, só arestas de peso 0 unem, e o resultado, antes do tamanho mínimo, são as zonas planas. Como os pesos estão em [0, 255] nos dois modos, o mesmo `k` vale o mesmo em cinza e em cor. |
| `tamanhoMinimo` (`--tam-min`) | 20 | Regiões menores são unidas a uma vizinha pelo pós-processamento, sem consultar o predicado. `1` desliga a passada. |
| `sigma` (`--sigma`) | 0,8 | Desvio da gaussiana antes dos pesos. `0` desliga. Reduz ruído de digitalização, mas transforma um degrau nítido numa rampa de poucas colunas, que pode sobrar como faixas finas (é o que acontece na `isoluminante` em cor; ver [perguntas da entrevista](../../docs/perguntas-entrevista.md#felzenszwalb-e-huttenlocher-4)). |
| `cor` (`--estrategia-cor`) | `Canais` | `Canais` segmenta R, G e B e intersecta; `Rgb` roda uma vez com o peso de cor. Só vale em imagem de 3 canais no modo cor. |
| vizinhança (`--vizinhanca`) | 8 | Passada a `construirGrafo`. O artigo usa a vizinhança 8 (Seção 5). |

### Complexidade

Com `n` pixels e `m` arestas (`m < 4n` na vizinhança 8):

- ordenação: `O(m log m)` com `std::stable_sort`, que funciona também com os pesos reais do modo cor (o artigo lembra que pesos inteiros podem ser ordenados em tempo linear, Seção 4.1);
- laço principal e pós-processamento: `O(m·α(n))`, no máximo três operações de conjuntos disjuntos por aresta;
- compactação dos rótulos: `O(n)`;
- gaussiana: `O(n·r)` por canal, com `r = ⌈4σ⌉`.

Total `O(m log m) = O(n log n)` na grade. A estratégia `Canais` monta mais três grafos (um por canal), faz três execuções, a interseção e mais uma ordenação (a do grafo de cor), isto é, quatro ordenações em vez de uma: a mesma ordem assintótica, com uma constante maior.

### O que segue o artigo e o que é nosso

| Item | Origem |
| --- | --- |
| Predicado `D`, `MInt`, `τ = k/\|C\|` e o Algoritmo 1 em ordem não decrescente | Artigo, Seções 3 e 4 |
| `Int` atualizado pela aresta da união, sem montar a MST | Artigo, Seção 4.1 |
| Conjuntos disjuntos com compressão de caminho | Artigo usa união por posto; aqui é união por tamanho, com a mesma garantia, porque o tamanho já é necessário para `k/\|C\|` |
| Gaussiana com σ = 0,8 antes dos pesos | Artigo, Seção 5 |
| Cor por canais com interseção | Artigo, Seção 5 |
| Estratégia `rgb` | Variação para comparar. O artigo cita essa alternativa (uma execução com distância num espaço de cor) e diz ter obtido resultados melhores com a interseção (Seção 5); o comentário de [Felzenszwalb.hpp](Felzenszwalb.hpp) registra que o código público dos autores faz uma única execução com a distância em RGB |
| Tamanho mínimo (`--tam-min`) | Implementação pública dos autores, não o texto do artigo |
| Repetir o tamanho mínimo depois da interseção, com o peso de cor | Adaptação nossa |
| Imagem suavizada arredondada para 8 bits | Nossa; os autores mantêm `float` (comentário em `segmentarFH`) |
| Peso de cor `‖p − q‖ / √3` | Convenção do projeto, para `k` valer o mesmo nos dois modos |

### Casos de borda e desempates

- **Empates de peso**: `stable_sort` mantém a ordem original das arestas, como no Kruskal. Pelo Teorema 3 o algoritmo principal não depende dessa ordem; o pós-processamento segue a mesma ordem estável, o que o torna determinístico.
- **`MInt` usa os dois lados**: no caminho `0 −5− 1 −0− 2 −0− 3` com `k = 12`, o componente `{1, 2, 3}` tem limiar `0 + 12/3 = 4 < 5`, e o pixel 0 fica sozinho, embora o próprio limiar dele (12) aceitasse a aresta (`testePredicado`).
- **Imagem constante**: uma região, em todos os modos e estratégias (`testeConstante`).
- **Entradas inválidas** (`std::invalid_argument`): `k` negativo ou não finito (`k deve ser finito e maior ou igual a 0`), `tamanhoMinimo < 1` (`tamanho minimo deve ser maior ou igual a 1`), `sigma` negativo ou não finito (`sigma deve ser finito e maior ou igual a 0`), imagem que não tem 1 nem 3 canais (`imagem deve ter 1 ou 3 canais`). As duas primeiras valem também para `felzenszwalb`; as duas últimas, só para `segmentarFH`.
- **A partição não é um corte da MST global**: ver [Como os métodos se relacionam](#como-os-métodos-se-relacionam).

### Testes

Em [teste_felzenszwalb.cpp](../../testes/teste_felzenszwalb.cpp):

| Teste | O que verifica |
| --- | --- |
| `testePredicado` | O predicado em caminhos feitos à mão: separa ou une conforme `k`; `MInt` usa os dois componentes; o pós-processamento une quando **algum** lado é pequeno |
| `testeNaoECorteDaMstGlobal` | Grade 3×2 em que a F&H aceita uma aresta que a MST global não contém |
| `testeConstante` | Imagem constante dá 1 região (1 e 3 canais, `Canais` e `Rgb`) |
| `testeDuasMetades` | Duas metades 0/255 dão exatamente 2 regiões, com a divisa no lugar certo (vizinhança 4 e 8, cinza e cor, as duas estratégias) |
| `testeSoUmCanalMuda` | Com `Canais`, uma borda em um só canal basta para separar |
| `testeCanaisMesmaTriplaDistante` | A interseção usa componentes conexos, e não só a igualdade da tripla de rótulos |
| `testePropriedadesGerais` | Em imagens aleatórias: um rótulo por pixel, rótulos contíguos, menor região ≥ `tamanhoMinimo` e cada região conexa |
| `testeGrafoNaoMuda` | `felzenszwalb` não altera o grafo recebido |
| `testeCorrelacaoComCousty` | Com `k = 0` e tamanho mínimo 1, o resultado é igual às zonas planas por busca em largura e a `zonasQuasePlanas(kruskal(g), 0)` |
| `testeParametrosInvalidos` | `k < 0`, `tamanhoMinimo = 0` e `sigma < 0` lançam exceção |
| `testeNomeParametros` | Nome das saídas (`k300-min20-s0.8-canais-v8`), com e sem estratégia |
| `tempo800x600` | Só imprime o tempo das duas estratégias numa imagem 800×600 |

Não há força bruta na F&H: as garantias do artigo são verificadas por casos construídos à mão e por propriedades.

## Cousty et al.

Artigo: [cousty-najman-kenmochi-guimaraes-2018.pdf](../../docs/artigos/cousty-najman-kenmochi-guimaraes-2018.pdf). Código: [Cousty.hpp](Cousty.hpp), [Cousty.cpp](Cousty.cpp). Testes: [teste_cousty.cpp](../../testes/teste_cousty.cpp).

### A ideia e a definição do artigo

Em vez de **uma** partição, o método produz uma **hierarquia** de partições encaixadas, e a MST é a estrutura que a representa sem perda. As definições do artigo, com pesos inteiros:

- **conjunto de nível λ**: `w_λ = {u ∈ E | w(u) < λ}` (Eq. 1); **grafo de nível λ**: `(V, w_λ)` (Eq. 2);
- **partição de nível λ**: os componentes conexos do grafo de nível λ. Suas regiões são as **λ-quasi-flat zones**: `x` e `y` ficam juntos se **existe** um caminho entre eles com **todas** as arestas abaixo de λ, mesmo que outros caminhos passem por arestas pesadas;
- **hierarquia de quasi-flat zones**: `QFZ(G, w)`, a sequência dessas partições (Eq. 3). Aumentar λ só acrescenta arestas, então cada partição refina a seguinte: vai dos singletons até uma região só.

O **mapa de saliência** de uma hierarquia `H = (P_0, …, P_ℓ)` dá a cada **aresta** `u = {x, y}` o maior nível em que `u` ainda está no corte, isto é, em que `x` e `y` ainda estão separados:

$$\Phi(H)(u) = \max\{\lambda \mid u \in \varphi(P_\lambda)\} \;\;\text{(Eq. 5)} \;=\; \min\{\lambda \mid [P_\lambda]_x = [P_\lambda]_y\} - 1 \;\;\text{(Eq. 6)}$$

Resultados do artigo usados aqui:

- **Teorema 1**: `Φ` é uma bijeção entre hierarquias conexas e mapas de saliência, e a inversa é `QFZ`. O mapa de saliência guarda a hierarquia inteira.
- **Eq. 9 e Propriedade 3**: a saliência de um mapa de pesos é `Ψ(w) = Φ(QFZ(G, w))`; `Ψ` é idempotente, antiextensiva (`Ψ(w) ≤ w`) e crescente.
- **Teorema 4**: um subgrafo tem a mesma hierarquia de quasi-flat zones que `G`, e é mínimo com essa propriedade, se e somente se é uma MST. A intuição: o caminho entre `x` e `y` na MST é **minimax**, o seu maior peso é o menor possível entre todos os caminhos de `G`; se algum caminho tem todas as arestas abaixo de λ, o da MST também tem.
- **Algoritmo 1 (Seção 7)**: a saliência de `{x, y}` é lida no ancestral comum mais baixo de `{x}` e `{y}` na árvore da hierarquia.
- **Seção 8.1**: essa árvore é a *binary partition tree by altitude ordering*, que o próprio Kruskal constrói (cada união cria um nó).

### Convenção de λ: o corte do programa e o nível do artigo

O código usa `w ≤ λ`; o artigo usa `w < λ`. Com pesos inteiros (modo cinza), `w ≤ λ ⇔ w < λ + 1`, então **o corte λ do programa é o nível λ + 1 do artigo**:

- λ = 0 aqui dá as zonas planas (componentes das arestas de peso 0), que no artigo são o nível 1;
- o nível 0 do artigo só tem singletons (todo peso é ≥ 0) e corresponde aqui a qualquer λ < 0.

A saliência coincide nas duas convenções. Seja `m` o maior peso do caminho de `x` a `y` na MST. No artigo, `x` e `y` se juntam no nível `m + 1`, e a Eq. 6 dá `(m + 1) − 1 = m`; aqui, eles se juntam no corte λ = `m`. O `−1` da Eq. 6 (e do Algoritmo 1, `level[LCA] − 1`) compensa o `<`, e por isso o código não subtrai nada.

Com pesos reais (modo cor), o artigo troca os pesos pelos seus postos por uma bijeção crescente (Seção 3). O código mantém os pesos reais: cada corte λ continua sendo um nível dessa hierarquia, e a saliência guarda o peso original no lugar do posto. λ não precisa ser inteiro.

### O algoritmo como está implementado

O fluxo de [AppCousty.cpp](../app/AppCousty.cpp) monta o grafo e a MST **uma única vez** e tira dela todos os níveis:

```mermaid
flowchart LR
  G["construirGrafo"] --> K["kruskal: MST"]
  K --> Z["zonasQuasePlanas: um corte por lambda"]
  K --> C["curvaRegioes: regioes por lambda"]
  K --> T["arvoreDeParticoes"]
  T --> S["mapaSaliencia: um valor por aresta de G"]
  G --> S
  S --> I["imagemSaliencia: figura"]
```

**`zonasQuasePlanas(mst, λ)`**: une, com conjuntos disjuntos, as arestas da MST com `w ≤ λ` e numera as regiões pela primeira aparição. Pelo Teorema 4, o resultado é igual aos componentes do grafo **inteiro** restrito a `w ≤ λ`, mas percorre só as `n − 1` arestas da MST.

**`numRegioes(mst, λ)`** e **`curvaRegioes(mst, lambdas)`**: uma floresta com `n` vértices e `j` arestas tem `n − j` componentes, então o corte λ tem `n − #{arestas da MST com w ≤ λ}` regiões, sem montar rótulos. `curvaRegioes` ordena os pesos da MST uma vez e, para cada λ, acha o prefixo `w ≤ λ` com `std::partition_point` (busca binária). O app usa `curvaRegioes` para `--curva` (λ = 0, …, 255); `numRegioes` é usada pelos testes, como conferência.

**`arvoreDeParticoes(mst)`**: a árvore de partições binária.

```text
folhas 0..n−1 = pixels, altitude 0, pai −1
no[r] ← r para cada pixel (nó da árvore que representa o conjunto de raiz r)
para cada aresta e = (a, b) da MST em ordem não decrescente (stable_sort, por segurança):
    ra ← raiz(a); rb ← raiz(b)
    novo ← próximo índice; altitude[novo] ← w(e); pai[novo] ← −1
    pai[no[ra]] ← novo; pai[no[rb]] ← novo
    no[unir(ra, rb)] ← novo
```

Resultado: `n` folhas e `n − 1` nós internos (`2n − 1` nós numa imagem, que é conexa), uma raiz, altitude que não decresce do filho para o pai e **pai sempre com índice maior que o filho**, porque o nó é criado depois dos filhos.

**`mapaSaliencia(g, t)`**: para cada aresta `{x, y}` de `G` (não só da MST), a saliência é a altitude do ancestral comum mais baixo de `x` e `y` na árvore. Por que é o maior peso do caminho na MST: o ancestral comum é o nó criado quando o Kruskal uniu pela primeira vez um conjunto com `x` a um conjunto com `y`; a aresta dessa união é a mais pesada do caminho de `x` a `y` na MST, e a altitude é o seu peso. O ancestral comum é achado pela classe interna `AncestralComum` (*binary lifting*): `subir_[k][v]` é o ancestral `2^k` níveis acima de `v`; as profundidades são calculadas de trás para a frente, o que só funciona porque o pai tem índice maior. Antes disso, `validarArvore` confere a árvore: `pai` e `altitude` do mesmo tamanho, pai fora da ordem e número de folhas igual ao de pixels (com `r` raízes há `2n − r` nós). Se `x` e `y` estão em árvores diferentes (grafo desconexo), a saliência é `+inf`.

**`imagemSaliencia(g, saliencia)`**: a figura `hierarquia-v<4|8>_saliencia.png` (com `-mediana` antes do `_` quando há `--mediana`). Cada pixel recebe a maior saliência das suas arestas, e o valor finito `s` vira `255·√(s / máx)`; `+inf` vira 255 e não entra no máximo; se todo valor é 0, a figura é preta. Três cuidados, comentados em [Cousty.hpp](Cousty.hpp):

- é **só uma visualização**: quem determina a hierarquia é o mapa nas **arestas**, e o máximo por pixel perde informação (numa linha de 4 pixels, as saliências `(5, 0, 5)` e `(5, 5, 5)` dão a mesma figura, mas o corte λ = 0 tem 3 regiões na primeira e 4 na segunda). A representação fiel do artigo, na vizinhança 4, usa o complexo cúbico da Fig. 5(e, f);
- a escala começa em 0, porque saliência 0 significa interior de zona plana;
- a raiz quadrada é crescente, então preserva a ordem das saliências; serve só para realçar os contornos, que na escala linear ficavam quase pretos.

### Parâmetros e efeito de cada um

| Opção | Padrão | Efeito |
| --- | --- | --- |
| `--lambdas` | `10,20,40,80` | Um corte por λ, com três figuras cada. λ maior junta mais (menos regiões); λ ≥ maior peso (no máximo 255) dá uma região. λ repetido é erro. Pela API, λ < 0 dá singletons. |
| `--curva <arquivo.csv>` | nenhum | Acrescenta a curva regiões × λ para λ = 0..255, da mesma MST |
| `--vizinhanca`, `--mediana`, `--modo` | 8, desligada, `cor` | Mudam o grafo; o método não tem suavização própria |

Nos experimentos, os λ são escolhidos pela curva: os menores λ inteiros com no máximo 1000, 100 e 10 regiões ([README principal](../../README.md#experimentos)).

### Complexidade

| Etapa | Custo | Justificativa |
| --- | --- | --- |
| MST (`kruskal`, em [src/grafo](../grafo/README.md)) | `O(m log m)` | ordenação das arestas; feita uma vez |
| Cada corte (`zonasQuasePlanas`) | `O(n·α(n))` | só as `n − 1` arestas da MST |
| `curvaRegioes` | `O(n log n + L log n)` | uma ordenação e uma busca binária por λ |
| `arvoreDeParticoes` | `O(n log n)` | ordenação estável das `n − 1` arestas e uniões quase lineares |
| `mapaSaliencia` | `O((n + m) log n)` | preparo `O(n log n)` do *binary lifting* e `O(log n)` por aresta de `G` |
| `imagemSaliencia` | `O(n + m)` | uma passada pelas arestas e outra pelos pixels |

Vários λ custam pouco porque nenhum corte volta ao grafo nem reordena nada; o app imprime o tempo de cada corte em porcentagem do tempo do Kruskal (coluna `corte/MST`).

### O que segue o artigo e o que é nosso

| Item | Origem |
| --- | --- |
| Quasi-flat zones, hierarquia, mapa de saliência nas arestas | Artigo, Eq. 1 a 9 |
| Trabalhar só na MST | Artigo, Teorema 4 |
| Árvore de partições construída pelo Kruskal | Artigo, Seção 8.1 |
| Saliência pelo ancestral comum mais baixo | Artigo, Algoritmo 1 (sem o `−1`, pela convenção) |
| Corte com `w ≤ λ` e pesos reais sem postos | Nosso; equivale ao nível λ + 1 do artigo com pesos inteiros |
| Ancestral comum por *binary lifting*, `O(log n)` por consulta | Nosso; o artigo usa um ancestral comum com consulta `O(1)`, o que deixa a saliência linear depois da árvore |
| Figura com o máximo por pixel e raiz quadrada | Nosso, só para visualizar |
| Curva regiões × λ | Nossa, para escolher os λ dos experimentos |

### Casos de borda e desempates

- **Empates de peso**: com pesos repetidos pode haver várias MSTs, mas os cortes e a saliência **não dependem** de qual foi escolhida, porque são os componentes do grafo inteiro restrito a `w ≤ λ` e o valor minimax entre `x` e `y`. O formato da árvore de partições pode mudar entre uniões de mesma altitude; as altitudes dos ancestrais comuns, não.
- **Imagem 1×1**: árvore com uma folha, corte com uma região e saliência vazia (`testeImagemUnitaria`).
- **Grafo desconexo** (só fora do programa): a árvore é uma floresta, válida, e a saliência entre componentes é `+inf`.
- **Árvore de outro grafo ou malformada**: `mapaSaliencia` lança `std::invalid_argument` (`arvore de particoes de outro grafo: …`, `arvore de particoes invalida: pai fora da ordem`); `imagemSaliencia` recusa um mapa com tamanho diferente do número de arestas.

### Testes

Em [teste_cousty.cpp](../../testes/teste_cousty.cpp):

| Teste | O que verifica |
| --- | --- |
| `testeExemploAMao` | Linha `0 −1− 1 −5− 2`: pais e altitudes da árvore, cortes em λ = 0, 1, 4,9 e 5, saliência e figura |
| `testeImagemSalienciaExtremos` | Figura toda preta com saliência 0 e `+inf` em branco, fora do máximo |
| `testeSalienciaMenorQueOPeso` | Uma aresta de peso 9 fora da MST tem saliência 3 (`Ψ(w) ≤ w`) |
| `testeImagemUnitaria` | Imagem de um pixel |
| `testeTamanhosInvalidos` | Árvore de outro grafo ou com pai fora da ordem é recusada; a floresta de um grafo desconexo é aceita, com saliência `+inf` entre componentes; mapa de saliência com tamanho errado é recusado |
| `testeCurvaRegioes` | `curvaRegioes`, `numRegioes` e o número de rótulos de `zonasQuasePlanas` coincidem, com pesos inteiros, reais e λ fora de ordem; a curva não cresce e termina em 1 região |
| `testePropriedadesAleatorias` | Em 40 grafos aleatórios (20 sementes × vizinhança 4 e 8): árvore com `2n − 1` nós, uma raiz e altitudes monótonas; **corte da MST = componentes do grafo inteiro por busca em largura**; mesma região no corte λ ⇔ saliência ≤ λ; encaixe dos cortes; `Ψ(w) ≤ w`; idempotência de `Ψ`; saliência = peso nas arestas da MST |
| `testeNomeParametros`, `testeCurvaCsv`, `testeExecutarCousty` | Nome das saídas, CSV da curva e execução do app com `--mediana`, `--metricas` e `--curva` |

## Image Foresting Transform

Artigo: [falcao-stolfi-lotufo-2004.pdf](../../docs/artigos/falcao-stolfi-lotufo-2004.pdf). Código: [IFT.hpp](IFT.hpp), [IFT.cpp](IFT.cpp). Testes: [teste_ift.cpp](../../testes/teste_ift.cpp).

### A ideia e a definição do artigo

A IFT reduz várias operações de imagem a um problema de caminho mínimo: cada pixel recebe o caminho de menor custo a partir de um conjunto de sementes, e os caminhos ótimos formam uma **floresta de caminhos ótimos** enraizada nas sementes. Para segmentar, cada semente tem um rótulo, e cada pixel herda o rótulo da raiz da sua árvore. O artigo define:

- uma relação de adjacência `A`, **irreflexiva e não necessariamente simétrica** (Seção 3);
- funções de custo de caminho, com um custo para o caminho trivial `⟨t⟩` e uma regra de extensão por um arco `(s, t)`:

$$f_{\mathrm{sum}}(\pi \cdot \langle s, t\rangle) = f_{\mathrm{sum}}(\pi) + w(s, t) \;\;\text{(Eq. 1)} \qquad f_{\max}(\pi \cdot \langle s, t\rangle) = \max\big(f_{\max}(\pi),\ w(s, t)\big) \;\;\text{(Eq. 2)}$$

- a restrição às sementes `f^S` (Seção 3.2): um caminho que não começa numa semente custa `+∞`.

Com `f_max`, um caminho custa o peso da sua aresta mais pesada, e o custo ótimo de `t` é o **minimax** (gargalo) entre `t` e as sementes. O algoritmo é essencialmente o de Dijkstra com várias fontes (Seção 4): sai da fila o pixel de menor custo, que já está ótimo, e os vizinhos são relaxados. Ele é correto para funções **suaves** (Teorema 1); toda função monotônica incremental é suave, e `f_max` e `f_sum` com pesos não negativos são monotônicas incrementais: estender um caminho não o barateia (`max(x, w) ≥ x`) e não inverte a ordem entre custos. O Algoritmo 2 do artigo calcula, junto com o custo `C(t)` e o predecessor `P(t)`, o rótulo `L(t)` da raiz.

### O algoritmo como está implementado

`ift(adj, largura, sementes, funcaoCusto)` recebe listas de adjacência (`ListaAdjacencia`, cada entrada de `adj[s]` é um arco `(s, t)`), a largura da grade e as sementes. A sobrecarga sem `funcaoCusto` usa `f_max`.

```text
valida largura, adj, sementes; valida TODOS os arcos (destino na grade, peso ≥ 0 e não NaN)
C(t) ← +inf, P(t) ← −1, L(t) ← −1 para todo pixel t
para cada semente s, na ordem da lista:
    valida posição e rótulo ≥ 0
    se C(s) = +inf: C(s) ← 0, L(s) ← rótulo(s), insere (0, s) na fila
    senão, se L(s) ≠ rótulo(s): erro (rótulos conflitantes)     repetida com o mesmo rótulo: ignora
enquanto a fila não está vazia:
    (c, s) ← extrair(C)              menor custo; no empate, quem entrou primeiro (FIFO)
    se s já está finalizado: continua
    finaliza s
    para cada arco (s, t, w) com t não finalizado:
        c' ← max(c, w)  ou  c + w    f_max ou f_sum
        se c' < C(t):                estritamente menor
            C(t) ← c', P(t) ← s, L(t) ← L(s), insere (c', t)
devolve FlorestaOtima{custo, predecessor, rotulo}
```

Ligação com o artigo e com [src/grafo](../grafo/README.md):

- **Fila só com custos finitos.** Como no Algoritmo 2 (otimização "handling of infinite costs", Seção 4.5), a fila começa só com as sementes, e um pixel inalcançável nunca entra nela.
- **Remoção preguiçosa no lugar de *decrease-key*.** O Algoritmo 2 remove `t` da fila antes de reinseri-lo com custo menor. A `FilaPrioridade` (um `std::priority_queue`) não tem essa operação: o pixel é inserido de novo, `FilaPrioridade::extrair` descarta as entradas com custo maior que o atual, e o vetor `finalizado` faz a IFT ignorar pixels já resolvidos. O artigo testa `C(t) > C(s)` antes de relaxar; aqui o teste é "`t` não finalizado", com o mesmo efeito, porque um pixel finalizado já tem o custo ótimo.
- **Toda semente é raiz.** O caminho trivial custa 0 numa semente (escolha do projeto para o *handicap* `h(s)`, a imposição de marcadores da Seção 6.2) e `+∞` nos demais pixels (`f^S`). Como os pesos são ≥ 0, nenhum caminho custa menos que 0, e a troca exige custo estritamente menor; logo, nenhuma semente é conquistada por outra e cada uma fica com o próprio rótulo. O artigo observa que, em geral, uma semente pode não ser raiz; aqui isso não acontece.
- **Várias sementes com o mesmo rótulo** formam árvores separadas, uma por semente, e a região é a união das árvores de mesmo rótulo (`testeSementesDistintasComMesmoRotulo`).
- **Grafo direcionado.** Como só os arcos de `adj[s]` são usados, uma lista não simétrica é aceita, e o custo é o minimax sobre caminhos orientados (`testeGrafoDirecionado`). O programa, porém, roda a IFT só sobre `listaAdjacencia(construirGrafo(...))`, que tem cada aresta nos dois sentidos.

### Desempate FIFO

Caminhos ótimos empatados são comuns, porque os custos são discretos (Seção 5 do artigo). Dois mecanismos resolvem os empates, ambos do artigo:

1. **Um pixel só troca de predecessor por um caminho estritamente mais barato** (`c' < C(t)`), então fica com o primeiro caminho ótimo encontrado.
2. **Entre pixels de mesmo custo na fila, sai o que entrou primeiro** (FIFO), pelo contador `ordemInsercao` da `FilaPrioridade`.

Consequências que valem a pena saber explicar:

- num platô (todos os pesos 0), as sementes avançam alternadamente, como numa busca em largura simultânea, e o pixel equidistante fica com a semente **inserida primeiro**; as sementes entram na fila na ordem da lista, isto é, na ordem das linhas do CSV. Trocar a ordem das sementes muda o resultado (`testeDesempateFifoNoPlato`);
- o artigo avisa que o FIFO sozinho não garante uma partição sem viés no caso extremo em que todo caminho tem o mesmo custo: é o que acontece na `isoluminante` em cinza, em que todas as arestas pesam 0 e a fronteira segue a posição das sementes, e não a imagem ([resultados](../../resultados/README.md#o-que-os-resultados-mostram), item 1).

### `f_max` × `f_sum`

`FuncaoCustoIFT::Maximo` (`--custo max`, padrão) é a IFT do trabalho; `FuncaoCustoIFT::Soma` (`--custo soma`) é o Dijkstra clássico, só para comparação. O código é o mesmo, mudando só a linha que calcula `c'`. A diferença de comportamento:

- `f_max` só vê o maior degrau do caminho: um caminho longo dentro de uma região uniforme não fica mais caro. É a família do watershed por marcadores (o artigo mostra o watershed como caso particular de `f_max`, Seção 6.2);
- `f_sum` acumula as pequenas diferenças e penaliza caminhos longos em regiões com ruído ou textura.

Exemplo de `testeCustoSomaDijkstra`, com uma semente em 0 e as arestas `0–1 (3)`, `1–3 (3)`, `0–2 (4)`, `2–3 (1)`: com `f_sum`, `C(3) = 5` pelo caminho `0–2–3`; com `f_max`, `C(3) = 3` pelo caminho `0–1–3`.

### Sementes: CSV e grade

**CSV** (`--sementes`), lido por `lerSementes(caminho, largura, altura, erro)` em [IFT.cpp](IFT.cpp):

- cabeçalho exatamente `x,y,rotulo` (um BOM UTF-8 no início é aceito);
- uma semente por linha, com três inteiros separados por vírgula; espaços nas pontas de cada valor são tolerados, mas o valor só pode ter dígitos e um `-` inicial (`lerInteiroEstrito`); fins de linha `\n` ou `\r\n`;
- linhas em branco só no fim do arquivo;
- linhas repetidas com o mesmo rótulo contam uma vez; a mesma posição com outro rótulo é erro.

Em caso de erro, a função devolve `std::nullopt` e descreve o problema em `erro`; o app imprime `Erro ao ler as sementes: <mensagem>` e termina com código 1. As mensagens (`testeLeituraCsv` confere um trecho de cada uma, menos as três primeiras da tabela):

| Situação | Mensagem |
| --- | --- |
| Largura ou altura ≤ 0 | `Dimensoes da imagem invalidas.` |
| Arquivo não abre | `Nao foi possivel abrir o CSV: <caminho>` |
| Falha de leitura no meio do arquivo | `Erro durante a leitura do CSV: <caminho>` |
| Arquivo vazio | `Arquivo CSV vazio.` |
| Cabeçalho diferente | `Cabecalho do CSV invalido.` |
| Linha em branco no meio | `Linha N em branco no meio do CSV (so e aceita no fim do arquivo).` |
| Número de campos diferente de 3 | `Linha N mal formatada.` |
| Valor não inteiro ou vazio | `Valores invalidos na linha N` |
| Fora da imagem | `Semente fora da imagem na linha N: (x, y) numa imagem LxA.` |
| Rótulo negativo | `Rotulo negativo na linha N (os rotulos devem ser >= 0).` |
| Dois rótulos na mesma posição | `Rotulos conflitantes para a mesma coordenada na linha N` |
| Nenhuma semente | `Nenhuma semente valida encontrada.` |

Os CSVs dos experimentos e a validação deles estão em [dados/README.md](../../dados/README.md#sementes-para-ift).

**Grade** (`--grade LxC`, padrão `3x3` quando não há `--sementes`): `L` linhas e `C` colunas. O texto é interpretado por `lerGrade`, em [Opcoes.cpp](../app/Opcoes.cpp) (não em `IFT.cpp`): exige um `x` e dois inteiros ≥ 1, senão `Grade invalida: <texto>. Utilize o formato LxC, por exemplo 3x3`; `--sementes` e `--grade` juntos são recusados. As sementes são geradas por `sementesEmGrade(largura, altura, linhas, colunas)`, em [IFT.cpp](IFT.cpp): a célula da linha `i` vai de `i·A/L` a `(i+1)·A/L` (divisão inteira, em `long long`), a semente fica no centro `(início + fim)/2`, e os rótulos são `0, 1, …, L·C − 1`, linha a linha (numa imagem 5×4 com grade 2×2: `(1,1)`, `(3,1)`, `(1,3)`, `(3,3)`). Erros: argumento não positivo (`Parametros invalidos para criacao da grade.`), mais linhas que a altura ou mais colunas que a largura (`Grade maior que a imagem.`) ou mais rótulos que cabem num `int` (`Grade com mais rotulos que o limite suportado.`). Como cada semente tem um rótulo diferente e é raiz, a grade sempre dá `L·C` regiões: é a comparação "sem conhecimento do conteúdo".

`ift` repete as validações (semente fora da grade, rótulo negativo, conflito) como exceções, porque pode ser chamada sem passar pelo CSV.

### Parâmetros e efeito de cada um

| Opção | Padrão | Efeito |
| --- | --- | --- |
| `--sementes <csv>` / `--grade LxC` | grade `3x3` | Quem são as raízes e quantos rótulos há; o número de regiões é o número de rótulos distintos |
| `--custo max\|soma` | `max` | `f_max` (gargalo) ou `f_sum` (soma) |
| `--vizinhanca`, `--mediana`, `--modo` | 8, desligada, `cor` | Mudam o grafo; as sementes são as mesmas em cinza e em cor |

### Complexidade

`O((n + m) log n)`. Cada relaxamento bem-sucedido insere uma entrada e cada pixel é finalizado uma vez (então cada arco é examinado uma vez), logo a fila recebe no máximo uma entrada por semente e uma por arco; cada inserção e extração custa `O(log(n + m))` no heap binário do `std::priority_queue`, e `log(n + m) = O(log n)` porque, na grade, cada pixel tem no máximo 8 arcos de saída. A validação dos arcos e a inicialização são `O(n + m)`; a lista de adjacência é montada pelo app em `O(n + m)`; `lerSementes` custa `O(S log S)` para `S` sementes, pelo `std::map` que detecta repetições. O artigo discute filas por baldes para custos inteiros e observa que, na prática, um heap balanceado pode ser tão eficiente (Seção 4.5); aqui os pesos de cor são reais, e o heap serve aos dois modos.

### O que segue o artigo e o que é nosso

| Item | Origem |
| --- | --- |
| `f_max`, restrição `f^S`, floresta de caminhos ótimos com `C`, `P` e `L` | Artigo, Eq. 2, Seções 3 e 4, Algoritmo 2 |
| Fila iniciada só com as sementes | Artigo, Seção 4.5 |
| Desempate pelo primeiro caminho ótimo e FIFO na fila | Artigo, Seção 5 |
| Custo 0 nas sementes | Escolha do projeto para o *handicap*; garante que toda semente é raiz |
| Remoção preguiçosa no lugar de remover da fila | Nosso, pela `FilaPrioridade` sem *decrease-key* |
| `f_sum` como opção | Do artigo (Eq. 1), usada só para comparação |
| Rótulos não compactados e −1 em pixel inalcançável | Contrato do projeto |
| Validação com exceções (arco inválido, peso negativo ou NaN, semente repetida com outro rótulo) | Nosso |

### Casos de borda

- **Peso `+inf`** equivale a não haver o arco: se não houver outro caminho de custo finito, o pixel do outro lado fica com custo `+inf`, predecessor −1 e rótulo −1.
- **Entradas inválidas** (`std::invalid_argument`, mensagens começando por `Erro no IFT:`): `largura ≤ 0`, `adj` vazia, nenhuma semente, função de custo fora de `Maximo` e `Soma`, `adj.size()` não múltiplo da largura, arco para fora do grafo, peso negativo ou NaN (mesmo num arco que a propagação nunca alcançaria), semente fora da grade, rótulo negativo, mesma posição com rótulos diferentes.
- **Sementes repetidas com o mesmo rótulo** contam uma vez.

### Testes

Em [teste_ift.cpp](../../testes/teste_ift.cpp):

| Teste | O que verifica |
| --- | --- |
| `testeInicializacaoDasSementes` | Sementes com custo 0, sem predecessor e com o próprio rótulo |
| `testeSegmentacaoDeDuasRegioes` | Degrau 0/255 com duas sementes dá as duas metades |
| `testePredecessoresEPropriedadeDosCustos` | Seguir `P` sempre chega a uma semente do rótulo do pixel, e o custo não diminui ao se afastar da raiz |
| `testeCustosContraReferenciaMinimax` | Custos iguais à **força bruta** que enumera todos os caminhos simples e minimiza o maior peso; pixel isolado fica com `+inf` |
| `testeCustoSomaDijkstra` | `f_sum` e `f_max` no mesmo grafo: custos e predecessores diferentes |
| `testeSementesDuplicadas` | Repetida com o mesmo rótulo é aceita; com outro, exceção |
| `testeLeituraCsv` | O formato do CSV e cada mensagem de erro |
| `testeEntradasInvalidasDaIFT` | Cada entrada inválida lança exceção; peso `+inf` deixa o pixel inalcançável |
| `testeSementesEmGrade` | Posições e rótulos da grade e os casos inválidos |
| `testeSementesDistintasComMesmoRotulo` | Cada semente é raiz da sua árvore; árvores de mesmo rótulo formam uma região |
| `testeDesempateFifoNoPlato` | No platô, o resultado depende da ordem das sementes, como prevê o FIFO |
| `testeLigacaoComFlorestaGeradoraMinima` | Em 800 configurações aleatórias (imagens em cinza e cor, vizinhança 4 e 8, e grafos quaisquer): `C(t)` é o gargalo da floresta geradora mínima enraizada nas sementes, e todo rótulo diferente é um empate de custo |
| `testeGrafoDirecionado` | Arcos só num sentido e 200 grafos direcionados aleatórios contra a força bruta minimax |
| `testeTextoParametrosIFT`, `testeSaidasDoModoCinza`, `testeSaidasSeparadasPorFuncaoDeCusto`, `testeVisualizacoesSemMediana` | Nome das saídas, figuras no modo cinza, `fmax` e `fsum` em arquivos diferentes, visualizações sobre a imagem sem filtro |

## Arborescência geradora mínima

Não há PDF desses algoritmos em [docs/artigos](../../docs/artigos/); as referências (Chu e Liu, 1965; Edmonds, 1967; Tarjan, 1977) estão no [README principal](../../README.md#referências), e a descrição abaixo segue o código e o relatório. Código: [Arborescencia.hpp](Arborescencia.hpp), [Arborescencia.cpp](Arborescencia.cpp) e, para o grafo, [GrafoDirecionado.hpp](../grafo/GrafoDirecionado.hpp). Testes: [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp).

### O problema: o que substitui a MST num grafo direcionado

O enunciado pergunta como fica a árvore geradora mínima num grafo direcionado. O análogo é a **arborescência geradora** enraizada em `r`: cada vértice `v ≠ r` recebe **exatamente um** arco, `r` não recebe nenhum, e todos são alcançáveis a partir de `r`. A de custo mínimo minimiza a soma dos pesos dos arcos escolhidos (o problema também se chama *optimum branching*). A struct `Arborescencia` guarda `pai[v]` (origem do arco escolhido; −1 na raiz), `custo` e `existe`.

**Por que Kruskal e Prim não servem** (`testeContraexemplo`): com `r→a (3)`, `r→b (4)` e `b→a (1)`, o ótimo é `r→b + b→a = 5`. O Prim a partir de `r` fixa `r→a` antes de ver que `b→a` sairia mais barato e chega a 7; o Kruskal, ignorando o sentido, escolhe `b→a` e `r→a`, e `a` recebe dois arcos, enquanto `b` não recebe nenhum. O guloso é ótimo sobre um matroide, mas os *branchings* são os conjuntos independentes comuns a dois matroides, o gráfico (sem ciclo no grafo subjacente) e o de partição (grau de entrada ≤ 1), e sobre essa interseção o guloso não garante o ótimo.

**O grafo direcionado da imagem** (`construirGrafoDirecionado`, em [src/grafo](../grafo/README.md)): cada par de vizinhos vira dois arcos, na ordem das arestas de `construirGrafo`, com

$$w(p \to q) = d(p, q) + \alpha \cdot \max\big(0,\ I(q) - I(p)\big)$$

em que `d` é o peso de cinza ou de cor e `I` é a luminância de `Imagem::emCinza()`, também no modo cor. Subir de escuro para claro custa mais; com `α = 0` os dois sentidos pesam o mesmo.

### Chu-Liu/Edmonds: a ideia

1. Cada `v ≠ r` escolhe o arco de entrada mais barato, `e_v`.
2. Se essas escolhas não formam ciclo, elas são a arborescência mínima.
3. Se formam um ciclo `C`, contrai-se `C` num vértice, e cada arco `u→v` que entra em `C` (com `v ∈ C`) passa a custar `w(u→v) − w(e_v)`.
4. Resolve-se o grafo contraído e expande-se `C`: o vértice `v` em que entra o arco escolhido troca `e_v` por ele, e os demais vértices do ciclo mantêm as suas escolhas.

**Por que a reponderação funciona**: toda arborescência tem exatamente um arco entrando em `v`; subtrair `w(e_v)` de todos os arcos que entram em `v` muda o custo de **toda** arborescência pelo mesmo valor, e o ótimo não muda. Depois disso, os arcos do ciclo custam 0, e entrar no ciclo por `u→v` custa exatamente o preço de trocar `e_v` por esse arco.

O código tem duas versões, que passam pelos mesmos testes. Ambas ignoram laços e arcos que entram na raiz (`arcoUtil`), usam uma **floresta de contração** (`paiNo`: cada ciclo contraído ganha um nó novo, pai dos nós do ciclo; `entrada[c]`: o último arco original escolhido pelo nó `c`) e terminam com a mesma expansão:

- **`expandir`** começa pelos nós que nunca foram contraídos, cada um com a sua entrada. Se o nó `c` recebe o arco `e`, que entra no vértice original `v`, então `v` fica com `e`; no caminho de `v` até `c` na floresta, o ciclo de cada nó perde a entrada do filho por onde o caminho passa, e os outros filhos mantêm a própria entrada e são expandidos do mesmo jeito. Usa uma pilha explícita (`pendentes`), sem recursão, e visita cada nó uma vez: `O(V)`;
- **`montarArborescencia`** preenche `pai` e soma o `custo` com os pesos **originais**, e não os reduzidos, para o custo conferir exatamente com `pai`.

### Versão direta, por rodadas (`chuLiuEdmonds`)

```text
arcos ← arcos úteis de g (sem laços e sem arcos que entram na raiz)
repita:
    menor[v] ← arco mais barato que entra em cada vértice ativo         menorEntrada
               (empate: o primeiro da lista)
    se algum v ≠ raiz não tem entrada: devolve "não existe"
    entrada[nó de v] ← arco original de menor[v]
    ciclos ← seguir os ponteiros menor[v] a partir de cada vértice      encontrarCiclos, O(V)
    se não há ciclo: pare
    cada ciclo vira um vértice novo e um nó novo na floresta            renumerar
    arcos ← sem os internos; quem entra em v de um ciclo pesa w − w(menor[v])   contrairArcos
    arcos ← só o mais leve de cada par u→v                              semParalelos, O(V + E)
devolve montarArborescencia(expandir(...))
```

`semParalelos` agrupa os arcos por destino (ordenação por contagem, estável) e usa `marca[u] = v` para achar repetições em `O(V + E)`; sem ela, a contração dos arcos da raiz virtual deixaria muitos arcos paralelos. Cada rodada com ciclo tira pelo menos um vértice ativo, então há no máximo `V` rodadas de `O(E)`: **`O(V·E)`**. O pior caso aparece em regiões planas, em que um único ciclo absorve um vértice por rodada (`testeCadeiaDeCiclosAninhados` monta uma cadeia assim).

### Versão de Tarjan (`chuLiuEdmondsTarjan`)

A mesma ideia, mas cada ciclo é contraído **assim que fecha**, e os arcos que entram em cada grupo de vértices ficam num heap:

```text
heapDe[u] ← heap com os arcos úteis que entram em u (pelo peso)
busca[raiz] ← raiz; busca[u] ← −1 para os demais
para cada vértice inicio:
    u ← inicio
    enquanto busca[u] < 0:                                   u ainda não escolheu entrada
        descarta do heap de u os arcos internos ao grupo de u
        se o heap está vazio: devolve "não existe"
        escolhido ← mínimo do heap; busca[u] ← inicio; empilha u no caminho
        entrada[nó de u] ← escolhido
        subtrai o peso do escolhido de todo o heap e o remove   reponderação, O(1) preguiçosa
        u ← grupo da origem do escolhido
        se busca[u] = inicio:                                o caminho voltou: fechou um ciclo
            desempilha até u: cada membro vira filho de um nó novo da floresta,
            os heaps são fundidos e os grupos unidos
            o grupo novo tem busca = −1 e precisa escolher a sua entrada
    (o laço para ao chegar à raiz ou a um grupo de uma busca anterior, já ligado à raiz)
devolve montarArborescencia(expandir(...))
```

As estruturas:

- **`HeapsDeArcos`**: heaps esquerdistas com soma preguiçosa. `somar(h, x)` soma `x` a todos os arcos do heap em `O(1)`, guardando o valor pendente na raiz, que só desce aos filhos quando o nó é visitado (`propagar`). `fundir` e `semMinimo` descem só pelo caminho mais à direita, que tem `O(log E)` nós; a recursão de `fundir` tem essa profundidade;
- **`ConjuntosDisjuntos`** para os grupos já contraídos (`grupos.raiz(origem)` diz em que grupo um arco começa).

Complexidade **`O(E log E)`**: cada arco entra num heap uma vez e sai no máximo uma vez; há no máximo `V − 1` contrações, e cada membro de ciclo é fundido uma vez por contração em que é absorvido. Sem arcos paralelos, `E ≤ V²` e `O(E log E) = O(E log V)`, que é a forma usada no relatório. O custo ótimo é o mesmo da versão direta, mas, entre arborescências mínimas empatadas, a escolhida pode ser outra.

### Segmentação com raiz virtual (`segmentarArborescencia`)

Uma arborescência tem uma raiz só e cobriria a imagem inteira com uma única árvore. Para obter várias regiões, entra uma **raiz virtual** `r*`:

```text
valida λ (finito e ≥ 0), as dimensões (largura·altura = numVertices) e o grafo
comRaiz ← cópia de g com o vértice r* = n e um arco r*→v de custo λ para cada pixel v
arb ← chuLiuEdmondsTarjan(comRaiz, r*)                     sempre existe: r* alcança todos
topo[v] ← filho de r* que é ancestral de v                  cada caminho é percorrido uma vez, O(V)
rótulos ← topo numerado pela primeira aparição              contíguos, 0..R−1
```

**Interpretação.** O custo total é `λ·R + (soma dos arcos internos às regiões)`: `λ` é o preço de abrir uma região. Numa arborescência mínima nenhum arco de pixel com peso **maior** que λ entra, porque trocá-lo pelo arco `r*→v` reduziria o custo sem criar ciclo. Com λ maior há menos regiões: com λ = 0 e pesos positivos cada pixel é uma região, e com λ alto a imagem toda é uma só (`testeLambdaExtremos`).

**O papel de α.** O arco `p→q` significa que `q` fica pendurado em `p`, isto é, a região cresce de `p` para `q`. Com `α > 0`, crescer de um pixel escuro para um claro paga `α·(I(q) − I(p))` a mais, e as regiões passam a crescer sobretudo no sentido da descida de intensidade. Em `testeAssimetriaSeparaOVale`, na linha de intensidades `(100, 0, 100)` com λ = 150: com `α = 0` todos os arcos pesam 100 e uma região só custa `150 + 2·100 = 350`; com `α = 1`, subir do vale para o claro custa 200, uma região só custa 450, e duas regiões custam `150 + 100 + 150 = 400`, então o vale se junta a um dos lados.

**Relação com o corte de Cousty quando os pesos são simétricos** (`α = 0`). Com `w(u→v) = w(v→u)`, as arborescências enraizadas são as árvores geradoras do grafo subjacente orientadas a partir da raiz, e a mínima custa o peso da MST (`testeSimetricoIgualKruskal`). Com a raiz virtual, ela é uma MST do grafo com `r*`, e então:

- toda MST contém uma árvore geradora de cada componente das arestas com `w < λ`, pois, se o caminho da MST entre dois pixels de um mesmo componente passasse por uma aresta de peso ≥ λ (ou por `r*`), trocar essa aresta por uma aresta do componente que liga os dois lados daria uma árvore mais leve;
- nenhuma aresta de peso **maior** que λ entra, porque ela é a mais pesada do ciclo que forma com os arcos de `r*` até as suas duas pontas;
- arestas de peso **igual** a λ empatam com os arcos de `r*`; sem elas, cada componente das arestas com `w < λ` se pendura em `r*` por um único arco λ.

Logo, sem nenhum peso igual a λ, a partição é **única e igual ao corte λ de Cousty** (`zonasQuasePlanas`), com os mesmos rótulos (`testeRaizVirtualIgualCousty`). Com pesos iguais a λ, ela fica entre os componentes de `w < λ` e o corte λ (`w ≤ λ`), conforme a arborescência que o algoritmo escolher; com pesos inteiros e λ inteiro, entre os cortes λ − 1 e λ de Cousty. Nos resultados, a `camera` em cinza com λ = 30 e α = 0 tem 745 regiões ([resultados, arborescência](../../resultados/README.md#arborescência-geradora-mínima)), e o corte λ = 30 da curva de Cousty tem 736 ([resultados, Cousty](../../resultados/README.md#cousty-et-al)). Também por isso a versão simétrica **encadeia** como o Cousty.

**O par simétrico × assimétrico.** Em cinza, com `α = 1`, o arco que sobe pesa `2|ΔI|` e o que desce pesa `|ΔI|`; simetrizando pelo máximo, o peso é o dobro do de `α = 0`. Então `α = 1` com `λ = 60` tem a mesma simetrização por máximo que `α = 0` com `λ = 30`, multiplicada por 2, e a diferença entre os dois resultados vem só da direção dos arcos. É a comparação extra dos experimentos ([resultados](../../resultados/README.md#arborescência-geradora-mínima)).

### Parâmetros e efeito de cada um

| Opção | Padrão | Efeito |
| --- | --- | --- |
| `--lambda` | 30 | Custo do arco `r*→v`, o preço de cada região: maior dá menos regiões; nenhum arco mais pesado que λ entra |
| `--alfa` | 1.0 | Penalidade por subir de intensidade; `0` dá pesos simétricos e reproduz o corte de Cousty (a menos de empates em `w = λ`) |
| `--vizinhanca`, `--mediana`, `--modo` | 8, desligada, `cor` | Mudam o grafo; no modo cor, `d` é o peso de cor, mas `I` continua sendo a luminância |

### Complexidade

| Etapa | Custo | Justificativa |
| --- | --- | --- |
| `construirGrafoDirecionado` | `O(n + m)` | dois arcos por aresta |
| `chuLiuEdmonds` | `O(V·E)` | até `V` rodadas de `O(E)` |
| `chuLiuEdmondsTarjan` | `O(E log E)` | operações de heap esquerdista por arco e por contração |
| `segmentarArborescencia` | `O(E log E)` com `V = n + 1` e `E = 2m + n` | Tarjan sobre o grafo com a raiz virtual; `topo` e rótulos em `O(V)` |

A segmentação usa só a versão de Tarjan; `testeDesempenho` roda a direta apenas numa imagem plana 40×40, o seu pior caso.

### O que segue a literatura e o que é nosso

| Item | Origem |
| --- | --- |
| Definição da arborescência geradora, escolha das entradas, contração e reponderação `w − w(e_v)` | Chu e Liu (1965), Edmonds (1967) |
| Contração imediata de cada ciclo e heaps fundíveis | Organização de Tarjan (1977); aqui com heaps esquerdistas de soma preguiçosa e conjuntos disjuntos |
| Floresta de contração e expansão iterativa | Implementação nossa |
| Raiz virtual com custo λ, peso assimétrico com α, rótulos pelas subárvores de `r*` | Modelagem nossa para segmentar com a arborescência |

### Casos de borda e desempates

- **Laços** são ignorados; **arcos que entram na raiz** também (`testeLacosIgnorados`).
- **Arcos paralelos**: só o mais leve pode ser escolhido (`semParalelos` na versão direta; o heap, na de Tarjan).
- **Pesos negativos** são aceitos por `chuLiuEdmonds` e `chuLiuEdmondsTarjan` (só se exige peso finito); a força bruta testa pesos negativos. A segmentação exige λ ≥ 0, e os pesos da imagem já são ≥ 0.
- **Vértice inalcançável**: `existe = false`, `pai` vazio e `custo = 0`, inclusive quando o problema só aparece depois de uma contração (um ciclo em que nada de fora entra; `testeInalcancavel`). Na segmentação isso nunca acontece, por causa de `r*`.
- **Grafo de 0 vértices** na segmentação: rótulos vazios.
- **Desempates**: a versão direta fica com o primeiro arco da lista entre entradas de mesmo peso; a de Tarjan, com o que o heap deixa na raiz (determinístico, mas sem uma regra simples). Por isso, quando há mais de uma arborescência mínima, a partição é a de uma delas, sem regra fixa de desempate (comentário de [Arborescencia.hpp](Arborescencia.hpp)).
- **Entradas inválidas** (`std::invalid_argument`): raiz ou arco fora de `[0, numVertices)`, peso não finito, λ negativo ou não finito, dimensões incoerentes com `numVertices` (com `largura = altura = 0` o grafo é aceito sem grade).

### Testes

Em [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp), os testes de arborescência rodam nas duas versões (`ALGORITMOS`):

| Teste | O que verifica |
| --- | --- |
| `testePesosAssimetricosCinza`, `testePesosAssimetricosCor`, `testeArcosSeguemOGrafoDaImagem` | O peso `d + α·max(0, ΔI)` nos dois modos e os arcos na ordem das arestas |
| `testeContraexemplo` | O exemplo em que Prim e Kruskal falham: custo 5 |
| `testeCicloContraido` | Um ciclo contraído e expandido: custo 11 |
| `testeLacosIgnorados`, `testeRaizSozinha`, `testeInalcancavel` | Laços, raiz sem outros vértices, vértice sem entrada e ciclo em que nada de fora entra |
| `testeCadeiaDeCiclosAninhados` | Cadeia com a raiz e mais 3000 vértices, em que cada contração absorve um só vértice: floresta de contração profunda, expandida sem recursão, e o único ótimo encontrado |
| `testeForcaBruta` | **Força bruta** em 3000 grafos de até 7 vértices (laços, paralelos, pesos inteiros, reais e negativos, com e sem arborescência): existência e custo ótimo |
| `testeTarjanIgualDireto` | As duas versões em 1500 grafos de até 60 vértices e em grafos de imagem assimétricos: mesma existência e mesmo custo |
| `testeSimetricoIgualKruskal`, `testeImagemSimetricaIgualKruskal` | Com pesos simétricos, o custo mínimo é o peso da MST, para qualquer raiz |
| `testeRaizVirtualIgualCousty` | Pesos simétricos sem empate em λ: `segmentarArborescencia` = `zonasQuasePlanas` |
| `testeAssimetriaSeparaOVale`, `testeLambdaExtremos` | O efeito de α e de λ |
| `testeEntradasInvalidas`, `testeNomeParametros`, `testeAppRecusaParametrosInvalidos`, `testeAppGravaSaidas` | Validações, nome das saídas e execução do app |
| `testeDesempenho` | A versão de Tarjan em imagens 100×100 e a direta no seu pior caso |

## Como os métodos se relacionam

Os quatro métodos particionam o mesmo grafo `G = (V, E, w)` (pixels, vizinhança 4 ou 8, peso em [0, 255]); as diferenças de entrada são que a F&H suaviza antes e, em cor, por padrão usa um grafo por canal, e que a arborescência usa a versão direcionada do grafo. A tabela segue a Tabela 1 do relatório, com a arborescência acrescentada:

| | F&H | Cousty et al. | IFT | Arborescência |
| --- | --- | --- | --- | --- |
| Grafo | não direcionado | não direcionado | arcos de `adj` (no programa, os dois sentidos) | direcionado, com raiz virtual |
| Estrutura | MST de cada região | uma MST global | floresta de caminhos ótimos | arborescência geradora mínima |
| Critério | predicado adaptativo | limiar global λ | custo `f_max` (gargalo) | soma mínima, λ por região |
| Parâmetro | escala `k` | nível λ | sementes | λ e α |
| Supervisão | não | não | sim, sementes rotuladas | não |
| Saída | uma partição | hierarquia (cortes e mapa de saliência) | rótulos das sementes, custo e predecessor | uma partição |
| Custo | `O(m log m)` | `O(m log m)` (MST) | `O((n + m) log n)` | `O(E log E)` |

Os quatro produzem uma floresta geradora: na F&H, as arestas de união; no Cousty, a MST sem as arestas acima de λ; na IFT, o mapa de predecessores, com uma árvore por semente; na arborescência, as subárvores penduradas em `r*`.

**MST global × MST de cada região (F&H × Cousty).** Os dois percorrem as arestas na ordem do Kruskal. O Cousty corta **uma** MST global. A F&H aceita ou recusa cada aresta por um predicado que depende das regiões já formadas; pelo Lema 1, as arestas de união formam uma MST **de cada região**, mas a partição, em geral, **não é** um corte da MST global. Exemplo do relatório e de `testeNaoECorteDaMstGlobal` (grade 3×2, vizinhança 4, `k = 30`): A e B são um pixel cada, C é uma região uniforme de 4 pixels; A–C e C–B pesam 10 e A–B pesa 20. Como `Int(C) + k/|C| = 0 + 30/4 = 7,5 < 10`, A–C e C–B são recusadas, e A–B é aceita (`20 ≤ 30`). A MST global contém A–C e C–B e não contém A–B, então `{A, B}` nem é conexa nela. Pelo mesmo motivo, variar `k` não dá uma hierarquia: mudar `k` muda as uniões desde o começo, e nada garante o encaixe. O próprio artigo de Cousty et al. diz que o método de F&H não é hierárquico (Seção 8.2).

**Limiar fixo × predicado adaptativo.** No Cousty, toda aresta da MST com `w ≤ λ` une, em qualquer lugar da imagem. Isso causa **encadeamento**: um caminho de passos pequenos, todos ≤ λ, liga regiões bem diferentes. Nos resultados, no corte mais fino do Cousty a maior região já tem de 98,3% a 99,3% dos pixels nas imagens naturais, contra 3,6% a 16,8% na F&H com `k = 300` ([resultados](../../resultados/README.md#o-que-os-resultados-mostram), item 3). A hierarquia não se perde: o mapa de saliência guarda todos os níveis. No caso extremo os dois coincidem: com `k = 0`, sem suavização e sem tamanho mínimo, a F&H só une arestas de peso 0 e dá o corte λ = 0 (`testeCorrelacaoComCousty`).

**Gargalo (minimax): saliência × IFT com `f_max`.** O gargalo entre dois vértices é o menor valor possível do maior peso de um caminho entre eles:

$$\mathrm{saliência}(\{x, y\}) = \min_{\pi:\, x \leadsto y}\ \max_{e \in \pi} w(e), \qquad C_{\mathrm{IFT}}(t) = \min_{\pi:\, S \leadsto t}\ \max_{e \in \pi} w(e)$$

A saliência é o gargalo entre dois pixels, lido no caminho da MST. A IFT com `f_max` calcula o gargalo de cada pixel até o conjunto de sementes. Se as sementes forem ligadas a uma raiz virtual por arestas de peso 0, `C(t)` é o maior peso no caminho de `t` até a raiz numa **floresta geradora mínima enraizada nas sementes**, e os rótulos das duas florestas só diferem em empates (`testeLigacaoComFlorestaGeradoraMinima`, 800 configurações). É a segmentação por marcadores com floresta geradora mínima da Seção 8.1 de Cousty et al., e o artigo da IFT mostra o watershed como caso particular de `f_max` (Seção 6.2). `f_sum` não tem essa ligação.

**Supervisão por sementes.** A F&H, o Cousty e a arborescência só recebem a imagem e um parâmetro de escala (`k`, λ, ou λ e α); as regiões emergem desse parâmetro. Na IFT, as regiões **são** os rótulos das sementes: o número de regiões é o número de rótulos distintos (2 com objeto e fundo, `L·C` com a grade), e o trabalho do método é decidir a fronteira. A raiz virtual mostra a diferença de outro ângulo: na ligação IFT–MST, a raiz liga-se só às sementes, com peso 0, e as raízes das regiões são impostas; na arborescência, liga-se a todos os pixels, com custo λ, e o próprio algoritmo escolhe onde cada região começa.

**Direcionado × não direcionado.** A F&H e o Cousty dependem de componentes conexos e de uma MST não direcionada; com pesos assimétricos, ou se simetriza o peso (máximo, mínimo ou média dos dois sentidos), ou se troca a MST pela arborescência mínima, que é o que a raiz virtual faz. Com pesos simétricos, a arborescência com raiz virtual reproduz o corte λ de Cousty (a menos de empates em `w = λ`). A IFT aceita arcos diretamente (`testeGrafoDirecionado`), mas a ponte com a MST deixa de valer: a arborescência mínima minimiza a **soma** dos arcos, e não o gargalo. No contraexemplo `r→a (3)`, `r→b (4)`, `b→a (1)`, a IFT a partir de `r` dá `C(a) = 3`, pelo arco `r→a`, enquanto a arborescência mínima pendura `a` em `b`, num caminho `r→b→a` de gargalo 4.

## Onde aprofundar

- [README principal](../../README.md#abordagens): resumo dos métodos, opções da linha de comando e nomes das saídas.
- [src/README.md](../README.md): arquitetura geral do código.
- [src/grafo/README.md](../grafo/README.md): o grafo da imagem, os pesos, `ConjuntosDisjuntos`, `FilaPrioridade`, Kruskal e `GrafoDirecionado`.
- [src/imagem/README.md](../imagem/README.md): gaussiana, mediana e as visualizações (`compactarRotulos`, `coresAleatorias`, `contornos`, mapa de custo).
- [src/app/README.md](../app/README.md): como cada método é chamado, tempos e métricas.
- [testes/README.md](../../testes/README.md): como rodar e ler os testes.
- [scripts/README.md](../../scripts/README.md) e [resultados/README.md](../../resultados/README.md): os experimentos e os números.
- [dados/README.md](../../dados/README.md): imagens, sementes e a validação delas.
- [docs/README.md](../../docs/README.md): índice e guia de estudo.
- Artigos: [Felzenszwalb e Huttenlocher](../../docs/artigos/felzenszwalb-huttenlocher-2004.pdf) (Seções 3 a 5), [Cousty et al.](../../docs/artigos/cousty-najman-kenmochi-guimaraes-2018.pdf) (Seções 3 a 8.1) e [Falcão, Stolfi e Lotufo](../../docs/artigos/falcao-stolfi-lotufo-2004.pdf) (Seções 3 a 6.2).
- Perguntas da entrevista: [F&H](../../docs/perguntas-entrevista.md#felzenszwalb-e-huttenlocher-4), [Cousty](../../docs/perguntas-entrevista.md#cousty-et-al-5), [IFT](../../docs/perguntas-entrevista.md#ift-6), [grafo direcionado](../../docs/perguntas-entrevista.md#grafo-direcionado-7), [correlação](../../docs/perguntas-entrevista.md#correlação-entre-os-métodos-11) e [complexidade](../../docs/perguntas-entrevista.md#complexidade).
