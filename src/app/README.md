# src/app: linha de comando e orquestração

Esta pasta é a camada que transforma `grafoseg <metodo> <imagem> [opcoes]` numa execução: interpreta e valida os argumentos ([Opcoes.hpp](Opcoes.hpp), [Opcoes.cpp](Opcoes.cpp)), lê a imagem e despacha para o método ([main.cpp](main.cpp)), monta o nome de cada arquivo de saída e grava o CSV de métricas ([Saidas.hpp](Saidas.hpp), [Saidas.cpp](Saidas.cpp)) e, em cada `App<Metodo>.cpp`, encadeia as etapas de um método: pré-processamento, grafo, segmentação, figuras, saída padrão e métricas. Nenhum algoritmo de grafo mora aqui; os algoritmos estão em `src/grafo` e `src/segmentacao`, e esta pasta só os chama na ordem certa e mede o tempo de cada etapa. É também a única parte do programa que escreve na tela: os outros módulos avisam erros por exceção ou valor de retorno, e quem imprime a mensagem e escolhe o código de saída é o código daqui. Para começar, leia [main.cpp](main.cpp) (93 linhas) e depois o `App` do método que você vai explicar; os comentários dos `.hpp` descrevem o contrato de cada função.

## O caminho de uma execução

```mermaid
flowchart TD
    A["argv"] --> B["interpretarOpcoes - Opcoes.cpp"]
    B -- "erro" --> E1["stderr: Erro: ... / codigo 1"]
    B -- "pediu ajuda" --> H["mostrarAjuda / codigo 0"]
    B -- "Opcoes valida" --> C["Imagem::carregar - mede ms_leitura"]
    C -- "falhou" --> E2["stderr: Erro ao carregar a imagem / codigo 1"]
    C --> D{"modo cinza?"}
    D -- "sim" --> D2["emCinza - mede msConversao"]
    D -- "nao" --> F
    D2 --> F{"metodo"}
    F -- "copia" --> G0["emRgb e salvar - original_copia.png"]
    F -- "fh" --> G1["executarFH - AppFH.cpp"]
    F -- "cousty" --> G2["executarCousty - AppCousty.cpp"]
    F -- "ift" --> G3["executarIFT - AppIFT.cpp"]
    F -- "arborescencia" --> G4["executarArborescencia - AppArborescencia.cpp"]
    G1 --> S["caminhoSaida e registrarMedicao - Saidas.cpp"]
    G2 --> S
    G3 --> S
    G4 --> S
```

| Arquivo | Responsabilidade |
| --- | --- |
| [main.cpp](main.cpp) | `main`: opções, leitura, conversão para cinza, método `copia` e despacho; captura qualquer exceção |
| [Opcoes.hpp](Opcoes.hpp), [Opcoes.cpp](Opcoes.cpp) | `struct Opcoes`, `interpretarOpcoes` e `mostrarAjuda` |
| [Saidas.hpp](Saidas.hpp), [Saidas.cpp](Saidas.cpp) | `caminhoSaida`, `textoNumero`, `numeroNoNome`, `campoCsv`, `acrescentarCsv`, `Medicao` e `registrarMedicao` |
| [AppFH.hpp](AppFH.hpp), [AppFH.cpp](AppFH.cpp) | `textoParametrosFH` e `executarFH` |
| [AppCousty.hpp](AppCousty.hpp), [AppCousty.cpp](AppCousty.cpp) | `textoParametrosCousty`, `textoParametrosHierarquia`, `parametrosDosLambdas`, `lambdasDaCurva`, `registrarCurva` e `executarCousty` |
| [AppIFT.hpp](AppIFT.hpp), [AppIFT.cpp](AppIFT.cpp) | `textoParametrosIFT` e `executarIFT` |
| [AppArborescencia.hpp](AppArborescencia.hpp), [AppArborescencia.cpp](AppArborescencia.cpp) | `textoParametrosArborescencia` e `executarArborescencia` |

No [Makefile](../../Makefile), `Saidas.cpp` está em `FONTES` (ligado ao executável e a todos os testes), enquanto `main.cpp`, `Opcoes.cpp` e os `App<Metodo>.cpp` estão em `FONTES_APP`. Cada teste que precisa de um `App` o declara como pré-requisito extra (`teste_felzenszwalb` liga `AppFH.cpp`, `teste_opcoes` liga `Opcoes.cpp` etc.). O `main.cpp` nunca entra num teste, porque cada teste tem o seu próprio `main`.

## main.cpp: despacho e códigos de saída

O `main` faz, nesta ordem:

1. Chama `interpretarOpcoes`. Se ela devolver `std::nullopt`, imprime `Erro: <mensagem>` em `stderr` e devolve 1. Se `op->ajuda` estiver ligado, chama `mostrarAjuda` e devolve 0.
2. Lê a imagem com `Imagem::carregar`, cronometrando só essa chamada (`msLeitura`, que vira a coluna `ms_leitura`). Se a leitura falhar, imprime `Erro ao carregar a imagem: <caminho>` e devolve 1. É aqui que um arquivo que existe mas não é imagem (por exemplo, `grafoseg fh README.md`) é recusado: `interpretarOpcoes` só confere que o arquivo existe.
3. No modo `cinza`, converte com `emCinza` e mede essa conversão (`msConversao`). No modo `cor` o tempo medido é o de um `if` vazio, praticamente 0. A conversão é feita uma única vez aqui, e cada `App` já recebe a imagem no modo pedido; por isso `msConversao` é passado ao `App`, que o soma em `ms_preproc`.
4. Despacha pelo nome do método. O `copia` é resolvido no próprio `main`: grava `emRgb(*img)` em `caminhoSaida(op->saida, nome, "copia", cinza, "original", "copia")`, isto é, `<saida>/<imagem>/copia/<modo>/original_copia.png`, sempre com 3 canais, como as demais saídas, e imprime `Imagem salva em: <caminho>`. Os outros quatro chamam `executarFH`, `executarCousty`, `executarIFT` ou `executarArborescencia` e devolvem o código que elas devolvem. A arborescência é o último caso, sem `if`, porque `interpretarOpcoes` só aceita os cinco nomes.

Tudo fica dentro de um `try`; o `catch (const std::exception&)` imprime `Erro: <what()>` e devolve 1. É esse `catch` que transforma em mensagem as exceções dos módulos que os `App` não tratam, por exemplo `grafoseg fh <img> --sigma 3000`, que termina com `Erro: sigma muito grande` (lançada pela gaussiana, ver [src/imagem/README.md](../imagem/README.md)), e `grafoseg ift <img> --grade 1000x2`, que termina com `Erro: Grade maior que a imagem.` (lançada por `sementesEmGrade`).

**Códigos de saída.** Só há dois: 0 em sucesso e com `--ajuda`, e 1 em qualquer erro, sempre com uma mensagem em `stderr`. Isso segue a [convenção de erros](../../README.md#convenções) do README principal. Os casos que dão 1 são: argumento inválido, imagem ausente ou ilegível, parâmetro que não cabe no nome das saídas, sementes inválidas, exceção de um módulo, falha ao gravar uma figura e falha ao gravar um CSV.

O nome `<imagem>` usado nas pastas de saída e na coluna `imagem` do CSV é `std::filesystem::path(op.imagem).stem()`, o nome do arquivo sem pasta e sem extensão. Consequência: `a/coffee.png` e `b/coffee.jpg` gravam na mesma pasta `<saida>/coffee/`. O `_` é permitido nesse nome (`formas_ruido` vira a pasta `formas_ruido/`), porque ele é uma pasta, e não parte do nome do arquivo (ver [caminhoSaida](#caminhosaida-o-caminho-de-cada-figura)).

## Opcoes: leitura e validação dos argumentos

### A struct Opcoes

[Opcoes.hpp](Opcoes.hpp) declara `struct Opcoes`, com um campo por opção e os valores padrão escritos nos próprios inicializadores (`modo = "cor"`, `vizinhanca = 8`, `k = 300.0`, `lambdas = {10, 20, 40, 80}`, `gradeX = gradeY = 3`, `custoIFT = "max"`, `lambda = 30.0`, `alfa = 1.0` etc.). A lista completa das opções e dos padrões está nas tabelas da seção [Uso](../../README.md#uso) do README principal e em `mostrarAjuda`; esta seção explica o que as tabelas não dizem: como cada valor é lido, a ordem das verificações e as mensagens.

Três detalhes dos campos:

- `gradeY` guarda as linhas e `gradeX` as colunas da grade `LxC` da IFT.
- `sementes`, `metricas` e `curva` vazios significam "não informado"; é assim que os `App` decidem usar a grade, gravar métricas ou gravar a curva.
- `custoIFT` e `estrategiaCor` ficam como texto (`"max"`/`"soma"`, `"canais"`/`"rgb"`); a conversão para os `enum` dos módulos (`FuncaoCustoIFT`, `EstrategiaCor`) é feita no `App`.

### interpretarOpcoes passo a passo

`interpretarOpcoes(argc, argv, erro)` devolve `std::optional<Opcoes>`. Internamente, toda validação lança `std::runtime_error`; um único `catch` no fim copia `what()` para `erro` e devolve `std::nullopt`. Assim a primeira falha interrompe a leitura, e o `main` só precisa imprimir `erro`. A ordem das verificações é:

1. `grafoseg --ajuda` (exatamente um argumento): devolve `ajuda = true`.
2. Menos de dois argumentos: `Informe o metodo e a imagem. Utilize --ajuda`.
3. O primeiro argumento tem de ser um dos cinco métodos (`metodoValido`): senão, `Metodo desconhecido: <texto>`. Por isso `grafoseg --ajuda x` é recusado com `Metodo desconhecido: --ajuda`.
4. `grafoseg <metodo> --ajuda` (exatamente dois argumentos): devolve `ajuda = true`.
5. O segundo argumento é sempre a imagem, sem nenhuma análise nesse momento. Se ele parecer uma opção, o erro aparece no argumento seguinte: `grafoseg fh --k 3` termina com `Opcao desconhecida: 3`.
6. As opções são percorridas da esquerda para a direita (laço a partir de `argv[3]`). A primeira inválida interrompe tudo. `--ajuda` no meio das opções devolve imediatamente `ajuda = true`, sem olhar o resto: `grafoseg fh nao.png --ajuda` mostra a ajuda mesmo com a imagem inexistente, mas `grafoseg fh img.png --k abc --ajuda` dá erro, porque `--k abc` vem antes. Uma opção repetida fica com o último valor (`--modo cinza --modo cor` resulta em `cor`; um segundo `--lambdas` substitui a lista inteira).
7. Depois do laço, as verificações que dependem do conjunto: `--mediana` ou `--metricas` no `copia`; a imagem existe; a imagem é um arquivo; `--sementes` e `--grade` juntas; o arquivo de sementes existe; o arquivo de sementes é um arquivo.

A verificação do `copia` (passo 7) vem antes da verificação da imagem; por isso `grafoseg copia nao.png --mediana` informa o problema do `--mediana`, e não a imagem ausente.

### Como cada valor é lido

**`proximoValor`** (uma lambda dentro do laço) lê o argumento seguinte a uma opção que exige valor. Recusa com `Valor ausente para <opcao>` quando não há próximo argumento ou quando ele começa com `--` (então `--saida --mediana` não toma `--mediana` como nome de pasta), e com `Valor vazio para <opcao>` quando o valor é a string vazia (`--saida ""`). Um valor começado por um único `-`, como `-1`, passa por aqui e é recusado adiante, com uma mensagem que explica o formato esperado.

**Reais** (`--k`, `--sigma`, `--lambda`, `--alfa` e cada item de `--lambdas`) passam por `lerRealDaOpcao`, que usa `lerReal`:

- `std::stod` tem de consumir o texto inteiro (`pos == texto.size()`): `1e3x` e `2,5` são recusados;
- o valor tem de ser finito (`std::isfinite`): `inf` e `nan`, que `stod` aceitaria, são recusados, assim como valores fora da faixa do `double`, como `1e400`, que fazem `stod` lançar;
- o valor tem de ser `≥ 0`: `-1` é recusado;
- qualquer texto com `x` ou `X` é recusado antes de chamar `lerReal`, porque `stod` lê hexadecimal e `--k 0x10` viraria 16 sem aviso.

Notação decimal comum e científica são aceitas (`0.5`, `.5`, `1e3`). A mensagem cita a opção e o valor: `Valor invalido para --k: 0x10 (use um numero decimal >= 0, por exemplo 30 ou 0.5)`. Aceitar só reais `≥ 0` é suficiente para todos esses parâmetros: `k`, σ, λ e α negativos não fazem sentido nos métodos (σ = 0 desliga a gaussiana, α = 0 é a versão simétrica). O texto `-0` passa (vale −0,0, que é `≥ 0`), e por isso `textoNumero` escreve `"0"` em vez de `"-0"` (ver [textoNumero](#textonumero-um-número-legível-e-estável)).

**Inteiros** (`--tam-min`, por meio de `lerInteiroDaOpcao`, e as duas partes de `--grade`) passam por `lerInteiro`: `std::stoi` tem de consumir o texto inteiro e o valor tem de ser `≥ 1`. `2.5` é recusado (a leitura para no ponto), `0` também, e um valor que não cabe em `int` (`99999999999`) faz `stoi` lançar e é recusado. Em `--tam-min`, a mensagem é `Valor invalido para --tam-min: <valor> (use um inteiro >= 1)`.

Tanto `stod` quanto `stoi` ignoram espaços no início e aceitam sinal `+`: `--tam-min +5` é lido como 5. Isso não cria nome ambíguo, porque o nome das saídas é escrito a partir do número lido, e não do texto digitado.

**`--vizinhanca`** não usa `lerInteiro`: o texto é comparado com `"4"` e `"8"` literalmente. Com só dois valores possíveis, a comparação exata é mais simples e recusa `04` e `+4`, que `lerInteiro` aceitaria como 4 (`4.0` seria recusado de qualquer forma). Mensagem: `Vizinhanca deve ser 4 ou 8: <valor>`.

**Opções de lista fechada** (`--modo`, `--estrategia-cor`, `--custo`) também são comparadas literalmente. As mensagens não repetem o valor: `Modo deve ser cinza ou cor`, `Estrategia de cor deve ser canais ou rgb`, `Custo da IFT deve ser max ou soma`.

**`--lambdas`** (`lerLambdas`) separa o texto nas vírgulas. Um item vazio, como em `10,,20`, `10,` ou `,10`, dá `Lista de lambdas invalida: <texto inteiro>`; cada item é lido por `lerRealDaOpcao("--lambdas", item)`, e a mensagem cita só o item ruim (`Valor invalido para --lambdas: abc (...)`). λ repetidos e λ que não cabem no nome das saídas **não** são verificados aqui, e sim em `parametrosDosLambdas`, no `AppCousty` (ver [AppCousty](#appcousty-vários-λ-de-uma-mesma-mst)).

**`--grade`** (`lerGrade`) procura o primeiro `x` minúsculo e lê as duas partes com `lerInteiro`. Qualquer problema (sem `x`, `3X3`, `3x`, `x3`, `3x0`, `3x3x3`) gera a mesma mensagem: `Grade invalida: <texto>. Utilize o formato LxC, por exemplo 3x3`. Uma grade maior que a imagem só pode ser detectada depois de ler a imagem: quem recusa é `sementesEmGrade`, já no `AppIFT`.

**Caminhos** (`--saida`, `--metricas`, `--curva`, `--sementes`) são guardados como estão, desde que não sejam vazios. Se a pasta de saída pode ser criada ou se o CSV pode ser escrito, só se descobre na gravação.

**`--mediana`** é uma opção sem valor; só liga `op.mediana`.

### Opções de outro método e o copia

Cada opção específica chama `exigirMetodo(op, "<metodo>", opcao)` **antes** de ler o valor. Uma opção de outro método é recusada com `<opcao> pertence ao metodo <metodo>` (por exemplo, `--lambda pertence ao metodo arborescencia` ao rodar a `fh`), mesmo que o valor também esteja errado. O `copia` não tem opções próprias, então qualquer opção específica é recusada nele.

As opções comuns (`--modo`, `--vizinhanca`, `--saida`) são aceitas por todos os métodos, inclusive o `copia`, em que `--vizinhanca` não tem efeito. As exceções são `--mediana` e `--metricas`: elas são aceitas no laço, mas, ao final, o `copia` com qualquer uma das duas é recusado com `--mediana e --metricas nao valem no metodo copia`. A regra fica no fim, e não no laço, porque são opções comuns aos quatro métodos de segmentação; o `copia` só lê e grava a imagem, sem filtro nem segmentação para medir.

### Arquivo inexistente × não é arquivo

A imagem e o arquivo de sementes passam por duas verificações separadas, com mensagens diferentes:

| Situação | Imagem | Sementes |
| --- | --- | --- |
| O caminho não existe (`std::filesystem::exists` falso) | `Imagem inexistente: <caminho>` | `Arquivo de sementes inexistente: <caminho>` |
| Existe, mas não é arquivo regular (uma pasta, por exemplo) | `Nao e um arquivo: <caminho>` | `Sementes nao sao um arquivo: <caminho>` |

A separação dá ao usuário o diagnóstico certo: um caminho digitado errado e uma pasta passada no lugar do arquivo são enganos diferentes. Sem a segunda verificação, uma pasta só falharia depois, com a mensagem genérica `Erro ao carregar a imagem` ou um erro de leitura do CSV. As duas chamadas usam a sobrecarga com `std::error_code` (`arquivoExiste` usa `std::filesystem::is_regular_file`), que não lança exceção quando o estado do caminho não pode ser lido; nesse caso o caminho é tratado como inexistente ou como não arquivo. O conteúdo não é examinado aqui: uma imagem corrompida é recusada pelo `main` e um CSV de sementes mal formado, pelo `AppIFT`.

Por fim, `--sementes` e `--grade` juntas dão `Utilize --sementes ou --grade, nao ambos`: são duas formas alternativas de obter as sementes, e aceitar as duas exigiria escolher uma em silêncio. Sem nenhuma das duas, a IFT usa a grade padrão 3×3.

### Onde fica cada verificação

Nem tudo pode ser validado em `interpretarOpcoes`, que não conhece a imagem nem calcula nomes de arquivo. O que fica para depois:

| Verificação | Onde | Mensagem (exemplo) |
| --- | --- | --- |
| A imagem é legível | `main` | `Erro ao carregar a imagem: README.md` |
| Número cabe no nome das saídas | `AppFH`, `AppCousty`, `AppArborescencia` (via `numeroNoNome`) | `Erro nos parametros da fh: k 1e-07 nao cabe no nome das saidas (use no maximo 6 casas decimais e 20 caracteres)` |
| λ repetidos | `AppCousty` (`parametrosDosLambdas`) | `Erro: lambda repetido em --lambdas: 40` |
| Nome do CSV de sementes válido no nome das saídas | `AppIFT` (`caminhoSaida` antecipado) | `Erro: parametros invalido no nome de saida: "a\b-v8-fmax" (...)` |
| Conteúdo do CSV de sementes | `AppIFT` (`lerSementes`) | `Erro ao ler as sementes: Semente fora da imagem na linha 2: (9999, 1) numa imagem 512x512.` |
| Grade maior que a imagem | `sementesEmGrade`, capturada no `main` | `Erro: Grade maior que a imagem.` |
| σ grande demais | gaussiana, capturada no `main` | `Erro: sigma muito grande` |
| Exceção do grafo direcionado ou da arborescência | `AppArborescencia` | `Erro na segmentacao por arborescencia: <what()>` |
| Gravação de figura | cada `App` | `Erro ao salvar imagem: <caminho>` |
| Gravação da curva | `AppCousty` | `Erro ao registrar a curva: <what()>` |
| Gravação de CSV de métricas | cada `App` | `Erro ao registrar as metricas: o CSV <arquivo> tem outras colunas: "..."` |

Essas mensagens foram conferidas executando o programa, exceto a da arborescência: pela linha de comando, λ e α já chegam válidos, e ela só aparece quando o `App` é chamado direto, como nos testes. No código, as mensagens são escritas sem acentos, como os identificadores.

## Saidas: nomes de arquivo e CSV

### caminhoSaida: o caminho de cada figura

`caminhoSaida(pasta, imagem, metodo, cinza, parametros, tipo)` devolve `<pasta>/<imagem>/<metodo>/<cinza|cor>/<parametros>_<tipo>.png`, montado com `std::filesystem::path` e convertido por `generic_string()`, que usa `/` também no Windows. A pasta `<cinza|cor>` segue o modo pedido (`--modo`), e não o número de canais: a `camera`, que tem 1 canal, rodada no modo `cor` grava em `cor/`. Os exemplos e a lista de `<tipo>` estão na seção [Resultados](../../README.md#resultados) do README principal.

Antes de montar, `validarTermo` recusa `parametros` ou `tipo` vazios ou com `_`, `/` ou `\`, lançando `std::invalid_argument` com a mensagem `parametros invalido no nome de saida: "<valor>" (nao pode ser vazio nem conter '_', '/' ou '\')` (ou `tipo invalido ...`, quando o problema está no tipo). Os motivos:

- o `_` separa os parâmetros do tipo. Com ele reservado, a coluna `parametros` do CSV é exatamente o começo do nome do arquivo, e o [scripts/figuras.py](../../scripts/figuras.py) acha a figura de cada linha por `<parametros>_regioes.png` (ver [scripts/README.md](../../scripts/README.md)). Por isso os termos dentro de `<parametros>` são separados por `-`;
- `/` e `\` criariam subpastas ou sairiam da pasta do método.

`imagem` e `metodo` não passam por `validarTermo`: são nomes de pasta, e o `_` neles não gera ambiguidade.

### textoNumero: um número legível e estável

`textoNumero(valor)` escreve um `double` para o nome dos arquivos, com `std::fixed`, `std::setprecision(6)` e `std::locale::classic()`, e depois apaga os zeros à direita e o ponto que sobrar: `300` vira `"300"`, `0.8` vira `"0.8"`, `1e9` vira `"1000000000"`, `1.0/3` vira `"0.333333"`, e `-0.0` vira `"0"`. Lança `std::invalid_argument` para valor não finito. Cada escolha evita um problema concreto:

- o formato padrão do `ostream` usa 6 algarismos significativos e passa para notação científica quando eles não bastam, e `1234567` e `1234568` virariam o mesmo `1.23457e+06`; `std::fixed` nunca usa notação científica;
- `std::to_string` escreveria `"300.000000"`, e a vírgula decimal de um locale brasileiro mudaria os nomes de máquina para máquina; o locale clássico fixa o ponto.

Além dos nomes de arquivo, `textoNumero` escreve λ na tabela que o `cousty` imprime, na coluna `lambda` da curva e na mensagem de λ repetido.

### numeroNoNome: no máximo 6 casas decimais e 20 caracteres

`numeroNoNome(parametro, valor)` é `textoNumero(valor)` com uma garantia a mais: o texto identifica o valor sem ambiguidade. Ela lança `std::invalid_argument` quando

- `std::stod(texto) != valor`, isto é, o texto não reproduz o valor exato. Como `textoNumero` arredonda para 6 casas, isso acontece com mais de 6 casas decimais; ou
- o texto tem mais de 20 caracteres (`maxCaracteresNumero`).

Por que recusar em vez de arredondar: o nome é a única coisa que distingue as saídas de duas execuções, e a coluna `parametros` do CSV é o mesmo texto. Com arredondamento, `--alfa 0.0000001` viraria `alfa0` e sobrescreveria as figuras da versão simétrica (`alfa0`), e `--lambdas 0.9999999` viraria `lambda1`, o nome de λ = 1; o CSV também registraria o parâmetro errado. Seis casas cobrem qualquer valor que faça sentido digitar para `k`, σ, λ ou α.

Por que 20 caracteres: `std::fixed` escreve um número grande por extenso, e `--lambda 1e300` geraria um nome de mais de 300 caracteres, acima do limite de nome de arquivo dos sistemas de arquivos comuns (em geral 255). Sem o limite, esse erro só apareceria na gravação, depois de segmentar a imagem toda. Vinte caracteres cabem em qualquer inteiro até 10^19 (que tem 20 dígitos) e em valores com parte inteira e decimais razoáveis; `99999999999999999999`, lido como o `double` 1e20, já tem 21 caracteres e é recusado.

A mensagem mostra o valor com a menor precisão que o reproduz (de 1 a 17 algarismos), para exibir o número digitado e não o arredondado: `k 1e-07 nao cabe no nome das saidas (use no maximo 6 casas decimais e 20 caracteres)`, ou `k 0.1234567 nao cabe ...`.

Quem usa: `textoParametrosFH` (k e σ), `textoParametrosCousty` (cada λ) e `textoParametrosArborescencia` (λ e α), sempre antes de qualquer processamento da imagem. A IFT não tem parâmetros reais, e os inteiros (`--tam-min`, vizinhança, grade) são escritos com `std::to_string`, que já é exato.

### O CSV de métricas

As colunas e o significado de cada tempo estão na seção [Resultados](../../README.md#resultados) do README principal. Aqui, o mecanismo:

- `struct Medicao` guarda uma linha: textos `imagem`, `metodo`, `modo` e `parametros`; inteiros `largura`, `altura`, `vizinhanca` e `regioes`; e os cinco tempos em milissegundos.
- `campoCsv` põe cada texto entre aspas e duplica as aspas internas, para que um nome com vírgula (`"a,b"`) não quebre as colunas. Os números vão sem aspas.
- `registrarMedicao` monta a linha com `std::locale::classic()` e os tempos com `std::fixed` e 3 casas (`1e-7` ms vira `0.000`, e nunca há notação científica) e chama `acrescentarCsv` com o cabeçalho fixo.
- `acrescentarCsv(arquivo, cabecalho, linhas)` cria as pastas do caminho e decide se escreve o cabeçalho pelo tamanho do arquivo (`std::filesystem::file_size` com `std::error_code`): escreve quando o arquivo não existe, está vazio ou não tem tamanho legível (uma pasta, por exemplo; nesse caso a abertura logo adiante falha com `nao foi possivel abrir o CSV: <arquivo>`). Se o arquivo já tem conteúdo, lê a primeira linha (descartando um `\r` final, para aceitar um CSV salvo com fim de linha do Windows) e, se ela for diferente do cabeçalho esperado, lança `std::runtime_error` (`o CSV <arquivo> tem outras colunas: "<primeira linha>"`) **sem gravar nada**. É isso que impede misturar `--curva` e `--metricas` no mesmo arquivo, nas duas ordens. Depois abre em modo de acréscimo, grava, chama `flush` e `close` e confere `fail()`: disco cheio e falta de permissão só aparecem ao descarregar o buffer (`erro ao gravar o CSV: <arquivo>`).

`acrescentarCsv` não usa trava de arquivo: dois processos gravando no mesmo CSV ao mesmo tempo podem intercalar linhas. O `scripts/experimentos.sh` roda as execuções em sequência.

Em todos os métodos, as métricas são gravadas por último, depois das figuras e da saída padrão. Se a gravação do CSV falhar, as figuras já estão no disco, e o programa termina com 1.

## Os arquivos `App<Metodo>.cpp`

Os quatro seguem o mesmo esqueleto, e as diferenças estão nas seções abaixo:

```text
executar<Metodo>(op, img, msLeitura, msConversao):
    nome <- stem(op.imagem)
    parametros <- textoParametros<Metodo>(op, ...)    # recusa nomes inválidos ANTES de calcular
    [IFT] sementes <- grade ou CSV
    entrada <- op.mediana ? filtroMediana3x3(img) : img
    grafo <- construir(entrada)                       # cronometrado: ms_grafo
    rotulos <- segmentar(grafo)                       # cronometrado: ms_segmentacao
    para cada tipo de figura:                         # cronometrado: ms_saida
        salvar(figura(rotulos, img), caminhoSaida(op.saida, nome, metodo, cinza, parametros, tipo))
    imprimir resumo na saída padrão
    se op.metricas: registrarMedicao(op.metricas, Medicao{...})
    devolver 0
```

Dois princípios valem para todos:

- **Validar antes de calcular.** O texto dos parâmetros é montado (e, com ele, `numeroNoNome` e `caminhoSaida` são exercitados) antes de qualquer filtro ou grafo. Um parâmetro que geraria um nome inválido ou ambíguo é recusado em milissegundos, e não depois de segmentar uma imagem grande.
- **Filtros só na entrada do grafo.** A mediana (e, na F&H, a gaussiana) produz `entrada`, que só é usada para construir o grafo. As figuras `media`, `contornos` e `sementes` são desenhadas sobre `img`, a imagem lida no modo pedido e sem filtros: a figura mostra a partição sobre a imagem que o usuário forneceu, e a cor média de cada região é a dos pixels originais. No modo cinza, essas figuras são desenhadas sobre a imagem em cinza.

O `ms_preproc` de cada linha do CSV é `msConversao` (medido no `main`) mais o tempo da mediana e, na F&H, o da gaussiana. Todos os tempos usam `std::chrono::steady_clock`, por meio da função local `msDesde`.

### AppFH: Felzenszwalb e Huttenlocher

**Nome.** `textoParametrosFH(op, canais)` gera `k<k>-min<tam-min>-s<sigma>[-<estrategia>]-v<4|8>[-mediana]`, por exemplo `k300-min20-s0.8-canais-v8`. A estratégia de cor só entra quando a imagem a segmentar tem 3 canais (`canais == 3`, com `img.canais` passado por `executarFH`). No modo cinza, ou numa imagem de 1 canal como a `camera` mesmo no modo `cor`, `segmentarFH` faz uma única execução e a estratégia não tem efeito; deixá-la fora do nome evita registrar `canais` e `rgb` como se fossem resultados diferentes. O [scripts/experimentos.sh](../../scripts/experimentos.sh) usa esse comportamento: só roda a variante `rgb` quando a saída padrão da execução `canais` contém `-canais-`. Se `numeroNoNome` recusar k ou σ, a mensagem é `Erro nos parametros da fh: ...` e o código é 1.

**Pipeline.**

1. Monta `ParametrosFH` (`k`, `tamanhoMinimo`, `sigma` e `cor`, com `"rgb"` virando `EstrategiaCor::Rgb` e qualquer outro valor, `EstrategiaCor::Canais`) e a `Vizinhanca`.
2. Com `--mediana`, aplica `filtroMediana3x3`. A mediana vem antes da gaussiana, que é feita dentro de `segmentarFH`.
3. Chama `segmentarFH(entrada, viz, p, &t)`, que suaviza, monta o grafo (na estratégia `canais`, um por canal e um de cor para o pós-processamento) e segmenta, preenchendo `TemposFH` com os tempos dessas três etapas. A estratégia de cor é decidida lá dentro; ver [src/segmentacao/README.md](../segmentacao/README.md).
4. `ms_preproc` = conversão + mediana + gaussiana (`t.msPreproc`); `ms_grafo` = `t.msGrafo`; `ms_segmentacao` = `t.msSegmentacao` (algoritmo, interseção e pós-processamento de tamanho mínimo).
5. Grava `regioes`, `media` e `contornos`.

`executarFH` não captura exceções de `segmentarFH`: uma exceção do módulo, como `sigma muito grande`, sobe até o `catch` do `main`.

**Saída padrão.** Três linhas, por exemplo:

```text
Imagem camera (512x512, modo cor, vizinhanca 8): k300-min20-s0.8-v8
Regioes: <R> | segmentacao: <ms> ms | grafo: <ms> ms | preproc: <ms> ms
Saidas em: saida/camera/fh/cor
```

A pasta da última linha é obtida chamando `caminhoSaida` com um tipo fictício `"x"` e tirando o nome do arquivo.

### AppCousty: vários λ de uma mesma MST

O `cousty` é o único método que aceita vários valores do parâmetro numa execução (`--lambdas 10,20,40,80`). O motivo vem do artigo de Cousty et al.: toda a hierarquia de quasi-flat zones é lida numa única árvore geradora mínima, e o corte λ é só um filtro das arestas da MST com peso `≤ λ`. A parte cara (grafo e Kruskal, com a ordenação das arestas) é feita uma vez, e cada λ adicional custa um percurso pelas `n − 1` arestas da MST com conjuntos disjuntos, mais a rotulação dos `n` pixels, e as suas três figuras.

**Nomes.** `parametrosDosLambdas(op)` gera, na ordem de `--lambdas`, `lambda<λ>-v<4|8>[-mediana]` para cada λ (`textoParametrosCousty`) e lança `std::invalid_argument` se algum λ não couber no nome (`numeroNoNome`) ou se dois λ derem o mesmo nome. A repetição é verificada pelo nome, e não pelo valor, porque o problema é um corte sobrescrever as figuras de outro. Ela é chamada antes de qualquer cálculo; o erro sai como `Erro: lambda repetido em --lambdas: 40` ou `Erro: lambda 1e-07 nao cabe no nome das saidas (...)`, com código 1. O mapa de saliência, que não depende de λ, usa `textoParametrosHierarquia(op)`: `hierarquia-v<4|8>[-mediana]`.

**Pipeline.**

1. Mediana opcional. O método não tem suavização, então `ms_preproc` = conversão + mediana.
2. `construirGrafo(entrada, viz)` (`ms_grafo`) e `kruskal(g)` (`msMst`), uma única vez.
3. Para cada λ, na ordem pedida: `zonasQuasePlanas(mst, λ)` (`msCorte`), `contarRegioes`, uma linha da tabela na saída padrão, as figuras `regioes`, `media` e `contornos`, e uma `Medicao` guardada num vetor.
4. `arvoreDeParticoes(mst)` e `mapaSaliencia(g, t)`, cronometrados juntos, e a figura `hierarquia-..._saliencia.png` (`imagemSaliencia`).
5. Com `--curva`, a curva regiões × λ (abaixo).
6. Com `--metricas`, as linhas guardadas no passo 3, uma por λ.

**Métricas por λ.** Cada λ vira uma linha. `ms_leitura`, `ms_preproc` e `ms_grafo` se repetem em todas, porque essas etapas são feitas uma vez. `ms_segmentacao` é `msMst + msCorte`: o tempo para obter aquela partição a partir do grafo, como numa execução só com esse λ, comparável ao `ms_segmentacao` da F&H, que também vai do grafo aos rótulos. `ms_saida` é o das três figuras daquele λ. A árvore de partições, a saliência e a curva são da hierarquia inteira, e não de uma partição: ficam fora do CSV, e os seus tempos saem só na saída padrão.

**A curva (`--curva <arquivo>`).** `lambdasDaCurva()` devolve os inteiros de 0 a 255, porque os pesos estão em [0, 255] nos dois modos: λ = 0 dá as zonas planas e λ = 255, uma única região. Com pesos inteiros (modo cinza), esses λ percorrem todos os cortes distintos, exceto o dos pixels isolados (λ < 0); com pesos reais (modo cor), são uma amostra. `curvaRegioes(mst, lambdas)`, em `src/segmentacao`, conta as regiões sem montar rótulos: uma floresta de `n` vértices e `m` arestas tem `n − m` componentes, então cada λ tem `n − #{arestas da MST com w ≤ λ}` regiões. `registrarCurva` grava as 256 linhas de uma vez, com as colunas `imagem,modo,vizinhanca,mediana,lambda,regioes` (`mediana` 0 ou 1, `lambda` por `textoNumero`), pelo mesmo `acrescentarCsv` das métricas. A curva usa a mesma MST dos cortes e não grava figuras; o `scripts/experimentos.sh` a obtém rodando o `cousty` com `--lambdas 0` e `--saida` numa pasta temporária. Se a gravação da curva falhar, o programa sai com 1 sem gravar as métricas.

**Saída padrão.** Um cabeçalho com o número de pixels e de arestas (com `--mediana`, a primeira linha traz também `, mediana` depois da vizinhança), os tempos de pré-processamento, grafo e MST, e uma tabela com uma linha por λ:

```text
Imagem camera (512x512, modo cor, vizinhanca 8): 262144 pixels, 1045506 arestas
Preproc: <ms> ms | grafo: <ms> ms | MST (Kruskal): <ms> ms

      lambda     regioes    corte (ms)     corte/MST
          10      <R>          <ms>          <p>%
...

Arvore de particoes + saliencia: <ms> ms
Saidas em: saida/camera/cousty/cor
Curva regioes x lambda (lambda = 0..255) em: <arquivo>      (só com --curva)
```

A coluna `corte/MST` é o tempo do corte em porcentagem do tempo da MST: mostra quanto custa cada λ adicional em relação à parte feita uma única vez.

### AppIFT: sementes, grade e colisão de nomes

**Nome.** `textoParametrosIFT(op)` não tem números reais; o nome é `<origem>-v<4|8>-<fmax|fsum>[-mediana]`. A origem é:

- sem `--sementes`: `grade<L>x<C>`, com `L = gradeY` e `C = gradeX` (`grade3x3` por padrão);
- com `--sementes`: o nome do CSV sem pasta e sem extensão, com `_` trocado por `-` (`dados/sementes/formas_ruido.csv` vira `formas-ruido`).

Só o nome do arquivo entra, e não o caminho, para que a mesma execução gere o mesmo nome em qualquer pasta ou máquina. O custo dessa escolha é a **colisão de nomes**: dois CSVs com o mesmo nome em pastas diferentes, dois nomes que só diferem em `_` × `-`, ou um CSV chamado `grade3x3.csv` e a grade padrão produzem o mesmo `<parametros>`, e a segunda execução sobrescreve as figuras da primeira sem aviso (conferido executando a `camera` com uma cópia das suas sementes chamada `grade3x3.csv`). O programa não guarda estado entre execuções e não tem como detectar isso; quem garante nomes únicos nos experimentos é o `scripts/experimentos.sh`, que termina com erro se duas execuções tiverem o mesmo nome. A colisão está documentada na seção [Resultados](../../README.md#resultados) do README principal.

Como a origem vem de um nome de arquivo escolhido pelo usuário, ela pode conter caracteres que `caminhoSaida` recusa (por exemplo, `\` num nome de arquivo no Linux). Por isso `executarIFT` chama `caminhoSaida` uma vez, com o tipo `"regioes"`, logo no início, só para validar; o erro sai como `Erro: parametros invalido no nome de saida: "..."`, antes de ler as sementes e de construir o grafo.

**Sementes.** Sem `--sementes`, `sementesEmGrade(largura, altura, gradeY, gradeX)` põe uma semente no centro de cada célula, com rótulos distintos de 0 a `L·C − 1`; uma grade maior que a imagem lança exceção, tratada no `main`. Com `--sementes`, `lerSementes(op.sementes, largura, altura, erro)` lê o CSV `x,y,rotulo` e confere cada linha contra as dimensões da imagem; qualquer problema sai como `Erro ao ler as sementes: <erro>` (com o número da linha) e código 1. O formato do CSV está em [dados/README.md](../../dados/README.md). As sementes são lidas antes da mediana e do grafo, para falhar cedo; o tempo dessa leitura não entra em nenhuma coluna.

**Pipeline.**

1. Mediana opcional; `ms_preproc` = conversão + mediana.
2. `listaAdjacencia(construirGrafo(entrada, viz))`: as duas etapas entram em `ms_grafo`, porque a IFT percorre vizinhos por lista de adjacência.
3. `ift(adj, largura, sementes, funcaoCusto)` (`ms_segmentacao`), com `FuncaoCustoIFT::Maximo` (`--custo max`, `f_max`) ou `FuncaoCustoIFT::Soma` (`--custo soma`, `f_sum`), devolve a floresta de caminhos ótimos com `rotulo` e `custo` por pixel. As regiões são contadas em `floresta.rotulo`.
4. Grava cinco figuras: `regioes`, `media`, `contornos`, `custo` (`mapaEmCinza(floresta.custo, ...)`) e `sementes` (`desenharSementes(img, sementes)`).

**Saída padrão**, por exemplo com `--sementes dados/sementes/camera.csv`:

```text
Imagem camera (512x512, modo cor, vizinhanca 8): camera-v8-fmax
Sementes: 10 | regioes: <R> | segmentacao: <ms> ms | grafo: <ms> ms | preproc: <ms> ms
Saidas em: saida/camera/ift/cor
```

`Sementes` é o número de sementes depois da leitura (linhas repetidas com o mesmo rótulo contam uma vez).

### AppArborescencia: λ da raiz virtual e α da assimetria

**Nome.** `textoParametrosArborescencia(op)` gera `lambda<λ>-alfa<α>-v<4|8>[-mediana]`, por exemplo `lambda30-alfa1-v8`. α sempre aparece, mesmo com o padrão, para que a versão simétrica (`alfa0`) e a assimétrica fiquem lado a lado na mesma pasta. É justamente esse par que torna `numeroNoNome` necessário: sem ele, `--alfa 0.0000001` viraria `alfa0` e sobrescreveria a versão simétrica. Erro de nome: `Erro nos parametros da arborescencia: ...`, código 1.

**Pipeline**, todo dentro de um `try`:

1. Mediana opcional.
2. `construirGrafoDirecionado(entrada, viz, op.alfa)` (`ms_grafo`): dois arcos por par de vizinhos, com `w(p→q) = d(p, q) + α·max(0, I(q) − I(p))`, em que subir de um pixel escuro para um claro custa mais.
3. `segmentarArborescencia(g, op.lambda)` (`ms_segmentacao`): acrescenta a raiz virtual ligada a cada pixel por um arco de custo λ, calcula a arborescência geradora mínima (Chu-Liu/Edmonds, versão de Tarjan) e rotula cada subárvore pendurada na raiz virtual como uma região. O tempo inclui os arcos da raiz virtual, a arborescência e os rótulos.

Fora do `try`, `ms_preproc` = conversão + mediana, e o `App` grava `regioes`, `media` e `contornos`.

Qualquer exceção dos três passos sai como `Erro na segmentacao por arborescencia: <what()>` e código 1. Pela linha de comando, λ e α negativos ou não finitos já são recusados em `interpretarOpcoes`, mas o `App` não depende disso: chamado direto (como nos testes), ele recusa esses valores com código 1 antes de gravar qualquer saída, porque `numeroNoNome` recusa os não finitos e os módulos lançam exceção para os negativos.

**Saída padrão.** Igual à da F&H; por exemplo, com `--alfa 0`:

```text
Imagem camera (512x512, modo cor, vizinhanca 8): lambda30-alfa0-v8
Regioes: <R> | segmentacao: <ms> ms | grafo: <ms> ms | preproc: <ms> ms
Saidas em: saida/camera/arborescencia/cor
```

## Saída padrão × saída de erro

A saída padrão só tem o resumo da execução (o que foi feito, quantas regiões e quanto tempo), e tudo o que é erro vai para `stderr`. Os scripts dependem disso: o `scripts/experimentos.sh` guarda a saída padrão de cada execução e procura `-canais-` na linha de parâmetros da `fh`. Os números que o relatório cita não vêm da saída padrão, e sim de `--metricas`, porque o CSV tem uma coluna por tempo e é lido pelo [scripts/figuras.py](../../scripts/figuras.py). Os valores de regiões e tempos dos experimentos estão em [resultados/README.md](../../resultados/README.md).

## Complexidade da camada

A camada em si é barata comparada aos métodos:

- `interpretarOpcoes`: O(número de argumentos + tamanho dos textos), um passe pela linha de comando.
- `numeroNoNome`, `textoNumero` e `caminhoSaida`: O(1) por chamada, no sentido de que não dependem da imagem: o texto de um `double` em notação fixa tem tamanho limitado (algumas centenas de caracteres no pior caso, como `1e300`), o que vai para o nome tem no máximo 20, e `caminhoSaida` é linear no tamanho dos textos que recebe.
- `acrescentarCsv`: lê só a primeira linha de um arquivo já existente e acrescenta no fim, sem reescrever o arquivo; o custo não cresce com o número de linhas já gravadas.
- No `cousty`, com `L` valores de λ, o custo é o de uma MST (O(m log m), dominado pela ordenação das `m` arestas) mais `L` cortes, cada um com um percurso pelas `n − 1` arestas da MST e pelos `n` pixels, em vez de `L` MSTs. A curva custa O(n log n + 256 log n) (ordenação dos pesos da MST e uma busca binária por λ).
- As figuras são lineares no número de pixels.

## Testes que cobrem a pasta

`make teste-opcoes` e os testes dos métodos (`make teste-felzenszwalb`, `teste-cousty`, `teste-ift`, `teste-arborescencia`), além de `make teste-visualizacao` para `Saidas.cpp`. Todos rodam em `make testes` e no CI.

- [testes/teste_opcoes.cpp](../../testes/teste_opcoes.cpp):
  - `testeOpcaoCustoIFT`: `--custo` padrão `max`, `max`, `soma`, valor inválido e `--custo` fora da IFT (no `copia`);
  - `testeValidacoes`: `--k 2.5 --sigma 0.8 --vizinhanca 4` aceitos; `--vizinhanca 04`, `--k 0x10` e `--tam-min 0` recusados (nos dois últimos, o teste confere o nome da opção na mensagem); `copia` com `--mediana` e com `--metricas`; uma pasta no lugar da imagem (`Nao e um arquivo`) e no lugar das sementes (`Sementes nao sao um arquivo`).
- [testes/teste_visualizacao.cpp](../../testes/teste_visualizacao.cpp): `testeTextoNumero` (inteiros, decimais, `-0.0`, `0.1 + 0.2`, `1/3` e não finitos), `testeCaminhoSaida` (caminhos esperados e recusa de vazio, `_`, `/` e `\` nos parâmetros e no tipo), `testeMedicao` (cabeçalho, aspas, 3 casas fixas, tempos muito pequenos e muito grandes, pasta no lugar do CSV e, no Linux, `/dev/full` para a falha de escrita) e, no `main` do teste, a separação entre `cinza/` e `cor/`.
- [testes/teste_felzenszwalb.cpp](../../testes/teste_felzenszwalb.cpp): `testeNomeParametros`, com e sem a estratégia de cor (3 canais × 1 canal), `rgb`, `v4`, `-mediana` e o caminho completo de uma figura.
- [testes/teste_cousty.cpp](../../testes/teste_cousty.cpp): `testeNomeParametros` (nomes dos cortes e da hierarquia, λ = 10^6 sem notação científica, 1234567 ≠ 1234568, e `parametrosDosLambdas` com λ repetido, `0.0000001`, `0.9999999`, `1e300` e lista vazia); `testeCurvaCsv` (`lambdasDaCurva`, linhas da curva com aspas e acréscimo sem novo cabeçalho, tamanhos diferentes e a mistura de curva e métricas no mesmo arquivo, nas duas ordens); `testeExecutarCousty` (o app com `--mediana`, `--metricas` e `--curva`: três figuras por λ, figuras sobre a imagem sem filtro, uma linha de métricas por λ, saliência, 257 linhas na curva, e λ repetido terminando com 1 sem criar a pasta de saída).
- [testes/teste_ift.cpp](../../testes/teste_ift.cpp): `testeTextoParametrosIFT` (grade, `fsum`, `-mediana`, `_` trocado por `-`, pastas diferentes com o mesmo nome); `testeSaidasDoModoCinza` (`executarIFT` no modo cinza: figuras sobre a imagem em cinza, todas com 3 canais); `testeSaidasSeparadasPorFuncaoDeCusto` (`fmax` e `fsum` não se sobrescrevem); `testeVisualizacoesSemMediana` (com `--mediana`, a figura `media` usa a imagem sem filtro).
- [testes/teste_arborescencia.cpp](../../testes/teste_arborescencia.cpp): `testeNomeParametros` (padrões, `alfa0`, valores grandes sem notação científica, não finitos, `0.123456` aceito, `1e-7` e `1e300` recusados); `testeAppRecusaParametrosInvalidos` (λ ou α negativos, NaN, infinitos, `1e-7` e `1e300` dão código 1 sem criar a pasta); `testeAppGravaSaidas` (vizinhança, mediana e modo respeitados, figuras em RGB sobre a imagem sem filtro, linha do CSV e saída padrão).

O que não tem teste automatizado: o `main.cpp` (nenhum teste o liga), o `executarFH` inteiro, a leitura de `--lambdas` e de `--grade`, `Valor ausente`/`Valor vazio`, a ordem das verificações de `interpretarOpcoes` e as mensagens de imagem inexistente e de método desconhecido. Esses comportamentos foram conferidos executando o programa compilado.

## Onde aprofundar

- [src/README.md](../README.md): arquitetura geral e dependências entre as pastas.
- [src/segmentacao/README.md](../segmentacao/README.md): o que acontece dentro de `segmentarFH`, `zonasQuasePlanas`, `curvaRegioes`, `mapaSaliencia`, `ift`, `lerSementes` e `segmentarArborescencia`.
- [src/grafo/README.md](../grafo/README.md): `construirGrafo`, `listaAdjacencia`, `kruskal` e `construirGrafoDirecionado`.
- [src/imagem/README.md](../imagem/README.md): `Imagem::carregar`, `emCinza`, `filtroMediana3x3`, a gaussiana e as figuras gravadas pelos `App`.
- [testes/README.md](../../testes/README.md): como os testes são organizados e executados.
- [scripts/README.md](../../scripts/README.md): como `experimentos.sh` chama o programa e como `figuras.py` usa os nomes e o CSV.
- [README principal](../../README.md): [Uso](../../README.md#uso) (opções e padrões), [Resultados](../../README.md#resultados) (nomes de saída, tipos de figura e colunas do CSV) e [Convenções](../../README.md#convenções).
- [dados/README.md](../../dados/README.md): o formato dos CSVs de sementes; [resultados/README.md](../../resultados/README.md): os números dos experimentos.
- Artigos em [docs/artigos/](../../docs/artigos/): o de Cousty et al. justifica uma única MST para todos os λ; o da F&H, a estratégia de cor por canais.
- [Perguntas da entrevista](../../docs/perguntas-entrevista.md): seção [Programa, Makefile e CI](../../docs/perguntas-entrevista.md#programa-makefile-e-ci-1) ("O que o `main` faz?", "Como a linha de comando é interpretada?", "Como os erros são tratados?") e seção [Saídas, filtros e métricas](../../docs/perguntas-entrevista.md#saídas-filtros-e-métricas-8) (caminho das saídas, o `_` reservado, CSV de métricas e medição dos tempos).
- [docs/README.md](../../docs/README.md): índice da documentação e guia de estudo.
