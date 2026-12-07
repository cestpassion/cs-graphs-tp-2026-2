#pragma once

#include "grafo/GrafoImagem.hpp"
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"

// Segmentação de Felzenszwalb e Huttenlocher (IJCV, 2004).
//
// Int(C) é o maior peso da MST do componente C, e τ(C) = k / |C|. As arestas são
// percorridas em ordem não decrescente de peso; a aresta (a, b), com a ∈ C1 e b ∈ C2,
// une os dois componentes quando w(a, b) ≤ MInt(C1, C2) = min(Int(C1) + τ(C1),
// Int(C2) + τ(C2)), um critério local e adaptativo, e não um limiar global.
//
// Relação com a MST (Lema 1 do artigo): se uma aresta entre dois componentes é recusada,
// um deles já é final. Logo, cada união usa a aresta mais leve entre os dois componentes
// atuais e, antes do pós-processamento, as arestas de união formam uma MST de cada região
// (do subgrafo induzido por ela). A partição, em geral, NÃO é um corte da MST global:
// regiões texturizadas A e B (Int grande) ligadas por uma região uniforme e grande C
// (Int(C) = 0, k/|C| pequeno) podem ter as arestas A–C e C–B (peso 10) recusadas e a
// aresta A–B (peso 20) aceita, embora a MST global contenha A–C e C–B e não A–B
// (testeNaoECorteDaMstGlobal, em testes/teste_felzenszwalb.cpp).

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
// com os pesos de cor (adaptação nossa: o código dos autores faz uma única execução com a
// distância em RGB). Se tempos não for nulo, preenche os tempos das etapas.
Rotulos segmentarFH(const Imagem& img, Vizinhanca viz, const ParametrosFH& p,
                    TemposFH* tempos = nullptr);
