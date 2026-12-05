// src/grafo/Kruskal.hpp
// arvore (ou floresta) geradora minima pelo algoritmo de Kruskal.
// Custo O(m log m), dominado pela ordenacao das arestas.
#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"

struct ArvoreGeradora {
    int largura = 0;
    int altura = 0;
    std::vector<Aresta> arestas;  // na ORDEM em que o Kruskal as aceitou (pesos nao decrescentes)
    double pesoTotal = 0;
};

/** Nao altera g. Empates de peso sao resolvidos de forma estavel (ordem originaldas 
arestas em g). Em grafo desconexo devolve a floresta geradora mínima.*/
ArvoreGeradora kruskal(const GrafoImagem& g);
