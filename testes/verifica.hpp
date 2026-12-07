#pragma once

#include <cmath>
#include <iostream>

// contador global de falhas
inline int& falhasVerifica() {
    static int falhas = 0;
    return falhas;
}

// imprime o resumo e devolve o código de saída do teste: 0 se nenhuma verificação falhou
inline int resultadoVerifica() {
    if (falhasVerifica() == 0) {
        std::cout << "Todos os testes passaram\n";
        return 0;
    }
    std::cout << falhasVerifica() << " verificacao(oes) falhou(aram)\n";
    return 1;
}

#define VERIFICA(cond)                                                           \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falhou: " #cond "\n"; \
            ++falhasVerifica();                                                  \
        }                                                                        \
    } while (0)

#define VERIFICA_IGUAL(a, b)                                                                       \
    do {                                                                                           \
        const auto verificaA = (a);                                                                \
        const auto verificaB = (b);                                                                \
        if (!(verificaA == verificaB)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " #a " == " #b " falhou (" << verificaA \
                      << " vs " << verificaB << ")\n";                                             \
            ++falhasVerifica();                                                                    \
        }                                                                                          \
    } while (0)

#define VERIFICA_PERTO(a, b, eps)                                                                 \
    do {                                                                                          \
        const double verificaA = (a);                                                             \
        const double verificaB = (b);                                                             \
        if (std::fabs(verificaA - verificaB) > (eps)) {                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " #a " ~ " #b " falhou (" << verificaA \
                      << " vs " << verificaB << ")\n";                                            \
            ++falhasVerifica();                                                                   \
        }                                                                                         \
    } while (0)
