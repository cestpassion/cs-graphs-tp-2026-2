// Fila de prioridade mínima: menor custo sai primeiro; em caso de empate,
// sai quem foi inserido antes (FIFO), o que deixa o resultado determinístico.
// Usa remoção preguiçosa (lazy deletion): entradas desatualizadas ficam na
// fila e só são descartadas na hora de extrair.
// Custo: O(log n) por operação.
#pragma once

#include <queue>
#include <utility>
#include <vector>

class FilaPrioridade {
public:
    // Insere o vértice com o custo dado. Para baixar o custo de um vértice que já está
    // na fila, atualize custoAtual[vertice] e insira-o de novo: a entrada antiga passa a
    // ter custo maior que custoAtual[vertice] e é descartada em extrair.
    void inserir(double custo, int vertice);

    // true se não há nenhuma entrada na fila (inclusive desatualizadas).
    bool vazia() const;

    // Descarta as entradas desatualizadas (custo maior que custoAtual[vertice])
    // e devolve {custo, vertice} da melhor entrada válida.
    // Se a fila estiver vazia ou só tiver entradas desatualizadas, devolve {infinito, -1}.
    std::pair<double, int> extrair(const std::vector<double>& custoAtual);

private:
    struct Entrada {
        double custo;
        long long ordemInsercao;  // desempate FIFO
        int vertice;
    };

    // priority_queue tira o "maior"; aqui o "maior" é o de MENOR custo
    // (e, no empate, o de menor ordem de inserção).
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
