#pragma once
#include <vector>

// Resultado de um método de segmentação (R = número de regiões).
using Rotulos = std::vector<int>;  // um rótulo por pixel (indice = y*largura + x), contíguos 0..R-1
