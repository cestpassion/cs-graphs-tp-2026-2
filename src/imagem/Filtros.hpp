#pragma once
#include "imagem/Imagem.hpp"

// Aplica convolução gaussiana separável com bordas replicadas.
Imagem suavizacaoGaussiana(const Imagem& img, double sigma);
// Aplica mediana 3x3 em cada canal, com bordas replicadas.
Imagem filtroMediana3x3(const Imagem& img);
