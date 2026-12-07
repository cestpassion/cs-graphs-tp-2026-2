# testes: a suíte de testes

Esta pasta tem um programa de teste por área do código (`teste_<modulo>.cpp`, que pode cobrir mais de um módulo, como o `teste_visualizacao.cpp`, que testa `Visualizacao`, `Filtros` e `Saidas`) e um mini-framework de verificações ([verifica.hpp](verifica.hpp)), sem dependência externa. Cada teste é um executável próprio, com o seu `main`, que chama uma sequência de funções `teste...()` e termina com o código de saída 0 se todas as verificações passaram, ou 1 se alguma falhou. Para começar, leia o [verifica.hpp](verifica.hpp) (50 linhas) e depois um teste curto, como o [teste_grafo.cpp](teste_grafo.cpp). Os testes conferem **propriedades** dos algoritmos (igualdade com força bruta ou com outro algoritmo em grafos pequenos, invariantes, casos de borda, mensagens de erro), e não só a saída de um exemplo.

## O mini-framework: verifica.hpp

O [verifica.hpp](verifica.hpp) define três macros e duas funções:

| Macro ou função              | O que faz                                                                                     |
| ---------------------------- | --------------------------------------------------------------------------------------------- |
| `VERIFICA(cond)`             | Falha se `cond` for falsa; imprime `arquivo:linha: falhou: cond`                              |
| `VERIFICA_IGUAL(a, b)`       | Falha se `!(a == b)`; imprime as duas expressões e os dois valores                            |
| `VERIFICA_PERTO(a, b, eps)`  | Converte `a` e `b` para `double` e falha se a diferença absoluta passa de `eps`               |
| `falhasVerifica()`           | Contador global de falhas (uma variável `static` dentro de uma função `inline`)               |
| `resultadoVerifica()`        | Imprime o resumo e devolve o código de saída: 0 sem falhas, 1 com alguma                      |

Como funcionam:

- Uma falha **não interrompe** o teste: a macro escreve a mensagem em `std::cerr`, incrementa `falhasVerifica()` e o programa segue. Assim uma execução mostra todas as verificações que falharam, e não só a primeira.
- Cada macro avalia os seus argumentos **uma vez só** (guarda `a` e `b` em `verificaA` e `verificaB`), então uma expressão com efeito colateral não roda duas vezes.
- As macros ficam dentro de `do { ... } while (0)`, para se comportarem como uma instrução comum depois de um `if` sem chaves.
- No fim do `main`, `return resultadoVerifica();` imprime `Todos os testes passaram` ou `N verificacao(oes) falhou(aram)` (os dois em `std::cout`) e devolve 0 ou 1. É esse código que o `make` e o CI leem.
- `VERIFICA_IGUAL` imprime os valores com `<<`. Para tipos sem `operator<<`, como `Rotulos` (`std::vector<int>`), os testes usam `VERIFICA(a == b)`, por exemplo `VERIFICA((felzenszwalb(g, 4, 1) == Rotulos{0, 0, 1, 1}))`. Os parênteses extras evitam que a vírgula dentro das chaves seja lida como separador de argumentos da macro.

Para exceções não há macro: cada teste que precisa define um auxiliar local, `lancaInvalido` (em `teste_grafo`, `teste_visualizacao`, `teste_felzenszwalb` e `teste_cousty`) ou `lancaArgumentoInvalido` (em `teste_arborescencia`), verdadeiro se a chamada lança `std::invalid_argument`, e `lancaErro` (em `teste_visualizacao` e `teste_cousty`, para `std::runtime_error`). O [teste_ift.cpp](teste_ift.cpp) usa um lambda `lanca` dentro de `testeEntradasInvalidasDaIFT` e, nos outros pontos, blocos `try`/`catch` escritos no próprio teste. O `lancaInvalido` de [teste_grafo.cpp](teste_grafo.cpp) também confere um trecho da mensagem, e captura qualquer outra exceção para que ela vire uma falha em vez de abortar o programa.

## Como rodar

Sempre a partir da raiz do repositório: os testes gravam arquivos temporários em caminhos relativos como `build/tmp_teste/` e os apagam no fim.

```bash
make testes                        # compila e roda os 9 testes
make teste-grafo                   # compila e roda só testes/teste_grafo.cpp
make testes FLAGS_EXTRA=-Werror    # como o CI: qualquer warning vira erro
make limpar                        # apaga build/
```

Os alvos individuais são `teste-imagem`, `teste-grafo`, `teste-estruturas`, `teste-visualizacao`, `teste-felzenszwalb`, `teste-cousty`, `teste-ift`, `teste-opcoes` e `teste-arborescencia`. O [Makefile](../Makefile) os gera a partir da lista `TESTES` com `patsubst testes/teste_%.cpp,teste-%`: o arquivo `testes/teste_<modulo>.cpp` vira o executável `build/teste_<modulo>` e o alvo `teste-<modulo>`.

No Windows, use `mingw32-make` no lugar de `make` (`mingw32-make testes`, `mingw32-make teste-grafo`). O Makefile detecta `OS=Windows_NT` e então roda as receitas no `cmd.exe`, acrescenta `.exe`, liga os executáveis com `-static` (para não depender das DLLs do MinGW) e troca `/` por `\` no caminho do executável. O ambiente pedido está no [README principal](../README.md#ambiente).

Detalhes do Makefile que importam para os testes:

- `make testes` chama `$(MAKE) -k` com todos os alvos `teste-*`. Com `-k`, um teste que falha não impede os outros de rodarem, e o `make` termina com erro no fim se algum falhou.
- Cada teste é compilado por um único `g++` com o seu `.cpp` e todos os `.cpp` de `FONTES`, sem arquivos `.o`. O executável depende também de todos os cabeçalhos (`src/*/*.hpp`, `testes/*.hpp`, `stb/*.h`): qualquer mudança recompila o teste inteiro.
- `FLAGS_EXTRA` soma flags a `-std=c++17 -Wall -Wextra -O2` sem substituí-las. A pasta `stb/` entra com `-isystem`, então os warnings das bibliotecas de imagem não contam.

### Quais fontes cada teste liga

`FONTES` tem tudo o que não é linha de comando: `src/imagem/` (`Imagem.cpp`, `Filtros.cpp`, `Visualizacao.cpp`), `src/grafo/` (os cinco `.cpp`), `src/segmentacao/` (os quatro `.cpp`) e `src/app/Saidas.cpp`. Todo teste liga `FONTES`. O `src/app/main.cpp` nunca entra, porque cada teste tem o seu `main`. Os testes que exercitam uma parte da linha de comando declaram no Makefile um pré-requisito extra:

```mermaid
flowchart LR
    F["FONTES: imagem, grafo, segmentacao e Saidas.cpp"]
    F --> TI["teste_imagem"]
    F --> TG["teste_grafo"]
    F --> TE["teste_estruturas"]
    F --> TV["teste_visualizacao"]
    F --> TFH["teste_felzenszwalb"]
    F --> TC["teste_cousty"]
    F --> TIFT["teste_ift"]
    F --> TO["teste_opcoes"]
    F --> TA["teste_arborescencia"]
    AFH["src/app/AppFH.cpp"] --> TFH
    AC["src/app/AppCousty.cpp"] --> TC
    AI["src/app/AppIFT.cpp"] --> TIFT
    OP["src/app/Opcoes.cpp"] --> TO
    AA["src/app/AppArborescencia.cpp"] --> TA
```

## O que o CI faz

O [.github/workflows/ci.yml](../.github/workflows/ci.yml) roda a cada push em `main` e `develop` e a cada pull request para esses dois branches, numa máquina `ubuntu-latest`, com permissão só de leitura. Os passos são:

1. baixar o código (`actions/checkout@v5`);
2. mostrar a versão do compilador (`g++ --version`);
3. compilar o programa com `make FLAGS_EXTRA=-Werror`;
4. rodar os testes com `make testes FLAGS_EXTRA=-Werror`.

Um warning em qualquer arquivo ou uma verificação que falha deixa o CI vermelho. O CI não roda `make experimentos`, não confere a formatação com `clang-format` e não compila o relatório.

## Saída real

Trecho de `make testes FLAGS_EXTRA=-Werror` num contêiner Ubuntu com g++ 13, numa cópia do repositório. As linhas de `g++` foram encurtadas com `...` (cada uma lista todos os `.cpp` de `FONTES`). Os tempos variam de máquina para máquina.

```text
make --no-print-directory -k teste-imagem teste-grafo teste-estruturas teste-visualizacao teste-felzenszwalb teste-cousty teste-ift teste-opcoes teste-arborescencia
mkdir -p build
g++ -Isrc -isystem stb -std=c++17 -Wall -Wextra -O2 -Werror testes/teste_imagem.cpp src/imagem/Imagem.cpp ... -o build/teste_imagem
./build/teste_imagem
Todos os testes passaram
...
./build/teste_estruturas
Desempenho do Kruskal (800x600, vizinhanca 8, 1915802 arestas): 1521 ms (limite: 2000 ms)
Todos os testes passaram
...
./build/teste_felzenszwalb
F&H 800x600, vizinhanca 8, canais: 2.37756 s, 9321 regioes
F&H 800x600, vizinhanca 8, rgb: 1.32872 s, 7795 regioes
Todos os testes passaram
...
./build/teste_ift
...
  imagens 0..3: 200 configuracoes, 3133 pixels, 171 rotulos diferentes
  imagens 0..255: 200 configuracoes, 3281 pixels, 5 rotulos diferentes
  grafos quaisquer: 400 configuracoes, 2381 pixels, 22 rotulos diferentes
Ligacao com a MST: 800 configuracoes, 8795 pixels, 198 rotulos diferentes (todos em empates de custo)
...
Todos os testes passaram
...
./build/teste_arborescencia
Arborescencia (Tarjan) 100x100 ruido, vizinhanca 8, alfa 1.000, lambda 60.000 (88804 arcos com a raiz virtual): 0.004 s, 4984 regioes
Arborescencia (Tarjan) 100x100 ruido, vizinhanca 8, alfa 5.000, lambda 5000.000 (88804 arcos com a raiz virtual): 0.022 s, 1 regioes
Arborescencia (Tarjan) 100x100 plana, vizinhanca 8, alfa 0.000, lambda 60.000 (88804 arcos com a raiz virtual): 0.006 s, 1 regioes
Arborescencia (direta) 40x40 plana, vizinhanca 8, lambda 60: 0.113 s
Todos os testes passaram
```

O `teste_ift` também imprime as linhas de resumo do app (`Imagem duas (40x20, ...)`, `Sementes: ...`, `Saidas em: build/tmp_teste_ift_...`), porque chama `executarIFT` sem desviar o `std::cout`.

## Como os dados de teste são gerados

Nenhum teste lê arquivos de [dados/](../dados/README.md): todas as imagens e grafos são montados em memória. Quando um teste passa um caminho como `"dados/imagens/flor.png"` para `Opcoes::imagem`, é só para formar o nome das saídas. Os tipos de dados são:

- **Exemplos feitos à mão**, de 1 a 9 vértices, com o resultado calculado no comentário (por exemplo, o caminho `0 −1− 1 −10− 2 −1− 3` da F&H).
- **Imagens sintéticas pequenas**: constante, duas metades, degradê, xadrez, um pixel de ruído impulsivo, blocos 8×8 com ruído.
- **Grafos e imagens aleatórios com semente fixa**: sempre `std::mt19937` com uma semente literal (`12345`, `2026`, `1977`, `4321`, `55`, `7`...), para que toda execução gere os mesmos casos e uma falha seja reproduzível. Os pesos costumam ser inteiros pequenos (0 a 9, ou 0 a 3) de propósito, para haver muitos empates, que é onde os algoritmos de MST e de floresta costumam errar.
- **Instâncias grandes**: as grades 800×600 e 100×100 dos testes de desempenho; casos extremos de estrutura, que não medem tempo ($2^{20}$ elementos em `testeConjuntosDisjuntosArvoreMaisFunda`, cadeia de 3001 vértices em `testeCadeiaDeCiclosAninhados`); e a imagem 512×512 de `testeMarcadoresDasSementes`, grande o bastante para o raio dos marcadores passar do mínimo.

O [teste_ift.cpp](teste_ift.cpp) embaralha as sementes com um Fisher-Yates próprio em vez de `std::shuffle`: o padrão C++ fixa a sequência do `mt19937`, mas não o algoritmo de `std::shuffle`, e assim as configurações (e a contagem impressa) são as mesmas em qualquer biblioteca padrão. O [teste_arborescencia.cpp](teste_arborescencia.cpp) usa `std::shuffle` só para embaralhar pesos distintos, e ali a propriedade verificada vale para qualquer ordem.

## teste_imagem.cpp

Testa a estrutura `Imagem` ([src/imagem/Imagem.cpp](../src/imagem/Imagem.cpp)): luminância, acesso a pixels, leitura e gravação de PNG.

- `testeLuminancia` e `testeLuminanciaEmpates`: `Imagem::emCinza` dá a luminância `0,299R + 0,587G + 0,114B` arredondada para o inteiro mais próximo, com empates (valores terminados em ,5) sempre para cima. Os três pixels do segundo teste têm luminância exata 28,5, 22,5 e 12,5; os dois últimos foram escolhidos porque em `double` a conta dá 22,4999... e 12,4999...: uma implementação em ponto flutuante arredondaria para baixo. O código evita isso com aritmética inteira em milésimos (`Imagem::emCinza`).
- `testeValorEDefinir`: `valor` e `definir` acessam o byte `(y·largura + x)·canais + c`.
- `testarSalvarECarregar`: gravar e reler um PNG 3×2 devolve os mesmos bytes e dimensões.
- `testeSalvarRecusaDadosIncoerentes`: `salvar` recusa dados com um byte a menos ou a mais que `largura × altura × canais`, sem criar o arquivo.
- `testeSalvarFalhaNaGravacao`: `salvar` devolve falso quando a pasta-pai é um arquivo, quando o destino é uma pasta e, no Linux, ao gravar em `/dev/full` (que aceita a abertura e recusa a escrita, como um disco cheio).
- `testeRgbaViraTresCanais`: um PNG RGBA, gravado com `stbi_write_png`, é lido com 3 canais e o alfa é descartado.

## teste_grafo.cpp

Testa a construção do grafo da imagem ([src/grafo/GrafoImagem.cpp](../src/grafo/GrafoImagem.cpp)): `construirGrafo`, `pesoCinza`, `pesoCor` e `listaAdjacencia`.

- `testeContagemEEstrutura`: em grades de 1×1 a 16×9, nas vizinhanças 4 e 8, o número de arestas é exatamente $(L-1)A + L(A-1)$, mais $2(L-1)(A-1)$ diagonais na vizinhança 8. O grafo é **simples** (sem laços, sem pares repetidos, sem vértice fora da imagem) e toda aresta liga pixels vizinhos de fato (distância de Manhattan 1, ou de Chebyshev 1 na vizinhança 8): nenhuma aresta passa do fim de uma linha para o começo da seguinte.
- `testeCasosPequenos`: imagens 0×0 e 1×1 não têm arestas; 1×N e N×1 são caminhos, sem diagonais.
- `testePesos`: o peso cinza é `|p − q|`; o de cor é `‖p − q‖ / √3`, de 0 a 255. Entre dois pixels cinza, o peso de cor é **exatamente** igual ao de cinza para as 256 diferenças possíveis (comparação com `!=`, sem tolerância), para que um corte em λ inteiro dê o mesmo resultado nos dois modos.
- `testeGrafoDeImagem`: os pesos das arestas vêm dos pixels certos, em cinza e em cor.
- `testeEntradasInvalidas`: dimensões negativas, número de canais diferente de 1 e 3, dados com tamanho errado e vizinhança fora de {4, 8} lançam `std::invalid_argument` com a mensagem certa. Com vários erros ao mesmo tempo, o primeiro acusado segue a ordem documentada no cabeçalho (dimensões, vizinhança, canais, dados).
- `testeListaAdjacencia`: a soma dos graus é $2|E|$, cada aresta aparece nos dois sentidos com o mesmo peso, um pixel interno tem grau 4 ou 8 e um canto tem grau 2 ou 3.

## teste_estruturas.cpp

Testa as estruturas compartilhadas de [src/grafo/](../src/grafo/README.md): `ConjuntosDisjuntos`, `FilaPrioridade` e `kruskal`.

**Conjuntos disjuntos** ([ConjuntosDisjuntos.cpp](../src/grafo/ConjuntosDisjuntos.cpp)):

- `testeConjuntosDisjuntos`: `numConjuntos` cai de um em um a cada união de conjuntos diferentes, `tamanho` acompanha as uniões, e unir dois elementos já juntos não muda nada.
- `testeConjuntosDisjuntosUniaoPorTamanho`: o conjunto menor entra embaixo da raiz do maior, esteja ele no primeiro ou no segundo argumento de `unir`.
- `testeConjuntosDisjuntosArvoreMaisFunda`: monta o pior caso da união por tamanho, a árvore binomial com $2^{20}$ elementos e profundidade 20 (blocos vizinhos de mesmo tamanho unidos rodada a rodada), e confere que todos os elementos chegam à mesma raiz. Com união por tamanho, um elemento só desce um nível quando o tamanho do seu conjunto pelo menos dobra, então a profundidade nunca passa de $\log_2 n$.

**Fila de prioridade** ([FilaPrioridade.cpp](../src/grafo/FilaPrioridade.cpp)):

- `testeFilaOrdemCrescente`: os custos saem em ordem não decrescente.
- `testeFilaEmpateFifo`: no empate de custo, sai primeiro quem entrou antes. A IFT depende disso.
- `testeFilaIgnoraEntradasDesatualizadas`: não há *decrease-key*; quando um vértice melhora, é reinserido, e `extrair` descarta a entrada antiga (comparando com `custoAtual`). Quando só restam entradas velhas, devolve o vértice −1.

**Kruskal** ([Kruskal.cpp](../src/grafo/Kruskal.cpp)):

- `testeKruskalExemploManual`: grafo de 5 vértices com peso total calculado à mão (11), $n - 1$ arestas, em ordem de peso não decrescente.
- `testeKruskalContraPrim`: em 300 grafos aleatórios (semente 12345, de 2 a 40 vértices, pesos de 0 a 9), metade garantidamente conexos (um caminho 0-1-2-... mais arestas extras) e metade possivelmente desconexos, o peso total do Kruskal é igual ao de um **Prim** escrito no próprio teste (`pesoTotalPrim`, que usa a `FilaPrioridade` e recomeça em cada componente). Dois algoritmos independentes dando o mesmo peso é a verificação central da MST.
- `testeKruskalNaoAlteraEntrada`: o grafo recebido não muda (convenção do `const&`).
- `testeKruskalGrafoDesconexo`: num grafo desconexo sai a floresta geradora mínima.
- `testeKruskalDesempateEstavel`: com todos os pesos iguais, as arestas aceitas seguem a ordem original. O Kruskal usa `std::stable_sort`, então a MST escolhida entre várias de mesmo peso é a mesma em qualquer compilador.
- `testeKruskalImagemConstante`: numa imagem 20×15 constante, a MST tem $n - 1$ arestas, todas de peso 0.
- `testeKruskalDesempenho`: a MST de uma grade 800×600 na vizinhança 8 (cerca de 1,9 milhão de arestas, pesos aleatórios com semente 777) precisa sair em menos de 2 s. O tempo e o limite são impressos, para acompanhar a folga no log.

## teste_visualizacao.cpp

Testa as saídas visuais e os arquivos gravados: [Visualizacao.cpp](../src/imagem/Visualizacao.cpp), [Filtros.cpp](../src/imagem/Filtros.cpp) e [Saidas.cpp](../src/app/Saidas.cpp).

- `testeTextoNumero`: `textoNumero` escreve números para nomes de arquivo sem notação científica e sem zeros sobrando (`0.1 + 0.2` vira `0.3`, `1e9` vira `1000000000`, `-0.0` vira `0`) e recusa infinito e NaN.
- `testeCaminhoSaida`: `caminhoSaida` monta `<saida>/<imagem>/<metodo>/<cinza|cor>/<parametros>_<tipo>.png` e recusa parâmetros ou tipo vazios ou com `_`, `/` ou `\`, que quebrariam a convenção de nomes. O formato está no [README principal](../README.md#resultados).
- `testeGaussianaIdentidade`: `suavizacaoGaussiana` com σ ≤ 0 devolve cópia exata; σ > 0 altera uma imagem não constante; σ NaN, infinito ou absurdo (1e4) lança exceção.
- No próprio `main`: a gaussiana não altera uma imagem constante; `filtroMediana3x3` apaga um pixel de ruído impulsivo; `compactarRotulos` renumera os rótulos para 0..R−1 na ordem de aparição; `contarRegioes` conta as regiões; `contornos` marca só os pixels cujo vizinho da direita ou de baixo tem outro rótulo (em branco ou preto, o que contrastar com o pixel; aqui, branco sobre o cinza 42); `corMedia` de uma imagem constante é a própria imagem; `coresAleatorias` é determinística.
- `testeEmRgb`: `emRgb` repete o cinza nos três canais, copia o RGB e recusa 2 canais.
- `testeMapaEmCinza`: `mapaEmCinza` normaliza os valores finitos por mínimo e máximo, pinta +inf de branco e −inf e NaN de preto, não divide por zero num mapa constante e não estoura com amplitude maior que o maior `double` (−1e308 a 1e308).
- `testeCoresDistintas`: as cores de 10 rótulos ficam a pelo menos 40 de distância em RGB umas das outras, são as mesmas para a mesma semente e mudam com outra semente.
- `testeMarcadoresDasSementes`: `raioDasSementes` é o menor lado da imagem dividido por 100, com mínimo 2 (2, 5 e 3 em 9×1, 512×512 e 1000×300); `desenharSementes` pinta um disco com a cor do rótulo (borda inclusive), um anel preto ou branco de 1 pixel em volta e nada além. Com duas sementes vizinhas de rótulos diferentes, cada pixel-semente fica com a cor do seu rótulo, em qualquer ordem das sementes.
- `testeMedicao`: `registrarMedicao` grava o cabeçalho uma vez, põe aspas nos campos de texto (o nome `a,b` não quebra o CSV), escreve tempos em notação fixa com 3 casas e lança `std::runtime_error` se o arquivo não abre (é uma pasta) ou se a gravação falha (`/dev/full`, só no Linux).

## teste_felzenszwalb.cpp

Testa o método de Felzenszwalb e Huttenlocher ([src/segmentacao/Felzenszwalb.cpp](../src/segmentacao/Felzenszwalb.cpp): `felzenszwalb` e `segmentarFH`) e o nome das saídas do app ([AppFH.cpp](../src/app/AppFH.cpp): `textoParametrosFH`).

- `testePredicado`: exemplos de 4 vértices em que o resultado sai do predicado $D(C_1, C_2)$ calculado à mão. Confere que `k` maior junta mais, que `MInt` usa o **mínimo dos dois componentes** (um pixel sozinho fica separado mesmo que o seu próprio limiar aceitasse a aresta) e que a passada de tamanho mínimo une quando **algum** dos lados é pequeno.
- `testeNaoECorteDaMstGlobal`: numa grade 3×2 com `k = 30`, a F&H une os pixels 0 e 1 pela aresta 0–1, que **não** está na MST global (o Kruskal liga 0 e 1 por dentro da outra região). Logo, a partição da F&H em geral não é um corte da MST da imagem inteira, diferente do método de Cousty.
- `testeConstante` e `testeDuasMetades`: imagem constante dá 1 região; duas metades (0 e 255) dão exatamente 2, com a divisa no lugar certo, em cinza e cor, nas estratégias `canais` e `rgb` e nas vizinhanças 4 e 8.
- `testeSoUmCanalMuda`: na estratégia `canais`, uma borda em um único canal (R, G ou B) basta para separar as metades.
- `testeCanaisMesmaTriplaDistante`: imagem 9×5 em que duas regiões, L e R, recebem os mesmos rótulos nos três canais mas não se tocam. A interseção dos canais as mantém separadas, e toda região resultante é conexa. É o caso que uma interseção feita só pela tripla de rótulos erraria.
- `testePropriedadesGerais`: em imagens aleatórias 64×48 (blocos 8×8 com ruído, sementes `2026 + canais`), em todas as combinações de canais, estratégia e vizinhança: um rótulo por pixel, mais de uma região, rótulos contíguos de 0 a R−1, nenhuma região menor que o tamanho mínimo e **toda região é um único componente conexo** do grafo (verificado por busca em largura).
- `testeGrafoNaoMuda`: `felzenszwalb` não altera o grafo recebido.
- `testeCorrelacaoComCousty`: com `k = 0` e tamanho mínimo 1, o limiar é sempre 0 e o resultado são as zonas planas; o teste confere a igualdade com uma busca em largura pelas arestas de peso 0 e com `zonasQuasePlanas(kruskal(g), 0)` do método de Cousty.
- `testeParametrosInvalidos`: `k` negativo, tamanho mínimo 0 e σ negativo lançam `std::invalid_argument`.
- `testeNomeParametros`: `textoParametrosFH` gera `k300-min20-s0.8-canais-v8` com os padrões, omite a estratégia de cor quando a imagem tem 1 canal e acrescenta `-mediana`.
- `tempo800x600`: só imprime o tempo e o número de regiões numa imagem 800×600 nas duas estratégias; não há limite verificado.

## teste_cousty.cpp

Testa a hierarquia de quasi-flat zones e o mapa de saliência ([src/segmentacao/Cousty.cpp](../src/segmentacao/Cousty.cpp)) e a parte do app que grava cortes, curva e saliência ([AppCousty.cpp](../src/app/AppCousty.cpp)).

- `testeExemploAMao`: no caminho `0 —1— 1 —5— 2`, confere campo a campo a árvore de partições (`arvoreDeParticoes`: vetor `pai` e `altitude`), os cortes de `zonasQuasePlanas` em λ = 0, 1, 4,9 e 5, o mapa de saliência e os bytes da `imagemSaliencia` (escala $255\sqrt{s/s_{max}}$).
- `testeImagemSalienciaExtremos`: saliência toda 0 dá figura preta sem divisão por zero; +inf vira branco e não entra no máximo.
- `testeSalienciaMenorQueOPeso`: um quadrado 2×2 em que a aresta `{0, 2}` pesa 9 mas tem saliência 3, o maior peso do caminho entre 0 e 2 na MST.
- `testeImagemUnitaria`: imagem 1×1 (árvore de uma folha, mapa vazio).
- `testeTamanhosInvalidos`: `mapaSaliencia` recusa uma árvore de outra imagem, vazia, com campos de tamanhos diferentes ou com `pai` fora da ordem (laço, pai antes do filho, pai além do fim); aceita a floresta de um grafo desconexo e dá saliência +inf entre componentes; `imagemSaliencia` recusa um mapa com tamanho diferente do número de arestas.
- `testeCurvaRegioes`: `curvaRegioes` (contagem por busca binária nos pesos ordenados da MST) bate com `numRegioes` e com o número de rótulos de `zonasQuasePlanas` para λ fora de ordem, repetidos e não inteiros; não depende da ordem das arestas; é não crescente em λ e termina em 1 região em λ = 255. Preto ao lado de branco, em cor, dá exatamente 1 região em λ = 255.
- `testeNomeParametros`: `textoParametrosCousty`, `textoParametrosHierarquia` e `parametrosDosLambdas`, que recusa λ repetidos ou que o nome do arquivo não representaria exatamente (mais de 6 casas decimais, mais de 20 caracteres).
- `testeCurvaCsv`: `lambdasDaCurva` é 0..255; `registrarCurva` grava o cabeçalho uma vez, recusa vetores de tamanhos diferentes antes de criar o arquivo e não mistura colunas com `registrarMedicao` no mesmo arquivo, nas duas ordens.
- `testeExecutarCousty`: roda `executarCousty` numa imagem 7×5 com `--mediana`, `--metricas` e `--curva` e confere que existem as três figuras por λ e o mapa de saliência, que a figura `media` usa a imagem **sem** o filtro e os rótulos da imagem **com** o filtro, e que o CSV de métricas e a curva (257 linhas) têm os valores esperados. Com λ repetido, devolve 1, imprime `lambda repetido` e não grava nada.
- `testePropriedadesAleatorias`: o teste principal. Em 40 grafos aleatórios (sementes 1 a 20, vizinhanças 4 e 8, pesos inteiros de 0 a 9) e 13 valores de λ:
  - a árvore de partições tem $2n - 1$ nós, uma única raiz, e a altitude não decresce do filho para o pai;
  - **MST e quasi-flat zones**: o corte λ da MST é igual aos componentes do grafo **inteiro** restrito a $w \le \lambda$, achados por busca em largura sem usar a MST (Teorema 4 do artigo);
  - `numRegioes` bate com o número de rótulos;
  - dois extremos de uma aresta estão na mesma região do corte λ se e somente se a saliência da aresta é $\le \lambda$;
  - **encaixe**: cada região do corte $\lambda_1$ cabe numa única região do corte $\lambda_2 > \lambda_1$ (é uma hierarquia);
  - $\Psi(w) \le w$ em toda aresta e $\Psi$ é idempotente, isto é, a saliência do mapa de saliência é ele mesmo (Propriedade 3 do artigo, citada nos comentários do teste);
  - saliência = peso nas arestas da MST.

## teste_ift.cpp

Testa a Image Foresting Transform ([src/segmentacao/IFT.cpp](../src/segmentacao/IFT.cpp): `ift`, `lerSementes`, `sementesEmGrade`) e o app ([AppIFT.cpp](../src/app/AppIFT.cpp): `executarIFT`, `textoParametrosIFT`).

- `testeInicializacaoDasSementes`, `testeSegmentacaoDeDuasRegioes`: semente com custo 0, sem predecessor e com o próprio rótulo; duas regiões separadas por uma borda forte.
- `testePredecessoresEPropriedadeDosCustos`: seguindo o predecessor a partir de qualquer pixel chega-se a uma semente em menos de $n$ passos (não há ciclo), o custo não aumenta no caminho para a raiz e o rótulo é o da semente raiz.
- `testeCustosContraReferenciaMinimax`: os custos $f_{max}$ batem com uma **força bruta** que enumera todos os caminhos simples (`custosMinimaxReferencia`) e minimiza o maior peso, independente da fila e do relaxamento. Um vértice isolado fica com custo +inf.
- `testeCustoSomaDijkstra`: com `FuncaoCustoIFT::Soma` a IFT é um Dijkstra (custos 0, 3, 4, 5); com `Maximo` (o padrão) os custos são 0, 3, 3, 3, e os predecessores diferem.
- `testeSementesDuplicadas`: a mesma semente repetida é aceita; o mesmo pixel com rótulos diferentes lança exceção.
- `testeLeituraCsv`: `lerSementes` aceita o CSV `x,y,rotulo`, com BOM UTF-8, `\r\n` e linhas em branco no fim, e descarta linhas repetidas. Para 14 CSVs inválidos confere o trecho da mensagem: cabeçalho errado, arquivo vazio, nenhuma semente, linha em branco no meio, valores inválidos, colunas a mais ou separador errado, semente fora da imagem, rótulo negativo e sementes conflitantes. Nos erros de uma linha específica (linha em branco no meio, valores inválidos, linha mal formatada, semente fora da imagem, rótulo negativo), o trecho conferido inclui o número da linha, como `Valores invalidos na linha 2`.
- `testeEntradasInvalidasDaIFT`: peso negativo ou NaN (mesmo num arco inalcançável), vizinho fora do grafo, rótulo negativo, semente fora da grade, nenhuma semente e largura incoerente lançam `std::invalid_argument`. Peso +inf equivale a não haver o arco.
- `testeSementesEmGrade`: a grade 2×2 numa imagem 5×4 põe as sementes no centro das células, com posições e rótulos distintos; grades impossíveis lançam exceção.
- `testeTextoParametrosIFT`: nomes `grade3x3-v8-fmax`, `grade2x5-v4-fsum-mediana` e, com CSV, o nome do arquivo com `_` trocado por `-`.
- `testeSaidasDoModoCinza`: no modo cinza, as cinco saídas têm 3 canais e são desenhadas sobre a imagem em cinza, não sobre a original colorida.
- `testeSementesDistintasComMesmoRotulo`: várias sementes de mesmo rótulo são raízes de árvores diferentes que formam uma só região.
- `testeDesempateFifoNoPlato`: num platô (todos os pesos 0) as sementes avançam alternadamente e o pixel equidistante fica com a semente inserida primeiro; trocar a ordem das sementes troca o dono desse pixel.
- `testeLigacaoComFlorestaGeradoraMinima`: o teste de correlação com a MST. Liga as sementes a uma raiz virtual por arestas de peso 0, roda o `kruskal` e compara. Em 800 configurações (semente 2026: 400 imagens pequenas aleatórias, em cinza e cor, vizinhanças 4 e 8, valores 0..3 ou 0..255, e 400 grafos quaisquer, às vezes desconexos), em **todo** pixel: o custo da IFT é o gargalo do caminho até a raiz na floresta geradora mínima; o caminho de predecessores termina numa semente do rótulo certo e custa exatamente o custo do pixel; e, quando os rótulos das duas florestas diferem, os dois rótulos alcançam o pixel com o mesmo custo (é um empate). O resumo é impresso (ver [Saída real](#saída-real)).
- `testeGrafoDirecionado`: com lista de adjacência não simétrica, a IFT usa só os arcos de saída; em 200 grafos direcionados aleatórios (semente 7), os custos batem com a força bruta.
- `testeSaidasSeparadasPorFuncaoDeCusto`: `--custo max` e `--custo soma` gravam em arquivos diferentes, a segunda execução não sobrescreve a primeira e, num degradê, os mapas de custo diferem como esperado.
- `testeVisualizacoesSemMediana`: com `--mediana`, o filtro entra só no grafo; a figura `media` usa a imagem recebida (o pixel de ruído puxa a média para cima de 100).

## teste_opcoes.cpp

Testa a leitura da linha de comando ([src/app/Opcoes.cpp](../src/app/Opcoes.cpp): `interpretarOpcoes`). Monta um `argv` a partir de um vetor de `std::string` e cria arquivos de fixture em `build/` para que a verificação "a imagem existe e é um arquivo" passe.

- `testeOpcaoCustoIFT`: `--custo` tem padrão `max`, aceita `max` e `soma`, recusa outro valor e recusa a opção em outro método.
- `testeValidacoes`: aceita `--k 2.5 --sigma 0.8 --vizinhanca 4`; recusa `--vizinhanca 04`, `--k 0x10` (só decimais) e `--tam-min 0`, e nos dois últimos confere o nome da opção na mensagem; recusa `--mediana` e `--metricas` no `copia`; recusa uma pasta no lugar da imagem (`Nao e um arquivo`) ou das sementes (`Sementes nao sao um arquivo`).

As opções em si estão descritas em [src/app/README.md](../src/app/README.md).

## teste_arborescencia.cpp

Testa o grafo direcionado ([src/grafo/GrafoDirecionado.cpp](../src/grafo/GrafoDirecionado.cpp): `construirGrafoDirecionado`), a arborescência geradora mínima ([src/segmentacao/Arborescencia.cpp](../src/segmentacao/Arborescencia.cpp): `chuLiuEdmonds`, `chuLiuEdmondsTarjan`, `segmentarArborescencia`) e o app ([AppArborescencia.cpp](../src/app/AppArborescencia.cpp)). As duas versões de Chu-Liu/Edmonds, a direta e a de Tarjan, ficam no arranjo de ponteiros de função `ALGORITMOS` e passam pelos mesmos testes.

O auxiliar `verificarArborescencia` confere a **validade** de qualquer resposta: `pai[raiz] = −1`, cada outro vértice tem como pai a origem de um arco real que entra nele, todos chegam à raiz subindo pelos pais (sem ciclo) e o custo é a soma desses arcos. `custoForcaBruta` acha o **ótimo** enumerando todas as escolhas de um arco de entrada por vértice (como um odômetro) e descartando as que têm ciclo; é exponencial, por isso só roda até 7 vértices.

**Grafo direcionado da imagem**:

- `testePesosAssimetricosCinza` e `testePesosAssimetricosCor`: o peso é $w(p \to q) = d(p, q) + \alpha \cdot \max(0, I(q) - I(p))$, isto é, subir de intensidade paga a mais; em cor, `d` é o peso de cor e `I` a luminância.
- `testeArcosSeguemOGrafoDaImagem`: em imagens aleatórias, cada aresta de `construirGrafo` vira dois arcos consecutivos; o mais leve pesa `d` e a diferença entre eles é $\alpha |\Delta I|$; com $\alpha = 0$ os dois pesam igual.

**Chu-Liu/Edmonds**:

- `testeContraexemplo`: o grafo em que Prim (7) e Kruskal sem sentido falham; o ótimo é 5.
- `testeCicloContraido`: dois vértices que escolhem um ao outro formam um ciclo, que é contraído e depois expandido.
- `testeLacosIgnorados`, `testeRaizSozinha`: laços (mesmo de peso negativo) são ignorados; a raiz sozinha tem custo 0.
- `testeInalcancavel`: sem arco de entrada num vértice, ou com um ciclo no qual nada de fora entra (só aparece depois da contração), `existe` é falso e `pai` fica vazio.
- `testeCadeiaDeCiclosAninhados`: cadeia com a raiz e mais 3000 vértices em que cada contração absorve um único vértice, e a floresta de contração fica com profundidade 2999. Exercita a expansão nesse caso extremo (o código a faz sem recursão, com uma pilha explícita em `expandir`, em [Arborescencia.cpp](../src/segmentacao/Arborescencia.cpp)) e confere, nas duas versões, que sai o único ótimo, a cadeia 0→1→…→3000, de custo igual ao do arco da raiz.
- `testeForcaBruta`: 3000 grafos aleatórios (semente 2026) de 1 a 7 vértices, com laços, arcos paralelos, pesos inteiros ou reais (inclusive negativos) e às vezes vértices inalcançáveis. As duas versões dão a mesma existência e o **mesmo custo da força bruta**, e a resposta é válida. O teste exige mais de 100 casos com e mais de 100 sem arborescência, para garantir que os dois foram exercitados.
- `testeTarjanIgualDireto`: 1500 grafos aleatórios de até 60 vértices (semente 1977), grandes demais para a força bruta: as duas versões concordam em existência e custo, e as duas respostas são válidas. Repete em grafos de imagem com $\alpha = 2$.
- `testeSimetricoIgualKruskal` e `testeImagemSimetricaIgualKruskal`: com pesos simétricos, a arborescência mínima custa o mesmo que a MST do `kruskal`, para qualquer raiz; em 300 grafos aleatórios (semente 4321) e em imagens com $\alpha = 0$.

**Segmentação com raiz virtual** (`segmentarArborescencia` acrescenta um vértice $r^*$ com um arco de peso λ para cada pixel e roda a versão de Tarjan):

- `testeRaizVirtualIgualCousty`: com pesos simétricos e nenhum igual a λ, a partição é **igual ao corte λ de `zonasQuasePlanas`** do método de Cousty, com os mesmos rótulos. Testado com pesos distintos embaralhados e com pesos inteiros com muitos empates (λ = l + 0,5), em 20 grades e nas duas vizinhanças (semente 55).
- `testeAssimetriaSeparaOVale`: na linha 100, 0, 100 com λ = 150, a versão simétrica dá uma região; com $\alpha = 1$ o vale escuro se junta a um lado e o outro fica separado. É o exemplo de que a assimetria muda o resultado.
- `testeLambdaExtremos`: λ = 0 dá um pixel por região; λ alto dá uma região só.
- `testeEntradasInvalidas`: raiz fora do grafo, grafo vazio ou com arco para vértice inexistente, peso infinito ou NaN, λ negativo ou não finito, `largura × altura` diferente de `numVertices`, α negativo ou não finito, 2 canais e dados incompletos lançam `std::invalid_argument`.
- `testeNomeParametros`: `textoParametrosArborescencia` gera `lambda30-alfa1-v8` com os padrões e recusa valores que o nome não representaria exatamente (α = 1e-7 viraria `alfa0` e sobrescreveria a versão simétrica).
- `testeAppRecusaParametrosInvalidos`: `executarArborescencia` chamado direto, sem `interpretarOpcoes`, devolve 1 com uma mensagem de erro (com `Erro`, em `std::cerr`) para λ ou α inválidos (negativos, não finitos ou que o nome das saídas não representa), antes de gravar qualquer arquivo. Como o seguinte, usa a pasta temporária do sistema.
- `testeAppGravaSaidas`: numa imagem feita para distinguir as opções (xadrez à esquerda, que separa vizinhança 4 de 8, e um pixel claro isolado à direita, que a mediana apaga), confere que o app usa a vizinhança, a mediana e o modo pedidos, grava as três figuras pintadas sobre a imagem sem filtro e acrescenta ao CSV de métricas uma linha por execução. Usa a pasta temporária do sistema (`std::filesystem::temp_directory_path`), não `build/`.
- `testeDesempenho`: a versão de Tarjan resolve imagens 100×100 coloridas, vizinhança 8, em menos de 1 s cada; a versão direta, no seu pior caso (imagem plana, um vértice absorvido por rodada), roda numa 40×40 em menos de 5 s.

## Como acrescentar um teste

**Num arquivo existente**: escreva uma função `void testeAlgo()` dentro do `namespace { }` anônimo, use as macros de [verifica.hpp](verifica.hpp) e chame-a no `main`, antes de `return resultadoVerifica();`. Prefira verificar uma propriedade (comparação com força bruta, invariante, caso de borda) a congelar a saída de um exemplo. Se usar números aleatórios, use `std::mt19937` com uma semente literal.

**Um arquivo novo** para um módulo novo:

1. Crie `testes/teste_<modulo>.cpp` com o esqueleto abaixo.
2. Acrescente `TESTES += testes/teste_<modulo>.cpp` no [Makefile](../Makefile). O alvo `teste-<modulo>` e a inclusão em `make testes` saem automaticamente.
3. Se o teste usar uma fonte de `FONTES_APP` (`Opcoes.cpp` ou um `App<Metodo>.cpp`), declare-a como pré-requisito, junto das outras: `$(BUILD)/teste_<modulo>$(EXE): src/app/<Arquivo>.cpp`.
4. Rode `make teste-<modulo>` e depois `make testes FLAGS_EXTRA=-Werror`, como o CI. Formate com `clang-format -i testes/teste_<modulo>.cpp` (regras em [.clang-format](../.clang-format)).

```cpp
#include <cstddef>

#include "grafo/GrafoImagem.hpp"
#include "verifica.hpp"

namespace {

void testeExemplo() {
    const GrafoImagem g = construirGrafo(3, 2, Vizinhanca::Quatro, [](int, int) { return 1.0; });
    VERIFICA_IGUAL(g.arestas.size(), std::size_t{7});
}

}  // namespace

int main() {
    testeExemplo();
    return resultadoVerifica();
}
```

Arquivos temporários vão para `build/` (ou para a pasta temporária do sistema) e são apagados no fim do teste, para não sujar o repositório. Para testar uma exceção, copie um dos auxiliares `lancaInvalido` dos testes existentes.

## Onde aprofundar

- [README principal](../README.md): visão geral, [convenções](../README.md#convenções), [ambiente](../README.md#ambiente) e [uso](../README.md#uso).
- [src/README.md](../src/README.md): arquitetura geral do código testado; [src/imagem/README.md](../src/imagem/README.md), [src/grafo/README.md](../src/grafo/README.md), [src/segmentacao/README.md](../src/segmentacao/README.md) e [src/app/README.md](../src/app/README.md) para cada módulo.
- [scripts/README.md](../scripts/README.md): os experimentos, que o CI não roda; [resultados/README.md](../resultados/README.md) e [dados/README.md](../dados/README.md).
- [docs/README.md](../docs/README.md): índice e guia de estudo. Os artigos em [docs/artigos/](../docs/artigos/) justificam as propriedades testadas: Felzenszwalb e Huttenlocher (2004) para o predicado e o Lema 1, Cousty et al. (2018) para o Teorema 4 e a Propriedade 3, Falcão, Stolfi e Lotufo (2004) para a IFT e o desempate FIFO.
- [Perguntas da entrevista](../docs/perguntas-entrevista.md): em especial [Programa, Makefile e CI](../docs/perguntas-entrevista.md#programa-makefile-e-ci-1), [Estruturas e MST](../docs/perguntas-entrevista.md#estruturas-e-mst-3), [Felzenszwalb e Huttenlocher](../docs/perguntas-entrevista.md#felzenszwalb-e-huttenlocher-4), [Cousty et al.](../docs/perguntas-entrevista.md#cousty-et-al-5), [IFT](../docs/perguntas-entrevista.md#ift-6), [Grafo direcionado](../docs/perguntas-entrevista.md#grafo-direcionado-7) e [Correlação entre os métodos](../docs/perguntas-entrevista.md#correlação-entre-os-métodos-11), que citam os testes pelo nome.
