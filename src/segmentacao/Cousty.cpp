#include "segmentacao/Cousty.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>

namespace {

// Conjuntos disjuntos mínimos, com compressão de caminho e união por tamanho.
// TODO(#3): trocar pela classe ConjuntosDisjuntos quando a #3 entrar na develop.
class UniaoBusca {
public:
    explicit UniaoBusca(int n) : pai_(n), tamanho_(n, 1) {
        std::iota(pai_.begin(), pai_.end(), 0);
    }

    int raiz(int x) {
        int r = x;
        while (pai_[r] != r) {
            r = pai_[r];
        }
        while (pai_[x] != r) {
            const int prox = pai_[x];
            pai_[x] = r;
            x = prox;
        }
        return r;
    }

    // Supõe raízes distintas; devolve a raiz resultante.
    int unirRaizes(int a, int b) {
        if (tamanho_[a] < tamanho_[b]) {
            std::swap(a, b);
        }
        pai_[b] = a;
        tamanho_[a] += tamanho_[b];
        return a;
    }

private:
    std::vector<int> pai_;
    std::vector<int> tamanho_;
};

// Arestas da MST em ordem não decrescente de peso. O Kruskal já as entrega assim, mas a
// ordenação estável garante a propriedade da qual a árvore de partições depende.
std::vector<Aresta> arestasOrdenadas(const ArvoreGeradora& mst) {
    std::vector<Aresta> arestas = mst.arestas;
    std::stable_sort(arestas.begin(), arestas.end(),
                     [](const Aresta& e, const Aresta& f) { return e.peso < f.peso; });
    return arestas;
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

    UniaoBusca conjuntos(n);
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
        no[conjuntos.unirRaizes(ra, rb)] = novo;
    }
    return t;
}

Rotulos zonasQuasePlanas(const ArvoreGeradora& mst, double lambda) {
    const int n = mst.largura * mst.altura;
    UniaoBusca conjuntos(n);
    for (const Aresta& e : mst.arestas) {
        if (e.peso <= lambda) {
            const int ra = conjuntos.raiz(e.a);
            const int rb = conjuntos.raiz(e.b);
            if (ra != rb) {
                conjuntos.unirRaizes(ra, rb);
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

std::vector<double> mapaSaliencia(const GrafoImagem& g, const ArvoreParticoes& t) {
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
    img.canais = 1;
    img.dados.resize(n);
    for (int p = 0; p < n; ++p) {
        double v = 255.0;  // +inf (regiões desconexas) vira branco
        if (std::isfinite(porPixel[p])) {
            v = maximoFinito > 0.0 ? 255.0 * porPixel[p] / maximoFinito : 0.0;
        }
        img.dados[p] = static_cast<std::uint8_t>(std::lround(v));
    }
    return img;
}
