#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "verifica.hpp"

namespace {

constexpr double EPS = 1e-9;

std::size_t arestasEsperadas(std::size_t l, std::size_t a, Vizinhanca viz) {
    std::size_t total = (l - 1) * a + l * (a - 1);
    if (viz == Vizinhanca::Oito) {
        total += 2 * (l - 1) * (a - 1);
    }
    return total;
}

GrafoImagem grafoUnitario(int largura, int altura, Vizinhanca viz) {
    return construirGrafo(largura, altura, viz, [](int, int) { return 1.0; });
}

// Imagem com numBytes bytes nulos, coerentes ou não com largura × altura × canais.
Imagem imagemZerada(int largura, int altura, int canais, std::size_t numBytes) {
    Imagem img;
    img.largura = largura;
    img.altura = altura;
    img.canais = canais;
    img.dados.assign(numBytes, 0);
    return img;
}

// Verdadeiro se f lança std::invalid_argument com uma mensagem que contém trecho. Exceção
// de outro tipo também vira falso: falha o VERIFICA, sem abortar os testes seguintes.
template <typename Funcao>
bool lancaInvalido(const Funcao& f, const std::string& trecho) {
    try {
        f();
    } catch (const std::invalid_argument& e) {
        return std::string(e.what()).find(trecho) != std::string::npos;
    } catch (...) {
        return false;
    }
    return false;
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

// Toda aresta liga pixels a distância de Manhattan 1 (vizinhança 4) ou de
// Chebyshev 1 (vizinhança 8): nada atravessa a borda de uma linha para a outra.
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

void testeContagemEEstrutura() {
    const int tamanhos[][2] = {{1, 1}, {1, 7}, {7, 1}, {2, 2}, {5, 3}, {3, 5}, {16, 9}};
    for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
        for (const auto& t : tamanhos) {
            const GrafoImagem g = grafoUnitario(t[0], t[1], viz);
            VERIFICA_IGUAL(g.arestas.size(), arestasEsperadas(t[0], t[1], viz));
            VERIFICA_IGUAL(g.numVertices(), t[0] * t[1]);
            VERIFICA(grafoSimplesValido(g));
            VERIFICA(somenteVizinhos(g, viz));
        }
    }
}

void testeCasosPequenos() {
    VERIFICA(grafoUnitario(1, 1, Vizinhanca::Oito).arestas.empty());
    VERIFICA(grafoUnitario(0, 0, Vizinhanca::Oito).arestas.empty());
    // 1xN e Nx1 são caminhos: a vizinhança 8 não acrescenta diagonais.
    VERIFICA_IGUAL(grafoUnitario(1, 6, Vizinhanca::Oito).arestas.size(), std::size_t{5});
    VERIFICA_IGUAL(grafoUnitario(6, 1, Vizinhanca::Oito).arestas.size(), std::size_t{5});
}

void testePesos() {
    VERIFICA_PERTO(pesoCinza(10, 250), 240.0, EPS);
    VERIFICA_PERTO(pesoCinza(250, 10), 240.0, EPS);
    VERIFICA_PERTO(pesoCinza(77, 77), 0.0, EPS);

    const std::uint8_t preto[3] = {0, 0, 0};
    const std::uint8_t branco[3] = {255, 255, 255};
    const std::uint8_t c345[3] = {3, 4, 0};
    VERIFICA_PERTO(pesoCor(preto, c345), 5.0 / std::sqrt(3.0), EPS);
    VERIFICA_PERTO(pesoCor(preto, branco), 255.0, EPS);
    // O maior peso em cor é igual ao maior peso em cinza.
    VERIFICA_PERTO(pesoCor(branco, preto), pesoCinza(0, 255), EPS);

    // Sem erro de arredondamento: entre dois cinzas, o peso de cor é EXATAMENTE o de cinza,
    // para que um corte em λ inteiro dê o mesmo resultado nos dois modos, e nenhum peso passa
    // de 255.
    VERIFICA(pesoCor(preto, branco) == 255.0);
    int diferentes = 0;
    for (int d = 0; d <= 255; ++d) {
        const std::uint8_t v = static_cast<std::uint8_t>(d);
        const std::uint8_t cinzaD[3] = {v, v, v};
        if (pesoCor(preto, cinzaD) != pesoCinza(0, v)) {
            ++diferentes;
        }
    }
    VERIFICA_IGUAL(diferentes, 0);
}

void testeGrafoDeImagem() {
    // Imagem cinza 2x2: [0 10; 20 30]
    Imagem cinza;
    cinza.largura = 2;
    cinza.altura = 2;
    cinza.canais = 1;
    cinza.dados = {0, 10, 20, 30};
    const GrafoImagem g = construirGrafo(cinza, Vizinhanca::Oito);
    VERIFICA_IGUAL(g.arestas.size(), std::size_t{6});
    for (const Aresta& e : g.arestas) {
        VERIFICA_PERTO(e.peso, pesoCinza(cinza.dados[e.a], cinza.dados[e.b]), EPS);
    }

    // Imagem colorida 2x1: preto e branco
    Imagem cor;
    cor.largura = 2;
    cor.altura = 1;
    cor.canais = 3;
    cor.dados = {0, 0, 0, 255, 255, 255};
    const GrafoImagem gc = construirGrafo(cor, Vizinhanca::Quatro);
    VERIFICA_IGUAL(gc.arestas.size(), std::size_t{1});
    VERIFICA_PERTO(gc.arestas.at(0).peso, 255.0, EPS);
}

void testeEntradasInvalidas() {
    // Dimensão negativa, nas duas formas de construir o grafo. Na imagem, a mensagem
    // aponta as dimensões, e não o tamanho dos dados.
    VERIFICA(
        lancaInvalido([] { grafoUnitario(-1, 3, Vizinhanca::Quatro); }, "dimensoes invalidas"));
    VERIFICA(lancaInvalido([] { grafoUnitario(3, -1, Vizinhanca::Oito); }, "dimensoes invalidas"));
    const Imagem negativa = imagemZerada(-2, 2, 1, 0);
    VERIFICA(lancaInvalido([&] { construirGrafo(negativa, Vizinhanca::Quatro); },
                           "dimensoes invalidas"));

    // Número de canais diferente de 1 e 3.
    const Imagem rgba = imagemZerada(2, 2, 4, 16);
    VERIFICA(lancaInvalido([&] { construirGrafo(rgba, Vizinhanca::Quatro); }, "1 ou 3 canais"));

    // Dados com um byte a menos que largura × altura × canais.
    const Imagem incompleta = imagemZerada(2, 2, 3, 11);
    VERIFICA(lancaInvalido([&] { construirGrafo(incompleta, Vizinhanca::Quatro); },
                           "dados da imagem nao conferem"));

    // Vizinhança fora de {4, 8}, obtida por static_cast, nas duas formas.
    const Imagem valida = imagemZerada(2, 2, 1, 4);
    for (int valor : {0, 6}) {
        const Vizinhanca viz = static_cast<Vizinhanca>(valor);
        VERIFICA(lancaInvalido([&] { grafoUnitario(2, 2, viz); }, "vizinhanca invalida"));
        VERIFICA(lancaInvalido([&] { construirGrafo(valida, viz); }, "vizinhanca invalida"));
    }

    // Com vários erros, a imagem acusa o primeiro na ordem documentada no cabeçalho:
    // dimensões, vizinhança, canais e dados. Trocar duas verificações quebra um destes.
    const Vizinhanca seis = static_cast<Vizinhanca>(6);
    const Imagem quatroErros = imagemZerada(-1, 2, 4, 0);
    VERIFICA(lancaInvalido([&] { construirGrafo(quatroErros, seis); }, "dimensoes invalidas"));
    const Imagem rgbaIncompleta = imagemZerada(2, 2, 4, 3);
    VERIFICA(lancaInvalido([&] { construirGrafo(rgbaIncompleta, seis); }, "vizinhanca invalida"));
    VERIFICA(
        lancaInvalido([&] { construirGrafo(rgbaIncompleta, Vizinhanca::Oito); }, "1 ou 3 canais"));
}

void testeListaAdjacencia() {
    for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
        const GrafoImagem g = construirGrafo(7, 5, viz, [](int a, int b) { return a + b; });
        const ListaAdjacencia adj = listaAdjacencia(g);
        VERIFICA_IGUAL(adj.size(), static_cast<std::size_t>(g.numVertices()));

        // Num grafo não direcionado a soma dos graus é 2|E| (Cormen, seção 22.1).
        std::size_t somaGraus = 0;
        for (const auto& lista : adj) {
            somaGraus += lista.size();
        }
        VERIFICA_IGUAL(somaGraus, 2 * g.arestas.size());

        // Cada aresta aparece nos dois sentidos, com o mesmo peso.
        for (const Aresta& e : g.arestas) {
            bool ida = false, volta = false;
            for (const Vizinho& v : adj[e.a]) {
                ida = ida || (v.vertice == e.b && std::fabs(v.peso - e.peso) < EPS);
            }
            for (const Vizinho& v : adj[e.b]) {
                volta = volta || (v.vertice == e.a && std::fabs(v.peso - e.peso) < EPS);
            }
            VERIFICA(ida && volta);
        }

        // Pixel interno tem grau igual à vizinhança; canto tem grau 2 ou 3.
        const std::size_t grauInterno = viz == Vizinhanca::Quatro ? 4 : 8;
        const std::size_t grauCanto = viz == Vizinhanca::Quatro ? 2 : 3;
        VERIFICA_IGUAL(adj[indice(3, 2, 7)].size(), grauInterno);
        VERIFICA_IGUAL(adj[indice(0, 0, 7)].size(), grauCanto);
    }
}

}  // namespace

int main() {
    testeContagemEEstrutura();
    testeCasosPequenos();
    testePesos();
    testeGrafoDeImagem();
    testeEntradasInvalidas();
    testeListaAdjacencia();
    return resultadoVerifica();
}
