#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"

// TEMPORÁRIO: cópia do contrato da issue #3, só para a #5 compilar enquanto a #3 não
// entra na develop. Ao integrar a #3, este arquivo deve ser substituído pelo dela.

struct ArvoreGeradora {
    int largura = 0, altura = 0;
    std::vector<Aresta> arestas;  // na ORDEM em que o Kruskal as aceitou (pesos não decrescentes)
    double pesoTotal = 0;
};

ArvoreGeradora kruskal(const GrafoImagem& g);  // não altera g; empates resolvidos de forma estável
