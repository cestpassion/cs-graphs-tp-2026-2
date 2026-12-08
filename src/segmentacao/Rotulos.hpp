#pragma once
#include <vector>

// Resultado de um método de segmentação (R = número de regiões).
// Um rótulo por pixel (indice = y*largura + x), contíguos 0..R-1.
// Exceção: FlorestaOtima::rotulo da IFT mantém os rótulos das sementes
// e usa -1 em pixel inalcançável (ver IFT.hpp).
using Rotulos = std::vector<int>;
