// src/grafo/Kruskal.cpp
#include "grafo/Kruskal.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>

#include "grafo/ConjuntosDisjuntos.hpp"

ArvoreGeradora kruskal(const GrafoImagem& g) {
    ArvoreGeradora arvore;
    arvore.largura = g.largura;
    arvore.altura = g.altura;

    const int numVertices = g.numVertices();

    // Ordena um vetor de ÍNDICES das arestas (o grafo de entrada não é tocado).
    // stable_sort mantém a ordem original nos empates, então o resultado é determinístico.
    std::vector<int> ordemDasArestas(g.arestas.size());
    std::iota(ordemDasArestas.begin(), ordemDasArestas.end(), 0);
    std::stable_sort(ordemDasArestas.begin(), ordemDasArestas.end(),
                     [&g](int indiceA, int indiceB) {
                         return g.arestas[indiceA].peso < g.arestas[indiceB].peso;
                     });

    ConjuntosDisjuntos componentes(numVertices);

    // O laço para sozinho quando sobra 1 componente: a árvore está completa (n - 1 arestas).
    for (std::size_t posicao = 0;
         posicao < ordemDasArestas.size() && componentes.numConjuntos() > 1; ++posicao) {
        const Aresta& aresta = g.arestas[ordemDasArestas[posicao]];

        const bool formariaCiclo = componentes.raiz(aresta.a) == componentes.raiz(aresta.b);
        if (!formariaCiclo) {
            componentes.unir(aresta.a, aresta.b);
            arvore.arestas.push_back(aresta);  // guarda na ordem de aceitação
            arvore.pesoTotal += aresta.peso;
        }
    }
    return arvore;
}
