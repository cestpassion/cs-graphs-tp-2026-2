#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"

// Segmentação hierárquica de Cousty, Najman, Kenmochi e Guimarães (JMIV, 2018).
//
// A λ-quasi-flat zone (λ-QFZ) de um pixel é o conjunto dos pixels ligados a ele por
// ALGUM caminho cujas arestas pesam no máximo λ. Variando λ, as partições são
// encaixadas e formam uma hierarquia, que é a mesma do grafo e de qualquer MST dele:
// por isso basta trabalhar com as n − 1 arestas da MST.

// Árvore de partições binária: cada união do Kruskal cria um nó com altitude = peso da
// aresta. Folhas 0..n−1 são os pixels; nós internos n..2n−2. Raiz: pai = −1.
struct ArvoreParticoes {
    std::vector<int> pai;
    std::vector<double> altitude;  // 0 nas folhas; não decresce do filho para o pai
};

ArvoreParticoes arvoreDeParticoes(const ArvoreGeradora& mst);

// Corte λ: componentes da MST restrita às arestas com w ≤ λ, rotulados de 0 a R − 1
// na ordem em que aparecem na imagem.
Rotulos zonasQuasePlanas(const ArvoreGeradora& mst, double lambda);

// Número de regiões do corte λ sem montar os rótulos: n − #{arestas da MST com w ≤ λ}.
int numRegioes(const ArvoreGeradora& mst, double lambda);

// Mapa de saliência: um valor por aresta de g, na mesma ordem de g.arestas. A saliência
// de {x, y} é o menor λ em que x e y ficam na mesma λ-QFZ, ou seja, a altitude do
// ancestral comum mais baixo de x e y na árvore de partições (+inf se não houver).
std::vector<double> mapaSaliencia(const GrafoImagem& g, const ArvoreParticoes& t);

// Visualização (1 canal): cada pixel recebe a maior saliência das suas arestas,
// normalizada para [0, 255] pela maior saliência finita.
Imagem imagemSaliencia(const GrafoImagem& g, const std::vector<double>& saliencia);
