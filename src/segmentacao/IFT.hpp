#pragma once

#include <optional>
#include <string>
#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "segmentacao/Rotulos.hpp"
#include "segmentacao/Semente.hpp"

// Image Foresting Transform (Falcão, Stolfi e Lotufo, IEEE TPAMI 2004) com sementes
// rotuladas. O caminho trivial ⟨t⟩ custa +inf fora das sementes (restrição f^S, Seção 3.2 do
// artigo) e 0 nas sementes (escolha do projeto: com pesos >= 0, toda semente é raiz e fica com
// o seu rótulo, a imposição de marcadores da Seção 6.2). Estender um caminho π até o vizinho t
// custa
//   Maximo (f_max, Eq. 2): max(f(π), w(s, t))  — o padrão, a IFT do trabalho;
//   Soma   (f_sum, Eq. 1): f(π) + w(s, t)      — Dijkstra clássico, só para comparação.
enum class FuncaoCustoIFT { Maximo, Soma };

// Resultado da IFT: um valor por pixel, com índice indice(x, y, largura).
// - custo: C(t), o custo do caminho ótimo até t; 0 nas sementes e +inf em pixel que
//   nenhuma semente alcança.
// - predecessor: P(t), o pixel anterior no caminho ótimo; -1 nas sementes (raízes) e em
//   pixel inalcançável. Seguir P a partir de um pixel alcançado sempre leva a uma semente.
// - rotulo: L(t), o rótulo da semente que conquistou t. Ao contrário dos métodos não
//   guiados, NÃO é compactado para 0..R−1: L(s) = rótulo(s) nas sementes, como prescreve a
//   issue #6, para que "objeto" e "fundo" mantenham os valores do CSV (por isso os rótulos
//   das sementes devem ser >= 0). Pixel inalcançável fica com -1. As visualizações e
//   contarRegioes (Visualizacao.hpp) compactam os rótulos por conta própria.
struct FlorestaOtima {
    std::vector<double> custo;
    std::vector<int> predecessor;
    Rotulos rotulo;
};

// Floresta de caminhos ótimos a partir das sementes (Algoritmo 2 do artigo), com a
// FilaPrioridade: sai o pixel de menor custo e, nos empates, o que entrou primeiro (FIFO,
// Seção 5). Um pixel só muda de predecessor por um caminho estritamente mais barato, então
// nos empates fica com o primeiro caminho ótimo encontrado. A sobrecarga sem funcaoCusto
// usa f_max.
// adj é a lista de adjacência de uma grade com largura colunas (adj.size() múltiplo de
// largura); cada entrada de adj[s] é um arco (s, t), então uma lista não simétrica (grafo
// direcionado) também é aceita. Peso +inf equivale a não haver o arco.
// Lança std::invalid_argument se largura <= 0, adj for vazia, não houver sementes,
// adj.size() não for múltiplo de largura, um arco apontar para fora de 0..adj.size()−1,
// um peso for negativo ou NaN (f_sum exige pesos não negativos, Seção 4.2; os pesos do
// projeto estão em [0, 255]), uma semente estiver fora da grade, tiver rótulo negativo ou
// repetir a posição de outra com rótulo diferente. Sementes repetidas com o mesmo rótulo
// contam uma vez. Custo O((n + m) log n) para n pixels e m arcos.
FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes);
FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes,
                  FuncaoCustoIFT funcaoCusto);

// Lê as sementes de um CSV com cabeçalho "x,y,rotulo" (um BOM UTF-8 é aceito) e uma
// semente por linha, com inteiros e fins de linha \n ou \r\n. Linhas em branco só são
// aceitas no fim do arquivo. Linhas repetidas com o mesmo rótulo contam uma vez. Em caso de
// erro devolve std::nullopt e descreve o problema em erro (com o número da linha): arquivo
// ausente ou vazio, cabeçalho diferente, linha mal formatada ou em branco no meio, valor
// não inteiro, semente fora da imagem largura × altura, rótulo negativo, dois rótulos na
// mesma posição ou nenhuma semente.
std::optional<std::vector<Semente>> lerSementes(const std::string& caminho, int largura, int altura,
                                                std::string& erro);

// Uma semente no centro de cada célula de uma grade linhas × colunas sobre a imagem, com
// rótulos 0, 1, ..., linhas × colunas − 1 linha a linha. Serve só de comparação: sempre dá
// linhas × colunas regiões. Lança std::invalid_argument se algum argumento não for
// positivo ou se a grade tiver mais linhas que a altura ou mais colunas que a largura.
std::vector<Semente> sementesEmGrade(int largura, int altura, int linhas, int colunas);
