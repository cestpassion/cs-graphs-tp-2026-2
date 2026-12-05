// Union-find com uniao por tamanho e compressao de caminho iterativa.
// Custo amortizado O(alpha(n)) por operacao.

#pragma once

#include <vector>

class ConjuntosDisjuntos {
public:
    // (0 .. n-1).
    explicit ConjuntosDisjuntos(int n);

    int raiz(int x);

    // Une os conjuntos de a e b (o menor entra no maior). Devolve a raiz resultante.
    int unir(int a, int b);

    int tamanho(int x);

    // Quantos conjuntos distintos existem agora.
    int numConjuntos() const;

private:
    std::vector<int> pai_;      // pai_[x] = pai de x (a raiz aponta para si mesma)
    std::vector<int> tamanho_;  // numero de elementos; so vale nas raizes
    int numConjuntos_;
};
