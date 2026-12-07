#pragma once

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Executa `grafoseg cousty`: constrói UMA única MST da imagem, corta-a em cada λ de
// op.lambdas e grava, para cada λ, as saídas regioes, media e contornos, além do mapa
// de saliência. Imprime o número de regiões e o tempo de cada etapa. Devolve o código
// de saída do programa.
int executarCousty(const Opcoes& op, const Imagem& img);
