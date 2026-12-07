#include "segmentacao/IFT.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <map>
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
    return ift(adj, largura, sementes, FuncaoCustoIFT::Maximo);
}

FlorestaOtima ift(const ListaAdjacencia& adj, int largura, const std::vector<Semente>& sementes,
                  FuncaoCustoIFT funcaoCusto) {
    if (largura <= 0 || adj.empty() || sementes.empty()) {
        throw std::invalid_argument("Erro no IFT: parametros invalidos ou sem sementes.");
    }
    if (funcaoCusto != FuncaoCustoIFT::Maximo && funcaoCusto != FuncaoCustoIFT::Soma) {
        throw std::invalid_argument("Erro no IFT: funcao de custo invalida.");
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

        if (floresta.custo[id_pixel] == infinito) {
            floresta.custo[id_pixel] = 0.0;
            floresta.rotulo[id_pixel] = sementes[i].rotulo;
            fila.inserir(0.0, id_pixel);
        } else if (floresta.rotulo[id_pixel] != sementes[i].rotulo) {
            throw std::invalid_argument("Erro no IFT: coordenada de semente possui rotulos conflitantes.");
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
                    const double novo_custo =
                        funcaoCusto == FuncaoCustoIFT::Maximo
                            ? std::max(custo_atual, peso_aresta)
                            : custo_atual + peso_aresta;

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
    erro.clear();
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
    std::map<std::pair<int, int>, int> rotulosPorCoordenada;
    std::string linha;

    // valida cabecalho
    if (std::getline(arquivo, linha)) {
        if (!linha.empty() && linha.back() == '\r')
            linha.pop_back();
        if (linha.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            linha.erase(0, 3);
        }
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

        const std::size_t primeiraVirgula = linha.find(',');
        const std::size_t segundaVirgula =
            primeiraVirgula == std::string::npos ? std::string::npos : linha.find(',', primeiraVirgula + 1);
        if (linha.empty() || primeiraVirgula == std::string::npos || segundaVirgula == std::string::npos ||
            linha.find(',', segundaVirgula + 1) != std::string::npos) {
            erro = "Linha " + std::to_string(numero_linha) + " mal formatada.";
            return std::nullopt;
        }

        const std::string campoX = linha.substr(0, primeiraVirgula);
        const std::string campoY = linha.substr(primeiraVirgula + 1, segundaVirgula - primeiraVirgula - 1);
        const std::string campoRotulo = linha.substr(segundaVirgula + 1);
        int x, y, rotulo;
        if (!ler_inteiro_estrito(campoX, x) || !ler_inteiro_estrito(campoY, y) ||
            !ler_inteiro_estrito(campoRotulo, rotulo)) {
            erro = "Valores invalidos na linha " + std::to_string(numero_linha);
            return std::nullopt;
        }

        if (x < 0 || x >= largura || y < 0 || y >= altura || rotulo < 0) {
            erro = "Semente fora da imagem na linha " + std::to_string(numero_linha);
            return std::nullopt;
        }

        Semente s{x, y, rotulo};
        const auto coordenada = std::make_pair(s.x, s.y);
        const auto [existente, inserido] = rotulosPorCoordenada.emplace(coordenada, s.rotulo);
        if (!inserido) {
            if (existente->second != s.rotulo) {
                erro = "Rotulos conflitantes para a mesma coordenada na linha " +
                       std::to_string(numero_linha);
                return std::nullopt;
            }
        } else {
            sementes.push_back(s);
        }
        numero_linha++;
    }

    if (arquivo.bad()) {
        erro = "Erro durante a leitura do CSV: " + caminho;
        return std::nullopt;
    }

    if (sementes.empty()) {
        erro = "Nenhuma semente valida encontrada.";
        return std::nullopt;
    }

    erro.clear();
    return sementes;
}

std::vector<Semente> sementesEmGrade(int largura, int altura, int linhas, int colunas) {
    if (largura <= 0 || altura <= 0 || linhas <= 0 || colunas <= 0) {
        throw std::invalid_argument("Parametros invalidos para criacao da grade.");
    }
    if (linhas > altura || colunas > largura) {
        throw std::invalid_argument("Erro na grade: dimensoes excedem a imagem.");
    }
    const long long totalSementes = static_cast<long long>(linhas) * colunas;
    if (totalSementes > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Erro na grade: quantidade de rotulos excede o limite suportado.");
    }

    std::vector<Semente> sementes;
    sementes.reserve(static_cast<std::size_t>(totalSementes));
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

            if (centro_x < 0 || centro_x >= largura || centro_y < 0 || centro_y >= altura) {
                throw std::logic_error("Erro na grade: coordenada de semente fora da imagem.");
            }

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
