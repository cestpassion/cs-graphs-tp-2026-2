#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "imagem/Imagem.hpp"

// Modelagem da imagem como grafo simples, não direcionado e ponderado G = (V, E, w):
// cada pixel é um vértice, cada par de pixels vizinhos é ligado por uma aresta e
// w : E → [0, 255] mede o quanto os dois pixels diferem.

struct Aresta {
    int a, b;
    double peso;
};  // aresta não direcionada {a, b}

enum class Vizinhanca { Quatro = 4, Oito = 8 };

struct GrafoImagem {
    int largura = 0, altura = 0;
    std::vector<Aresta> arestas;                          // cada par {a, b} aparece uma única vez
    int numVertices() const { return largura * altura; }  // |V| = largura × altura
};

// Vértice do pixel (x, y): os pixels são numerados linha a linha, a partir de 0.
inline int indice(int x, int y, int largura) {
    return y * largura + x;
}

double pesoCinza(std::uint8_t p, std::uint8_t q);              // |p − q|
double pesoCor(const std::uint8_t* p, const std::uint8_t* q);  // ‖p − q‖₂ / √3

// Grafo da imagem com a vizinhança viz: usa pesoCinza (1 canal) ou pesoCor (3 canais).
// Lança std::invalid_argument, nesta ordem, se a largura ou a altura for negativa, se viz
// não for Quatro nem Oito, se img.canais não for 1 nem 3 ou se img.dados.size() diferir
// de largura × altura × canais.
GrafoImagem construirGrafo(const Imagem& img, Vizinhanca viz);

// Grafo de uma grade largura × altura com o peso fornecido por quem chama (testes e F&H
// canal a canal): a aresta {a, b} recebe peso(a, b), com os vértices dados por indice().
// Lança std::invalid_argument se a largura ou a altura for negativa ou se viz não for
// Quatro nem Oito.
GrafoImagem construirGrafo(int largura, int altura, Vizinhanca viz,
                           const std::function<double(int, int)>& peso);

struct Vizinho {
    int vertice;
    double peso;
};
using ListaAdjacencia = std::vector<std::vector<Vizinho>>;
ListaAdjacencia listaAdjacencia(const GrafoImagem& g);  // cada aresta nos dois sentidos
