#pragma once

#include <cmath>
#include <iostream>

// contador global de falhas
inline int& falhasVerifica() {
    static int falhas = 0;
    return falhas;
}

// verifica se testes passaram ou não baseado na quantidade de erros
inline int resultadoVerifica() {
    if (falhasVerifica() == 0) {
        std::cout << "Todos os testes passaram\n";
        return 0;
    }
    std::cout << falhasVerifica() << "verificacao(oes) falhou(aram)\n";
    return 1;
}

#define VERIFICA(cond)                                                           \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falhou: " #cond "\n"; \
            ++falhasVerifica();                                                  \
        }                                                                        \
    } while (0)

#define VERIFICA_IGUAL(a, b)                                                                 \
    do {                                                                                     \
        const auto va = (a);                                                                 \
        const auto vb = (b);                                                                 \
        if (!(va == vb)) {                                                                   \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " #a "==" #b << " falhou (" << va \
                      << "vs" << vb << ")\n";                                                \
            ++falhasVerifica();                                                              \
        }                                                                                    \
    } while (0)

#define VERIFICA_PERTO(a, b, eps)                                                             \
    do {                                                                                      \
        const double va = a;                                                                  \
        const double vb = b;                                                                  \
        if (std::fabs(va - vb) > eps) {                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " #a " ~ " #b << " falhou (" << va \
                      << "vs" << vb << ")\n";                                                 \
            ++falhasVerifica();                                                               \
        }                                                                                     \
    } while (0)
