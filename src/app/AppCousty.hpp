#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros de um corte λ no nome das saídas, com os termos separados por "-" (ver
// caminhoSaida): "lambda<λ>-v<4|8>", seguido de "-mediana" com --mediana; por exemplo,
// "lambda40-v8" e "lambda2.5-v4-mediana". λ é escrito por textoNumero, sem notação científica
// (1e6 → "1000000"). A vizinhança sempre aparece, para que as saídas de v4 e v8 não se
// sobrescrevam.
std::string textoParametrosCousty(const Opcoes& op, double lambda);

// Parâmetros do mapa de saliência, que representa a hierarquia inteira e não depende de λ:
// "hierarquia-v<4|8>", seguido de "-mediana" com --mediana.
std::string textoParametrosHierarquia(const Opcoes& op);

// Executa grafoseg cousty: com --mediana, aplica o filtro de mediana a img (já no modo pedido);
// constrói UMA única MST, corta-a em cada λ de op.lambdas e grava, para cada λ, as saídas
// regioes, media e contornos (sobre img, sem o filtro), além do mapa de saliência. Imprime o
// número de regiões, o tempo da MST e o de cada corte, que mostra o custo de cada λ adicional.
// msLeitura é o tempo de leitura do arquivo e msConversao o da conversão para cinza (0 no modo
// cor), ambos medidos pelo main. Devolve o código de saída do programa (1 se dois λ tiverem o
// mesmo nome ou se uma gravação falhar).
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
