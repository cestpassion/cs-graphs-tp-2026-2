#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "imagem/Imagem.hpp"

// Versão direcionada do grafo da imagem (issue #7): cada par de pixels vizinhos vira
// dois arcos, p→q e q→p, cujos pesos podem ser diferentes.

struct Arco {
    int origem, destino;
    double peso;
};  // arco direcionado origem → destino

struct GrafoDirecionado {
    int largura = 0, altura = 0, numVertices = 0;  // numa imagem, numVertices = largura·altura
    std::vector<Arco> arcos;
};

// Dois arcos por par de vizinhos (4 ou 8), na ordem das arestas de construirGrafo, com
// w(p→q) = d(p, q) + alfa·max(0, I(q) − I(p)): d é pesoCinza ou pesoCor (escala [0, 255])
// e I é a intensidade de Imagem::emCinza(). Subir de escuro para claro custa mais; com
// alfa = 0 os dois sentidos pesam o mesmo. Lança std::invalid_argument se alfa não for
// finito e ≥ 0 ou se a imagem não tiver 1 ou 3 canais.
GrafoDirecionado construirGrafoDirecionado(const Imagem& img, Vizinhanca viz, double alfa);
