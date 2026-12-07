#include "grafo/FilaPrioridade.hpp"

#include <limits>

void FilaPrioridade::inserir(double custo, int vertice) {
    heap_.push(Entrada{custo, proximaOrdemInsercao_++, vertice});
}

bool FilaPrioridade::vazia() const {
    return heap_.empty();
}

std::pair<double, int> FilaPrioridade::extrair(const std::vector<double>& custoAtual) {
    while (!heap_.empty()) {
        Entrada melhor = heap_.top();
        heap_.pop();

        bool atualizada = melhor.custo <= custoAtual[melhor.vertice];
        if (atualizada) {
            return {melhor.custo, melhor.vertice};
        }
        // Se estiver desatualizada, o laço simplesmente segue para a próxima entrada.
    }
    return {std::numeric_limits<double>::infinity(), -1};
}
