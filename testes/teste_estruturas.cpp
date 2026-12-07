// Testes das estruturas compartilhadas: ConjuntosDisjuntos, FilaPrioridade e Kruskal (issue #3).
#include <chrono>
#include <cstddef>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "grafo/ConjuntosDisjuntos.hpp"
#include "grafo/FilaPrioridade.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "verifica.hpp"

namespace {

// Conjuntos disjuntos

void testeConjuntosDisjuntos() {
    ConjuntosDisjuntos conjuntos(6);
    VERIFICA_IGUAL(conjuntos.numConjuntos(), 6);
    for (int x = 0; x < 6; ++x) {
        VERIFICA_IGUAL(conjuntos.raiz(x), x);
        VERIFICA_IGUAL(conjuntos.tamanho(x), 1);
    }

    // numConjuntos diminui de um em um a cada união de conjuntos diferentes.
    const int raizUniao = conjuntos.unir(0, 1);
    VERIFICA_IGUAL(conjuntos.numConjuntos(), 5);
    VERIFICA_IGUAL(conjuntos.raiz(0), raizUniao);
    VERIFICA_IGUAL(conjuntos.raiz(1), raizUniao);
    VERIFICA_IGUAL(conjuntos.tamanho(0), 2);

    conjuntos.unir(2, 3);
    VERIFICA_IGUAL(conjuntos.numConjuntos(), 4);
    conjuntos.unir(1, 3);
    VERIFICA_IGUAL(conjuntos.numConjuntos(), 3);
    VERIFICA_IGUAL(conjuntos.raiz(0), conjuntos.raiz(2));
    VERIFICA_IGUAL(conjuntos.tamanho(3), 4);

    // Unir elementos que já estão juntos não muda nada.
    const int raizAntes = conjuntos.raiz(0);
    VERIFICA_IGUAL(conjuntos.unir(0, 3), raizAntes);
    VERIFICA_IGUAL(conjuntos.numConjuntos(), 3);

    // Os elementos 4 e 5 continuam isolados.
    VERIFICA(conjuntos.raiz(4) != conjuntos.raiz(0));
    VERIFICA_IGUAL(conjuntos.tamanho(5), 1);
}

// União por tamanho: o conjunto menor entra embaixo da raiz do maior, esteja ele no
// primeiro ou no segundo argumento de unir.
void testeConjuntosDisjuntosUniaoPorTamanho() {
    ConjuntosDisjuntos conjuntos(5);
    const int raizMaior = conjuntos.unir(0, 1);

    VERIFICA_IGUAL(conjuntos.unir(2, 0), raizMaior);
    VERIFICA_IGUAL(conjuntos.unir(1, 3), raizMaior);
    VERIFICA_IGUAL(conjuntos.unir(4, 3), raizMaior);
    VERIFICA_IGUAL(conjuntos.tamanho(4), 5);
}

// Com união por tamanho, um elemento só desce um nível quando o seu conjunto entra embaixo de
// outro pelo menos do mesmo tamanho, isto é, quando o tamanho do seu conjunto pelo menos dobra;
// por isso a profundidade nunca passa de log2(n): não há como formar uma cadeia longa
// (unir(i, i + 1) em sequência, por exemplo, pendura tudo direto na raiz). O pior caso é a
// árvore binomial, montada aqui unindo blocos vizinhos de mesmo tamanho, rodada a rodada
// (1 + 1, 2 + 2, 4 + 4, ...), até sobrar um conjunto com 2^20 elementos e profundidade 20.
void testeConjuntosDisjuntosArvoreMaisFunda() {
    const int profundidade = 20;
    const int n = 1 << profundidade;
    ConjuntosDisjuntos conjuntos(n);

    for (int tamanhoBloco = 1; tamanhoBloco < n; tamanhoBloco *= 2) {
        for (int inicio = 0; inicio < n; inicio += 2 * tamanhoBloco) {
            conjuntos.unir(inicio, inicio + tamanhoBloco);
        }
        // Cada rodada une os blocos dois a dois: o número de conjuntos cai pela metade.
        VERIFICA_IGUAL(conjuntos.numConjuntos(), n / (2 * tamanhoBloco));
    }
    VERIFICA_IGUAL(conjuntos.tamanho(0), n);

    // raiz percorre (e comprime) os caminhos mais longos: todos chegam à mesma raiz.
    const int raizFinal = conjuntos.raiz(0);
    int foraDaRaiz = 0;
    for (int x = n - 1; x >= 0; --x) {
        if (conjuntos.raiz(x) != raizFinal) {
            ++foraDaRaiz;
        }
    }
    VERIFICA_IGUAL(foraDaRaiz, 0);
}

// Fila de prioridade

void testeFilaOrdemCrescente() {
    FilaPrioridade fila;
    const std::vector<double> custoAtual = {5, 3, 8, 1, 9};
    for (int v = 0; v < 5; ++v) {
        fila.inserir(custoAtual[v], v);
    }

    double anterior = -std::numeric_limits<double>::infinity();
    while (!fila.vazia()) {
        const auto [custo, vertice] = fila.extrair(custoAtual);
        VERIFICA(custo >= anterior);
        VERIFICA_IGUAL(custo, custoAtual[vertice]);
        anterior = custo;
    }
}

void testeFilaEmpateFifo() {
    FilaPrioridade fila;
    const std::vector<double> custoAtual = {2, 2, 2, 1};
    fila.inserir(2, 2);
    fila.inserir(2, 0);
    fila.inserir(2, 1);
    fila.inserir(1, 3);

    VERIFICA_IGUAL(fila.extrair(custoAtual).second, 3);  // menor custo primeiro
    VERIFICA_IGUAL(fila.extrair(custoAtual).second, 2);  // empate: ordem de inserção
    VERIFICA_IGUAL(fila.extrair(custoAtual).second, 0);
    VERIFICA_IGUAL(fila.extrair(custoAtual).second, 1);
    VERIFICA(fila.vazia());
}

void testeFilaIgnoraEntradasDesatualizadas() {
    FilaPrioridade fila;
    std::vector<double> custoAtual = {10, 20};
    fila.inserir(10, 0);
    fila.inserir(20, 1);

    custoAtual[1] = 5;   // o vértice 1 melhorou...
    fila.inserir(5, 1);  // ...e foi reinserido; a entrada com custo 20 ficou velha

    const auto primeiro = fila.extrair(custoAtual);
    VERIFICA_IGUAL(primeiro.first, 5.0);
    VERIFICA_IGUAL(primeiro.second, 1);

    const auto segundo = fila.extrair(custoAtual);
    VERIFICA_IGUAL(segundo.first, 10.0);
    VERIFICA_IGUAL(segundo.second, 0);

    // Sobrou só a entrada velha (20, vértice 1): é descartada.
    VERIFICA_IGUAL(fila.extrair(custoAtual).second, -1);
    VERIFICA(fila.vazia());
}

// Auxiliares do Kruskal

// Grafo com n vértices dispostos em uma linha (só importa largura * altura = n).
GrafoImagem criarGrafo(int numVertices, const std::vector<Aresta>& arestas) {
    GrafoImagem g;
    g.largura = numVertices;
    g.altura = 1;
    g.arestas = arestas;
    return g;
}

bool arestasIguais(const std::vector<Aresta>& x, const std::vector<Aresta>& y) {
    if (x.size() != y.size()) {
        return false;
    }
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (x[i].a != y[i].a || x[i].b != y[i].b || x[i].peso != y[i].peso) {
            return false;
        }
    }
    return true;
}

bool pesosNaoDecrescentes(const std::vector<Aresta>& arestas) {
    for (std::size_t i = 1; i < arestas.size(); ++i) {
        if (arestas[i - 1].peso > arestas[i].peso) {
            return false;
        }
    }
    return true;
}

// Prim, só para validar o Kruskal: cresce uma árvore a partir de um vértice, sempre
// pegando a aresta mais leve que sai dela. Usa a FilaPrioridade (com lazy deletion) e
// a listaAdjacencia. Em grafo desconexo, recomeça em cada componente (floresta).
// Devolve o peso total da árvore (ou floresta) geradora mínima.
double pesoTotalPrim(const GrafoImagem& g) {
    const int n = g.numVertices();
    const ListaAdjacencia adjacencia = listaAdjacencia(g);

    std::vector<double> custoAtual(n, std::numeric_limits<double>::infinity());
    std::vector<bool> naArvore(n, false);
    double pesoTotal = 0;

    for (int inicio = 0; inicio < n; ++inicio) {
        if (!naArvore[inicio]) {
            FilaPrioridade fila;
            custoAtual[inicio] = 0;
            fila.inserir(0, inicio);

            while (!fila.vazia()) {
                const auto [custo, vertice] = fila.extrair(custoAtual);
                // vertice == -1: só havia entradas desatualizadas. naArvore: entrada repetida.
                if (vertice >= 0 && !naArvore[vertice]) {
                    naArvore[vertice] = true;
                    pesoTotal += custo;

                    for (const Vizinho& vizinho : adjacencia[vertice]) {
                        if (!naArvore[vizinho.vertice] &&
                            vizinho.peso < custoAtual[vizinho.vertice]) {
                            custoAtual[vizinho.vertice] = vizinho.peso;
                            fila.inserir(vizinho.peso, vizinho.vertice);
                        }
                    }
                }
            }
        }
    }
    return pesoTotal;
}

// Kruskal
void testeKruskalExemploManual() {
    const GrafoImagem g = criarGrafo(
        5, {{0, 1, 4}, {0, 2, 1}, {1, 2, 2}, {1, 3, 5}, {2, 3, 8}, {3, 4, 3}, {2, 4, 10}});
    const ArvoreGeradora arvore = kruskal(g);

    VERIFICA_IGUAL(arvore.arestas.size(), static_cast<std::size_t>(4));  // n - 1 arestas
    VERIFICA_IGUAL(arvore.pesoTotal, 11.0);                              // 1 + 2 + 3 + 5, à mão
    VERIFICA_IGUAL(arvore.largura, g.largura);
    VERIFICA_IGUAL(arvore.altura, g.altura);
    VERIFICA(pesosNaoDecrescentes(arvore.arestas));
}

// Compara o peso do Kruskal com o do Prim em grafos aleatórios, conexos e desconexos.
void testeKruskalContraPrim() {
    std::mt19937 sorteio(12345);  // semente fixa: teste reproduzível

    for (int rodada = 0; rodada < 300; ++rodada) {
        const int numVertices = 2 + static_cast<int>(sorteio() % 39);  // de 2 a 40 vértices
        const bool garanteConexo = rodada % 2 == 0;

        std::vector<Aresta> arestas;
        if (garanteConexo) {
            // O caminho 0-1-2-... garante que o grafo é conexo.
            for (int v = 1; v < numVertices; ++v) {
                arestas.push_back({v - 1, v, static_cast<double>(sorteio() % 10)});
            }
        }
        // Arestas extras aleatórias. Pesos de 0 a 9 de propósito, para haver muitos empates.
        const int extras = static_cast<int>(sorteio() % (3 * numVertices));
        for (int k = 0; k < extras; ++k) {
            const int a = static_cast<int>(sorteio() % numVertices);
            const int b = static_cast<int>(sorteio() % numVertices);
            if (a != b) {
                arestas.push_back({a, b, static_cast<double>(sorteio() % 10)});
            }
        }

        const GrafoImagem g = criarGrafo(numVertices, arestas);
        const ArvoreGeradora arvore = kruskal(g);

        VERIFICA_PERTO(arvore.pesoTotal, pesoTotalPrim(g), 1e-9);
        VERIFICA(pesosNaoDecrescentes(arvore.arestas));
        if (garanteConexo) {
            VERIFICA_IGUAL(static_cast<int>(arvore.arestas.size()), numVertices - 1);
        }
    }
}

void testeKruskalNaoAlteraEntrada() {
    const std::vector<Aresta> original = {{0, 1, 3}, {1, 2, 1}, {0, 2, 2}, {2, 3, 1}};
    const GrafoImagem g = criarGrafo(4, original);

    kruskal(g);

    VERIFICA(arestasIguais(g.arestas, original));
}

void testeKruskalGrafoDesconexo() {
    const ArvoreGeradora floresta = kruskal(criarGrafo(4, {{0, 1, 1}, {2, 3, 2}}));

    VERIFICA_IGUAL(floresta.arestas.size(), static_cast<std::size_t>(2));  // 2 árvores
    VERIFICA_IGUAL(floresta.pesoTotal, 3.0);
}

// Empates resolvidos de forma estável: as arestas aceitas seguem a ordem original.
void testeKruskalDesempateEstavel() {
    const ArvoreGeradora arvore =
        kruskal(criarGrafo(4, {{2, 3, 1}, {0, 1, 1}, {1, 2, 1}, {0, 2, 1}}));

    VERIFICA_IGUAL(arvore.arestas.size(), static_cast<std::size_t>(3));
    VERIFICA(arvore.arestas[0].a == 2 && arvore.arestas[0].b == 3);
    VERIFICA(arvore.arestas[1].a == 0 && arvore.arestas[1].b == 1);
    VERIFICA(arvore.arestas[2].a == 1 && arvore.arestas[2].b == 2);
}

// Imagem constante: todas as arestas têm peso 0, logo a MST só tem arestas de peso 0.
void testeKruskalImagemConstante() {
    const GrafoImagem g = construirGrafo(20, 15, Vizinhanca::Oito, [](int, int) { return 0.0; });
    const ArvoreGeradora arvore = kruskal(g);

    VERIFICA_IGUAL(static_cast<int>(arvore.arestas.size()), 20 * 15 - 1);
    VERIFICA_IGUAL(arvore.pesoTotal, 0.0);
    for (const Aresta& aresta : arvore.arestas) {
        VERIFICA_IGUAL(aresta.peso, 0.0);
    }
}

// Critério de aceite da issue: MST de 800x600 com vizinhança 8 em menos de 2 s. O tempo
// medido e o limite saem no log do make testes (e do CI), para acompanhar a folga.
void testeKruskalDesempenho() {
    const std::chrono::milliseconds limite(2000);
    std::mt19937 sorteio(777);
    const GrafoImagem g = construirGrafo(800, 600, Vizinhanca::Oito, [&sorteio](int, int) {
        return static_cast<double>(sorteio() % 256);
    });

    const auto inicio = std::chrono::steady_clock::now();
    const ArvoreGeradora arvore = kruskal(g);
    const auto duracao = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - inicio);

    std::cout << "Desempenho do Kruskal (800x600, vizinhanca 8, " << g.arestas.size()
              << " arestas): " << duracao.count() << " ms (limite: " << limite.count() << " ms)\n";
    VERIFICA_IGUAL(static_cast<int>(arvore.arestas.size()), 800 * 600 - 1);
    VERIFICA(duracao < limite);
}

}  // namespace

int main() {
    testeConjuntosDisjuntos();
    testeConjuntosDisjuntosUniaoPorTamanho();
    testeConjuntosDisjuntosArvoreMaisFunda();
    testeFilaOrdemCrescente();
    testeFilaEmpateFifo();
    testeFilaIgnoraEntradasDesatualizadas();
    testeKruskalExemploManual();
    testeKruskalContraPrim();
    testeKruskalNaoAlteraEntrada();
    testeKruskalGrafoDesconexo();
    testeKruskalDesempateEstavel();
    testeKruskalImagemConstante();
    testeKruskalDesempenho();
    return resultadoVerifica();
}
