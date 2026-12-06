#pragma once

#include "grafo/GrafoImagem.hpp"
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"

// Segmentação de Felzenszwalb e Huttenlocher (IJCV, 2004).
//
// Int(C) é o maior peso da MST do componente C, e τ(C) = k / |C|. As arestas são
// percorridas em ordem não decrescente de peso; a aresta (a, b), com a ∈ C1 e b ∈ C2,
// une os dois componentes quando w(a, b) ≤ min(Int(C1) + τ(C1), Int(C2) + τ(C2)).
// Como a ordem é crescente, toda aresta usada numa união é uma aresta de Kruskal: o
// resultado é uma MST da qual foram retiradas arestas por um critério local e adaptativo.

// Canais segmenta R, G e B separadamente e faz a interseção, como no artigo (padrão).
// Rgb faz uma única execução com o peso de cor normalizado do grafo da imagem.
enum class EstrategiaCor { Canais, Rgb };

struct ParametrosFH {
    double k = 300;          // escala: valores maiores favorecem regiões maiores
    int tamanhoMinimo = 20;  // regiões menores são unidas a uma vizinha no pós-processamento
    double sigma = 0.8;      // desvio da gaussiana aplicada antes do grafo; 0 desliga
    EstrategiaCor cor = EstrategiaCor::Canais;
};

// Tempos de cada etapa de segmentarFH, em milissegundos.
struct TemposFH {
    double msPreproc = 0;      // suavização gaussiana
    double msGrafo = 0;        // construção do(s) grafo(s)
    double msSegmentacao = 0;  // algoritmo, interseção e pós-processamento
};

// Uma execução sobre um grafo pronto, com pós-processamento de tamanho mínimo.
// Não altera g. Devolve rótulos contíguos de 0 a R − 1 na ordem dos pixels.
// Exige k ≥ 0 e tamanhoMinimo ≥ 1 (1 desliga o pós-processamento).
Rotulos felzenszwalb(const GrafoImagem& g, double k, int tamanhoMinimo);

// Ponto de entrada do app: suaviza, monta o(s) grafo(s) e segmenta. Em imagem de 1
// canal faz uma execução. Em cor, com Canais, segmenta cada canal, coloca dois pixels
// vizinhos na mesma região só se estão juntos nas três segmentações e, como a
// interseção pode criar regiões pequenas, refaz o pós-processamento de tamanho mínimo
// com os pesos de cor. Se tempos não for nulo, preenche os tempos das etapas.
Rotulos segmentarFH(const Imagem& img, Vizinhanca viz, const ParametrosFH& p,
                    TemposFH* tempos = nullptr);
