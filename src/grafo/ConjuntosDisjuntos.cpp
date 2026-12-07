// src/grafo/ConjuntosDisjuntos.cpp
#include "grafo/ConjuntosDisjuntos.hpp"

#include <utility>

ConjuntosDisjuntos::ConjuntosDisjuntos(int n) : pai_(n), tamanho_(n, 1), numConjuntos_(n) {
    for (int elemento = 0; elemento < n; ++elemento) {
        pai_[elemento] = elemento;
    }
}

int ConjuntosDisjuntos::raiz(int x) {
    // Sobe até a raiz (sem recursão, para não estourar a pilha).
    int raizEncontrada = x;
    while (pai_[raizEncontrada] != raizEncontrada) {
        raizEncontrada = pai_[raizEncontrada];
    }

    // Compressão de caminho: todo mundo do caminho passa a apontar para a raiz.
    while (pai_[x] != raizEncontrada) {
        int proximo = pai_[x];
        pai_[x] = raizEncontrada;
        x = proximo;
    }
    return raizEncontrada;
}

int ConjuntosDisjuntos::unir(int a, int b) {
    int raizA = raiz(a);
    int raizB = raiz(b);
    if (raizA == raizB) {
        return raizA;  // já estão no mesmo conjunto
    }

    // União por tamanho: o conjunto menor entra embaixo do maior.
    if (tamanho_[raizA] < tamanho_[raizB]) {
        std::swap(raizA, raizB);
    }
    pai_[raizB] = raizA;
    tamanho_[raizA] += tamanho_[raizB];
    --numConjuntos_;
    return raizA;
}

int ConjuntosDisjuntos::tamanho(int x) {
    return tamanho_[raiz(x)];
}

int ConjuntosDisjuntos::numConjuntos() const {
    return numConjuntos_;
}
