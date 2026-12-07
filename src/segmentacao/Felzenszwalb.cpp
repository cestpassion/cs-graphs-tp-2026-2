#include "segmentacao/Felzenszwalb.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "grafo/ConjuntosDisjuntos.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

void validar(double k, int tamanhoMinimo) {
    if (!std::isfinite(k) || k < 0) {
        throw std::invalid_argument("k deve ser finito e maior ou igual a 0");
    }
    if (tamanhoMinimo < 1) {
        throw std::invalid_argument("tamanho minimo deve ser maior ou igual a 1");
    }
}

// Índices das arestas em ordem não decrescente de peso; empates na ordem de g, como no
// Kruskal da #3. O grafo não é alterado.
std::vector<int> ordemCrescente(const GrafoImagem& g) {
    std::vector<int> ordem(g.arestas.size());
    std::iota(ordem.begin(), ordem.end(), 0);
    std::stable_sort(ordem.begin(), ordem.end(),
                     [&g](int a, int b) { return g.arestas[a].peso < g.arestas[b].peso; });
    return ordem;
}

// Pós-processamento da implementação pública dos autores (não está no texto do artigo):
// nova passada pelas arestas ordenadas, unindo os componentes das extremidades quando algum
// deles tem menos de tamanhoMinimo pixels. Essas uniões ignoram o predicado.
void unirPequenas(const GrafoImagem& g, const std::vector<int>& ordem, ConjuntosDisjuntos& cd,
                  int tamanhoMinimo) {
    if (tamanhoMinimo <= 1) {
        return;
    }
    for (int i : ordem) {
        const int a = cd.raiz(g.arestas[i].a);
        const int b = cd.raiz(g.arestas[i].b);
        if (a != b && (cd.tamanho(a) < tamanhoMinimo || cd.tamanho(b) < tamanhoMinimo)) {
            cd.unir(a, b);
        }
    }
}

Rotulos rotulosDosConjuntos(ConjuntosDisjuntos& cd, int n) {
    Rotulos r(n);
    for (int v = 0; v < n; ++v) {
        r[v] = cd.raiz(v);
    }
    return compactarRotulos(r);
}

// Algoritmo principal, sem pós-processamento. limiar[raiz] guarda Int(C) + k / |C|.
void segmentarGrafo(const GrafoImagem& g, const std::vector<int>& ordem, double k,
                    ConjuntosDisjuntos& cd) {
    // Componente unitário: Int(C) = 0 e |C| = 1.
    std::vector<double> limiar(g.numVertices(), k);
    for (int i : ordem) {
        const Aresta& e = g.arestas[i];
        const int a = cd.raiz(e.a);
        const int b = cd.raiz(e.b);
        if (a != b && e.peso <= limiar[a] && e.peso <= limiar[b]) {
            const int r = cd.unir(a, b);
            // Pelo Lema 1, e é a aresta mais leve entre os dois componentes e, como a ordem é
            // crescente, a mais pesada da MST do novo componente: Int = w(e).
            limiar[r] = e.peso + k / cd.tamanho(r);
        }
    }
}

Rotulos felzenszwalbOrdenado(const GrafoImagem& g, const std::vector<int>& ordem, double k,
                             int tamanhoMinimo) {
    const int n = g.numVertices();
    ConjuntosDisjuntos cd(n);
    segmentarGrafo(g, ordem, k, cd);
    unirPequenas(g, ordem, cd, tamanhoMinimo);
    return rotulosDosConjuntos(cd, n);
}

}  // namespace

Rotulos felzenszwalb(const GrafoImagem& g, double k, int tamanhoMinimo) {
    validar(k, tamanhoMinimo);
    return felzenszwalbOrdenado(g, ordemCrescente(g), k, tamanhoMinimo);
}

Rotulos segmentarFH(const Imagem& img, Vizinhanca viz, const ParametrosFH& p, TemposFH* tempos) {
    validar(p.k, p.tamanhoMinimo);
    if (!std::isfinite(p.sigma) || p.sigma < 0) {
        throw std::invalid_argument("sigma deve ser finito e maior ou igual a 0");
    }
    if (img.canais != 1 && img.canais != 3) {
        throw std::invalid_argument("imagem deve ter 1 ou 3 canais");
    }
    TemposFH t;

    // A imagem suavizada é arredondada para 8 bits antes dos pesos; a implementação dos
    // autores usa float (ver suavizacaoGaussiana).
    auto inicio = Relogio::now();
    const Imagem suave = suavizacaoGaussiana(img, p.sigma);
    t.msPreproc = msDesde(inicio);

    // O grafo da imagem suavizada usa pesoCinza (1 canal) ou pesoCor (3 canais). Ele dá
    // a execução única e, com Canais, a vizinhança da interseção e os pesos do
    // pós-processamento final.
    inicio = Relogio::now();
    const GrafoImagem gImagem = construirGrafo(suave, viz);
    t.msGrafo = msDesde(inicio);

    Rotulos resultado;
    if (img.canais == 1 || p.cor == EstrategiaCor::Rgb) {
        inicio = Relogio::now();
        resultado = felzenszwalb(gImagem, p.k, p.tamanhoMinimo);
        t.msSegmentacao = msDesde(inicio);
    } else {
        const int n = gImagem.numVertices();
        std::array<Rotulos, 3> porCanal;
        for (int c = 0; c < 3; ++c) {
            inicio = Relogio::now();
            const GrafoImagem gCanal =
                construirGrafo(suave.largura, suave.altura, viz, [&suave, c](int a, int b) {
                    return pesoCinza(suave.dados[static_cast<std::size_t>(a) * 3 + c],
                                     suave.dados[static_cast<std::size_t>(b) * 3 + c]);
                });
            t.msGrafo += msDesde(inicio);

            inicio = Relogio::now();
            porCanal[c] = felzenszwalb(gCanal, p.k, p.tamanhoMinimo);
            t.msSegmentacao += msDesde(inicio);
        }

        inicio = Relogio::now();
        // Interseção: une vizinhos com a mesma tripla de rótulos. Os componentes conexos
        // resultantes são as regiões: dois pixels com a mesma tripla só ficam juntos se um
        // caminho de vizinhos com essa tripla os liga, e pixels distantes podem ficar em
        // regiões diferentes.
        ConjuntosDisjuntos cd(n);
        for (const Aresta& e : gImagem.arestas) {
            if (porCanal[0][e.a] == porCanal[0][e.b] && porCanal[1][e.a] == porCanal[1][e.b] &&
                porCanal[2][e.a] == porCanal[2][e.b]) {
                cd.unir(e.a, e.b);
            }
        }
        unirPequenas(gImagem, ordemCrescente(gImagem), cd, p.tamanhoMinimo);
        resultado = rotulosDosConjuntos(cd, n);
        t.msSegmentacao += msDesde(inicio);
    }

    if (tempos) {
        *tempos = t;
    }
    return resultado;
}
