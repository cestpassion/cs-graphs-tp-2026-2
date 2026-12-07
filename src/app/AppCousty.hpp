#pragma once

#include <string>
#include <vector>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros de um corte λ no nome das saídas, com os termos separados por "-" (ver
// caminhoSaida): "lambda<λ>-v<4|8>", seguido de "-mediana" com --mediana; por exemplo,
// "lambda40-v8" e "lambda2.5-v4-mediana". λ é escrito por textoNumero, sem notação científica
// (1e6 → "1000000"). A vizinhança sempre aparece, para que as saídas de v4 e v8 não se
// sobrescrevam.
std::string textoParametrosCousty(const Opcoes& op, double lambda);

// Parâmetros do mapa de saliência, que vem da hierarquia inteira e não depende de λ:
// "hierarquia-v<4|8>", seguido de "-mediana" com --mediana.
std::string textoParametrosHierarquia(const Opcoes& op);

// textoParametrosCousty(op, λ) para cada λ de op.lambdas, na mesma ordem. Lança
// std::invalid_argument se dois λ tiverem o mesmo nome (repetidos ou com diferença abaixo de
// 1e-6, que textoNumero não distingue), o que faria um corte sobrescrever as figuras de outro,
// ou se o nome do arquivo passar de 255 bytes, o limite dos sistemas de arquivos comuns (por
// exemplo, λ = 1e300, que tem 301 algarismos). executarCousty chama esta função antes de
// qualquer cálculo.
std::vector<std::string> parametrosDosLambdas(const Opcoes& op);

// λ da curva regiões × λ (--curva): os inteiros de 0 a 255. Os pesos estão em [0, 255] nos dois
// modos, e a curva vai das zonas planas (λ = 0) a uma única região (λ = 255). Com pesos inteiros
// (modo cinza), esses λ percorrem todos os cortes distintos, exceto o dos singletons (λ < 0);
// com pesos reais (modo cor), são uma amostra deles.
std::vector<double> lambdasDaCurva();

// Acrescenta ao CSV da curva uma linha por λ, com as colunas imagem,modo,vizinhanca,mediana,
// lambda,regioes (mediana 0 ou 1; λ escrito por textoNumero), criando as pastas e o cabeçalho
// quando necessário (ver acrescentarCsv). Lança std::invalid_argument se lambdas e regioes
// tiverem tamanhos diferentes e std::runtime_error se o arquivo não puder ser aberto ou gravado.
void registrarCurva(const std::string& arquivoCsv, const std::string& imagem, const Opcoes& op,
                    const std::vector<double>& lambdas, const std::vector<int>& regioes);

// Executa grafoseg cousty: com --mediana, aplica o filtro de mediana a img (já no modo pedido);
// constrói UMA única MST, corta-a em cada λ de op.lambdas e grava, para cada λ, as saídas
// regioes, media e contornos (sobre img, sem o filtro), além do mapa de saliência; com --curva,
// acrescenta a curva regiões × λ da mesma MST, sem figuras. Imprime o número de regiões, o
// tempo da MST e o de cada corte, que mostra o custo de cada λ adicional. msLeitura é o tempo
// de leitura do arquivo e msConversao o da conversão para cinza (0 no modo cor), ambos medidos
// pelo main. Devolve o código de saída do programa (1 se parametrosDosLambdas recusar os λ ou
// se uma gravação de figura ou CSV falhar).
//
// Com --metricas, grava uma linha por λ, com as colunas da F&H (registrarMedicao):
// - parametros: textoParametrosCousty(op, λ); regioes: regiões do corte λ;
// - ms_leitura, ms_preproc e ms_grafo: iguais em todas as linhas, porque a leitura, o
//   pré-processamento (conversão para cinza e mediana; o método não tem suavização) e o grafo
//   são feitos uma vez;
// - ms_segmentacao: MST (Kruskal, com a ordenação das arestas) + corte daquele λ, isto é, o
//   tempo para obter aquela partição a partir do grafo, como numa execução só com esse λ. É
//   comparável ao ms_segmentacao da F&H, que também vai do grafo aos rótulos. A MST é a mesma
//   em todas as linhas; o custo de cada corte adicional é ms_segmentacao menos o tempo da MST,
//   impresso na saída padrão;
// - ms_saida: geração e gravação das três figuras daquele λ.
// A árvore de partições, o mapa de saliência e a curva representam a hierarquia inteira, e não
// uma partição: não entram no CSV, e o tempo da árvore e da saliência sai na saída padrão.
int executarCousty(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao);
