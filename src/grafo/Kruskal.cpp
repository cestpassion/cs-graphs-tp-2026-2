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
    // Uma árvore geradora tem n - 1 arestas; uma floresta, menos.
    arvore.arestas.reserve(static_cast<std::size_t>(std::max(numVertices - 1, 0)));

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

        // Só aceita a aresta se as extremidades estão em componentes diferentes; se estão
        // na mesma, ela fecharia um ciclo.
        const int raizA = componentes.raiz(aresta.a);
        const int raizB = componentes.raiz(aresta.b);
        if (raizA != raizB) {
            // unir recebe as raízes já encontradas, então não percorre os caminhos de novo.
            componentes.unir(raizA, raizB);
            arvore.arestas.push_back(aresta);  // guarda na ordem de aceitação
            arvore.pesoTotal += aresta.peso;
        }
    }
    return arvore;
}
