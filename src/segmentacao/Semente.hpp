#pragma once
// Posição e rótulo de uma semente da IFT; coordenadas começam em zero. Fica em um cabeçalho
// próprio para que a IFT e desenharSementes (Visualizacao.hpp) usem o mesmo tipo sem
// dependência circular.
struct Semente {
    int x, y, rotulo;
};
