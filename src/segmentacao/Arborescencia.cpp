#include "segmentacao/Arborescencia.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>

#include "grafo/ConjuntosDisjuntos.hpp"

namespace {

// Validação e expansão, comuns às duas versões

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

void validarEntrada(const GrafoDirecionado& g, int raiz) {
    validarGrafo(g);
    if (raiz < 0 || raiz >= g.numVertices) {
        throw std::invalid_argument("raiz " + std::to_string(raiz) + " fora de [0, " +
                                    std::to_string(g.numVertices) + ")");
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

// Laços e arcos que entram na raiz nunca fazem parte de uma arborescência.
bool arcoUtil(const Arco& a, int raiz) {
    return a.origem != a.destino && a.destino != raiz;
}

// Expansão sobre a floresta de contração (cada ciclo contraído é pai dos seus vértices).
// Começa pelos nós que nunca foram contraídos, cada um com o último arco de entrada que
// escolheu. Se o nó c recebe o arco e, que entra no vértice original v, então v fica com e;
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

// pai e custo a partir do arco de entrada de cada vértice. O custo é somado com os pesos
// originais, e não com os reduzidos, para conferir exatamente com pai.
Arborescencia montarArborescencia(const GrafoDirecionado& g, int raiz,
                                  const std::vector<int>& arcoDe) {
    Arborescencia arborescencia;
    arborescencia.existe = true;
    arborescencia.pai.assign(g.numVertices, -1);
    for (int v = 0; v < g.numVertices; ++v) {
        if (v != raiz) {
            const Arco& a = g.arcos[arcoDe[v]];
            arborescencia.pai[v] = a.origem;
            arborescencia.custo += a.peso;
        }
    }
    return arborescencia;
}

// Versão direta, por rodadas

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

// Versão de Tarjan

// Heaps esquerdistas de arcos com soma preguiçosa: o nó i guarda o arco i de g.arcos, e
// cada heap guarda os arcos que entram num grupo de vértices, pelo peso reduzido. somar(h, x)
// soma x a todos os arcos de h em O(1): o valor fica pendente na raiz e só desce para os
// filhos quando o nó é visitado. fundir e semMinimo custam O(log E), porque descem só pelo
// caminho mais à direita, que num heap esquerdista tem O(log E) nós; a recursão de fundir
// tem essa mesma profundidade.
class HeapsDeArcos {
public:
    explicit HeapsDeArcos(const std::vector<Arco>& arcos) : nos_(arcos.size()) {
        for (std::size_t i = 0; i < arcos.size(); ++i) {
            nos_[i].peso = arcos[i].peso;
        }
    }

    // Raiz do heap com os arcos de a e de b (−1 é o heap vazio).
    int fundir(int a, int b) {
        if (a < 0 || b < 0) {
            return a < 0 ? b : a;
        }
        propagar(a);
        propagar(b);
        if (nos_[b].peso < nos_[a].peso) {
            std::swap(a, b);
        }
        No& raiz = nos_[a];
        raiz.direita = fundir(raiz.direita, b);
        if (posto(raiz.esquerda) < posto(raiz.direita)) {
            std::swap(raiz.esquerda, raiz.direita);
        }
        raiz.posto = posto(raiz.direita) + 1;
        return a;
    }

    // Peso reduzido do arco mais leve de h, que é o arco de índice h (h ≠ −1).
    double minimo(int h) {
        propagar(h);
        return nos_[h].peso;
    }

    // Raiz do heap h sem o seu arco mais leve.
    int semMinimo(int h) {
        propagar(h);
        return fundir(nos_[h].esquerda, nos_[h].direita);
    }

    void somar(int h, double valor) { nos_[h].pendente += valor; }

private:
    struct No {
        double peso = 0;      // peso reduzido, fora o que está pendente nos ancestrais
        double pendente = 0;  // soma ainda não repassada ao próprio peso e aos filhos
        int esquerda = -1, direita = -1;
        int posto = 1;  // nós no caminho mais à direita da subárvore
    };

    int posto(int i) const { return i < 0 ? 0 : nos_[i].posto; }

    void propagar(int i) {
        No& no = nos_[i];
        no.peso += no.pendente;
        if (no.esquerda >= 0) {
            nos_[no.esquerda].pendente += no.pendente;
        }
        if (no.direita >= 0) {
            nos_[no.direita].pendente += no.pendente;
        }
        no.pendente = 0;
    }

    std::vector<No> nos_;
};

}  // namespace

Arborescencia chuLiuEdmonds(const GrafoDirecionado& g, int raiz) {
    validarEntrada(g, raiz);
    const int n = g.numVertices;

    // Floresta de contração: os nós 0..n−1 são os vértices originais e cada ciclo contraído
    // ganha um nó novo, pai dos vértices do ciclo. entrada[c] é o arco original escolhido
    // por c na última rodada em que c esteve ativo.
    std::vector<int> paiNo(n, -1);
    std::vector<int> entrada(n, -1);

    std::vector<int> no(n);  // no[v] = nó da floresta que o vértice ativo v representa
    std::iota(no.begin(), no.end(), 0);
    int raizAtiva = raiz;

    std::vector<ArcoAtivo> arcos;
    arcos.reserve(g.arcos.size());
    for (int i = 0; i < static_cast<int>(g.arcos.size()); ++i) {
        const Arco& a = g.arcos[i];
        if (arcoUtil(a, raiz)) {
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

    return montarArborescencia(g, raiz, expandir(g, raiz, paiNo, entrada));
}

Arborescencia chuLiuEdmondsTarjan(const GrafoDirecionado& g, int raiz) {
    validarEntrada(g, raiz);
    const int n = g.numVertices;

    // heapDe[u] = arcos que entram no grupo de representante u, pelo peso reduzido.
    HeapsDeArcos heaps(g.arcos);
    std::vector<int> heapDe(n, -1);
    for (int i = 0; i < static_cast<int>(g.arcos.size()); ++i) {
        if (arcoUtil(g.arcos[i], raiz)) {
            heapDe[g.arcos[i].destino] = heaps.fundir(heapDe[g.arcos[i].destino], i);
        }
    }

    // Grupos de vértices já contraídos e a mesma floresta de contração da versão direta;
    // noDe[u] = nó da floresta do grupo de representante u.
    ConjuntosDisjuntos grupos(n);
    std::vector<int> paiNo(n, -1);
    std::vector<int> entrada(n, -1);
    std::vector<int> noDe(n);
    std::iota(noDe.begin(), noDe.end(), 0);

    // busca[u] = busca em que o grupo u escolheu sua entrada (−1: ainda não escolheu). Um
    // grupo de uma busca anterior, assim como a raiz, já está ligado à raiz.
    std::vector<int> busca(n, -1);
    busca[raiz] = raiz;
    std::vector<int> caminho;  // grupos da busca atual, cada um escolheu a entrada do seguinte

    for (int inicio = 0; inicio < n; ++inicio) {
        caminho.clear();
        int u = inicio;
        while (busca[u] < 0) {
            int& h = heapDe[u];
            while (h >= 0 && grupos.raiz(g.arcos[h].origem) == u) {
                h = heaps.semMinimo(h);  // arco interno ao grupo: descartado
            }
            if (h < 0) {
                return {};  // nenhum arco entra no grupo de u: inalcançável
            }
            const int escolhido = h;
            busca[u] = inicio;
            caminho.push_back(u);
            entrada[noDe[u]] = escolhido;
            // Os demais arcos passam a valer o custo de trocar o escolhido por eles.
            heaps.somar(h, -heaps.minimo(h));
            h = heaps.semMinimo(h);

            u = grupos.raiz(g.arcos[escolhido].origem);
            if (busca[u] == inicio) {
                // O caminho voltou a u: contrai de u até o fim num grupo novo, que ainda
                // precisa escolher sua entrada.
                const int ciclo = static_cast<int>(paiNo.size());
                paiNo.push_back(-1);
                entrada.push_back(-1);
                int heapCiclo = -1;
                int representante = u;
                int membro;
                do {
                    membro = caminho.back();
                    caminho.pop_back();
                    paiNo[noDe[membro]] = ciclo;
                    heapCiclo = heaps.fundir(heapCiclo, heapDe[membro]);
                    representante = grupos.unir(representante, membro);
                } while (membro != u);
                heapDe[representante] = heapCiclo;
                noDe[representante] = ciclo;
                busca[representante] = -1;
                u = representante;
            }
        }
    }

    return montarArborescencia(g, raiz, expandir(g, raiz, paiNo, entrada));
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
    const Arborescencia arborescencia = chuLiuEdmondsTarjan(comRaiz, n);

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
