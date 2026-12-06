#include "segmentacao/IFT.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

#include "grafo/FilaPrioridade.hpp"

// converte string para inteiro garantindo que so tem digitos (tirando espacos das pontas)
bool ler_inteiro_estrito(std::string str, int& valor) {
    while (!str.empty() && std::isspace(static_cast<unsigned char>(str.front()))) {
        str.erase(str.begin());
    }
    while (!str.empty() && std::isspace(static_cast<unsigned char>(str.back()))) {
        str.pop_back();
    }

    if (str.empty())
        return false;

    for (int i = 0; i < (int)str.length(); i++) {
        if (i == 0 && str[i] == '-')
            continue;
        if (!std::isdigit(static_cast<unsigned char>(str[i])))
            return false;
    }

    try {
        valor = std::stoi(str);
        return true;
    } catch (...) {
        return false;
    }
}

FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes) {
    if (largura <= 0 || adj.empty() || sementes.empty()) {
        throw std::invalid_argument("Erro no IFT: parametros invalidos ou sem sementes.");
    }

    int num_vertices = adj.size();

    // a imagem precisa ser retangular (divisao exata)
    if (num_vertices % largura != 0) {
        throw std::invalid_argument("Erro no IFT: numero de vertices nao e multiplo da largura.");
    }
    int altura = num_vertices / largura;

    double infinito = std::numeric_limits<double>::infinity();
    FlorestaOtima floresta;

    // inicializa com custo infinito e sem pai (-1)
    floresta.custo.assign(num_vertices, infinito);
    floresta.predecessor.assign(num_vertices, -1);
    floresta.rotulo.assign(num_vertices, -1);

    FilaPrioridade fila;

    // insere sementes na fila (custo zero)
    for (int i = 0; i < (int)sementes.size(); i++) {
        if (sementes[i].x < 0 || sementes[i].x >= largura || sementes[i].y < 0 ||
            sementes[i].y >= altura || sementes[i].rotulo < 0) {
            throw std::invalid_argument("Erro no IFT: semente fora dos limites.");
        }

        int id_pixel = indice(sementes[i].x, sementes[i].y, largura);

        if (floresta.custo[id_pixel] > 0.0) {
            floresta.custo[id_pixel] = 0.0;
            floresta.rotulo[id_pixel] = sementes[i].rotulo;
            fila.inserir(0.0, id_pixel);
        }
    }

    // controle de finalizados para ignorar a lazy deletion da fila
    std::vector<bool> finalizado(num_vertices, false);

    while (!fila.vazia()) {
        std::pair<double, int> elemento_atual = fila.extrair(floresta.custo);
        double custo_atual = elemento_atual.first;
        int vertice_atual = elemento_atual.second;

        if (vertice_atual != -1 && !finalizado[vertice_atual]) {
            finalizado[vertice_atual] = true;

            for (int i = 0; i < (int)adj[vertice_atual].size(); i++) {
                int id_vizinho = adj[vertice_atual][i].vertice;
                double peso_aresta = adj[vertice_atual][i].peso;

                // checa aresta valida (finita e nao negativa)
                if (id_vizinho >= 0 && id_vizinho < num_vertices && std::isfinite(peso_aresta) &&
                    peso_aresta >= 0.0 && !finalizado[id_vizinho]) {
                    // funcao f_max: maior valor entre o pai e a aresta
                    double novo_custo = std::max(custo_atual, peso_aresta);

                    if (novo_custo < floresta.custo[id_vizinho]) {
                        floresta.custo[id_vizinho] = novo_custo;
                        floresta.predecessor[id_vizinho] = vertice_atual;
                        floresta.rotulo[id_vizinho] =
                            floresta.rotulo[vertice_atual];  // herda rotulo

                        fila.inserir(novo_custo, id_vizinho);
                    }
                }
            }
        }
    }

    return floresta;
}

std::optional<std::vector<Semente>> lerSementes(const std::string& caminho, int largura, int altura,
                                                std::string& erro) {
    if (largura <= 0 || altura <= 0) {
        erro = "Dimensoes da imagem invalidas.";
        return std::nullopt;
    }

    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) {
        erro = "Nao foi possivel abrir o CSV: " + caminho;
        return std::nullopt;
    }

    std::vector<Semente> sementes;
    std::string linha;

    // valida cabecalho
    if (std::getline(arquivo, linha)) {
        if (!linha.empty() && linha.back() == '\r')
            linha.pop_back();
        if (linha != "x,y,rotulo") {
            erro = "Cabecalho do CSV invalido.";
            return std::nullopt;
        }
    } else {
        erro = "Arquivo CSV vazio.";
        return std::nullopt;
    }

    int numero_linha = 2;
    while (std::getline(arquivo, linha)) {
        if (!linha.empty() && linha.back() == '\r')
            linha.pop_back();

        if (!linha.empty()) {
            std::stringstream ss(linha);
            std::string valor_str;
            std::vector<std::string> colunas;

            while (std::getline(ss, valor_str, ',')) {
                colunas.push_back(valor_str);
            }

            // garante que nao tem virgula sobrando
            if (colunas.size() != 3) {
                erro = "Linha " + std::to_string(numero_linha) + " mal formatada.";
                return std::nullopt;
            }

            int x, y, rotulo;
            if (!ler_inteiro_estrito(colunas[0], x) || !ler_inteiro_estrito(colunas[1], y) ||
                !ler_inteiro_estrito(colunas[2], rotulo)) {
                erro = "Valores invalidos na linha " + std::to_string(numero_linha);
                return std::nullopt;
            }

            if (x < 0 || x >= largura || y < 0 || y >= altura || rotulo < 0) {
                erro = "Semente fora da imagem na linha " + std::to_string(numero_linha);
                return std::nullopt;
            }

            Semente s;
            s.x = x;
            s.y = y;
            s.rotulo = rotulo;
            sementes.push_back(s);
        }
        numero_linha++;
    }

    if (sementes.empty()) {
        erro = "Nenhuma semente valida encontrada.";
        return std::nullopt;
    }

    return sementes;
}

std::vector<Semente> sementesEmGrade(int largura, int altura, int linhas, int colunas) {
    if (largura <= 0 || altura <= 0 || linhas <= 0 || colunas <= 0) {
        throw std::invalid_argument("Parametros invalidos para criacao da grade.");
    }
    if (linhas > altura || colunas > largura) {
        throw std::invalid_argument("Erro na grade: dimensoes excedem a imagem.");
    }

    std::vector<Semente> sementes;
    int proximo_rotulo = 0;

    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            // long long evita overflow; calcula o centro exato da celula
            long long inicio_y = (static_cast<long long>(i) * altura) / linhas;
            long long fim_y = (static_cast<long long>(i + 1) * altura) / linhas;
            int centro_y = static_cast<int>((inicio_y + fim_y) / 2);

            long long inicio_x = (static_cast<long long>(j) * largura) / colunas;
            long long fim_x = (static_cast<long long>(j + 1) * largura) / colunas;
            int centro_x = static_cast<int>((inicio_x + fim_x) / 2);

            Semente s;
            s.x = centro_x;
            s.y = centro_y;
            s.rotulo = proximo_rotulo;

            sementes.push_back(s);
            proximo_rotulo++;
        }
    }
    return sementes;
}