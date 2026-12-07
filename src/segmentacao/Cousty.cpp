#include "segmentacao/Cousty.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>

#include "grafo/ConjuntosDisjuntos.hpp"

namespace {

// Arestas da MST em ordem não decrescente de peso. O Kruskal já as entrega assim, mas a
// ordenação estável garante a propriedade da qual a árvore de partições depende.
std::vector<Aresta> arestasOrdenadas(const ArvoreGeradora& mst) {
    std::vector<Aresta> arestas = mst.arestas;
    std::stable_sort(arestas.begin(), arestas.end(),
                     [](const Aresta& e, const Aresta& f) { return e.peso < f.peso; });
    return arestas;
}

// Confere se t é a árvore de partições de um grafo com n pixels. Cada nó interno tem dois
// filhos: com r raízes (uma por componente conexo), há n folhas e n − r nós internos, ou seja,
// 2n − r nós. O pai sempre tem índice maior que o filho, o que o AncestralComum usa.
void validarArvore(const ArvoreParticoes& t, int n) {
    if (t.altitude.size() != t.pai.size()) {
        throw std::invalid_argument(
            "arvore de particoes com pai e altitude de tamanhos diferentes");
    }
    const int total = static_cast<int>(t.pai.size());
    int raizes = 0;
    for (int v = 0; v < total; ++v) {
        if (t.pai[v] == -1) {
            ++raizes;
        } else if (t.pai[v] <= v || t.pai[v] >= total) {
            throw std::invalid_argument("arvore de particoes invalida: pai fora da ordem");
        }
    }
    if (total + raizes != 2 * n) {
        throw std::invalid_argument(
            "arvore de particoes de outro grafo: " + std::to_string((total + raizes) / 2) +
            " folhas para " + std::to_string(n) + " pixels");
    }
}

// Ancestral comum mais baixo por binary lifting: O(N log N) de preparo e O(log N) por
// consulta, com N = número de nós da árvore de partições.
class AncestralComum {
public:
    explicit AncestralComum(const ArvoreParticoes& t) {
        const int total = static_cast<int>(t.pai.size());
        profundidade_.assign(total, 0);
        // O pai sempre tem índice maior que o filho, então basta percorrer de trás para a frente.
        for (int v = total - 1; v >= 0; --v) {
            if (t.pai[v] >= 0) {
                profundidade_[v] = profundidade_[t.pai[v]] + 1;
            }
        }
        int niveis = 1;
        while ((1 << niveis) < total) {
            ++niveis;
        }
        subir_.assign(niveis, std::vector<int>(total));
        for (int v = 0; v < total; ++v) {
            subir_[0][v] = t.pai[v] >= 0 ? t.pai[v] : v;  // a raiz aponta para si mesma
        }
        for (int k = 1; k < niveis; ++k) {
            for (int v = 0; v < total; ++v) {
                subir_[k][v] = subir_[k - 1][subir_[k - 1][v]];
            }
        }
    }

    // Devolve −1 se x e y estão em árvores diferentes (grafo desconexo).
    int consultar(int x, int y) const {
        if (profundidade_[x] < profundidade_[y]) {
            std::swap(x, y);
        }
        const int niveis = static_cast<int>(subir_.size());
        const int diferenca = profundidade_[x] - profundidade_[y];
        for (int k = 0; k < niveis; ++k) {
            if ((diferenca >> k) & 1) {
                x = subir_[k][x];
            }
        }
        if (x == y) {
            return x;
        }
        for (int k = niveis - 1; k >= 0; --k) {
            if (subir_[k][x] != subir_[k][y]) {
                x = subir_[k][x];
                y = subir_[k][y];
            }
        }
        return subir_[0][x] == subir_[0][y] && subir_[0][x] != x ? subir_[0][x] : -1;
    }

private:
    std::vector<int> profundidade_;
    std::vector<std::vector<int>> subir_;  // subir_[k][v] = ancestral 2^k níveis acima de v
};

}  // namespace

ArvoreParticoes arvoreDeParticoes(const ArvoreGeradora& mst) {
    const int n = mst.largura * mst.altura;
    ArvoreParticoes t;
    t.pai.assign(n, -1);
    t.altitude.assign(n, 0.0);
    if (n == 0) {
        return t;
    }
    t.pai.reserve(2 * n - 1);
    t.altitude.reserve(2 * n - 1);

    ConjuntosDisjuntos conjuntos(n);
    std::vector<int> no(n);  // no[r] = nó da árvore que representa o conjunto de raiz r
    std::iota(no.begin(), no.end(), 0);

    for (const Aresta& e : arestasOrdenadas(mst)) {
        const int ra = conjuntos.raiz(e.a);
        const int rb = conjuntos.raiz(e.b);
        if (ra == rb) {
            continue;  // não acontece numa MST; ignorado por segurança
        }
        const int novo = static_cast<int>(t.pai.size());
        t.pai.push_back(-1);
        t.altitude.push_back(e.peso);
        t.pai[no[ra]] = novo;
        t.pai[no[rb]] = novo;
        no[conjuntos.unir(ra, rb)] = novo;
    }
    return t;
}

Rotulos zonasQuasePlanas(const ArvoreGeradora& mst, double lambda) {
    const int n = mst.largura * mst.altura;
    ConjuntosDisjuntos conjuntos(n);
    for (const Aresta& e : mst.arestas) {
        if (e.peso <= lambda) {
            const int ra = conjuntos.raiz(e.a);
            const int rb = conjuntos.raiz(e.b);
            if (ra != rb) {
                conjuntos.unir(ra, rb);
            }
        }
    }
    // Rótulos contíguos na ordem da primeira aparição de cada região.
    Rotulos rotulos(n);
    std::vector<int> rotuloDaRaiz(n, -1);
    int proximo = 0;
    for (int p = 0; p < n; ++p) {
        int& r = rotuloDaRaiz[conjuntos.raiz(p)];
        if (r < 0) {
            r = proximo++;
        }
        rotulos[p] = r;
    }
    return rotulos;
}

int numRegioes(const ArvoreGeradora& mst, double lambda) {
    const int n = mst.largura * mst.altura;
    const auto abaixo = std::count_if(mst.arestas.begin(), mst.arestas.end(),
                                      [lambda](const Aresta& e) { return e.peso <= lambda; });
    return n - static_cast<int>(abaixo);
}

std::vector<int> curvaRegioes(const ArvoreGeradora& mst, const std::vector<double>& lambdas) {
    const int n = mst.largura * mst.altura;
    std::vector<double> pesos;
    pesos.reserve(mst.arestas.size());
    for (const Aresta& e : mst.arestas) {
        pesos.push_back(e.peso);
    }
    std::sort(pesos.begin(), pesos.end());

    std::vector<int> regioes;
    regioes.reserve(lambdas.size());
    for (double lambda : lambdas) {
        // Com os pesos ordenados, os que satisfazem w ≤ λ formam um prefixo.
        const auto fim = std::partition_point(pesos.begin(), pesos.end(),
                                              [lambda](double w) { return w <= lambda; });
        regioes.push_back(n - static_cast<int>(fim - pesos.begin()));
    }
    return regioes;
}

std::vector<double> mapaSaliencia(const GrafoImagem& g, const ArvoreParticoes& t) {
    validarArvore(t, g.numVertices());
    std::vector<double> saliencia;
    saliencia.reserve(g.arestas.size());
    if (t.pai.empty()) {
        return saliencia;
    }
    const AncestralComum lca(t);
    for (const Aresta& e : g.arestas) {
        const int comum = lca.consultar(e.a, e.b);
        saliencia.push_back(comum >= 0 ? t.altitude[comum]
                                       : std::numeric_limits<double>::infinity());
    }
    return saliencia;
}

Imagem imagemSaliencia(const GrafoImagem& g, const std::vector<double>& saliencia) {
    if (saliencia.size() != g.arestas.size()) {
        throw std::invalid_argument("mapa de saliencia com " + std::to_string(saliencia.size()) +
                                    " valores para " + std::to_string(g.arestas.size()) +
                                    " arestas");
    }
    const int n = g.numVertices();
    std::vector<double> porPixel(n, 0.0);
    double maximoFinito = 0.0;
    for (std::size_t i = 0; i < g.arestas.size(); ++i) {
        const double s = saliencia[i];
        const Aresta& e = g.arestas[i];
        porPixel[e.a] = std::max(porPixel[e.a], s);
        porPixel[e.b] = std::max(porPixel[e.b], s);
        if (std::isfinite(s)) {
            maximoFinito = std::max(maximoFinito, s);
        }
    }

    Imagem img;
    img.largura = g.largura;
    img.altura = g.altura;
    img.canais = 3;
    img.dados.resize(static_cast<std::size_t>(n) * 3);
    for (int p = 0; p < n; ++p) {
        double v = 255.0;  // +inf (regiões desconexas) vira branco
        if (std::isfinite(porPixel[p])) {
            // Realce pela raiz quadrada (ver Cousty.hpp): monotônico, 0 → 0 e máx → 255.
            v = maximoFinito > 0.0 ? 255.0 * std::sqrt(porPixel[p] / maximoFinito) : 0.0;
        }
        std::fill_n(img.dados.begin() + static_cast<std::ptrdiff_t>(p) * 3, 3,
                    static_cast<std::uint8_t>(std::lround(v)));
    }
    return img;
}
