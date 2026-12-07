// src/grafo/Kruskal.hpp
// Árvore (ou floresta) geradora mínima pelo algoritmo de Kruskal.
// Custo O(m log m), dominado pela ordenação das arestas.
#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"

struct ArvoreGeradora {
    int largura = 0;
    int altura = 0;
    std::vector<Aresta> arestas;  // na ORDEM em que o Kruskal as aceitou (pesos não decrescentes)
    double pesoTotal = 0;
};

// Árvore geradora mínima de g, sem alterar g. Empates de peso são resolvidos de forma
// estável (ordem original das arestas em g). Em grafo desconexo, devolve a floresta
// geradora mínima.
ArvoreGeradora kruskal(const GrafoImagem& g);
