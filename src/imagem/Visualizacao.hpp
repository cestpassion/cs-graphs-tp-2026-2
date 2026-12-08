#pragma once
#include <vector>
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"
#include "segmentacao/Semente.hpp"

// Visualizações dos resultados. Toda imagem devolvida tem 3 canais (RGB, sem alfa), mesmo
// quando a entrada é em cinza.

// A imagem em 3 canais: em cinza, o valor é repetido em R, G e B; uma imagem RGB é copiada.
// Lança std::invalid_argument se a imagem não tiver 1 ou 3 canais ou dados incompatíveis.
Imagem emRgb(const Imagem& img);
// Numera os rótulos pela ordem da primeira ocorrência.
Rotulos compactarRotulos(const Rotulos& r);
// Conta rótulos distintos.
int contarRegioes(const Rotulos& r);
// Uma cor por região, reproduzível para a mesma semente. Os rótulos são compactados e a cor
// de cada um é gerada por matiz no ângulo áureo e mistura splitmix64, de modo que rótulos
// pequenos e consecutivos (em geral regiões vizinhas) recebem cores bem distintas.
Imagem coresAleatorias(const Rotulos& r, int largura, int altura, unsigned semente = 2026);
// Pinta cada região com a média dos pixels originais.
Imagem corMedia(const Rotulos& r, const Imagem& original);
// Marca fronteiras com vizinhos à direita e abaixo.
Imagem contornos(const Rotulos& r, const Imagem& original);
// Mapa de valores por pixel (saliência, custos da IFT) em tons de cinza, com 3 canais
// iguais. Os valores finitos são levados linearmente de [mín, máx] (calculados só sobre os
// finitos) para [0, 255]; um mapa constante fica todo em 0. +inf vira 255 (branco, "além do
// máximo"); −inf e NaN viram 0. A normalização não estoura mesmo quando máx − mín não é
// representável em double.
Imagem mapaEmCinza(const std::vector<double>& valores, int largura, int altura);
// Raio, em pixels, dos marcadores de desenharSementes: max(2, min(largura, altura) / 100),
// para que continuem visíveis em imagens grandes (5 numa imagem 512 × 512).
int raioDasSementes(int largura, int altura);
// Desenha um disco de raio raioDasSementes por semente sobre a imagem, com uma cor por
// rótulo (mesmo esquema de coresAleatorias, com semente fixa) e um contorno de 1 pixel em
// preto ou branco, o que contrastar com essa cor. Marcadores próximos podem se sobrepor,
// mas o pixel de cada semente fica sempre com a cor do seu rótulo. Lança
// std::invalid_argument se uma semente estiver fora da imagem.
Imagem desenharSementes(const Imagem& original, const std::vector<Semente>& sementes);
