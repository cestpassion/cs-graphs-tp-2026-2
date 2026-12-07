// Union-find com união por tamanho e compressão de caminho iterativa.
// Custo amortizado O(α(n)) por operação.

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
    std::vector<int> tamanho_;  // número de elementos; só vale nas raízes
    int numConjuntos_;
};
