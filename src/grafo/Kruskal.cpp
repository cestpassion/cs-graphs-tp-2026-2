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

    // Ordena um vetor de INDICES das arestas (o grafo de entrada nao e' tocado).
    // stable_sort mantem a ordem original nos empates, entao o resultado e' deterministico.
    std::vector<int> ordemDasArestas(g.arestas.size());
    std::iota(ordemDasArestas.begin(), ordemDasArestas.end(), 0);
    std::stable_sort(ordemDasArestas.begin(), ordemDasArestas.end(),
                     [&g](int indiceA, int indiceB) {
                         return g.arestas[indiceA].peso < g.arestas[indiceB].peso;
                     });

    ConjuntosDisjuntos componentes(numVertices);

    // O laco para sozinho quando sobra 1 componente: a arvore esta completa (n - 1 arestas).
    for (std::size_t posicao = 0;
         posicao < ordemDasArestas.size() && componentes.numConjuntos() > 1; ++posicao) {
        const Aresta& aresta = g.arestas[ordemDasArestas[posicao]];

        const bool formariaCiclo = componentes.raiz(aresta.a) == componentes.raiz(aresta.b);
        if (!formariaCiclo) {
            componentes.unir(aresta.a, aresta.b);
            arvore.arestas.push_back(aresta);  // guarda na ordem de aceitacao
            arvore.pesoTotal += aresta.peso;
        }
    }
    return arvore;
}