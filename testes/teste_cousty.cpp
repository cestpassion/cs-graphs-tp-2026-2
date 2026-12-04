#include "segmentacao/Cousty.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <random>
#include <vector>

#include "verifica.hpp"

namespace {

// Kruskal de referência, só para os testes.
// TODO(#3): usar kruskal() da #3 quando ela entrar na develop.
ArvoreGeradora mstDeTeste(const GrafoImagem& g) {
    std::vector<Aresta> arestas = g.arestas;
    std::stable_sort(arestas.begin(), arestas.end(),
                     [](const Aresta& e, const Aresta& f) { return e.peso < f.peso; });
    std::vector<int> pai(g.numVertices());
    std::iota(pai.begin(), pai.end(), 0);
    auto raiz = [&pai](int x) {
        while (pai[x] != x) {
            x = pai[x] = pai[pai[x]];
        }
        return x;
    };
    ArvoreGeradora mst;
    mst.largura = g.largura;
    mst.altura = g.altura;
    for (const Aresta& e : arestas) {
        const int ra = raiz(e.a), rb = raiz(e.b);
        if (ra != rb) {
            pai[ra] = rb;
            mst.arestas.push_back(e);
            mst.pesoTotal += e.peso;
        }
    }
    return mst;
}

// Componentes do grafo COMPLETO restrito a w ≤ λ, por BFS e sem usar a MST.
// Rótulos na ordem de primeira aparição, como zonasQuasePlanas.
Rotulos componentesPorBusca(const GrafoImagem& g, double lambda) {
    const ListaAdjacencia adj = listaAdjacencia(g);
    Rotulos rotulos(g.numVertices(), -1);
    int proximo = 0;
    for (int s = 0; s < g.numVertices(); ++s) {
        if (rotulos[s] >= 0) {
            continue;
        }
        rotulos[s] = proximo;
        std::queue<int> fila;
        fila.push(s);
        while (!fila.empty()) {
            const int v = fila.front();
            fila.pop();
            for (const Vizinho& u : adj[v]) {
                if (u.peso <= lambda && rotulos[u.vertice] < 0) {
                    rotulos[u.vertice] = proximo;
                    fila.push(u.vertice);
                }
            }
        }
        ++proximo;
    }
    return rotulos;
}

// Pesos inteiros pequenos, para haver muitos empates.
GrafoImagem grafoAleatorio(int largura, int altura, Vizinhanca viz, unsigned semente) {
    std::mt19937 gerador(semente);
    std::uniform_int_distribution<int> dist(0, 9);
    return construirGrafo(largura, altura, viz, [&](int, int) { return double(dist(gerador)); });
}

void testeExemploAMao() {
    // Linha 0 —1— 1 —5— 2
    const GrafoImagem g = construirGrafo(3, 1, Vizinhanca::Quatro,
                                         [](int a, int) { return a == 0 ? 1.0 : 5.0; });
    const ArvoreGeradora mst = mstDeTeste(g);
    const ArvoreParticoes t = arvoreDeParticoes(mst);

    VERIFICA(t.pai == (std::vector<int>{3, 3, 4, 4, -1}));
    VERIFICA(t.altitude == (std::vector<double>{0, 0, 0, 1, 5}));

    VERIFICA(zonasQuasePlanas(mst, 0) == (Rotulos{0, 1, 2}));
    VERIFICA(zonasQuasePlanas(mst, 1) == (Rotulos{0, 0, 1}));
    VERIFICA(zonasQuasePlanas(mst, 4.9) == (Rotulos{0, 0, 1}));
    VERIFICA(zonasQuasePlanas(mst, 5) == (Rotulos{0, 0, 0}));
    VERIFICA_IGUAL(numRegioes(mst, 1), 2);

    VERIFICA(mapaSaliencia(g, t) == (std::vector<double>{1, 5}));

    const Imagem img = imagemSaliencia(g, mapaSaliencia(g, t));
    VERIFICA_IGUAL(img.canais, 1);
    VERIFICA_IGUAL(int(img.dados[0]), 51);  // 255 · 1/5
    VERIFICA_IGUAL(int(img.dados[1]), 255);
    VERIFICA_IGUAL(int(img.dados[2]), 255);
}

void testeSaliencaMenorQueOPeso() {
    // Quadrado 2×2 (vizinhança 4) em que a aresta {0, 2} pesa 9, mas 0 e 2 se ligam
    // por 0 —1— 1 —2— 3 —3— 2: a saliência dela é 3, o máximo do caminho na MST.
    const GrafoImagem g = construirGrafo(2, 2, Vizinhanca::Quatro, [](int a, int b) {
        if (a == 0 && b == 1) return 1.0;
        if (a == 1 && b == 3) return 2.0;
        if (a == 2 && b == 3) return 3.0;
        return 9.0;  // {0, 2}
    });
    const std::vector<double> sal = mapaSaliencia(g, arvoreDeParticoes(mstDeTeste(g)));
    for (std::size_t i = 0; i < g.arestas.size(); ++i) {
        const Aresta& e = g.arestas[i];
        VERIFICA_PERTO(sal[i], (e.a == 0 && e.b == 2) ? 3.0 : e.peso, 0.0);
    }
}

void testeImagemUnitaria() {
    const GrafoImagem g = construirGrafo(1, 1, Vizinhanca::Oito, [](int, int) { return 0.0; });
    const ArvoreGeradora mst = mstDeTeste(g);
    const ArvoreParticoes t = arvoreDeParticoes(mst);
    VERIFICA(t.pai == (std::vector<int>{-1}));
    VERIFICA(zonasQuasePlanas(mst, 10) == (Rotulos{0}));
    VERIFICA(mapaSaliencia(g, t).empty());
}

void testePropriedadesAleatorias() {
    const std::vector<double> lambdas = {-1, 0, 1, 2, 2.5, 3, 4, 5, 6, 7, 8, 9, 10};
    for (unsigned semente = 1; semente <= 20; ++semente) {
        for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
            const GrafoImagem g = grafoAleatorio(5 + semente % 3, 4 + semente % 2, viz, semente);
            const int n = g.numVertices();
            const ArvoreGeradora mst = mstDeTeste(g);
            const ArvoreParticoes t = arvoreDeParticoes(mst);

            // Árvore de partições: 2n − 1 nós, uma única raiz, altitude não decresce.
            VERIFICA_IGUAL(int(t.pai.size()), 2 * n - 1);
            VERIFICA_IGUAL(int(std::count(t.pai.begin(), t.pai.end(), -1)), 1);
            for (int v = 0; v < int(t.pai.size()); ++v) {
                if (t.pai[v] >= 0) {
                    VERIFICA(t.altitude[v] <= t.altitude[t.pai[v]]);
                }
            }

            const std::vector<double> sal = mapaSaliencia(g, t);
            VERIFICA_IGUAL(sal.size(), g.arestas.size());

            std::vector<Rotulos> cortes;
            for (double lambda : lambdas) {
                const Rotulos r = zonasQuasePlanas(mst, lambda);
                cortes.push_back(r);

                // MST ⇔ QFZ: o corte da MST coincide com os componentes do grafo completo.
                VERIFICA(r == componentesPorBusca(g, lambda));

                // Rótulos contíguos e contagem pela fórmula.
                const int regioes = *std::max_element(r.begin(), r.end()) + 1;
                VERIFICA_IGUAL(numRegioes(mst, lambda), regioes);

                // x e y na mesma região do corte λ ⇔ sal(x, y) ≤ λ.
                for (std::size_t i = 0; i < g.arestas.size(); ++i) {
                    const Aresta& e = g.arestas[i];
                    VERIFICA((r[e.a] == r[e.b]) == (sal[i] <= lambda));
                }
            }

            // Encaixe: para λ1 < λ2, cada região de λ1 cabe numa única região de λ2.
            for (std::size_t i = 0; i + 1 < cortes.size(); ++i) {
                const Rotulos& fino = cortes[i];
                const Rotulos& grosso = cortes[i + 1];
                std::vector<int> destino(n, -1);
                for (int p = 0; p < n; ++p) {
                    int& d = destino[fino[p]];
                    if (d < 0) {
                        d = grosso[p];
                    }
                    VERIFICA_IGUAL(d, grosso[p]);
                }
            }

            // sal ≤ w em toda aresta.
            for (std::size_t i = 0; i < g.arestas.size(); ++i) {
                VERIFICA(sal[i] <= g.arestas[i].peso);
            }

            // sal = w nas arestas da MST.
            const std::vector<double> salMst =
                mapaSaliencia(GrafoImagem{g.largura, g.altura, mst.arestas}, t);
            for (std::size_t i = 0; i < mst.arestas.size(); ++i) {
                VERIFICA_PERTO(salMst[i], mst.arestas[i].peso, 0.0);
            }
        }
    }
}

}  // namespace

int main() {
    testeExemploAMao();
    testeSaliencaMenorQueOPeso();
    testeImagemUnitaria();
    testePropriedadesAleatorias();
    return resultadoVerifica();
}
