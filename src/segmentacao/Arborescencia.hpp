#pragma once

#include <vector>

#include "grafo/GrafoDirecionado.hpp"
#include "segmentacao/Rotulos.hpp"

// Arborescência geradora de custo mínimo (Chu e Liu, 1965; Edmonds, 1967), o análogo da
// MST num grafo direcionado: cada vértice v ≠ raiz recebe exatamente um arco de entrada e
// todos são alcançáveis a partir da raiz. Kruskal e Prim não servem aqui (contraexemplo
// e discussão na issue #7).

struct Arborescencia {
    std::vector<int> pai;  // pai[v] = origem do arco escolhido que entra em v; pai[raiz] = −1
    double custo = 0;      // soma dos pesos dos arcos escolhidos
    bool existe = false;  // false se algum vértice for inalcançável; aí pai fica vazio e custo 0
};

// Chu-Liu/Edmonds na versão direta, por rodadas: cada rodada escolhe o arco de entrada mais
// barato de cada vértice, contrai todos os ciclos formados e repondera os arcos que entram
// neles; no fim os ciclos são expandidos, e cada pai[v] corresponde a um arco real de g.
// Laços são ignorados. O(V·E): o pior caso, com V rodadas, aparece em regiões planas, em
// que um único ciclo absorve um vértice por rodada. Lança std::invalid_argument se a raiz
// ou algum arco estiver fora de [0, numVertices) ou se algum peso não for finito.
Arborescencia chuLiuEdmonds(const GrafoDirecionado& g, int raiz);

// O mesmo problema na organização de Tarjan (1977): cresce um caminho de escolhas a partir
// de cada vértice e contrai cada ciclo assim que ele fecha, guardando os arcos de entrada
// de cada grupo num heap fundível; a reponderação vira uma soma preguiçosa no heap. O custo
// ótimo é o mesmo de chuLiuEdmonds, mas, entre arborescências mínimas empatadas, a escolhida
// pode ser outra. O(E log E). Mesmas regras de entrada e exceções de chuLiuEdmonds.
Arborescencia chuLiuEdmondsTarjan(const GrafoDirecionado& g, int raiz);

// Segmentação com raiz virtual r* = numVertices e um arco r*→v de custo lambda para todo
// vértice v: cada subárvore pendurada em r* na arborescência mínima (chuLiuEdmondsTarjan) é
// uma região, e lambda controla a granularidade. Rótulos contíguos de 0 a R − 1 na ordem
// dos pixels. Com pesos simétricos e nenhum arco de peso igual a lambda, a partição é única
// e igual ao corte lambda de Cousty (zonasQuasePlanas); quando há mais de uma arborescência
// mínima (por exemplo, com arcos de peso igual a lambda), a partição é a de uma delas, sem
// regra fixa de desempate. Lança std::invalid_argument se lambda não for finito e ≥ 0, se
// g tiver largura ou altura ≠ 0 e elas forem negativas ou largura·altura ≠ numVertices, ou
// se g for inválido (como acima).
Rotulos segmentarArborescencia(const GrafoDirecionado& g, double lambda);
