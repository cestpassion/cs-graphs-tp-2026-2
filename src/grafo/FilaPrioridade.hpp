
// Fila de prioridade minima: menor custo sai primeiro; em caso de empate,
// sai quem foi inserido antes (FIFO), o que deixa o resultado deterministico.
// Usa lazy deletion: entradas desatualizadas ficam na
// fila e so sao descartadas na hora de extrair.
// Custo: O(log n) por operacao.
#pragma once

#include <queue>
#include <utility>
#include <vector>

class FilaPrioridade {
public:
    void inserir(double custo, int vertice);

    // true se nao ha nenhuma entrada na fila (inclusive desatualizadas).
    bool vazia() const;

    // Descarta as entradas desatualizadas (custo maior que custoAtual[vertice])
    // e devolve {custo, vertice} da melhor entrada valida.
    // Se so sobrarem entradas desatualizadas, devolve {infinito, -1}.
    std::pair<double, int> extrair(const std::vector<double>& custoAtual);

private:
    struct Entrada {
        double custo;
        long long ordemInsercao;  // desempate FIFO
        int vertice;
    };

    // priority_queue tira o "maior"; aqui o "maior" e' o de MENOR custo
    // (e, no empate, o de menor ordem de insercao).
    struct TemMenorPrioridade {
        bool operator()(const Entrada& a, const Entrada& b) const {
            if (a.custo != b.custo) {
                return a.custo > b.custo;
            }
            return a.ordemInsercao > b.ordemInsercao;
        }
    };

    std::priority_queue<Entrada, std::vector<Entrada>, TemMenorPrioridade> heap_;
    long long proximaOrdemInsercao_ = 0;
};
