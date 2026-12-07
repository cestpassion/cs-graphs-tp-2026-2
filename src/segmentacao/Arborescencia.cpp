#include "segmentacao/Arborescencia.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Arco do grafo de uma rodada: os extremos são vértices ativos (originais ou ciclos já
// contraídos), o peso já está reduzido e id é o índice do arco original em g.arcos.
struct ArcoAtivo {
    int origem, destino;
    double peso;
    int id;
};

struct Ciclos {
    std::vector<int> deVertice;  // ciclo de cada vértice ativo (0, 1, ...) ou −1
    int quantidade = 0;
};

void validarGrafo(const GrafoDirecionado& g) {
    const int n = g.numVertices;
    if (n < 0) {
        throw std::invalid_argument("numero de vertices invalido: " + std::to_string(n));
    }
    for (std::size_t i = 0; i < g.arcos.size(); ++i) {
        const Arco& a = g.arcos[i];
        if (a.origem < 0 || a.origem >= n || a.destino < 0 || a.destino >= n) {
            throw std::invalid_argument(
                "arco " + std::to_string(i) + " (" + std::to_string(a.origem) + " -> " +
                std::to_string(a.destino) + ") fora de [0, " + std::to_string(n) + ")");
        }
        if (!std::isfinite(a.peso)) {
            throw std::invalid_argument("peso do arco " + std::to_string(i) + " nao e finito");
        }
    }
}

// Num grafo de imagem cada vértice é um pixel, e os rótulos são um por pixel: largura e
// altura ≥ 0 e largura·altura = numVertices. largura = altura = 0 indica grafo sem grade.
void validarDimensoes(const GrafoDirecionado& g) {
    if (g.largura == 0 && g.altura == 0) {
        return;
    }
    if (g.largura < 0 || g.altura < 0 ||
        static_cast<long long>(g.largura) * g.altura != g.numVertices) {
        throw std::invalid_argument("dimensoes " + std::to_string(g.largura) + " x " +
                                    std::to_string(g.altura) + " incoerentes com " +
                                    std::to_string(g.numVertices) + " vertices");
    }
}

// Índice, em arcos, do arco mais barato que entra em cada vértice ativo (−1 se nenhum
// entra). Nos empates fica o primeiro da lista, o que torna o resultado determinístico.
std::vector<int> menorEntrada(const std::vector<ArcoAtivo>& arcos, int ativos) {
    std::vector<int> menor(ativos, -1);
    for (int i = 0; i < static_cast<int>(arcos.size()); ++i) {
        int& m = menor[arcos[i].destino];
        if (m < 0 || arcos[i].peso < arcos[m].peso) {
            m = i;
        }
    }
    return menor;
}

// Cada vértice ≠ raiz aponta para a origem da sua menor entrada. Como cada um aponta para
// um único vértice, basta seguir os ponteiros a partir de cada vértice ainda não visitado:
// reencontrar um vértice do próprio percurso fecha um ciclo novo. O(V) por rodada.
Ciclos encontrarCiclos(const std::vector<ArcoAtivo>& arcos, const std::vector<int>& menor,
                       int raiz) {
    const int ativos = static_cast<int>(menor.size());
    Ciclos ciclos;
    ciclos.deVertice.assign(ativos, -1);
    std::vector<int> percurso(ativos, -1);  // em qual percurso o vértice foi visitado
    for (int inicio = 0; inicio < ativos; ++inicio) {
        int v = inicio;
        while (v != raiz && percurso[v] < 0) {
            percurso[v] = inicio;
            v = arcos[menor[v]].origem;
        }
        if (v != raiz && percurso[v] == inicio) {
            for (int u = v; ciclos.deVertice[u] < 0; u = arcos[menor[u]].origem) {
                ciclos.deVertice[u] = ciclos.quantidade;
            }
            ++ciclos.quantidade;
        }
    }
    return ciclos;
}

// Número de cada vértice ativo na próxima rodada: o ciclo c vira o vértice c, e os
// vértices fora de ciclos vêm em seguida, na ordem atual.
std::vector<int> renumerar(const Ciclos& ciclos) {
    std::vector<int> novo(ciclos.deVertice.size());
    int proximo = ciclos.quantidade;
    for (std::size_t v = 0; v < novo.size(); ++v) {
        novo[v] = ciclos.deVertice[v] >= 0 ? ciclos.deVertice[v] : proximo++;
    }
    return novo;
}

// Arcos da próxima rodada. Os internos a um ciclo somem; um arco que entra no vértice v
// de um ciclo passa a pesar w − w(menor entrada de v), o custo de trocar a entrada de v
// por ele ao expandir o ciclo.
std::vector<ArcoAtivo> contrairArcos(const std::vector<ArcoAtivo>& arcos,
                                     const std::vector<int>& menor, const Ciclos& ciclos,
                                     const std::vector<int>& novo) {
    std::vector<ArcoAtivo> proximos;
    proximos.reserve(arcos.size());
    for (const ArcoAtivo& a : arcos) {
        const int origem = novo[a.origem];
        const int destino = novo[a.destino];
        if (origem == destino) {
            continue;
        }
        double peso = a.peso;
        if (ciclos.deVertice[a.destino] >= 0) {
            peso -= arcos[menor[a.destino]].peso;
        }
        proximos.push_back({origem, destino, peso, a.id});
    }
    return proximos;
}

// Depois da contração surgem muitos arcos paralelos (todos os r*→v de um grupo, por
// exemplo), e só o mais leve de cada par u→v pode ser escolhido. Os arcos são agrupados
// por destino (ordenação por contagem, estável) e, dentro de cada grupo, marca[u] = v diz
// que o resultado já tem um arco u→v, em posicao[u]. O(V + E).
std::vector<ArcoAtivo> semParalelos(const std::vector<ArcoAtivo>& arcos, int ativos) {
    std::vector<int> inicio(ativos + 1, 0);  // arcos que entram em v: [inicio[v], inicio[v + 1])
    for (const ArcoAtivo& a : arcos) {
        ++inicio[a.destino + 1];
    }
    std::partial_sum(inicio.begin(), inicio.end(), inicio.begin());
    std::vector<int> porDestino(arcos.size());
    std::vector<int> livre(inicio.begin(), inicio.end() - 1);
    for (int i = 0; i < static_cast<int>(arcos.size()); ++i) {
        porDestino[livre[arcos[i].destino]++] = i;
    }

    std::vector<ArcoAtivo> resultado;
    resultado.reserve(arcos.size());
    std::vector<int> marca(ativos, -1);
    std::vector<int> posicao(ativos, -1);
    for (int v = 0; v < ativos; ++v) {
        for (int k = inicio[v]; k < inicio[v + 1]; ++k) {
            const ArcoAtivo& a = arcos[porDestino[k]];
            if (marca[a.origem] != v) {
                marca[a.origem] = v;
                posicao[a.origem] = static_cast<int>(resultado.size());
                resultado.push_back(a);
            } else if (a.peso < resultado[posicao[a.origem]].peso) {
                resultado[posicao[a.origem]] = a;
            }
        }
    }
    return resultado;
}

// Expansão sobre a floresta de contração (cada ciclo contraído é pai dos seus vértices).
// Começa pelos nós que nunca foram contraídos, cada um com o arco que escolheu na última
// rodada. Se o nó c recebe o arco e, que entra no vértice original v, então v fica com e;
// no caminho de v até c, o ciclo de cada nó perde a entrada do filho por onde o caminho
// passa, e os outros filhos mantêm a própria entrada e são expandidos do mesmo jeito.
// Cada nó é visitado uma vez: O(V). Devolve, para cada vértice original, o índice em
// g.arcos do arco que entra nele (−1 na raiz).
std::vector<int> expandir(const GrafoDirecionado& g, int raiz, const std::vector<int>& paiNo,
                          const std::vector<int>& entrada) {
    const int totalNos = static_cast<int>(paiNo.size());
    std::vector<std::vector<int>> filhos(totalNos);
    std::vector<int> pendentes;
    for (int c = 0; c < totalNos; ++c) {
        if (paiNo[c] >= 0) {
            filhos[paiNo[c]].push_back(c);
        } else if (c != raiz) {
            pendentes.push_back(c);
        }
    }

    std::vector<int> arcoDe(g.numVertices, -1);
    while (!pendentes.empty()) {
        const int c = pendentes.back();
        pendentes.pop_back();
        const int e = entrada[c];
        const int v = g.arcos[e].destino;
        arcoDe[v] = e;
        for (int anterior = v, x = paiNo[v]; anterior != c; anterior = x, x = paiNo[x]) {
            for (int filho : filhos[x]) {
                if (filho != anterior) {
                    pendentes.push_back(filho);
                }
            }
        }
    }
    return arcoDe;
}

}  // namespace

Arborescencia chuLiuEdmonds(const GrafoDirecionado& g, int raiz) {
    validarGrafo(g);
    const int n = g.numVertices;
    if (raiz < 0 || raiz >= n) {
        throw std::invalid_argument("raiz " + std::to_string(raiz) + " fora de [0, " +
                                    std::to_string(n) + ")");
    }

    // Floresta de contração: os nós 0..n−1 são os vértices originais e cada ciclo contraído
    // ganha um nó novo, pai dos vértices do ciclo. entrada[c] é o arco original escolhido
    // por c na última rodada em que c esteve ativo.
    std::vector<int> paiNo(n, -1);
    std::vector<int> entrada(n, -1);

    std::vector<int> no(n);  // no[v] = nó da floresta que o vértice ativo v representa
    std::iota(no.begin(), no.end(), 0);
    int raizAtiva = raiz;

    // Laços e arcos que entram na raiz nunca fazem parte de uma arborescência.
    std::vector<ArcoAtivo> arcos;
    arcos.reserve(g.arcos.size());
    for (int i = 0; i < static_cast<int>(g.arcos.size()); ++i) {
        const Arco& a = g.arcos[i];
        if (a.origem != a.destino && a.destino != raiz) {
            arcos.push_back({a.origem, a.destino, a.peso, i});
        }
    }

    // Toda rodada com ciclo tira ao menos um vértice ativo: no máximo V rodadas de O(E).
    while (true) {
        const int ativos = static_cast<int>(no.size());
        const std::vector<int> menor = menorEntrada(arcos, ativos);
        for (int v = 0; v < ativos; ++v) {
            if (v == raizAtiva) {
                continue;
            }
            if (menor[v] < 0) {
                return {};  // nenhum arco entra no grupo de vértices de v: inalcançável
            }
            entrada[no[v]] = arcos[menor[v]].id;
        }

        const Ciclos ciclos = encontrarCiclos(arcos, menor, raizAtiva);
        if (ciclos.quantidade == 0) {
            break;
        }

        const std::vector<int> novo = renumerar(ciclos);
        const int foraDeCiclos =
            static_cast<int>(std::count(ciclos.deVertice.begin(), ciclos.deVertice.end(), -1));
        std::vector<int> proximoNo(ciclos.quantidade + foraDeCiclos);
        for (int c = 0; c < ciclos.quantidade; ++c) {
            proximoNo[c] = static_cast<int>(paiNo.size());
            paiNo.push_back(-1);
            entrada.push_back(-1);
        }
        for (int v = 0; v < ativos; ++v) {
            if (ciclos.deVertice[v] >= 0) {
                paiNo[no[v]] = proximoNo[novo[v]];
            } else {
                proximoNo[novo[v]] = no[v];
            }
        }
        arcos = semParalelos(contrairArcos(arcos, menor, ciclos, novo),
                             static_cast<int>(proximoNo.size()));
        raizAtiva = novo[raizAtiva];
        no = std::move(proximoNo);
    }

    const std::vector<int> arcoDe = expandir(g, raiz, paiNo, entrada);
    Arborescencia arborescencia;
    arborescencia.existe = true;
    arborescencia.pai.assign(n, -1);
    for (int v = 0; v < n; ++v) {
        if (v != raiz) {
            const Arco& a = g.arcos[arcoDe[v]];
            arborescencia.pai[v] = a.origem;
            arborescencia.custo += a.peso;
        }
    }
    return arborescencia;
}

Rotulos segmentarArborescencia(const GrafoDirecionado& g, double lambda) {
    if (!std::isfinite(lambda) || lambda < 0) {
        throw std::invalid_argument("lambda deve ser finito e >= 0, recebeu " +
                                    std::to_string(lambda));
    }
    validarDimensoes(g);
    validarGrafo(g);
    const int n = g.numVertices;

    // Cópia de g acrescida da raiz virtual; como ela alcança todos, a arborescência existe.
    GrafoDirecionado comRaiz = g;
    comRaiz.numVertices = n + 1;
    comRaiz.arcos.reserve(g.arcos.size() + n);
    for (int v = 0; v < n; ++v) {
        comRaiz.arcos.push_back({n, v, lambda});
    }
    const Arborescencia arborescencia = chuLiuEdmonds(comRaiz, n);

    // topo[v] = filho de r* que é ancestral de v. Cada caminho até um vértice já resolvido
    // (ou até um filho de r*) é percorrido uma vez e preenchido de uma vez: O(V).
    std::vector<int> topo(n, -1);
    std::vector<int> caminho;
    for (int v = 0; v < n; ++v) {
        int u = v;
        while (topo[u] < 0 && arborescencia.pai[u] != n) {
            caminho.push_back(u);
            u = arborescencia.pai[u];
        }
        const int t = topo[u] >= 0 ? topo[u] : u;
        topo[u] = t;
        for (int w : caminho) {
            topo[w] = t;
        }
        caminho.clear();
    }

    // Rótulos contíguos na ordem da primeira aparição de cada região.
    Rotulos rotulos(n);
    std::vector<int> rotuloDoTopo(n, -1);
    int proximo = 0;
    for (int v = 0; v < n; ++v) {
        int& r = rotuloDoTopo[topo[v]];
        if (r < 0) {
            r = proximo++;
        }
        rotulos[v] = r;
    }
    return rotulos;
}
