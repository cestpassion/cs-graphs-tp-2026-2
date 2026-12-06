#pragma once
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"
#include "segmentacao/Semente.hpp"
#include <vector>

// Numera os rótulos pela ordem da primeira ocorrência.
Rotulos compactarRotulos(const Rotulos& r);
// Conta rótulos distintos.
int contarRegioes(const Rotulos& r);
// Gera cores reproduzíveis para cada região.
Imagem coresAleatorias(const Rotulos& r, int largura, int altura, unsigned semente = 2026);
// Pinta cada região com a média dos pixels originais.
Imagem corMedia(const Rotulos& r, const Imagem& original);
// Marca fronteiras com vizinhos à direita e abaixo.
Imagem contornos(const Rotulos& r, const Imagem& original);
// Normaliza valores finitos; não finitos são pretos.
Imagem mapaEmCinza(const std::vector<double>& valores, int largura, int altura);
// Desenha um quadrado por semente na imagem.
Imagem desenharSementes(const Imagem& original, const std::vector<Semente>& sementes);
