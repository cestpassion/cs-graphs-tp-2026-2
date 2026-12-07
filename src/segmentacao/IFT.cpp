#include "segmentacao/IFT.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>

#include "grafo/FilaPrioridade.hpp"

namespace {

// converte string para inteiro garantindo que so tem digitos (tirando espacos das pontas)
bool lerInteiroEstrito(std::string texto, int& valor) {
    while (!texto.empty() && std::isspace(static_cast<unsigned char>(texto.front()))) {
        texto.erase(texto.begin());
    }
    while (!texto.empty() && std::isspace(static_cast<unsigned char>(texto.back()))) {
        texto.pop_back();
    }

    if (texto.empty())
        return false;

    for (std::size_t i = 0; i < texto.size(); i++) {
        if (i == 0 && texto[i] == '-')
            continue;
        if (!std::isdigit(static_cast<unsigned char>(texto[i])))
            return false;
    }

    try {
        valor = std::stoi(texto);
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace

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

    const int numVertices = static_cast<int>(adj.size());

    // a imagem precisa ser retangular (divisao exata)
    if (numVertices % largura != 0) {
        throw std::invalid_argument("Erro no IFT: numero de vertices nao e multiplo da largura.");
    }
    const int altura = numVertices / largura;

    // Valida todos os arcos antes de começar: um arco inválido é erro mesmo que a
    // propagação nunca chegue até ele.
    for (const auto& vizinhos : adj) {
        for (const Vizinho& vizinho : vizinhos) {
            if (vizinho.vertice < 0 || vizinho.vertice >= numVertices) {
                throw std::invalid_argument("Erro no IFT: arco para vertice fora do grafo.");
            }
            if (std::isnan(vizinho.peso) || vizinho.peso < 0.0) {
                throw std::invalid_argument("Erro no IFT: peso de arco negativo ou NaN.");
            }
        }
    }

    const double infinito = std::numeric_limits<double>::infinity();
    FlorestaOtima floresta;

    // inicializa com custo infinito e sem pai (-1)
    floresta.custo.assign(numVertices, infinito);
    floresta.predecessor.assign(numVertices, -1);
    floresta.rotulo.assign(numVertices, -1);

    FilaPrioridade fila;

    // insere sementes na fila (custo zero)
    for (const Semente& semente : sementes) {
        if (semente.x < 0 || semente.x >= largura || semente.y < 0 || semente.y >= altura) {
            throw std::invalid_argument("Erro no IFT: semente fora dos limites.");
        }
        if (semente.rotulo < 0) {
            throw std::invalid_argument(
                "Erro no IFT: rotulo de semente negativo (-1 marca pixel inalcancavel).");
        }

        const int pixel = indice(semente.x, semente.y, largura);

        if (floresta.custo[pixel] == infinito) {
            floresta.custo[pixel] = 0.0;
            floresta.rotulo[pixel] = semente.rotulo;
            fila.inserir(0.0, pixel);
        } else if (floresta.rotulo[pixel] != semente.rotulo) {
            throw std::invalid_argument(
                "Erro no IFT: coordenada de semente possui rotulos conflitantes.");
        }
    }

    // controle de finalizados para ignorar a lazy deletion da fila
    std::vector<bool> finalizado(numVertices, false);

    while (!fila.vazia()) {
        const auto [custoAtual, verticeAtual] = fila.extrair(floresta.custo);

        if (verticeAtual != -1 && !finalizado[verticeAtual]) {
            finalizado[verticeAtual] = true;

            for (const Vizinho& vizinho : adj[verticeAtual]) {
                const int idVizinho = vizinho.vertice;
                const double pesoAresta = vizinho.peso;

                // arcos ja validados; com peso +inf o novo custo e +inf e nunca melhora C(t)
                if (!finalizado[idVizinho]) {
                    const double novoCusto = funcaoCusto == FuncaoCustoIFT::Maximo
                                                 ? std::max(custoAtual, pesoAresta)
                                                 : custoAtual + pesoAresta;

                    if (novoCusto < floresta.custo[idVizinho]) {
                        floresta.custo[idVizinho] = novoCusto;
                        floresta.predecessor[idVizinho] = verticeAtual;
                        floresta.rotulo[idVizinho] = floresta.rotulo[verticeAtual];  // herda rotulo

                        fila.inserir(novoCusto, idVizinho);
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

    int numeroLinha = 1;
    int primeiraEmBranco = 0;  // primeira linha em branco depois do cabecalho (0: nenhuma)
    while (std::getline(arquivo, linha)) {
        ++numeroLinha;
        if (!linha.empty() && linha.back() == '\r')
            linha.pop_back();

        // linhas em branco (ou so com espacos) so sao aceitas no fim do arquivo
        if (linha.find_first_not_of(" \t") == std::string::npos) {
            if (primeiraEmBranco == 0) {
                primeiraEmBranco = numeroLinha;
            }
            continue;
        }
        if (primeiraEmBranco != 0) {
            erro = "Linha " + std::to_string(primeiraEmBranco) +
                   " em branco no meio do CSV (so e aceita no fim do arquivo).";
            return std::nullopt;
        }

        const std::size_t primeiraVirgula = linha.find(',');
        const std::size_t segundaVirgula = primeiraVirgula == std::string::npos
                                               ? std::string::npos
                                               : linha.find(',', primeiraVirgula + 1);
        if (primeiraVirgula == std::string::npos || segundaVirgula == std::string::npos ||
            linha.find(',', segundaVirgula + 1) != std::string::npos) {
            erro = "Linha " + std::to_string(numeroLinha) + " mal formatada.";
            return std::nullopt;
        }

        const std::string campoX = linha.substr(0, primeiraVirgula);
        const std::string campoY =
            linha.substr(primeiraVirgula + 1, segundaVirgula - primeiraVirgula - 1);
        const std::string campoRotulo = linha.substr(segundaVirgula + 1);
        int x, y, rotulo;
        if (!lerInteiroEstrito(campoX, x) || !lerInteiroEstrito(campoY, y) ||
            !lerInteiroEstrito(campoRotulo, rotulo)) {
            erro = "Valores invalidos na linha " + std::to_string(numeroLinha);
            return std::nullopt;
        }

        if (x < 0 || x >= largura || y < 0 || y >= altura) {
            erro = "Semente fora da imagem na linha " + std::to_string(numeroLinha) + ": (" +
                   std::to_string(x) + ", " + std::to_string(y) + ") numa imagem " +
                   std::to_string(largura) + "x" + std::to_string(altura) + ".";
            return std::nullopt;
        }
        if (rotulo < 0) {
            erro = "Rotulo negativo na linha " + std::to_string(numeroLinha) +
                   " (os rotulos devem ser >= 0).";
            return std::nullopt;
        }

        const Semente semente{x, y, rotulo};
        const auto coordenada = std::make_pair(semente.x, semente.y);
        const auto [existente, inserido] = rotulosPorCoordenada.emplace(coordenada, semente.rotulo);
        if (!inserido) {
            if (existente->second != semente.rotulo) {
                erro = "Rotulos conflitantes para a mesma coordenada na linha " +
                       std::to_string(numeroLinha);
                return std::nullopt;
            }
        } else {
            sementes.push_back(semente);
        }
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
        throw std::invalid_argument(
            "Erro na grade: quantidade de rotulos excede o limite suportado.");
    }

    std::vector<Semente> sementes;
    sementes.reserve(static_cast<std::size_t>(totalSementes));
    int proximoRotulo = 0;

    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            // long long evita overflow; calcula o centro exato da celula
            const long long inicioY = (static_cast<long long>(i) * altura) / linhas;
            const long long fimY = (static_cast<long long>(i + 1) * altura) / linhas;
            const int centroY = static_cast<int>((inicioY + fimY) / 2);

            const long long inicioX = (static_cast<long long>(j) * largura) / colunas;
            const long long fimX = (static_cast<long long>(j + 1) * largura) / colunas;
            const int centroX = static_cast<int>((inicioX + fimX) / 2);

            if (centroX < 0 || centroX >= largura || centroY < 0 || centroY >= altura) {
                throw std::logic_error("Erro na grade: coordenada de semente fora da imagem.");
            }

            sementes.push_back(Semente{centroX, centroY, proximoRotulo});
            proximoRotulo++;
        }
    }
    return sementes;
}
