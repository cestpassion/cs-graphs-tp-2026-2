#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "grafo/GrafoImagem.hpp"

namespace {

int falhas = 0;

void verificar(bool condicao, const char* descricao) {
    if (!condicao) {
        std::cerr << "FALHOU: " << descricao << '\n';
        ++falhas;
    }
}

bool quaseIgual(double a, double b) { return std::fabs(a - b) < 1e-9; }

long long arestasEsperadas(long long l, long long a, Vizinhanca viz) {
    long long total = (l - 1) * a + l * (a - 1);
    if (viz == Vizinhanca::Oito) {
        total += 2 * (l - 1) * (a - 1);
    }
    return total;
}

GrafoImagem grafoUnitario(int largura, int altura, Vizinhanca viz) {
    return construirGrafo(largura, altura, viz, [](int, int) { return 1.0; });
}

// Grafo simples (West, Def. 1.1.4): sem laços, sem pares repetidos e, aqui, sem
// vértices fora da imagem.
bool grafoSimplesValido(const GrafoImagem& g) {
    std::set<std::pair<int, int>> pares;
    const int n = g.numVertices();
    for (const Aresta& e : g.arestas) {
        if (e.a == e.b || e.a < 0 || e.b < 0 || e.a >= n || e.b >= n) {
            return false;
        }
        const auto par = e.a < e.b ? std::make_pair(e.a, e.b) : std::make_pair(e.b, e.a);
        if (!pares.insert(par).second) {
            return false;
        }
    }
    return true;
}

// Toda aresta liga pixels a distância de Chebyshev 1 (vizinhança 8) ou de
// Manhattan 1 (vizinhança 4): nada atravessa a borda de uma linha para a outra.
bool somenteVizinhos(const GrafoImagem& g, Vizinhanca viz) {
    for (const Aresta& e : g.arestas) {
        const int dx = std::abs(e.a % g.largura - e.b % g.largura);
        const int dy = std::abs(e.a / g.largura - e.b / g.largura);
        const bool vizinho = viz == Vizinhanca::Quatro ? dx + dy == 1 : dx <= 1 && dy <= 1;
        if (!vizinho) {
            return false;
        }
    }
    return true;
}

void testarContagemEEstrutura() {
    const int tamanhos[][2] = {{1, 1}, {1, 7}, {7, 1}, {2, 2}, {5, 3}, {3, 5}, {16, 9}};
    for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
        for (const auto& t : tamanhos) {
            const GrafoImagem g = grafoUnitario(t[0], t[1], viz);
            verificar(static_cast<long long>(g.arestas.size()) ==
                          arestasEsperadas(t[0], t[1], viz),
                      "numero de arestas segue a formula");
            verificar(g.numVertices() == t[0] * t[1], "numero de vertices e L x A");
            verificar(grafoSimplesValido(g), "sem lacos, sem pares repetidos e dentro da imagem");
            verificar(somenteVizinhos(g, viz), "arestas so ligam pixels vizinhos");
        }
    }
}

void testarCasosPequenos() {
    verificar(grafoUnitario(1, 1, Vizinhanca::Oito).arestas.empty(), "1x1 nao tem arestas");
    verificar(grafoUnitario(0, 0, Vizinhanca::Oito).arestas.empty(), "0x0 nao tem arestas");
    // 1xN e Nx1 são caminhos: a vizinhança 8 não acrescenta diagonais.
    verificar(grafoUnitario(1, 6, Vizinhanca::Oito).arestas.size() == 5, "1x6 tem 5 arestas");
    verificar(grafoUnitario(6, 1, Vizinhanca::Oito).arestas.size() == 5, "6x1 tem 5 arestas");

    bool lancou = false;
    try {
        grafoUnitario(-1, 3, Vizinhanca::Quatro);
    } catch (const std::invalid_argument&) {
        lancou = true;
    }
    verificar(lancou, "dimensoes negativas sao rejeitadas");
}

void testarPesos() {
    verificar(quaseIgual(pesoCinza(10, 250), 240.0), "pesoCinza(10, 250) = 240");
    verificar(quaseIgual(pesoCinza(250, 10), 240.0), "pesoCinza e simetrico");
    verificar(quaseIgual(pesoCinza(77, 77), 0.0), "pesoCinza de pixels iguais e 0");

    const std::uint8_t preto[3] = {0, 0, 0};
    const std::uint8_t branco[3] = {255, 255, 255};
    const std::uint8_t c345[3] = {3, 4, 0};
    verificar(quaseIgual(pesoCor(preto, c345), 5.0 / std::sqrt(3.0)),
              "pesoCor((0,0,0), (3,4,0)) = 5/sqrt(3)");
    verificar(quaseIgual(pesoCor(preto, branco), 255.0), "pesoCor(preto, branco) = 255");
    verificar(quaseIgual(pesoCor(branco, preto), pesoCinza(0, 255)),
              "maximo de cor igual ao maximo de cinza");
}

void testarGrafoDeImagem() {
    // Imagem cinza 2x2: [0 10; 20 30]
    Imagem cinza;
    cinza.largura = 2;
    cinza.altura = 2;
    cinza.canais = 1;
    cinza.dados = {0, 10, 20, 30};
    const GrafoImagem g = construirGrafo(cinza, Vizinhanca::Oito);
    verificar(g.arestas.size() == 6, "2x2 com vizinhanca 8 tem 6 arestas");
    for (const Aresta& e : g.arestas) {
        verificar(quaseIgual(e.peso, pesoCinza(cinza.dados[e.a], cinza.dados[e.b])),
                  "peso da aresta em cinza vem dos pixels extremos");
    }

    // Imagem colorida 2x1: preto e branco
    Imagem cor;
    cor.largura = 2;
    cor.altura = 1;
    cor.canais = 3;
    cor.dados = {0, 0, 0, 255, 255, 255};
    const GrafoImagem gc = construirGrafo(cor, Vizinhanca::Quatro);
    verificar(gc.arestas.size() == 1 && quaseIgual(gc.arestas[0].peso, 255.0),
              "peso da aresta em cor vem de pesoCor");

    Imagem invalida = cinza;
    invalida.canais = 4;
    bool lancou = false;
    try {
        construirGrafo(invalida, Vizinhanca::Quatro);
    } catch (const std::invalid_argument&) {
        lancou = true;
    }
    verificar(lancou, "imagem com 4 canais e rejeitada");
}

void testarListaAdjacencia() {
    for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
        const GrafoImagem g = construirGrafo(7, 5, viz, [](int a, int b) { return a + b; });
        const ListaAdjacencia adj = listaAdjacencia(g);
        verificar(static_cast<int>(adj.size()) == g.numVertices(), "uma lista por vertice");

        std::size_t somaGraus = 0;
        for (const auto& lista : adj) {
            somaGraus += lista.size();
        }
        verificar(somaGraus == 2 * g.arestas.size(), "soma dos graus e 2|E|");

        // Cada aresta aparece nos dois sentidos, com o mesmo peso.
        for (const Aresta& e : g.arestas) {
            bool ida = false, volta = false;
            for (const Vizinho& v : adj[e.a]) {
                ida = ida || (v.vertice == e.b && quaseIgual(v.peso, e.peso));
            }
            for (const Vizinho& v : adj[e.b]) {
                volta = volta || (v.vertice == e.a && quaseIgual(v.peso, e.peso));
            }
            verificar(ida && volta, "aresta presente nos dois sentidos com o mesmo peso");
        }

        const int grauMaximo = viz == Vizinhanca::Quatro ? 4 : 8;
        verificar(static_cast<int>(adj[indice(3, 2, 7)].size()) == grauMaximo,
                  "pixel interno tem grau igual a vizinhanca");
        verificar(adj[indice(0, 0, 7)].size() == (viz == Vizinhanca::Quatro ? 2u : 3u),
                  "canto tem grau 2 (viz. 4) ou 3 (viz. 8)");
    }
}

}  // namespace

int main() {
    testarContagemEEstrutura();
    testarCasosPequenos();
    testarPesos();
    testarGrafoDeImagem();
    testarListaAdjacencia();

    if (falhas > 0) {
        std::cerr << falhas << " verificacao(oes) falharam\n";
        return 1;
    }
    std::cout << "teste_grafo: ok\n";
    return 0;
}
