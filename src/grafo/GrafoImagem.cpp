#include "grafo/GrafoImagem.hpp"

#include <cmath>
#include <cstdlib>

double pesoCinza(std::uint8_t p, std::uint8_t q) {
    return std::abs(static_cast<int>(p) - static_cast<int>(q));
}

// A maior distância euclidiana entre duas cores RGB é a de preto a branco, 255·√3.
// Dividir por √3 leva o peso de cor para [0, 255], a mesma escala do cinza, para que
// um mesmo k ou λ tenha o mesmo significado nos dois modos.
double pesoCor(const std::uint8_t* p, const std::uint8_t* q) {
    double soma = 0.0;
    for (int c = 0; c < 3; ++c) {
        const double d = static_cast<double>(p[c]) - static_cast<double>(q[c]);
        soma += d * d;
    }
    return std::sqrt(soma) / std::sqrt(3.0);
}
