#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/AppFH.hpp"
#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "segmentacao/Felzenszwalb.hpp"
#include "verifica.hpp"

#if __has_include("segmentacao/Cousty.hpp")
#include "segmentacao/Cousty.hpp"
#define TEM_COUSTY 1
#endif

namespace {

Imagem imagemConstante(int largura, int altura, int canais, std::uint8_t v) {
    return Imagem{
        largura, altura, canais,
        std::vector<std::uint8_t>(static_cast<std::size_t>(largura) * altura * canais, v)};
}

// Metade esquerda com valor a e direita com valor b, no canal c (ou em todos se c < 0).
Imagem duasMetades(int largura, int altura, int canais, std::uint8_t a, std::uint8_t b, int c) {
    Imagem img = imagemConstante(largura, altura, canais, 50);
    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < largura; ++x) {
            for (int k = 0; k < canais; ++k) {
                if (c < 0 || k == c) {
                    img.definir(x, y, k, x < largura / 2 ? a : b);
                }
            }
        }
    }
    return img;
}

Imagem imagemAleatoria(int largura, int altura, int canais, unsigned semente) {
    std::mt19937 gen(semente);
    Imagem img = imagemConstante(largura, altura, canais, 0);
    // Blocos de 8x8 com cor sorteada e ruído, para haver regiões de vários tamanhos.
    std::vector<std::uint8_t> base(static_cast<std::size_t>((largura / 8 + 1) * (altura / 8 + 1)) *
                                   canais);
    for (auto& v : base) {
        v = static_cast<std::uint8_t>(gen() % 256);
    }
    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < largura; ++x) {
            for (int c = 0; c < canais; ++c) {
                const int bloco = (y / 8) * (largura / 8 + 1) + x / 8;
                const int v = base[static_cast<std::size_t>(bloco) * canais + c] +
                              static_cast<int>(gen() % 31) - 15;
                img.definir(x, y, c, static_cast<std::uint8_t>(std::clamp(v, 0, 255)));
            }
        }
    }
    return img;
}

int numRegioes(const Rotulos& r) {
    return r.empty() ? 0 : *std::max_element(r.begin(), r.end()) + 1;
}

// Rótulos de 0 a R − 1, todos usados.
bool contiguos(const Rotulos& r) {
    const int n = numRegioes(r);
    std::vector<bool> usado(n, false);
    for (int v : r) {
        if (v < 0 || v >= n) {
            return false;
        }
        usado[v] = true;
    }
    return std::all_of(usado.begin(), usado.end(), [](bool u) { return u; });
}

int menorRegiao(const Rotulos& r) {
    std::vector<int> tamanho(numRegioes(r), 0);
    for (int v : r) {
        ++tamanho[v];
    }
    return *std::min_element(tamanho.begin(), tamanho.end());
}

// Cada região é um único componente conexo do grafo (BFS pelas arestas de g).
bool regioesConexas(const GrafoImagem& g, const Rotulos& r) {
    const ListaAdjacencia adj = listaAdjacencia(g);
    const int n = g.numVertices();
    std::vector<bool> visitado(n, false);
    std::vector<bool> regiaoVista(numRegioes(r), false);
    for (int s = 0; s < n; ++s) {
        if (visitado[s]) {
            continue;
        }
        if (regiaoVista[r[s]]) {
            return false;  // a região de s já tinha aparecido em outro componente
        }
        regiaoVista[r[s]] = true;
        std::queue<int> fila;
        fila.push(s);
        visitado[s] = true;
        while (!fila.empty()) {
            const int u = fila.front();
            fila.pop();
            for (const Vizinho& v : adj[u]) {
                if (!visitado[v.vertice] && r[v.vertice] == r[u]) {
                    visitado[v.vertice] = true;
                    fila.push(v.vertice);
                }
            }
        }
    }
    return true;
}

// Componentes das arestas com w ≤ λ por BFS, rotulados na ordem dos pixels: o corte λ de
// zonasQuasePlanas (com pesos inteiros, o nível λ + 1 de Cousty et al., que usam w < λ).
Rotulos zonasPorBusca(const GrafoImagem& g, double lambda) {
    const ListaAdjacencia adj = listaAdjacencia(g);
    Rotulos r(g.numVertices(), -1);
    int proximo = 0;
    for (int s = 0; s < g.numVertices(); ++s) {
        if (r[s] != -1) {
            continue;
        }
        std::queue<int> fila;
        fila.push(s);
        r[s] = proximo;
        while (!fila.empty()) {
            const int u = fila.front();
            fila.pop();
            for (const Vizinho& v : adj[u]) {
                if (r[v.vertice] == -1 && v.peso <= lambda) {
                    r[v.vertice] = proximo;
                    fila.push(v.vertice);
                }
            }
        }
        ++proximo;
    }
    return r;
}

bool mesmasArestas(const GrafoImagem& a, const GrafoImagem& b) {
    if (a.largura != b.largura || a.altura != b.altura || a.arestas.size() != b.arestas.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.arestas.size(); ++i) {
        if (a.arestas[i].a != b.arestas[i].a || a.arestas[i].b != b.arestas[i].b ||
            a.arestas[i].peso != b.arestas[i].peso) {
            return false;
        }
    }
    return true;
}

template <typename F>
bool lancaInvalido(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testePredicado() {
    // Caminho 0 −1− 1 −10− 2 −1− 3. Com k = 4, depois das duas uniões de peso 1 cada
    // componente tem Int + k/|C| = 1 + 4/2 = 3 < 10: ficam 2 regiões. Com k = 30 o
    // limiar vira 1 + 15 = 16 ≥ 10 e tudo se une.
    const std::vector<double> pesos = {1, 10, 1};
    const GrafoImagem g = construirGrafo(4, 1, Vizinhanca::Quatro,
                                         [&pesos](int a, int b) { return pesos[std::min(a, b)]; });
    VERIFICA((felzenszwalb(g, 4, 1) == Rotulos{0, 0, 1, 1}));
    VERIFICA((felzenszwalb(g, 30, 1) == Rotulos{0, 0, 0, 0}));
    // Com k = 4 e tamanho mínimo 3, as duas regiões de 2 pixels são unidas.
    VERIFICA((felzenszwalb(g, 4, 3) == Rotulos{0, 0, 0, 0}));

    // MInt usa os DOIS componentes. Caminho 0 −5− 1 −0− 2 −0− 3, k = 12: {1, 2, 3} tem
    // limiar 0 + 12/3 = 4 < 5, então o pixel 0 fica sozinho, embora o seu próprio limiar
    // (12) aceitasse a aresta.
    const std::vector<double> pesos2 = {5, 0, 0};
    const GrafoImagem g2 = construirGrafo(
        4, 1, Vizinhanca::Quatro, [&pesos2](int a, int b) { return pesos2[std::min(a, b)]; });
    VERIFICA((felzenszwalb(g2, 12, 1) == Rotulos{0, 1, 1, 1}));

    // O pós-processamento une quando ALGUM lado é pequeno: com tamanho mínimo 2, o pixel 0
    // entra na região de 3 pixels.
    VERIFICA((felzenszwalb(g2, 12, 2) == Rotulos{0, 0, 0, 0}));
}

void testeNaoECorteDaMstGlobal() {
    // Grade 3x2, vizinhança 4, k = 30 e sem tamanho mínimo:
    //   0 1 2    A = {0} e B = {1}: Int = 0 e τ = k = 30;
    //   3 4 5    C = {2, 3, 4, 5}: uniforme (peso 0 dentro), Int = 0 e τ = 30/4 = 7,5.
    // A–C e B–C pesam 10 > 7,5 e são recusadas; A–B pesa 20 ≤ 30 e é aceita.
    const GrafoImagem g = construirGrafo(3, 2, Vizinhanca::Quatro, [](int a, int b) {
        const bool aEmC = a >= 2, bEmC = b >= 2;
        return aEmC && bEmC ? 0.0 : (aEmC || bEmC ? 10.0 : 20.0);
    });
    VERIFICA((felzenszwalb(g, 30, 1) == Rotulos{0, 0, 1, 1, 1, 1}));
    // A MST global liga A e B por dentro de C e não tem a aresta 0–1 usada na união; logo,
    // a região {0, 1} não sai de nenhum corte da MST global.
    bool temArestaAB = false;
    for (const Aresta& e : kruskal(g).arestas) {
        temArestaAB = temArestaAB || (std::min(e.a, e.b) == 0 && std::max(e.a, e.b) == 1);
    }
    VERIFICA(!temArestaAB);
}

void testeConstante() {
    for (int canais : {1, 3}) {
        for (EstrategiaCor cor : {EstrategiaCor::Canais, EstrategiaCor::Rgb}) {
            ParametrosFH p;
            p.cor = cor;
            const Rotulos r = segmentarFH(imagemConstante(30, 20, canais, 90), Vizinhanca::Oito, p);
            VERIFICA_IGUAL(numRegioes(r), 1);
        }
    }
}

void testeDuasMetades() {
    const int largura = 40, altura = 30;
    ParametrosFH p;
    p.sigma = 0;
    p.k = 300;
    for (int canais : {1, 3}) {
        for (EstrategiaCor cor : {EstrategiaCor::Canais, EstrategiaCor::Rgb}) {
            p.cor = cor;
            const Imagem img = duasMetades(largura, altura, canais, 0, 255, -1);
            for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
                const Rotulos r = segmentarFH(img, viz, p);
                VERIFICA_IGUAL(numRegioes(r), 2);
                bool divisaCerta = true;
                for (int y = 0; y < altura; ++y) {
                    for (int x = 0; x < largura; ++x) {
                        divisaCerta =
                            divisaCerta && r[indice(x, y, largura)] == (x < largura / 2 ? 0 : 1);
                    }
                }
                VERIFICA(divisaCerta);
            }
        }
    }
}

void testeSoUmCanalMuda() {
    // Só um canal muda (R, G ou B): os outros dois dão uma região cada, o que muda dá
    // duas, e a interseção tem de manter as metades separadas.
    ParametrosFH p;
    p.sigma = 0;
    p.cor = EstrategiaCor::Canais;
    for (int c = 0; c < 3; ++c) {
        const Imagem img = duasMetades(40, 30, 3, 0, 200, c);
        VERIFICA_IGUAL(numRegioes(segmentarFH(img, Vizinhanca::Oito, p)), 2);
    }
}

void testeCanaisMesmaTriplaDistante() {
    // Faixa T no topo (y = 0), F na base (y = 4) e, no meio, L (x < 3), M (3 ≤ x < 6) e R:
    //   canal R: T, L e R valem 0; M e F valem 200   → L e R ligados por T;
    //   canal G: F, L e R valem 0; M e T valem 200   → L e R ligados por F;
    //   canal B: constante.
    // L e R têm a mesma tripla de rótulos, mas não são vizinhos nem ligados por pixels da
    // mesma tripla: a interseção os deixa em regiões diferentes (T, L, M, R e F).
    const int largura = 9, altura = 5;
    Imagem img = imagemConstante(largura, altura, 3, 100);
    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < largura; ++x) {
            const bool t = y == 0, f = y == altura - 1;
            const bool m = !t && !f && x >= 3 && x < 6;
            img.definir(x, y, 0, m || f ? 200 : 0);
            img.definir(x, y, 1, m || t ? 200 : 0);
        }
    }
    ParametrosFH p;
    p.sigma = 0;
    p.k = 100;
    p.tamanhoMinimo = 1;
    p.cor = EstrategiaCor::Canais;

    const int l = indice(1, 2, largura), r = indice(7, 2, largura);
    for (int c = 0; c < 3; ++c) {
        const GrafoImagem gCanal =
            construirGrafo(largura, altura, Vizinhanca::Oito, [&img, c](int a, int b) {
                return pesoCinza(img.dados[static_cast<std::size_t>(a) * 3 + c],
                                 img.dados[static_cast<std::size_t>(b) * 3 + c]);
            });
        const Rotulos rc = felzenszwalb(gCanal, p.k, p.tamanhoMinimo);
        VERIFICA_IGUAL(rc[l], rc[r]);  // mesma tripla
    }
    const Rotulos resultado = segmentarFH(img, Vizinhanca::Oito, p);
    VERIFICA(resultado[l] != resultado[r]);
    VERIFICA_IGUAL(numRegioes(resultado), 5);
    VERIFICA(regioesConexas(construirGrafo(img, Vizinhanca::Oito), resultado));
}

void testePropriedadesGerais() {
    for (int canais : {1, 3}) {
        const Imagem img = imagemAleatoria(64, 48, canais, 2026 + canais);
        for (EstrategiaCor cor : {EstrategiaCor::Canais, EstrategiaCor::Rgb}) {
            for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
                ParametrosFH p;
                p.cor = cor;
                p.k = 150;
                p.tamanhoMinimo = 20;
                const Rotulos r = segmentarFH(img, viz, p);
                VERIFICA_IGUAL(r.size(), static_cast<std::size_t>(64 * 48));
                VERIFICA(numRegioes(r) > 1);
                VERIFICA(contiguos(r));
                VERIFICA(menorRegiao(r) >= p.tamanhoMinimo);
                VERIFICA(regioesConexas(construirGrafo(img, viz), r));
            }
        }
    }
}

void testeGrafoNaoMuda() {
    const GrafoImagem g = construirGrafo(imagemAleatoria(30, 20, 3, 7), Vizinhanca::Oito);
    const GrafoImagem copia = g;
    const Rotulos r = felzenszwalb(g, 300, 20);
    VERIFICA(mesmasArestas(g, copia));
    VERIFICA(contiguos(r));
}

void testeCorrelacaoComCousty() {
    // Com k = 0 e tamanho mínimo 1, Int(C) + k/|C| = 0 sempre: só arestas de peso 0 são
    // usadas, e o resultado são as zonas planas, o corte λ = 0 de zonasQuasePlanas (w ≤ 0).
    // No artigo de Cousty et al. (w < λ) elas são o nível 1; o nível 0 só tem singletons.
    Imagem img = imagemAleatoria(40, 30, 1, 11);
    for (std::size_t i = 0; i < img.dados.size(); ++i) {
        img.dados[i] = static_cast<std::uint8_t>(img.dados[i] / 64 * 64);  // cria platôs
    }
    const GrafoImagem g = construirGrafo(img, Vizinhanca::Oito);
    const Rotulos fh = felzenszwalb(g, 0, 1);
    VERIFICA(fh == zonasPorBusca(g, 0));
    VERIFICA(numRegioes(fh) > 1);
#ifdef TEM_COUSTY
    VERIFICA(fh == zonasQuasePlanas(kruskal(g), 0));
#endif
}

void testeParametrosInvalidos() {
    const GrafoImagem g = construirGrafo(imagemConstante(4, 4, 1, 0), Vizinhanca::Quatro);
    VERIFICA(lancaInvalido([&] { felzenszwalb(g, -1, 1); }));
    VERIFICA(lancaInvalido([&] { felzenszwalb(g, 300, 0); }));
    ParametrosFH p;
    p.sigma = -1;
    VERIFICA(lancaInvalido([&] { segmentarFH(imagemConstante(4, 4, 1, 0), Vizinhanca::Oito, p); }));
}

void testeNomeParametros() {
    // Padrões: k 300, tam-min 20, sigma 0.8, estratégia canais e vizinhança 8.
    Opcoes op;
    VERIFICA_IGUAL(textoParametrosFH(op, 3), std::string("k300-min20-s0.8-canais-v8"));
    // Imagem de 1 canal (modo cinza ou entrada em cinza): a estratégia não tem efeito.
    VERIFICA_IGUAL(textoParametrosFH(op, 1), std::string("k300-min20-s0.8-v8"));
    op.k = 1000;
    op.sigma = 0;
    op.estrategiaCor = "rgb";
    op.vizinhanca = 4;
    op.mediana = true;
    VERIFICA_IGUAL(textoParametrosFH(op, 3), std::string("k1000-min20-s0-rgb-v4-mediana"));
    VERIFICA_IGUAL(textoParametrosFH(op, 1), std::string("k1000-min20-s0-v4-mediana"));
    op.k = 2.5;
    VERIFICA_IGUAL(
        caminhoSaida("resultados", "flor", "fh", false, textoParametrosFH(op, 3), "media"),
        std::string("resultados/flor/fh/cor/k2.5-min20-s0-rgb-v4-mediana_media.png"));
}

void tempo800x600() {
    const Imagem img = imagemAleatoria(800, 600, 3, 5);
    for (EstrategiaCor cor : {EstrategiaCor::Canais, EstrategiaCor::Rgb}) {
        ParametrosFH p;
        p.cor = cor;
        const auto inicio = std::chrono::steady_clock::now();
        const Rotulos r = segmentarFH(img, Vizinhanca::Oito, p);
        const double s =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
        std::cout << "F&H 800x600, vizinhanca 8, "
                  << (cor == EstrategiaCor::Canais ? "canais" : "rgb") << ": " << s << " s, "
                  << numRegioes(r) << " regioes\n";
    }
}

}  // namespace

int main() {
    testePredicado();
    testeNaoECorteDaMstGlobal();
    testeConstante();
    testeDuasMetades();
    testeSoUmCanalMuda();
    testeCanaisMesmaTriplaDistante();
    testePropriedadesGerais();
    testeGrafoNaoMuda();
    testeCorrelacaoComCousty();
    testeParametrosInvalidos();
    testeNomeParametros();
    tempo800x600();
    return resultadoVerifica();
}
