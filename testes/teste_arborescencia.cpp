// Testes do grafo direcionado e da arborescência geradora mínima (issue #7).
#include "segmentacao/Arborescencia.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/AppArborescencia.hpp"
#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "grafo/GrafoDirecionado.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/Cousty.hpp"
#include "verifica.hpp"

namespace {

const double INFINITO = std::numeric_limits<double>::infinity();

// As duas versões de Chu-Liu/Edmonds passam pelos mesmos testes de arborescência.
using Algoritmo = Arborescencia (*)(const GrafoDirecionado&, int);
const Algoritmo ALGORITMOS[] = {chuLiuEdmonds, chuLiuEdmondsTarjan};

// Auxiliares

GrafoDirecionado criarGrafo(int numVertices, const std::vector<Arco>& arcos) {
    GrafoDirecionado g;
    g.numVertices = numVertices;
    g.arcos = arcos;
    return g;
}

// Os dois sentidos de cada aresta de g, com o mesmo peso.
GrafoDirecionado simetrizar(const GrafoImagem& g) {
    GrafoDirecionado d;
    d.largura = g.largura;
    d.altura = g.altura;
    d.numVertices = g.numVertices();
    for (const Aresta& e : g.arestas) {
        d.arcos.push_back({e.a, e.b, e.peso});
        d.arcos.push_back({e.b, e.a, e.peso});
    }
    return d;
}

Imagem imagemAleatoria(int largura, int altura, int canais, unsigned semente) {
    std::mt19937 sorteio(semente);
    Imagem img;
    img.largura = largura;
    img.altura = altura;
    img.canais = canais;
    img.dados.resize(static_cast<std::size_t>(largura) * altura * canais);
    for (std::uint8_t& valor : img.dados) {
        valor = static_cast<std::uint8_t>(sorteio() % 256);
    }
    return img;
}

// Menor peso entre os arcos u→v de g, sem laços (+inf se não houver nenhum).
double menorPeso(const GrafoDirecionado& g, int u, int v) {
    double menor = INFINITO;
    for (const Arco& a : g.arcos) {
        if (a.origem == u && a.destino == v && u != v) {
            menor = std::min(menor, a.peso);
        }
    }
    return menor;
}

// Subindo pelos pais, todo vértice chega à raiz em no máximo n passos (não há ciclo).
bool todosChegamNaRaiz(const std::vector<int>& pai, int raiz) {
    const int n = static_cast<int>(pai.size());
    for (int v = 0; v < n; ++v) {
        int u = v;
        for (int passos = 0; u != raiz && u >= 0 && u < n && passos < n; ++passos) {
            u = pai[u];
        }
        if (u != raiz) {
            return false;
        }
    }
    return true;
}

// Validade: pai[raiz] = −1; cada v ≠ raiz tem um pai que é origem de um arco real que
// entra em v; todos chegam à raiz; e o custo é a soma dos pesos desses arcos (entre arcos
// paralelos, o mais leve, o único que uma arborescência mínima usa).
void verificarArborescencia(const GrafoDirecionado& g, int raiz, const Arborescencia& arb) {
    const int n = g.numVertices;
    VERIFICA(arb.existe);
    VERIFICA_IGUAL(static_cast<int>(arb.pai.size()), n);
    if (static_cast<int>(arb.pai.size()) != n) {
        return;
    }
    VERIFICA_IGUAL(arb.pai[raiz], -1);
    double soma = 0;
    for (int v = 0; v < n; ++v) {
        if (v != raiz) {
            const double peso = menorPeso(g, arb.pai[v], v);
            VERIFICA(std::isfinite(peso));  // o arco pai[v]→v existe
            soma += peso;
        }
    }
    VERIFICA(todosChegamNaRaiz(arb.pai, raiz));
    VERIFICA_PERTO(arb.custo, soma, 1e-6);
}

// Custo ótimo por enumeração: cada v ≠ raiz escolhe um dos arcos que entram nele (sem
// laços) e as escolhas com ciclo são descartadas. +inf se nenhuma escolha for arborescência.
double custoForcaBruta(const GrafoDirecionado& g, int raiz) {
    const int n = g.numVertices;
    std::vector<std::vector<int>> entradas(n);  // índices dos arcos que entram em cada v
    for (int i = 0; i < static_cast<int>(g.arcos.size()); ++i) {
        const Arco& a = g.arcos[i];
        if (a.origem != a.destino && a.destino != raiz) {
            entradas[a.destino].push_back(i);
        }
    }
    for (int v = 0; v < n; ++v) {
        if (v != raiz && entradas[v].empty()) {
            return INFINITO;
        }
    }

    double melhor = INFINITO;
    std::vector<int> escolha(n, 0);
    std::vector<int> pai(n, -1);
    while (true) {
        double custo = 0;
        for (int v = 0; v < n; ++v) {
            if (v != raiz) {
                const Arco& a = g.arcos[entradas[v][escolha[v]]];
                pai[v] = a.origem;
                custo += a.peso;
            }
        }
        if (custo < melhor && todosChegamNaRaiz(pai, raiz)) {
            melhor = custo;
        }
        // Próxima combinação, como um odômetro.
        int v = 0;
        for (; v < n; ++v) {
            if (v == raiz) {
                continue;
            }
            if (++escolha[v] < static_cast<int>(entradas[v].size())) {
                break;
            }
            escolha[v] = 0;
        }
        if (v == n) {
            return melhor;
        }
    }
}

template <typename Funcao>
bool lancaArgumentoInvalido(Funcao funcao) {
    try {
        funcao();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

// Grafo direcionado da imagem

void testePesosAssimetricosCinza() {
    // Linha 100, 0, 100 com alfa = 0,5: descer custa |Δ| = 100, subir custa 100 + 50.
    Imagem img;
    img.largura = 3;
    img.altura = 1;
    img.canais = 1;
    img.dados = {100, 0, 100};
    const GrafoDirecionado g = construirGrafoDirecionado(img, Vizinhanca::Quatro, 0.5);

    VERIFICA_IGUAL(g.largura, 3);
    VERIFICA_IGUAL(g.altura, 1);
    VERIFICA_IGUAL(g.numVertices, 3);
    VERIFICA_IGUAL(g.arcos.size(), static_cast<std::size_t>(4));
    VERIFICA(g.arcos[0].origem == 0 && g.arcos[0].destino == 1);
    VERIFICA_PERTO(g.arcos[0].peso, 100.0, 1e-12);
    VERIFICA(g.arcos[1].origem == 1 && g.arcos[1].destino == 0);
    VERIFICA_PERTO(g.arcos[1].peso, 150.0, 1e-12);
    VERIFICA(g.arcos[2].origem == 1 && g.arcos[2].destino == 2);
    VERIFICA_PERTO(g.arcos[2].peso, 150.0, 1e-12);
    VERIFICA(g.arcos[3].origem == 2 && g.arcos[3].destino == 1);
    VERIFICA_PERTO(g.arcos[3].peso, 100.0, 1e-12);
}

void testePesosAssimetricosCor() {
    // Vermelho (luminância 76) e azul (29): d = 255·√2/√3 nos dois sentidos, e só o
    // arco azul → vermelho, que sobe 47 de intensidade, paga alfa·47.
    Imagem img;
    img.largura = 2;
    img.altura = 1;
    img.canais = 3;
    img.dados = {255, 0, 0, 0, 0, 255};
    const GrafoDirecionado g = construirGrafoDirecionado(img, Vizinhanca::Oito, 2.0);
    const double d = 255.0 * std::sqrt(2.0) / std::sqrt(3.0);

    VERIFICA_IGUAL(g.arcos.size(), static_cast<std::size_t>(2));
    VERIFICA(g.arcos[0].origem == 0 && g.arcos[0].destino == 1);
    VERIFICA_PERTO(g.arcos[0].peso, d, 1e-9);
    VERIFICA(g.arcos[1].origem == 1 && g.arcos[1].destino == 0);
    VERIFICA_PERTO(g.arcos[1].peso, d + 2.0 * 47, 1e-9);
}

// Em qualquer imagem: os dois arcos de cada par seguem a aresta de construirGrafo; com
// alfa = 0 os dois pesam d; com alfa > 0 o mais leve pesa d e a diferença é alfa·|ΔI|.
void testeArcosSeguemOGrafoDaImagem() {
    for (int canais : {1, 3}) {
        for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
            const Imagem img = imagemAleatoria(7, 5, canais, 10 + canais);
            const Imagem cinza = img.emCinza();
            const GrafoImagem base = construirGrafo(img, viz);
            for (double alfa : {0.0, 0.75, 3.0}) {
                const GrafoDirecionado g = construirGrafoDirecionado(img, viz, alfa);
                VERIFICA_IGUAL(g.numVertices, base.numVertices());
                VERIFICA_IGUAL(g.arcos.size(), 2 * base.arestas.size());
                for (std::size_t i = 0; i < base.arestas.size(); ++i) {
                    const Aresta& e = base.arestas[i];
                    const Arco& ida = g.arcos[2 * i];
                    const Arco& volta = g.arcos[2 * i + 1];
                    VERIFICA(ida.origem == e.a && ida.destino == e.b);
                    VERIFICA(volta.origem == e.b && volta.destino == e.a);
                    const double variacao = std::fabs(static_cast<double>(cinza.dados[e.a]) -
                                                      static_cast<double>(cinza.dados[e.b]));
                    VERIFICA_PERTO(std::min(ida.peso, volta.peso), e.peso, 1e-9);
                    VERIFICA_PERTO(std::fabs(ida.peso - volta.peso), alfa * variacao, 1e-9);
                }
            }
        }
    }
}

// Chu-Liu/Edmonds em casos feitos à mão

// Contraexemplo da issue (r = 0, a = 1, b = 2): Prim chega a 7 e Kruskal sem sentido
// deixa b inalcançável; o ótimo é r→b + b→a = 5.
void testeContraexemplo() {
    const GrafoDirecionado g = criarGrafo(3, {{0, 1, 3}, {0, 2, 4}, {2, 1, 1}});
    for (Algoritmo algoritmo : ALGORITMOS) {
        const Arborescencia arb = algoritmo(g, 0);
        verificarArborescencia(g, 0, arb);
        VERIFICA_PERTO(arb.custo, 5.0, 0.0);
        VERIFICA(arb.pai == (std::vector<int>{-1, 2, 0}));
    }
}

// a e b escolhem um ao outro (ciclo de custo 2), que é contraído; ao expandir, um deles
// troca o arco do ciclo pelo arco da raiz: custo 10 + 1 = 11.
void testeCicloContraido() {
    const GrafoDirecionado g = criarGrafo(3, {{0, 1, 10}, {0, 2, 10}, {1, 2, 1}, {2, 1, 1}});
    for (Algoritmo algoritmo : ALGORITMOS) {
        const Arborescencia arb = algoritmo(g, 0);
        verificarArborescencia(g, 0, arb);
        VERIFICA_PERTO(arb.custo, 11.0, 0.0);
        VERIFICA((arb.pai == std::vector<int>{-1, 0, 1}) ||
                 (arb.pai == std::vector<int>{-1, 2, 0}));
    }
}

void testeLacosIgnorados() {
    const GrafoDirecionado g = criarGrafo(3, {{1, 1, -5}, {0, 1, 5}, {2, 2, 0}, {1, 2, 2}});
    for (Algoritmo algoritmo : ALGORITMOS) {
        const Arborescencia arb = algoritmo(g, 0);
        verificarArborescencia(g, 0, arb);
        VERIFICA_PERTO(arb.custo, 7.0, 0.0);
        VERIFICA(arb.pai == (std::vector<int>{-1, 0, 1}));
    }
}

void testeRaizSozinha() {
    for (Algoritmo algoritmo : ALGORITMOS) {
        const Arborescencia arb = algoritmo(criarGrafo(1, {}), 0);
        VERIFICA(arb.existe);
        VERIFICA(arb.pai == (std::vector<int>{-1}));
        VERIFICA_PERTO(arb.custo, 0.0, 0.0);
    }
}

void testeInalcancavel() {
    for (Algoritmo algoritmo : ALGORITMOS) {
        // Nada entra em 2.
        const Arborescencia semEntrada = algoritmo(criarGrafo(3, {{0, 1, 1}, {2, 1, 1}}), 0);
        VERIFICA(!semEntrada.existe);
        VERIFICA(semEntrada.pai.empty());
        VERIFICA_PERTO(semEntrada.custo, 0.0, 0.0);

        // {2, 3} formam um ciclo no qual nada de fora entra: só aparece depois da contração.
        const Arborescencia cicloIsolado =
            algoritmo(criarGrafo(4, {{0, 1, 1}, {2, 3, 1}, {3, 2, 1}, {2, 1, 0}}), 0);
        VERIFICA(!cicloIsolado.existe);
        VERIFICA(cicloIsolado.pai.empty());
    }
}

// Cadeia em que cada contração absorve um único vértice: os arcos i→i+1 custam 0, os
// i+1→i custam 1 e só o vértice 1 recebe arco da raiz. Na versão direta são m − 1
// rodadas; nas duas, a floresta de contração tem profundidade m − 1 e é expandida sem
// recursão. O único ótimo é 0→1→2→…→m, de custo igual ao do arco da raiz.
void testeCadeiaDeCiclosAninhados() {
    const int m = 3000;
    const double pesoRaiz = 1e6;
    GrafoDirecionado g = criarGrafo(m + 1, {{0, 1, pesoRaiz}});
    for (int i = 1; i < m; ++i) {
        g.arcos.push_back({i, i + 1, 0});
        g.arcos.push_back({i + 1, i, 1});
    }
    for (Algoritmo algoritmo : ALGORITMOS) {
        const Arborescencia arb = algoritmo(g, 0);
        VERIFICA(arb.existe);
        VERIFICA_PERTO(arb.custo, pesoRaiz, 0.0);
        bool cadeia = arb.pai.size() == static_cast<std::size_t>(m + 1);
        for (int i = 1; cadeia && i <= m; ++i) {
            cadeia = arb.pai[i] == i - 1;
        }
        VERIFICA(cadeia);
    }
}

// Força bruta em grafos aleatórios de até 7 vértices, com laços, arcos paralelos, pesos
// inteiros (muitos empates) ou reais, e às vezes tão poucos arcos que nem todo vértice é
// alcançável.
void testeForcaBruta() {
    std::mt19937 sorteio(2026);
    std::uniform_real_distribution<double> real(-5.0, 20.0);
    int comArborescencia = 0;
    int semArborescencia = 0;

    for (int rodada = 0; rodada < 3000; ++rodada) {
        const int n = 1 + static_cast<int>(sorteio() % 7);
        const int raiz = static_cast<int>(sorteio() % n);
        const int numArcos = static_cast<int>(sorteio() % (3 * n + 1));
        const bool pesosInteiros = rodada % 2 == 0;

        GrafoDirecionado g = criarGrafo(n, {});
        for (int k = 0; k < numArcos; ++k) {
            const int origem = static_cast<int>(sorteio() % n);
            const int destino = static_cast<int>(sorteio() % n);
            const double peso = pesosInteiros ? static_cast<double>(sorteio() % 10) : real(sorteio);
            g.arcos.push_back({origem, destino, peso});
        }

        const double otimo = custoForcaBruta(g, raiz);
        if (std::isfinite(otimo)) {
            ++comArborescencia;
        } else {
            ++semArborescencia;
        }
        for (Algoritmo algoritmo : ALGORITMOS) {
            const Arborescencia arb = algoritmo(g, raiz);
            VERIFICA_IGUAL(arb.existe, std::isfinite(otimo));
            if (arb.existe) {
                verificarArborescencia(g, raiz, arb);
                VERIFICA_PERTO(arb.custo, otimo, 1e-9);
            } else {
                VERIFICA(arb.pai.empty());
            }
        }
    }
    // Os dois casos precisam ter sido exercitados.
    VERIFICA(comArborescencia > 100);
    VERIFICA(semArborescencia > 100);
}

// As duas versões em grafos aleatórios maiores que os da força bruta (até 60 vértices),
// com pesos inteiros pequenos (muitos empates), negativos ou reais: mesma existência e
// mesmo custo, e cada resultado é uma arborescência válida.
void testeTarjanIgualDireto() {
    std::mt19937 sorteio(1977);
    std::uniform_real_distribution<double> real(-5.0, 20.0);
    int comArborescencia = 0;
    for (int rodada = 0; rodada < 1500; ++rodada) {
        const int n = 1 + static_cast<int>(sorteio() % 60);
        const int numArcos = static_cast<int>(sorteio() % (6 * n + 1));
        const int tipoDePeso = rodada % 3;  // 0: inteiros 0..3; 1: inteiros −3..3; 2: reais
        GrafoDirecionado g = criarGrafo(n, {});
        for (int k = 0; k < numArcos; ++k) {
            const int origem = static_cast<int>(sorteio() % n);
            const int destino = static_cast<int>(sorteio() % n);
            double peso = real(sorteio);
            if (tipoDePeso == 0) {
                peso = static_cast<double>(sorteio() % 4);
            } else if (tipoDePeso == 1) {
                peso = static_cast<double>(static_cast<int>(sorteio() % 7) - 3);
            }
            g.arcos.push_back({origem, destino, peso});
        }
        const int raiz = static_cast<int>(sorteio() % n);

        const Arborescencia direta = chuLiuEdmonds(g, raiz);
        const Arborescencia tarjan = chuLiuEdmondsTarjan(g, raiz);
        VERIFICA_IGUAL(tarjan.existe, direta.existe);
        if (direta.existe && tarjan.existe) {
            ++comArborescencia;
            verificarArborescencia(g, raiz, direta);
            verificarArborescencia(g, raiz, tarjan);
            VERIFICA_PERTO(tarjan.custo, direta.custo, 1e-9);
        }
    }
    VERIFICA(comArborescencia > 300);

    // Grafos de imagem assimétricos (alfa > 0), em que todo vértice alcança todos.
    for (int canais : {1, 3}) {
        const Imagem img = imagemAleatoria(12, 9, canais, 3 * canais);
        const GrafoDirecionado g = construirGrafoDirecionado(img, Vizinhanca::Oito, 2.0);
        for (int raiz : {0, 61, 107}) {
            const Arborescencia direta = chuLiuEdmonds(g, raiz);
            const Arborescencia tarjan = chuLiuEdmondsTarjan(g, raiz);
            verificarArborescencia(g, raiz, tarjan);
            VERIFICA_PERTO(tarjan.custo, direta.custo, 1e-6);
        }
    }
}

// Simetria: com w(u→v) = w(v→u), as arborescências são as árvores geradoras do grafo
// subjacente orientadas a partir da raiz, então o custo mínimo é o peso da MST do Kruskal
// (#3), qualquer que seja a raiz.
void testeSimetricoIgualKruskal() {
    std::mt19937 sorteio(4321);
    for (int rodada = 0; rodada < 300; ++rodada) {
        const int n = 2 + static_cast<int>(sorteio() % 39);
        GrafoImagem g;
        g.largura = n;
        g.altura = 1;
        // O caminho 0-1-…-(n−1) garante um grafo conexo; o resto é aleatório.
        for (int v = 1; v < n; ++v) {
            g.arestas.push_back({v - 1, v, static_cast<double>(sorteio() % 10)});
        }
        const int extras = static_cast<int>(sorteio() % (3 * n));
        for (int k = 0; k < extras; ++k) {
            const int a = static_cast<int>(sorteio() % n);
            const int b = static_cast<int>(sorteio() % n);
            if (a != b) {
                g.arestas.push_back({a, b, static_cast<double>(sorteio() % 10)});
            }
        }
        const GrafoDirecionado d = simetrizar(g);
        const int raiz = static_cast<int>(sorteio() % n);
        const double pesoMst = kruskal(g).pesoTotal;
        for (Algoritmo algoritmo : ALGORITMOS) {
            const Arborescencia arb = algoritmo(d, raiz);
            verificarArborescencia(d, raiz, arb);
            VERIFICA_PERTO(arb.custo, pesoMst, 1e-9);
        }
    }
}

// O mesmo numa imagem pequena com alfa = 0, em cinza e em cor.
void testeImagemSimetricaIgualKruskal() {
    for (int canais : {1, 3}) {
        for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
            const Imagem img = imagemAleatoria(12, 9, canais, 7 * canais);
            const GrafoDirecionado d = construirGrafoDirecionado(img, viz, 0.0);
            const double pesoMst = kruskal(construirGrafo(img, viz)).pesoTotal;
            for (int raiz : {0, 50, 107}) {
                for (Algoritmo algoritmo : ALGORITMOS) {
                    const Arborescencia arb = algoritmo(d, raiz);
                    verificarArborescencia(d, raiz, arb);
                    VERIFICA_PERTO(arb.custo, pesoMst, 1e-6);
                }
            }
        }
    }
}

// Segmentação com raiz virtual

// Pesos simétricos e nenhum igual a λ: toda MST do grafo com r* liga cada componente das
// arestas de peso < λ a r* por um único arco λ, e nenhuma aresta de peso > λ entra. A
// partição é a do corte λ de Cousty (#5), com os mesmos rótulos.
void testeRaizVirtualIgualCousty() {
    std::mt19937 sorteio(55);
    for (int rodada = 0; rodada < 20; ++rodada) {
        for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
            GrafoImagem g =
                construirGrafo(6 + rodada % 5, 5 + rodada % 3, viz, [](int, int) { return 0.0; });
            const int m = static_cast<int>(g.arestas.size());

            // Pesos k + 0,5 embaralhados (distintos) e λ inteiros.
            std::vector<double> pesos(m);
            for (int i = 0; i < m; ++i) {
                pesos[i] = i + 0.5;
            }
            std::shuffle(pesos.begin(), pesos.end(), sorteio);
            for (int i = 0; i < m; ++i) {
                g.arestas[i].peso = pesos[i];
            }
            ArvoreGeradora mst = kruskal(g);
            GrafoDirecionado d = simetrizar(g);
            for (int lambda : {0, 1, m / 8, m / 4, m / 2, m, m + 1}) {
                VERIFICA(segmentarArborescencia(d, lambda) == zonasQuasePlanas(mst, lambda));
            }

            // Pesos inteiros de 0 a 7, com muitos empates abaixo de λ, e λ = l + 0,5: a MST
            // não é única, mas a partição é.
            for (Aresta& e : g.arestas) {
                e.peso = static_cast<double>(sorteio() % 8);
            }
            mst = kruskal(g);
            d = simetrizar(g);
            for (int l = 0; l <= 8; ++l) {
                VERIFICA(segmentarArborescencia(d, l + 0.5) == zonasQuasePlanas(mst, l + 0.5));
            }
        }
    }
}

// Linha clara-escura-clara (100, 0, 100) com λ = 150. Simétrico (alfa = 0): todos os
// arcos pesam 100 e uma região só custa 150 + 2·100 = 350. Com alfa = 1, subir para o
// claro passa a custar 200: o vale escuro se junta a um dos lados (150 + 100) e o outro
// lado se pendura em r* (150), total 400 contra 450 de uma região só.
void testeAssimetriaSeparaOVale() {
    Imagem img;
    img.largura = 3;
    img.altura = 1;
    img.canais = 1;
    img.dados = {100, 0, 100};

    const Rotulos simetrico =
        segmentarArborescencia(construirGrafoDirecionado(img, Vizinhanca::Quatro, 0.0), 150);
    VERIFICA(simetrico == (Rotulos{0, 0, 0}));

    const Rotulos assimetrico =
        segmentarArborescencia(construirGrafoDirecionado(img, Vizinhanca::Quatro, 1.0), 150);
    VERIFICA_IGUAL(*std::max_element(assimetrico.begin(), assimetrico.end()), 1);
    VERIFICA_IGUAL(assimetrico[0], 0);
    VERIFICA(assimetrico[0] != assimetrico[2]);
}

// Granularidade: com λ = 0 nenhum arco de pixel (peso > 0) compensa e cada pixel é uma
// região; com λ alto a imagem toda é uma região.
void testeLambdaExtremos() {
    Imagem img;
    img.largura = 4;
    img.altura = 1;
    img.canais = 1;
    img.dados = {10, 20, 30, 40};
    const GrafoDirecionado g = construirGrafoDirecionado(img, Vizinhanca::Quatro, 1.0);

    VERIFICA(segmentarArborescencia(g, 0) == (Rotulos{0, 1, 2, 3}));
    VERIFICA(segmentarArborescencia(g, 1000) == (Rotulos{0, 0, 0, 0}));
    VERIFICA(segmentarArborescencia(criarGrafo(0, {}), 5).empty());
}

// Entradas inválidas

void testeEntradasInvalidas() {
    const GrafoDirecionado g = criarGrafo(3, {{0, 1, 1}, {1, 2, 1}});
    for (Algoritmo algoritmo : ALGORITMOS) {
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(g, -1); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(g, 3); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(criarGrafo(0, {}), 0); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(criarGrafo(-1, {}), 0); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(criarGrafo(2, {{0, 2, 1}}), 0); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(criarGrafo(2, {{-1, 1, 1}}), 0); }));
        VERIFICA(lancaArgumentoInvalido([&] { algoritmo(criarGrafo(2, {{0, 1, INFINITO}}), 0); }));
        VERIFICA(
            lancaArgumentoInvalido([&] { algoritmo(criarGrafo(2, {{0, 1, std::nan("")}}), 0); }));
    }

    VERIFICA(lancaArgumentoInvalido([&] { segmentarArborescencia(g, -1); }));
    VERIFICA(lancaArgumentoInvalido([&] { segmentarArborescencia(g, INFINITO); }));
    VERIFICA(lancaArgumentoInvalido([&] { segmentarArborescencia(g, std::nan("")); }));
    VERIFICA(lancaArgumentoInvalido([] { segmentarArborescencia(criarGrafo(-1, {}), 1); }));
    VERIFICA(lancaArgumentoInvalido([] { segmentarArborescencia(criarGrafo(2, {{0, 5, 1}}), 1); }));

    // Num grafo de imagem os rótulos são um por pixel: largura·altura tem de valer numVertices.
    // Sem grade (largura = altura = 0), o grafo é aceito como está.
    GrafoDirecionado grade = criarGrafo(4, {});
    grade.largura = 3;
    grade.altura = 3;
    VERIFICA(lancaArgumentoInvalido([&] { segmentarArborescencia(grade, 1); }));
    grade.largura = -2;
    grade.altura = -2;
    VERIFICA(lancaArgumentoInvalido([&] { segmentarArborescencia(grade, 1); }));
    grade.largura = 2;
    grade.altura = 2;
    VERIFICA(segmentarArborescencia(grade, 1) == (Rotulos{0, 1, 2, 3}));
    VERIFICA(segmentarArborescencia(criarGrafo(3, {}), 1) == (Rotulos{0, 1, 2}));

    const Imagem img = imagemAleatoria(3, 2, 1, 1);
    VERIFICA(
        lancaArgumentoInvalido([&] { construirGrafoDirecionado(img, Vizinhanca::Oito, -0.1); }));
    VERIFICA(lancaArgumentoInvalido(
        [&] { construirGrafoDirecionado(img, Vizinhanca::Oito, INFINITO); }));
    VERIFICA(lancaArgumentoInvalido(
        [&] { construirGrafoDirecionado(img, Vizinhanca::Oito, std::nan("")); }));
    const Imagem doisCanais = imagemAleatoria(3, 2, 2, 1);
    VERIFICA(lancaArgumentoInvalido(
        [&] { construirGrafoDirecionado(doisCanais, Vizinhanca::Oito, 1); }));
    Imagem incompleta = img;
    incompleta.dados.pop_back();
    VERIFICA(lancaArgumentoInvalido(
        [&] { construirGrafoDirecionado(incompleta, Vizinhanca::Oito, 1); }));
}

// Nome das saídas do app

void testeNomeParametros() {
    // Padrões: lambda 30, alfa 1 e vizinhança 8.
    Opcoes op;
    VERIFICA_IGUAL(textoParametrosArborescencia(op), std::string("lambda30-alfa1-v8"));
    op.lambda = 12.5;
    op.alfa = 0;
    op.vizinhanca = 4;
    op.mediana = true;
    VERIFICA_IGUAL(textoParametrosArborescencia(op), std::string("lambda12.5-alfa0-v4-mediana"));
    // Sem notação científica, e a versão simétrica (alfa0) não colide com a assimétrica.
    op.lambda = 1e7;
    op.alfa = 0.25;
    op.vizinhanca = 8;
    op.mediana = false;
    VERIFICA_IGUAL(textoParametrosArborescencia(op), std::string("lambda10000000-alfa0.25-v8"));
    VERIFICA_IGUAL(caminhoSaida("resultados", "camera", "arborescencia", true,
                                textoParametrosArborescencia(op), "contornos"),
                   std::string("resultados/camera/arborescencia/cinza/"
                               "lambda10000000-alfa0.25-v8_contornos.png"));
    // Um valor não finito (que interpretarOpcoes já rejeita) não vira nome de arquivo.
    op.alfa = INFINITO;
    VERIFICA(lancaArgumentoInvalido([&] { textoParametrosArborescencia(op); }));
    // O nome representa o valor exatamente: 6 casas decimais cabem, mas alfa 1e-7 viraria
    // "alfa0" e sobrescreveria as saídas da versão simétrica, e lambda 1e300 não cabe num
    // nome de arquivo.
    op.alfa = 0.123456;
    VERIFICA_IGUAL(textoParametrosArborescencia(op), std::string("lambda10000000-alfa0.123456-v8"));
    op.alfa = 1e-7;
    VERIFICA(lancaArgumentoInvalido([&] { textoParametrosArborescencia(op); }));
    op.alfa = 1;
    op.lambda = 1e300;
    VERIFICA(lancaArgumentoInvalido([&] { textoParametrosArborescencia(op); }));
}

// Chamado sem passar por interpretarOpcoes, o app recusa lambda e alfa inválidos (negativos,
// não finitos ou que o nome das saídas não representa) com código 1 e uma mensagem no
// stderr, antes de gravar qualquer saída.
void testeAppRecusaParametrosInvalidos() {
    const std::filesystem::path pasta =
        std::filesystem::temp_directory_path() / "grafoseg-teste-arborescencia";
    std::filesystem::remove_all(pasta);
    const Imagem img = imagemAleatoria(4, 3, 3, 7);

    Opcoes base;
    base.metodo = "arborescencia";
    base.imagem = "aleatoria.png";
    base.saida = pasta.string();
    const struct {
        double lambda, alfa;
    } casos[] = {{-1, 1},        {std::nan(""), 1}, {INFINITO, 1}, {30, -0.5},
                 {30, INFINITO}, {30, 1e-7},        {1e300, 1}};
    for (const auto& caso : casos) {
        Opcoes op = base;
        op.lambda = caso.lambda;
        op.alfa = caso.alfa;
        std::ostringstream erros;
        std::streambuf* anterior = std::cerr.rdbuf(erros.rdbuf());
        const int codigo = executarArborescencia(op, img, 0, 0);
        std::cerr.rdbuf(anterior);
        VERIFICA_IGUAL(codigo, 1);
        VERIFICA(erros.str().find("Erro") != std::string::npos);
    }
    VERIFICA(!std::filesystem::exists(pasta));
}

// Imagem em cinza que distingue as opções do app: à esquerda, um xadrez 0/255 (em v4 cada
// casa fica isolada; em v8 as diagonais juntam as casas da mesma cor); à direita, um fundo
// plano com um pixel claro isolado, que a mediana apaga.
Imagem imagemDasOpcoes() {
    Imagem img;
    img.largura = 12;
    img.altura = 8;
    img.canais = 1;
    img.dados.assign(static_cast<std::size_t>(img.largura) * img.altura, 100);
    for (int y = 0; y < img.altura; ++y) {
        for (int x = 0; x < 6; ++x) {
            img.definir(x, y, 0, (x + y) % 2 == 0 ? 0 : 255);
        }
    }
    img.definir(9, 4, 0, 255);
    return img;
}

// Rótulos da arborescência com os padrões do app (alfa 1, lambda 30), calculados sem ele.
Rotulos rotulosDiretos(const Imagem& img, Vizinhanca viz, bool mediana) {
    const Imagem entrada = mediana ? filtroMediana3x3(img) : img;
    return segmentarArborescencia(construirGrafoDirecionado(entrada, viz, 1.0), 30.0);
}

// Executa o app com a saída padrão capturada em impresso; devolve o código de saída.
int executarCapturando(const Opcoes& op, const Imagem& img, std::string& impresso) {
    std::ostringstream fluxo;
    std::streambuf* anterior = std::cout.rdbuf(fluxo.rdbuf());
    const int codigo = executarArborescencia(op, img, 0, 0);
    std::cout.rdbuf(anterior);
    impresso = fluxo.str();
    return codigo;
}

// O app usa a vizinhança, a mediana e o modo pedidos: grava as três saídas em RGB na pasta
// arborescencia/<cinza|cor>, pintadas sobre a imagem sem filtro, e acrescenta ao CSV uma
// linha com método, modo, parâmetros e o número de regiões da segmentação.
void testeAppGravaSaidas() {
    namespace fs = std::filesystem;
    const fs::path pasta = fs::temp_directory_path() / "grafoseg-teste-arborescencia-saidas";
    fs::remove_all(pasta);
    const Imagem cinza = imagemDasOpcoes();
    // A imagem só serve se distinguir v4 de v8 e a mediana da sua ausência.
    const Rotulos esperados = rotulosDiretos(cinza, Vizinhanca::Quatro, true);
    const int regioesCinza = contarRegioes(esperados);
    VERIFICA(regioesCinza != contarRegioes(rotulosDiretos(cinza, Vizinhanca::Oito, true)));
    VERIFICA(regioesCinza != contarRegioes(rotulosDiretos(cinza, Vizinhanca::Quatro, false)));

    Opcoes op;
    op.metodo = "arborescencia";
    op.imagem = "dados/opcoes.png";
    op.saida = (pasta / "saidas").string();
    op.metricas = (pasta / "metricas.csv").string();
    op.modo = "cinza";
    op.vizinhanca = 4;
    op.mediana = true;
    std::string impresso;
    VERIFICA_IGUAL(executarCapturando(op, cinza, impresso), 0);
    VERIFICA(impresso.find("Regioes: " + std::to_string(regioesCinza) + " ") != std::string::npos);
    const std::string parametrosCinza = "lambda30-alfa1-v4-mediana";
    // As visualizações partem dos rótulos da imagem filtrada, mas pintam a imagem lida.
    const struct {
        const char* tipo;
        Imagem esperada;
    } saidas[] = {
        {"regioes", coresAleatorias(esperados, cinza.largura, cinza.altura)},
        {"media", corMedia(esperados, cinza)},
        {"contornos", contornos(esperados, cinza)},
    };
    for (const auto& s : saidas) {
        const auto lida = Imagem::carregar(
            caminhoSaida(op.saida, "opcoes", "arborescencia", true, parametrosCinza, s.tipo));
        VERIFICA(lida && lida->canais == 3 && lida->largura == 12 && lida->altura == 8 &&
                 lida->dados == s.esperada.dados);
    }

    // Modo cor, vizinhança 8 e sem mediana, no mesmo CSV.
    Imagem cor;
    cor.largura = cinza.largura;
    cor.altura = cinza.altura;
    cor.canais = 3;
    for (const std::uint8_t v : cinza.dados) {
        cor.dados.insert(cor.dados.end(), {v, v, v});
    }
    const int regioesCor = contarRegioes(rotulosDiretos(cor, Vizinhanca::Oito, false));
    op.modo = "cor";
    op.vizinhanca = 8;
    op.mediana = false;
    VERIFICA_IGUAL(executarCapturando(op, cor, impresso), 0);
    VERIFICA(fs::exists(
        caminhoSaida(op.saida, "opcoes", "arborescencia", false, "lambda30-alfa1-v8", "regioes")));

    {
        std::ifstream csv(op.metricas);
        std::string cabecalho, linhaCinza, linhaCor, sobra;
        std::getline(csv, cabecalho);
        std::getline(csv, linhaCinza);
        std::getline(csv, linhaCor);
        VERIFICA_IGUAL(cabecalho, std::string("imagem,largura,altura,metodo,modo,parametros,"
                                              "vizinhanca,regioes,ms_leitura,ms_preproc,"
                                              "ms_grafo,ms_segmentacao,ms_saida"));
        VERIFICA(linhaCinza.rfind("\"opcoes\",12,8,\"arborescencia\",\"cinza\",\"" +
                                      parametrosCinza + "\",4," + std::to_string(regioesCinza) +
                                      ",",
                                  0) == 0);
        VERIFICA(
            linhaCor.rfind("\"opcoes\",12,8,\"arborescencia\",\"cor\",\"lambda30-alfa1-v8\",8," +
                               std::to_string(regioesCor) + ",",
                           0) == 0);
        VERIFICA(!std::getline(csv, sobra));
    }
    fs::remove_all(pasta);
}

// Desempenho

Imagem imagemPlana(int largura, int altura) {
    Imagem img;
    img.largura = largura;
    img.altura = altura;
    img.canais = 3;
    img.dados.assign(static_cast<std::size_t>(largura) * altura * 3, 128);
    return img;
}

// segmentarArborescencia (versão de Tarjan) em imagens 100×100 coloridas, vizinhança 8,
// com a raiz virtual: 10 001 vértices e cerca de 89 mil arcos. O pior caso da versão direta
// é a região plana: com todos os arcos de peso 0, o primeiro ciclo absorve um vértice por
// rodada, e são V rodadas (medido: cerca de 6 s nesta imagem plana e 1 s no ruído com
// alfa = 5 e λ = 5000). A versão de Tarjan, O(E log E), resolve todos em centésimos de
// segundo. A versão direta roda aqui só numa imagem plana 40×40 (cerca de 1600 rodadas).
void testeDesempenho() {
    struct Caso {
        const char* nome;
        Imagem img;
        double alfa, lambda;
    };
    const Imagem ruido = imagemAleatoria(100, 100, 3, 2026);
    const Caso casos[] = {{"ruido", ruido, 1, 60},
                          {"ruido", ruido, 5, 5000},
                          {"plana", imagemPlana(100, 100), 0, 60}};
    for (const Caso& caso : casos) {
        const GrafoDirecionado g = construirGrafoDirecionado(caso.img, Vizinhanca::Oito, caso.alfa);

        const auto inicio = std::chrono::steady_clock::now();
        const Rotulos rotulos = segmentarArborescencia(g, caso.lambda);
        const auto fim = std::chrono::steady_clock::now();
        const double segundos = std::chrono::duration<double>(fim - inicio).count();
        const int regioes = *std::max_element(rotulos.begin(), rotulos.end()) + 1;

        std::cout << "Arborescencia (Tarjan) 100x100 " << caso.nome << ", vizinhanca 8, alfa "
                  << caso.alfa << ", lambda " << caso.lambda << " ("
                  << g.arcos.size() + g.numVertices << " arcos com a raiz virtual): " << segundos
                  << " s, " << regioes << " regioes\n";
        VERIFICA_IGUAL(rotulos.size(), static_cast<std::size_t>(100 * 100));
        VERIFICA(segundos < 1.0);
    }

    // Versão direta no seu pior caso, com a raiz virtual montada aqui.
    const int lado = 40;
    GrafoDirecionado plana =
        construirGrafoDirecionado(imagemPlana(lado, lado), Vizinhanca::Oito, 0);
    const int n = plana.numVertices;
    plana.numVertices = n + 1;
    for (int v = 0; v < n; ++v) {
        plana.arcos.push_back({n, v, 60});
    }
    const auto inicio = std::chrono::steady_clock::now();
    const Arborescencia arb = chuLiuEdmonds(plana, n);
    const auto fim = std::chrono::steady_clock::now();
    const double segundos = std::chrono::duration<double>(fim - inicio).count();
    std::cout << "Arborescencia (direta) 40x40 plana, vizinhanca 8, lambda 60: " << segundos
              << " s\n";
    VERIFICA(arb.existe);
    VERIFICA_PERTO(arb.custo, 60.0, 0.0);
    VERIFICA(segundos < 5.0);
}

}  // namespace

int main() {
    testePesosAssimetricosCinza();
    testePesosAssimetricosCor();
    testeArcosSeguemOGrafoDaImagem();
    testeContraexemplo();
    testeCicloContraido();
    testeLacosIgnorados();
    testeRaizSozinha();
    testeInalcancavel();
    testeCadeiaDeCiclosAninhados();
    testeForcaBruta();
    testeTarjanIgualDireto();
    testeSimetricoIgualKruskal();
    testeImagemSimetricaIgualKruskal();
    testeRaizVirtualIgualCousty();
    testeAssimetriaSeparaOVale();
    testeLambdaExtremos();
    testeEntradasInvalidas();
    testeNomeParametros();
    testeAppRecusaParametrosInvalidos();
    testeAppGravaSaidas();
    testeDesempenho();
    return resultadoVerifica();
}
