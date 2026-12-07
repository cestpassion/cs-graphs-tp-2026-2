#pragma once
#include "imagem/Imagem.hpp"

// Convolução gaussiana separável (horizontal e depois vertical) em cada canal, com núcleo
// normalizado de raio ⌈4σ⌉ e bordas replicadas.
// - σ ≤ 0 devolve uma cópia de img (a suavização fica desligada).
// - Lança std::invalid_argument se σ não for finito ou se σ > 2500 (núcleo grande demais).
// O resultado é arredondado para 8 bits por canal. Assim, os pesos do grafo da F&H são
// calculados sobre a imagem suavizada já arredondada, enquanto a implementação dos autores
// mantém a imagem suavizada em float.
Imagem suavizacaoGaussiana(const Imagem& img, double sigma);
// Aplica mediana 3x3 em cada canal, com bordas replicadas.
Imagem filtroMediana3x3(const Imagem& img);
