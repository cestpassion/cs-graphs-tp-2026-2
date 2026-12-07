#include "grafo/GrafoImagem.hpp"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace {

// |E| = (L−1)·A + L·(A−1) na vizinhança 4; a vizinhança 8 soma 2·(L−1)·(A−1) diagonais.
std::size_t numArestas(int largura, int altura, Vizinhanca viz) {
    if (largura == 0 || altura == 0) {
        return 0;
    }
    const std::size_t l = largura, a = altura;
    std::size_t total = (l - 1) * a + l * (a - 1);
    if (viz == Vizinhanca::Oito) {
        total += 2 * (l - 1) * (a - 1);
    }
    return total;
}

// Primeira validação dos dois construirGrafo: com dimensão negativa o tamanho esperado
// dos dados não faz sentido, e a mensagem de erro apontaria a causa errada.
void validarDimensoes(int largura, int altura) {
    if (largura < 0 || altura < 0) {
        throw std::invalid_argument("dimensoes invalidas: " + std::to_string(largura) + "x" +
                                    std::to_string(altura));
    }
}

// Vizinhanca é um enum class de base int, então static_cast aceita qualquer valor; sem
// esta verificação, um valor diferente de 4 e 8 viraria vizinhança 4 em silêncio.
void validarVizinhanca(Vizinhanca viz) {
    if (viz != Vizinhanca::Quatro && viz != Vizinhanca::Oito) {
        throw std::invalid_argument(
            "vizinhanca invalida: " + std::to_string(static_cast<int>(viz)) + " (use 4 ou 8)");
    }
}

// Cada pixel liga-se só aos vizinhos à direita e abaixo (e, na vizinhança 8, às duas
// diagonais de baixo). Assim cada par {a, b} é gerado uma única vez, sem laços, e
// nenhum vizinho sai da imagem. O template evita o custo de std::function por aresta.
// Pressupõe entradas já validadas por quem chama.
template <typename Peso>
GrafoImagem gerarArestas(int largura, int altura, Vizinhanca viz, const Peso& peso) {
    GrafoImagem g;
    g.largura = largura;
    g.altura = altura;
    g.arestas.reserve(numArestas(largura, altura, viz));

    const bool oito = viz == Vizinhanca::Oito;
    for (int y = 0; y < altura; ++y) {
        const bool temBaixo = y + 1 < altura;
        for (int x = 0; x < largura; ++x) {
            const int p = indice(x, y, largura);
            if (x + 1 < largura) {
                g.arestas.push_back({p, p + 1, peso(p, p + 1)});
            }
            if (!temBaixo) {
                continue;
            }
            const int baixo = p + largura;
            g.arestas.push_back({p, baixo, peso(p, baixo)});
            if (oito && x + 1 < largura) {
                g.arestas.push_back({p, baixo + 1, peso(p, baixo + 1)});
            }
            if (oito && x > 0) {
                g.arestas.push_back({p, baixo - 1, peso(p, baixo - 1)});
            }
        }
    }
    return g;
}

}  // namespace

double pesoCinza(std::uint8_t p, std::uint8_t q) {
    return std::abs(static_cast<int>(p) - static_cast<int>(q));
}

// A maior distância euclidiana entre duas cores RGB é a de preto a branco, 255·√3.
// Dividir por √3 leva o peso de cor para [0, 255], a mesma escala do cinza, para que
// um mesmo k ou λ tenha o mesmo significado nos dois modos. A divisão fica dentro da raiz,
// √(soma / 3), e não fora, √soma / √3: para dois cinzas a distância d, soma / 3 = d² é exato,
// e o peso é exatamente d, o mesmo do modo cinza, com máximo exatamente 255. Com √soma / √3,
// 96 dos 256 valores de d davam d + ε (preto–branco dava 255,00000000000003), e um corte em
// λ inteiro separava em cor pixels que o mesmo corte une em cinza.
double pesoCor(const std::uint8_t* p, const std::uint8_t* q) {
    double soma = 0.0;
    for (int c = 0; c < 3; ++c) {
        const double d = static_cast<double>(p[c]) - static_cast<double>(q[c]);
        soma += d * d;
    }
    return std::sqrt(soma / 3.0);
}

GrafoImagem construirGrafo(int largura, int altura, Vizinhanca viz,
                           const std::function<double(int, int)>& peso) {
    validarDimensoes(largura, altura);
    validarVizinhanca(viz);
    return gerarArestas(largura, altura, viz, peso);
}

GrafoImagem construirGrafo(const Imagem& img, Vizinhanca viz) {
    validarDimensoes(img.largura, img.altura);
    validarVizinhanca(viz);
    if (img.canais != 1 && img.canais != 3) {
        throw std::invalid_argument("imagem deve ter 1 ou 3 canais, recebeu " +
                                    std::to_string(img.canais));
    }
    const std::size_t esperado = static_cast<std::size_t>(img.largura) * img.altura * img.canais;
    if (img.dados.size() != esperado) {
        throw std::invalid_argument("dados da imagem nao conferem com largura x altura x canais");
    }

    const std::uint8_t* d = img.dados.data();
    if (img.canais == 1) {
        return gerarArestas(img.largura, img.altura, viz,
                            [d](int a, int b) { return pesoCinza(d[a], d[b]); });
    }
    return gerarArestas(img.largura, img.altura, viz,
                        [d](int a, int b) { return pesoCor(d + 3 * a, d + 3 * b); });
}

// Representação por listas de adjacências (Cormen, seção 22.1): cada aresta {a, b}
// aparece em Adj[a] e em Adj[b], logo a soma dos graus é 2·|E|. Os graus são contados
// antes para reservar cada lista uma única vez, e o custo total fica em O(V + E).
ListaAdjacencia listaAdjacencia(const GrafoImagem& g) {
    const int n = g.numVertices();
    std::vector<int> grau(n, 0);
    for (const Aresta& e : g.arestas) {
        ++grau[e.a];
        ++grau[e.b];
    }

    ListaAdjacencia adj(n);
    for (int v = 0; v < n; ++v) {
        adj[v].reserve(grau[v]);
    }
    for (const Aresta& e : g.arestas) {
        adj[e.a].push_back({e.b, e.peso});
        adj[e.b].push_back({e.a, e.peso});
    }
    return adj;
}
