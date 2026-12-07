#include "grafo/GrafoDirecionado.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {

// w(p→q) = d(p, q) + α·max(0, I(q) − I(p)): só o sentido que sobe de intensidade é penalizado.
double pesoArco(double distancia, double intensidadeOrigem, double intensidadeDestino,
                double alfa) {
    return distancia + alfa * std::max(0.0, intensidadeDestino - intensidadeOrigem);
}

}  // namespace

GrafoDirecionado construirGrafoDirecionado(const Imagem& img, Vizinhanca viz, double alfa) {
    if (!std::isfinite(alfa) || alfa < 0) {
        throw std::invalid_argument("alfa deve ser finito e >= 0, recebeu " + std::to_string(alfa));
    }
    // O grafo não direcionado já valida a imagem e traz d(p, q) de cada par de vizinhos.
    const GrafoImagem base = construirGrafo(img, viz);
    const Imagem cinza = img.emCinza();

    GrafoDirecionado g;
    g.largura = base.largura;
    g.altura = base.altura;
    g.numVertices = base.numVertices();
    g.arcos.reserve(2 * base.arestas.size());
    for (const Aresta& e : base.arestas) {
        const double ia = cinza.dados[e.a];
        const double ib = cinza.dados[e.b];
        g.arcos.push_back({e.a, e.b, pesoArco(e.peso, ia, ib, alfa)});
        g.arcos.push_back({e.b, e.a, pesoArco(e.peso, ib, ia, alfa)});
    }
    return g;
}
