# src/imagem: leitura, filtros e visualizações

Esta pasta cuida de tudo o que é pixel e não é grafo: a estrutura `Imagem` com a leitura e a gravação de arquivos ([Imagem.hpp](Imagem.hpp), [Imagem.cpp](Imagem.cpp)), os filtros aplicados antes de montar o grafo ([Filtros.hpp](Filtros.hpp), [Filtros.cpp](Filtros.cpp)) e as figuras que mostram o resultado de uma segmentação ([Visualizacao.hpp](Visualizacao.hpp), [Visualizacao.cpp](Visualizacao.cpp)). Nenhum método de segmentação mora aqui, e nada aqui escreve na tela: os erros voltam por valor de retorno ou por exceção, e quem imprime a mensagem é `src/app`. Para começar, leia [Imagem.hpp](Imagem.hpp), que tem 29 linhas e define o tipo usado por todo o programa; depois os comentários de [Visualizacao.hpp](Visualizacao.hpp), que descrevem cada figura gravada.

## Onde o módulo entra no programa

O fluxo abaixo vale para os quatro métodos de segmentação. As caixas deste módulo são a leitura, a conversão para cinza, a mediana, a gaussiana (só na F&H), as visualizações e a gravação.

```mermaid
flowchart LR
    A["Imagem::carregar - main.cpp"] --> B{"modo cinza?"}
    B -- "sim" --> C["emCinza - main.cpp"]
    B -- "nao" --> D
    C --> D{"--mediana?"}
    D -- "sim" --> E["filtroMediana3x3 - App*.cpp"]
    D -- "nao" --> F
    E --> F["metodo: grafo e segmentacao"]
    F --> G["Rotulos"]
    G --> H["coresAleatorias, corMedia, contornos, mapaEmCinza, desenharSementes"]
    H --> I["Imagem::salvar - PNG RGB"]
```

Dois detalhes do fluxo são decisões de projeto:

- A suavização gaussiana não aparece no fluxo geral porque só a F&H a usa: ela é chamada dentro de `segmentarFH`, em [Felzenszwalb.cpp](../segmentacao/Felzenszwalb.cpp). Cousty, IFT e arborescência não suavizam.
- As visualizações que mostram a imagem (`media`, `contornos`, `sementes`) recebem a imagem lida, já no modo pedido (em cinza no modo cinza), e não a imagem filtrada. Os filtros mudam o grafo, e portanto os rótulos, mas não a figura sobre a qual os rótulos são desenhados. Isso está escrito em cada `App*.cpp` (por exemplo em `executarIFT`, [AppIFT.cpp](../app/AppIFT.cpp)) e é conferido por `testeVisualizacoesSemMediana`, em [teste_ift.cpp](../../testes/teste_ift.cpp).

Dependências: `Imagem` usa só a biblioteca padrão e a stb, e os filtros usam só `Imagem`. [Visualizacao.hpp](Visualizacao.hpp) inclui dois cabeçalhos de tipos de `src/segmentacao`, [Rotulos.hpp](../segmentacao/Rotulos.hpp) (o alias `Rotulos = std::vector<int>`) e [Semente.hpp](../segmentacao/Semente.hpp), mas nenhum algoritmo. Os três `.cpp` da pasta estão na lista `FONTES` do [Makefile](../../Makefile), ligada ao executável e a todos os testes.

## Imagem: a estrutura e o layout dos pixels

`struct Imagem` ([Imagem.hpp](Imagem.hpp)) é um agregado simples:

| Campo | Significado |
| --- | --- |
| `largura`, `altura` | dimensões em pixels |
| `canais` | 1 (cinza) ou 3 (RGB) em toda imagem válida do programa |
| `dados` | `std::vector<std::uint8_t>`, 8 bits por canal |

Os bytes ficam linha a linha, a partir do canto superior esquerdo, com os canais intercalados (`R G B R G B ...`). A posição do canal `c` do pixel `(x, y)` é

$$\text{indice} = (y \cdot \text{largura} + x) \cdot \text{canais} + c,$$

calculada pela função `indice`, no namespace anônimo de [Imagem.cpp](Imagem.cpp). Com `canais = 1`, isso é exatamente a regra pixel → vértice das [convenções](../../README.md#convenções) (`y * largura + x`), e é por isso que os módulos de grafo e as visualizações percorrem `dados` diretamente com o índice do vértice. Esse também é o layout que a `stb_image` devolve e que a `stb_image_write` espera, então não há conversão na entrada nem na saída.

Como é um agregado, os testes montam imagens pequenas direto, por exemplo `Imagem{3, 1, 1, {0, 128, 255}}`.

Métodos:

- `valor(x, y, c)` e `definir(x, y, c, v)` leem e escrevem um canal. Os limites são conferidos por `assert`, que fica ativo no build do projeto porque o [Makefile](../../Makefile) não define `NDEBUG`. Coberto por `testeValorEDefinir` ([teste_imagem.cpp](../../testes/teste_imagem.cpp)), que confere também a posição em `dados`.
- `carregar`, `salvar` e `emCinza`, descritos a seguir.

## Leitura: Imagem::carregar

A leitura usa a `stb_image` e a gravação, a `stb_image_write` (versões em [stb/README.md](../../stb/README.md)), bibliotecas só de cabeçalho; a implementação das duas é incluída uma única vez, em [Imagem.cpp](Imagem.cpp), com `STB_IMAGE_IMPLEMENTATION` e `STB_IMAGE_WRITE_IMPLEMENTATION`. Por isso o teste [teste_imagem.cpp](../../testes/teste_imagem.cpp) pode incluir `stb_image_write.h` sem definir nada: a implementação vem de `Imagem.cpp`, ligado a todos os testes pelo [Makefile](../../Makefile). O projeto usa as bibliotecas apenas para decodificar e codificar arquivos: todo o processamento é código próprio.

`Imagem::carregar(caminho)` faz duas chamadas:

1. `stbi_info` lê só o cabeçalho e informa quantos canais o arquivo tem.
2. `stbi_load` decodifica pedindo `canaisLidos` canais, e a própria biblioteca faz a conversão.

| Canais no arquivo | Canais na `Imagem` | O que acontece |
| --- | --- | --- |
| 1 (cinza) | 1 | copiado |
| 2 (cinza + alfa) | 1 | alfa descartado |
| 3 (RGB) | 3 | copiado |
| 4 (RGBA) | 3 | alfa descartado |

A regra no código é uma linha: `canaisLidos = (canaisOriginais <= 2) ? 1 : 3`. O motivo de consultar o cabeçalho antes é não inflar uma imagem cinza para 3 canais: a `camera`, por exemplo, é lida com 1 canal. O alfa é descartado porque nenhum método o usa e porque a [convenção](../../README.md#convenções) do projeto é que toda imagem tem 1 ou 3 canais; o resto do código pode então supor isso.

Erros: se o arquivo não existe ou não é uma imagem que a `stb_image` reconhece, `carregar` devolve `std::nullopt` (não lança exceção). Quem chama decide a mensagem: o `main` ([main.cpp](../app/main.cpp)) imprime `Erro ao carregar a imagem: <caminho>` e termina com código 1.

Testes: `testarSalvarECarregar` grava e relê uma imagem RGB 3×2 e confere que os bytes voltam iguais; `testeRgbaViraTresCanais` grava um PNG RGBA com a própria `stbi_write_png` e confere que ele é lido com 3 canais e os valores de R e B certos. Os dois estão em [teste_imagem.cpp](../../testes/teste_imagem.cpp).

## Gravação: Imagem::salvar

`salvar(caminho)` sempre grava PNG, qualquer que seja a extensão do caminho (as saídas do programa já terminam em `.png`, ver `caminhoSaida` em [Saidas.cpp](../app/Saidas.cpp)). Os passos, em ordem:

1. Recusa a imagem (devolve `false`) se `largura` ou `altura` não forem positivas, se `canais` não for 1 nem 3, ou se `dados.size()` for diferente de `largura * altura * canais`. Sem essa conferência, a `stb_image_write` leria fora do vetor.
2. Cria as pastas do caminho com `std::filesystem::create_directories`. É isso que permite ao app gravar em `<saida>/<imagem>/<metodo>/<modo>/` sem preparar nada antes.
3. Codifica o PNG **em memória**, com `stbi_write_png_to_func` e o callback `acrescentarBytes`, que acumula os bytes num `std::vector<char>`.
4. Abre o destino com `std::ofstream` (se a abertura falha, devolve `false` sem escrever), escreve o buffer e confere o erro **depois do `close`**, que é quando a falta de espaço em disco pode aparecer.
5. Se a escrita falhou, apaga o arquivo parcial, mas só se ele for um arquivo regular (para não tentar remover um dispositivo como `/dev/full`), e devolve `false`.

Por que não usar direto `stbi_write_png`? Porque ela ignora as falhas de `fwrite` e `fclose` e devolveria sucesso com um PNG truncado no disco. Codificar em memória e escrever com `ofstream` separa as duas coisas: erro de codificação e erro de escrita são ambos detectados.

`salvar` aceita 1 ou 3 canais, mas o programa grava sempre 3: as visualizações já devolvem RGB, e o método `copia` passa a imagem por `emRgb` antes de gravar ([main.cpp](../app/main.cpp)). Por isso até uma entrada cinza sai em RGB. Quem chama `salvar`: o `main` (método `copia`) e os quatro `App*.cpp` (`executarFH`, `executarCousty`, que usa um pequeno invólucro `salvar` no namespace anônimo, `executarIFT` e `executarArborescencia`). Em todos, `false` vira a mensagem `Erro ao salvar imagem: <caminho>` e código de saída 1.

Testes, em [teste_imagem.cpp](../../testes/teste_imagem.cpp):

- `testeSalvarRecusaDadosIncoerentes`: um byte a menos ou a mais em `dados` faz `salvar` falhar sem criar o arquivo.
- `testeSalvarFalhaNaGravacao`: falha quando a "pasta-pai" é um arquivo (`create_directories` falha), quando o destino é uma pasta (a abertura falha) e, no Linux, ao gravar em `/dev/full`, que aceita a abertura e recusa a escrita como um disco cheio.

## Conversão para cinza: Imagem::emCinza

Converte RGB para 1 canal pela luminância das [convenções](../../README.md#convenções), arredondada para o inteiro mais próximo. Se a imagem já tem 1 canal, devolve uma cópia. A conta é feita em inteiros, em milésimos:

$$I = \left\lfloor \frac{299\,R + 587\,G + 114\,B + 500}{1000} \right\rfloor$$

O `+ 500` arredonda para o mais próximo, com empate para cima. A razão de não usar `0.299 * R + ...` em `double` é que os coeficientes não são exatos em binário, e alguns empates caem do lado errado: em `double`, `0,587·36 + 0,114·12` dá `22,4999...` e arredondaria para 22, quando o valor exato é 22,5. Em milésimos inteiros não há erro de representação.

Quem chama:

- o `main` ([main.cpp](../app/main.cpp)), quando `--modo cinza`, antes de qualquer método; o tempo entra em `ms_preproc`;
- `construirGrafoDirecionado`, em [GrafoDirecionado.cpp](../grafo/GrafoDirecionado.cpp), que precisa da luminância `I` no termo de assimetria do peso do arco mesmo no modo cor (ver [src/grafo/README.md](../grafo/README.md)).

Testes: `testeLuminancia` (um pixel laranja, 151,38 → 151) e `testeLuminanciaEmpates` (três pixels com luminância exata 28,5, 22,5 e 12,5, que têm de dar 29, 23 e 13), em [teste_imagem.cpp](../../testes/teste_imagem.cpp). `testeSaidasDoModoCinza` ([teste_ift.cpp](../../testes/teste_ift.cpp)) e `testeArcosSeguemOGrafoDaImagem` ([teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp)) usam `emCinza` para montar o resultado esperado.

## Filtros

Os dois filtros de [Filtros.hpp](Filtros.hpp) recebem a imagem por `const&` e devolvem uma nova, com o mesmo número de canais. Ambos tratam a borda **replicando** o pixel mais próximo: a coordenada fora da imagem é presa ao intervalo válido com `std::clamp`, de modo que a janela nunca encolhe e a borda não escurece (o que aconteceria se os pixels de fora valessem 0).

### Suavização gaussiana: suavizacaoGaussiana

Usada só pela F&H, dentro de `segmentarFH` ([Felzenszwalb.cpp](../segmentacao/Felzenszwalb.cpp)), com o `--sigma` da linha de comando (padrão 0,8, o valor do artigo). O artigo suaviza a imagem antes de calcular os pesos para compensar artefatos de digitalização.

**Validação.** σ não finito lança `std::invalid_argument("sigma deve ser finito")`; σ ≤ 0 devolve uma cópia (a suavização fica desligada, é o `--sigma 0`); σ > 2500 lança `std::invalid_argument("sigma muito grande")`, porque o núcleo teria mais de 20 mil coeficientes. Pela linha de comando, σ negativo nem chega aqui: a leitura das opções exige reais `≥ 0`, e `segmentarFH` também recusa σ negativo antes de chamar o filtro.

**O núcleo.** Raio $r = \lceil 4\sigma \rceil$ (com σ = 0,8, r = 4 e 9 coeficientes). Cada coeficiente é a gaussiana amostrada nos inteiros e depois normalizado para que a soma seja 1:

$$g[i] = \frac{e^{-i^2/(2\sigma^2)}}{\sum_{j=-r}^{r} e^{-j^2/(2\sigma^2)}}, \qquad i = -r, \dots, r.$$

Quatro desvios-padrão cobrem praticamente toda a massa da gaussiana, e a normalização garante que uma região constante continue constante (não há ganho nem perda de brilho).

**A convolução é separável.** A gaussiana 2D é o produto de duas 1D, então em vez de uma janela $(2r+1)^2$ o código faz duas passadas 1D:

```text
para cada pixel (x, y) e canal c:                       # passada horizontal
    horizontal[x, y, c] = soma_i g[i] * img(clamp(x+i), y, c)     # em double
para cada pixel (x, y) e canal c:                       # passada vertical
    v = soma_i g[i] * horizontal[x, clamp(y+i), c]
    saida(x, y, c) = clamp(arredonda(v), 0, 255)                  # um único arredondamento
```

O resultado intermediário fica em `double`, e só o valor final é arredondado (`std::lround`) para 8 bits. Cada canal é filtrado de forma independente.

**Diferença em relação aos autores.** A implementação de referência da F&H mantém a imagem suavizada em `float`; aqui ela volta para 8 bits, e os pesos do grafo são calculados sobre essa imagem arredondada. A escolha mantém um único tipo `Imagem` para todo o programa e está registrada no comentário de [Filtros.hpp](Filtros.hpp).

**Complexidade.** $O(n \cdot C \cdot (2r+1))$ por passada, com $n$ pixels e $C$ canais, ou seja $O(n\,C\,\sigma)$: cada pixel de cada canal soma $2r+1$ termos em cada direção. A versão 2D direta seria $O(n\,C\,\sigma^2)$. Memória extra: um vetor de `double` do tamanho de `dados`.

**Testes**, em [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp): `testeGaussianaIdentidade` (σ = 0 e σ = −1 devolvem cópia exata de uma imagem não constante, σ = 0,8 altera os valores, NaN, infinito e 10⁴ lançam exceção) e as verificações do `main` desse arquivo (imagem constante continua constante com σ = 0,8; um pixel 255 numa imagem de valor 42 é espalhado para os vizinhos e fica entre 42 e 255). A F&H inteira, com a gaussiana dentro (σ padrão 0,8), é exercitada em [teste_felzenszwalb.cpp](../../testes/teste_felzenszwalb.cpp), por exemplo em `testeConstante` e `testePropriedadesGerais`; outros, como `testeDuasMetades`, usam σ = 0 para conferir a partição exata sem a suavização.

### Mediana 3×3: filtroMediana3x3

Experimento adicional, ligado por `--mediana`. É chamado pelos quatro `App*.cpp` (`executarFH`, `executarCousty`, `executarIFT`, `executarArborescencia`) antes de construir o grafo; na F&H, antes da gaussiana. Para cada pixel e cada canal, junta os 9 valores da janela 3×3 (com a borda replicada) num `std::array` e pega o 5º menor com `std::nth_element`, que é seleção em tempo linear (em média), sem ordenar a janela inteira.

A mediana remove ruído impulsivo (pixels isolados muito diferentes dos vizinhos) sem borrar bordas retas como a gaussiana faz. Como trabalha canal a canal, em cor o pixel resultante pode ser uma combinação de R, G e B que não existe na janela. Não há validação própria: a imagem deve ser válida, e os acessos passam pelos `assert` de `valor` e `definir`.

**Complexidade.** $O(9\,n\,C) = O(n\,C)$: janela de tamanho fixo e seleção linear nela.

**Testes.** No `main` de [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp), um pixel 255 no centro de uma imagem 3×3 de valor 42 volta a 42. Em [teste_cousty.cpp](../../testes/teste_cousty.cpp) (`testeExecutarCousty`) e [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp) (`rotulosDiretos`, usado por `testeAppGravaSaidas`), o resultado esperado com `--mediana` é calculado chamando `filtroMediana3x3` diretamente e comparado com o que o app gravou.

## Visualizações

[Visualizacao.hpp](Visualizacao.hpp) transforma `Rotulos` (ou um mapa de valores por pixel) em figuras. **Toda imagem devolvida tem 3 canais**, mesmo quando a entrada é cinza: assim todas as saídas do programa têm o mesmo formato. Os nomes dos arquivos gravados (`<parametros>_<tipo>.png`) são montados por `caminhoSaida` e estão no [README principal](../../README.md#uso) e em [src/app/README.md](../app/README.md); aqui o foco é como cada figura é calculada.

| Tipo da saída | Função | Quem grava |
| --- | --- | --- |
| `regioes` | `coresAleatorias` | `executarFH`, `executarCousty`, `executarIFT`, `executarArborescencia` |
| `media` | `corMedia` | os quatro |
| `contornos` | `contornos` | os quatro |
| `custo` | `mapaEmCinza` | só `executarIFT` |
| `sementes` | `desenharSementes` | só `executarIFT` |
| `saliencia` | `imagemSaliencia` (em [Cousty.cpp](../segmentacao/Cousty.cpp), não aqui) | só `executarCousty` |

As funções que recebem um vetor por pixel (rótulos ou valores) conferem antes que `largura` e `altura` são positivas e que `largura * altura` é o tamanho do vetor; se não for, lançam `std::invalid_argument("dimensoes e dados incompativeis")` (função `verificarDimensoes`, no namespace anônimo). Em `coresAleatorias` e `mapaEmCinza` as dimensões vêm dos parâmetros; em `corMedia` e `contornos`, da imagem recebida, o que garante que os rótulos e a imagem têm o mesmo tamanho.

### emRgb

Leva qualquer imagem válida para 3 canais: em cinza, o valor é repetido em R, G e B; em RGB, é uma cópia. Lança `std::invalid_argument` se `largura` ou `altura` não forem positivas (mensagem `dimensoes e dados incompativeis`, de `verificarDimensoes`) e se a imagem não tiver 1 ou 3 canais ou `dados` não tiver o tamanho `largura * altura * canais` (mensagem `imagem invalida`). É a base de `corMedia`, `contornos` e `desenharSementes` (que desenham sobre a imagem) e do método `copia`, no `main`. Teste: `testeEmRgb` ([teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp)).

### compactarRotulos e contarRegioes

F&H, Cousty e arborescência já entregam `Rotulos` contíguos, de `0` a `R − 1`, na ordem da primeira aparição; a IFT é a exceção: mantém os rótulos das sementes e usa −1 em pixel inalcançável (ver `Rotulos` nas [convenções](../../README.md#convenções) e o comentário de `FlorestaOtima` em [IFT.hpp](../segmentacao/IFT.hpp)). Para que as visualizações e a contagem funcionem com qualquer entrada, elas compactam por conta própria (nos três primeiros métodos isso não muda nada). `compactarRotulos` renumera para `0, 1, ..., R − 1` **pela ordem da primeira ocorrência** na varredura linha a linha: a região que contém o pixel `(0, 0)` vira 0, a próxima região encontrada vira 1, e assim por diante. Usa um `std::unordered_map<int, int>` do rótulo antigo para o novo, então custa $O(n)$ esperado. O −1 da IFT é tratado como mais um rótulo qualquer.

A ordem de primeira ocorrência tem duas vantagens: o resultado é determinístico (não depende dos valores internos dos rótulos, como ids de raízes) e regiões próximas na imagem tendem a receber números próximos, o que a escolha das cores aproveita (ver abaixo).

`contarRegioes` compacta e devolve o maior rótulo + 1 (0 para um vetor vazio). Todos os `App*.cpp` usam essa função para o número de regiões impresso e gravado nas métricas. `compactarRotulos` também é chamada por `rotulosDosConjuntos`, em [Felzenszwalb.cpp](../segmentacao/Felzenszwalb.cpp), para entregar rótulos contíguos.

Teste: no `main` de [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp), `{7, 7, 3, ...}` vira `{0, 0, 1, ...}` e conta 2 regiões.

### regioes: coresAleatorias

Uma cor por região. Apesar do nome, não há `rand` nem estado global: a cor é uma **função fixa do rótulo compactado e da semente** (parâmetro `semente`, padrão 2026, que o app não muda). A mesma partição dá sempre a mesma figura, em qualquer máquina, o que permite regenerar `resultados/` e comparar arquivos.

A cor do rótulo `k` é calculada por `corDoRotulo` em HSV e convertida para RGB por `hsvParaRgb`:

```text
matiz(k)     = fracao(misturar(semente)) + k * 0,6180339887...   (parte fracionária, em voltas)
sorteio      = misturar((semente << 32) xor k)
saturacao(k) = 0,55 + 0,45 * (byte 0 de sorteio) / 255
brilho(k)    = 0,60 + 0,40 * (byte 1 de sorteio) / 255
```

- **Matiz pelo ângulo áureo.** Somar $1/\varphi \approx 0{,}618$ de volta a cada rótulo é o mesmo que girar o ângulo áureo (≈ 137,5°) no outro sentido. Rótulos consecutivos ficam longe no círculo de cores, e os primeiros $n$ rótulos se espalham por todo ele sem se agrupar. Como a compactação dá números próximos a regiões que aparecem perto na varredura, regiões vizinhas tendem a receber cores bem diferentes. Na matiz, a semente só desloca o ponto de partida; ela também entra no `sorteio` abaixo, então trocar a semente muda ainda a saturação e o brilho.
- **Saturação e brilho pela mistura do splitmix64** (`misturar`). É uma função de espalhamento de 64 bits: entradas próximas dão saídas sem relação aparente. As faixas (saturação ≥ 0,55, brilho ≥ 0,6) evitam cores apagadas ou quase pretas e separam também rótulos cuja matiz ficou parecida.
- `fracao` usa os 53 bits mais altos para obter um `double` em [0, 1).

A cor não é garantidamente única: com milhares de regiões, dois rótulos podem cair na mesma cor de 8 bits por canal. A garantia testada é para poucos rótulos.

**Complexidade.** $O(n + R)$ esperado: compacta (com o `unordered_map`), calcula $R$ cores e pinta $n$ pixels.

**Testes**, em [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp): `testeCoresDistintas` confere que os rótulos 0 a 9 têm cores duas a duas a pelo menos 40 de distância em RGB, que a mesma semente reproduz a figura e que outra semente muda as cores; o `main` do arquivo confere que duas chamadas dão os mesmos bytes.

### media: corMedia

Pinta cada região com a média dos seus pixels na imagem recebida, canal a canal. A imagem passa antes por `emRgb`, então em cinza as três médias são iguais. As somas usam `unsigned long long` (não estouram nem numa imagem enorme), e a divisão arredonda para o mais próximo com `(soma + quantidade / 2) / quantidade`. Custo $O(n)$ esperado, por causa da compactação dos rótulos.

Como o app passa a imagem **sem** filtros, a média com `--mediana` reflete os pixels originais; `testeVisualizacoesSemMediana` ([teste_ift.cpp](../../testes/teste_ift.cpp)) confere exatamente isso com um pixel de ruído. Outros testes: no `main` de [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp), uma imagem constante dá média constante; `testeSaidasDoModoCinza` ([teste_ift.cpp](../../testes/teste_ift.cpp)) confere que, em duas metades constantes, a média é o próprio cinza; `testeExecutarCousty` ([teste_cousty.cpp](../../testes/teste_cousty.cpp)) e `testeAppGravaSaidas` ([teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp)) comparam o arquivo gravado com `corMedia` byte a byte.

### contornos

Desenha as fronteiras entre regiões sobre a imagem recebida (convertida por `emRgb`). Um pixel é de borda quando o vizinho **da direita** ou o **de baixo** tem rótulo diferente. Olhar só esses dois vizinhos basta para achar toda fronteira horizontal e vertical (cada par de vizinhos é examinado uma vez, a partir do pixel de cima ou da esquerda) e produz uma linha de 1 pixel de espessura, desenhada do lado esquerdo ou de cima da fronteira. Os rótulos são comparados como vieram, sem compactar, já que só importa se são iguais.

A cor da borda contrasta com o pixel que ela cobre: calcula-se a luminância do pixel, `(299 R + 587 G + 114 B) / 1000` em inteiros (aqui sem o `+ 500`, porque só importa de que lado de 127 ela fica), e a borda é **preta se o pixel for claro (> 127) e branca se for escuro**. Assim a linha aparece em qualquer região da foto. Custo $O(n)$.

Teste: no `main` de [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp), uma imagem 3×3 de valor 42 com rótulos `{7, 7, 3}` por linha fica branca (255) na coluna do meio, a última antes da troca de rótulo, e intacta nas outras. `testeAppGravaSaidas` ([teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp)) compara a saída gravada com `contornos`.

### custo: mapaEmCinza

Transforma um vetor de `double` por pixel numa figura em tons de cinza (3 canais iguais). No programa, é usada só para o custo `C(t)` da floresta de caminhos ótimos da IFT (`floresta.custo`, ver [IFT.hpp](../segmentacao/IFT.hpp)).

- Os valores **finitos** são levados linearmente de $[\min, \max]$ para $[0, 255]$, com $\min$ e $\max$ calculados só sobre os finitos, e arredondados com `std::lround`.
- `+inf` vira 255 (branco, "além do máximo"); `-inf` e NaN viram 0.
- Um mapa constante (amplitude 0) fica todo em 0, sem divisão por zero.

Na IFT, o custo é 0 nas sementes e `+inf` em pixel inalcançável, então as sementes saem pretas, o maior custo finito sai branco e um pixel inalcançável também sai branco (o comentário de `executarIFT` em [AppIFT.hpp](../app/AppIFT.hpp) descreve o mesmo).

A normalização tem um cuidado numérico: em vez de $(v - \min)/(\max - \min)$, o código calcula

$$t = \frac{v/2 - \min/2}{\max/2 - \min/2},$$

que é a mesma razão, mas não estoura quando $\max - \min$ passa do maior `double` (por exemplo, $\min = -10^{308}$ e $\max = 10^{308}$). Custo $O(n)$.

**Testes**: `testeMapaEmCinza` ([teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp)) cobre a escala, `+inf`, `-inf`, NaN, o mapa constante, a amplitude que estoura e o mapa sem nenhum valor finito. `testeSaidasSeparadasPorFuncaoDeCusto` ([teste_ift.cpp](../../testes/teste_ift.cpp)) confere, nos arquivos gravados, que com `fmax` o mapa satura em 255 e com `fsum` continua crescendo.

### saliencia: imagemSaliencia (em src/segmentacao)

A figura do mapa de saliência do Cousty **não** usa `mapaEmCinza`: ela é feita por `imagemSaliencia`, em [Cousty.cpp](../segmentacao/Cousty.cpp), porque depende do grafo (a saliência é definida nas arestas, e cada pixel recebe a maior saliência das suas arestas). Duas diferenças de escala em relação ao mapa de custo: a escala começa em 0, e não no menor valor, porque saliência 0 significa interior de uma quasi-flat zone; e o valor finito $s$ vira $255\sqrt{s/\max}$, um realce que preserva a ordem. O raciocínio completo está no comentário de `imagemSaliencia` em [Cousty.hpp](../segmentacao/Cousty.hpp) e em [src/segmentacao/README.md](../segmentacao/README.md).

### sementes: desenharSementes e raioDasSementes

Desenha as sementes da IFT sobre a imagem recebida (em RGB), para que se veja onde cada marcador foi colocado. Lança `std::invalid_argument("semente fora da imagem")` se alguma semente estiver fora; o tipo `Semente` (`x`, `y`, `rotulo`) fica em [Semente.hpp](../segmentacao/Semente.hpp), separado para que a IFT e esta função o usem sem dependência circular.

- **Tamanho.** `raioDasSementes(largura, altura)` = `max(2, min(largura, altura) / 100)`: o marcador cresce com a imagem para continuar visível (raio 5 numa imagem 512×512) e nunca fica menor que 2.
- **Forma.** Um disco de raio `r` (pixels a distância euclidiana `d ≤ r` da semente) na cor do rótulo, cercado por um anel de 1 pixel (`r < d ≤ r + 1`) preto ou branco, o que contrastar com a cor do rótulo (mesma regra de luminância > 127 dos contornos). As distâncias são comparadas ao quadrado, em inteiros.
- **Cor.** `corDoRotulo` com o **próprio rótulo da semente** (não compactado) e a semente de cores fixa 2026. É o mesmo esquema de `coresAleatorias`, mas como lá a cor sai do rótulo compactado, a cor do marcador não é necessariamente a mesma da região correspondente na figura `regioes`.
- **Três passadas**, para que marcadores próximos não se apaguem: primeiro todos os anéis, depois todos os discos, por fim o pixel exato de cada semente com a cor do seu rótulo. Assim, mesmo se dois discos se sobrepõem, cada pixel-semente fica com a sua cor, independentemente da ordem das sementes no vetor.

Custo: $O(n + S\,r^2)$ para $S$ sementes (cópia da imagem mais o quadrado em volta de cada marcador).

**Testes**, em [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp): `testeMarcadoresDasSementes` confere o raio para três tamanhos, o disco (inclusive o ponto a distância exatamente 5), o anel preto ou branco, que fora do marcador a imagem não muda, e as sementes vizinhas sobrepostas nas duas ordens; `testeCoresDistintas` confere que rótulos 0, 1 e 4 têm marcadores de cores distantes. `testeSaidasDoModoCinza` ([teste_ift.cpp](../../testes/teste_ift.cpp)) confere que, longe das sementes, a figura mostra o cinza, e não a cor original.

## Resumo de complexidades

Com $n$ pixels, $C \in \{1, 3\}$ canais, $R$ regiões e $S$ sementes:

| Função | Tempo | Justificativa |
| --- | --- | --- |
| `carregar`, `salvar` | $O(n\,C)$ | decodificar/codificar cada byte uma vez (dentro da stb) |
| `emCinza`, `emRgb` | $O(n)$ | uma conta por pixel |
| `suavizacaoGaussiana` | $O(n\,C\,\sigma)$ | duas passadas 1D de $2\lceil 4\sigma\rceil + 1$ termos |
| `filtroMediana3x3` | $O(n\,C)$ | janela fixa de 9 e `nth_element` linear |
| `compactarRotulos`, `contarRegioes` | $O(n)$ esperado | uma consulta ao `unordered_map` por pixel |
| `coresAleatorias` | $O(n + R)$ esperado | compactação, uma cor por região, uma escrita por pixel |
| `corMedia` | $O(n)$ esperado | compactação e duas varreduras (somas e pintura) |
| `contornos`, `mapaEmCinza` | $O(n)$ | uma ou duas varreduras da imagem, sem compactar |
| `desenharSementes` | $O(n + S\,r^2)$ | cópia da imagem e o quadrado de lado $2r + 3$ de cada marcador |

Todas são lineares no número de pixels, exceto a gaussiana, que também cresce com σ. As complexidades do grafo e dos métodos estão em [src/grafo/README.md](../grafo/README.md) e [src/segmentacao/README.md](../segmentacao/README.md).

## Testes que cobrem o módulo

- [teste_imagem.cpp](../../testes/teste_imagem.cpp) (`make teste-imagem`): `Imagem` inteira (luminância e empates, `valor`/`definir`, ida e volta em PNG, RGBA, recusa de dados incoerentes, falhas de gravação).
- [teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp) (`make teste-visualizacao`): filtros e visualizações (`testeGaussianaIdentidade`, `testeEmRgb`, `testeMapaEmCinza`, `testeCoresDistintas`, `testeMarcadoresDasSementes` e as verificações diretas no `main` para mediana, compactação, contornos, média e cores). O mesmo arquivo testa também `textoNumero`, `caminhoSaida` e as métricas, de [Saidas.cpp](../app/Saidas.cpp).
- Testes de integração que comparam os arquivos gravados pelos apps com as funções deste módulo: [teste_ift.cpp](../../testes/teste_ift.cpp) (`testeSaidasDoModoCinza`, `testeSaidasSeparadasPorFuncaoDeCusto`, `testeVisualizacoesSemMediana`), [teste_cousty.cpp](../../testes/teste_cousty.cpp) (`testeExecutarCousty`) e [teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp) (`testeAppGravaSaidas`).

Como rodar e como os testes são organizados: [testes/README.md](../../testes/README.md).

## Onde aprofundar

- [src/README.md](../README.md): arquitetura geral e dependências entre os módulos.
- [src/grafo/README.md](../grafo/README.md): como a `Imagem` vira grafo (pesos em cinza e em cor, vizinhança 4/8, grafo direcionado).
- [src/segmentacao/README.md](../segmentacao/README.md): os métodos que produzem os `Rotulos` desenhados aqui, a gaussiana dentro da F&H e o mapa de saliência.
- [src/app/README.md](../app/README.md): linha de comando, nomes das saídas e onde cada visualização é gravada.
- [README principal](../../README.md): [convenções](../../README.md#convenções) de imagem e de rótulos, [uso](../../README.md#uso) e opções.
- [stb/README.md](../../stb/README.md): versões e licença das bibliotecas de leitura e gravação.
- [resultados/README.md](../../resultados/README.md): as figuras geradas por estas funções nos experimentos.
- Artigo da F&H, para a suavização com σ = 0,8: [felzenszwalb-huttenlocher-2004.pdf](../../docs/artigos/felzenszwalb-huttenlocher-2004.pdf).
- [Perguntas da entrevista](../../docs/perguntas-entrevista.md): seção [Programa, Makefile e CI](../../docs/perguntas-entrevista.md#programa-makefile-e-ci-1) (leitura, gravação e conversão para cinza) e seção [Saídas, filtros e métricas](../../docs/perguntas-entrevista.md#saídas-filtros-e-métricas-8) (figuras, cores reprodutíveis, mediana e gaussiana).
- [docs/README.md](../../docs/README.md): índice da documentação e guia de estudo.
