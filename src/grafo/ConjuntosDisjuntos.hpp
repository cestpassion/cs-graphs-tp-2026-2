// Union-find com união por tamanho e compressão de caminho iterativa.
// Custo amortizado O(α(n)) por operação.

#pragma once

#include <vector>

class ConjuntosDisjuntos {
public:
    // Cria n conjuntos unitários, um para cada elemento: {0}, {1}, ..., {n - 1}.
    explicit ConjuntosDisjuntos(int n);

    // Devolve a raiz (representante) do conjunto de x. Faz a compressão de caminho de
    // forma iterativa: todo elemento percorrido passa a apontar direto para a raiz.
    int raiz(int x);

    // Une os conjuntos de a e b (o menor entra no maior). Devolve a raiz resultante;
    // se a e b já estão no mesmo conjunto, nada muda e devolve a raiz comum.
    int unir(int a, int b);

    // Tamanho (número de elementos) do conjunto de x.
    int tamanho(int x);

    // Quantos conjuntos distintos existem agora.
    int numConjuntos() const;

private:
    std::vector<int> pai_;      // pai_[x] = pai de x (a raiz aponta para si mesma)
    std::vector<int> tamanho_;  // número de elementos; só vale nas raízes
    int numConjuntos_;
};
