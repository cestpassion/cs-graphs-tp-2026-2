#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros de um corte λ no nome das saídas, com os termos separados por "-" (ver
// caminhoSaida): "lambda<λ>-v<4|8>", seguido de "-mediana" com --mediana; por exemplo,
// "lambda40-v8" e "lambda2.5-v4-mediana". λ é escrito por textoNumero, sem notação científica
// (1e6 → "1000000"). A vizinhança sempre aparece, para que as saídas de v4 e v8 não se
// sobrescrevam.
std::string textoParametrosCousty(const Opcoes& op, double lambda);

// Parâmetros do mapa de saliência, que representa a hierarquia inteira e não depende de λ:
// "hierarquia-v<4|8>", seguido de "-mediana" com --mediana.
std::string textoParametrosHierarquia(const Opcoes& op);

// Executa grafoseg cousty: constrói UMA única MST da imagem (já no modo pedido), corta-a em
// cada λ de op.lambdas e grava, para cada λ, as saídas regioes, media e contornos, além do mapa
// de saliência. Imprime o número de regiões e o tempo de cada etapa. Devolve o código de saída
// do programa (1 se dois λ tiverem o mesmo nome ou se uma gravação falhar).
int executarCousty(const Opcoes& op, const Imagem& img);
