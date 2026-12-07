#pragma once

#include <optional>
#include <string>
#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "segmentacao/Rotulos.hpp"
#include "segmentacao/Semente.hpp"

enum class FuncaoCustoIFT { Maximo, Soma };

// o resultado do IFT: guarda o custo, o pai e o rotulo de cada pixel
struct FlorestaOtima {
    std::vector<double> custo;     // C(t): custo segundo a funcao selecionada
    std::vector<int> predecessor;  // P(t): pai do pixel (-1 se for raiz)
    Rotulos rotulo;                // L(t): rotulo da semente que o conquistou
};

// funcao principal que roda o algoritmo
FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes);
FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes,
                  FuncaoCustoIFT funcaoCusto);

// funcao que le as sementes de um arquivo csv
std::optional<std::vector<Semente>> lerSementes(const std::string& caminho, int largura, int altura,
                                                std::string& erro);

// funcao que cria sementes automaticamente em uma grade
std::vector<Semente> sementesEmGrade(int largura, int altura, int linhas, int colunas);
