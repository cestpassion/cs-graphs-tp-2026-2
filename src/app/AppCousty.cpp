#include "app/AppCousty.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/Cousty.hpp"
#include "segmentacao/Rotulos.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

// Termos comuns ao corte e à hierarquia: a vizinhança e, com --mediana, "-mediana".
std::string textoVizinhancaMediana(const Opcoes& op) {
    return "-v" + std::to_string(op.vizinhanca) + (op.mediana ? "-mediana" : "");
}

// Maior nome de arquivo (sem a pasta) nos sistemas de arquivos comuns (ext4, NTFS, APFS) e
// tamanho do maior sufixo de um corte, "_contornos.png".
constexpr std::size_t maxNomeArquivo = 255;
constexpr std::size_t maiorSufixo = 14;

bool salvar(const Imagem& img, const std::string& caminho) {
    if (!img.salvar(caminho)) {
        std::cerr << "Erro ao salvar imagem: " << caminho << "\n";
        return false;
    }
    return true;
}

}  // namespace

std::string textoParametrosCousty(const Opcoes& op, double lambda) {
    return "lambda" + textoNumero(lambda) + textoVizinhancaMediana(op);
}

std::string textoParametrosHierarquia(const Opcoes& op) {
    return "hierarquia" + textoVizinhancaMediana(op);
}

std::vector<std::string> parametrosDosLambdas(const Opcoes& op) {
    std::vector<std::string> parametros;
    std::set<std::string> nomesUsados;
    for (double lambda : op.lambdas) {
        parametros.push_back(textoParametrosCousty(op, lambda));
        if (!nomesUsados.insert(parametros.back()).second) {
            throw std::invalid_argument("lambda repetido em --lambdas: " + textoNumero(lambda) +
                                        " (os nomes usam ate 6 casas decimais)");
        }
        if (parametros.back().size() + maiorSufixo > maxNomeArquivo) {
            throw std::invalid_argument(
                "lambda grande demais para o nome do arquivo (os pesos estao em [0, 255], e "
                "qualquer lambda >= 255 da uma unica regiao)");
        }
    }
    return parametros;
}

std::vector<double> lambdasDaCurva() {
    std::vector<double> lambdas(256);
    std::iota(lambdas.begin(), lambdas.end(), 0.0);
    return lambdas;
}

void registrarCurva(const std::string& arquivoCsv, const std::string& imagem, const Opcoes& op,
                    const std::vector<double>& lambdas, const std::vector<int>& regioes) {
    if (lambdas.size() != regioes.size()) {
        throw std::invalid_argument("curva com " + std::to_string(lambdas.size()) + " lambdas e " +
                                    std::to_string(regioes.size()) + " contagens de regioes");
    }
    std::string linhas;
    for (std::size_t i = 0; i < lambdas.size(); ++i) {
        linhas += campoCsv(imagem) + ',' + campoCsv(op.modo) + ',' + std::to_string(op.vizinhanca) +
                  ',' + (op.mediana ? '1' : '0') + ',' + textoNumero(lambdas[i]) + ',' +
                  std::to_string(regioes[i]) + '\n';
    }
    acrescentarCsv(arquivoCsv, "imagem,modo,vizinhanca,mediana,lambda,regioes", linhas);
}

int executarCousty(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    const bool cinza = op.modo == "cinza";
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

    // Os nomes são conferidos antes de qualquer cálculo (ver parametrosDosLambdas).
    std::vector<std::string> parametros;
    try {
        parametros = parametrosDosLambdas(op);
    } catch (const std::invalid_argument& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }

    // Pré-processamento: conversão para cinza (main) e, com --mediana, o filtro de mediana,
    // aplicado antes do grafo, como na F&H. O método de Cousty et al. não tem suavização.
    auto inicio = Relogio::now();
    std::optional<Imagem> filtrada;
    if (op.mediana) {
        filtrada = filtroMediana3x3(img);
    }
    const Imagem& entrada = filtrada ? *filtrada : img;
    const double msPreproc = msConversao + msDesde(inicio);

    // Grafo e MST: construídos UMA única vez para todos os níveis da hierarquia.
    inicio = Relogio::now();
    const GrafoImagem g = construirGrafo(entrada, viz);
    const double msGrafo = msDesde(inicio);

    inicio = Relogio::now();
    const ArvoreGeradora mst = kruskal(g);
    const double msMst = msDesde(inicio);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Imagem " << nome << " (" << img.largura << "x" << img.altura << ", modo "
              << op.modo << ", vizinhanca " << op.vizinhanca << (op.mediana ? ", mediana" : "")
              << "): " << g.numVertices() << " pixels, " << g.arestas.size() << " arestas\n";
    std::cout << "Preproc: " << msPreproc << " ms | grafo: " << msGrafo
              << " ms | MST (Kruskal): " << msMst << " ms\n\n";
    std::cout << std::setw(12) << "lambda" << std::setw(12) << "regioes" << std::setw(14)
              << "corte (ms)" << std::setw(14) << "corte/MST" << "\n";

    // Cortes λ: cada um só percorre as n − 1 arestas da MST.
    std::vector<Medicao> medicoes;
    for (std::size_t i = 0; i < op.lambdas.size(); ++i) {
        const double lambda = op.lambdas[i];
        inicio = Relogio::now();
        const Rotulos r = zonasQuasePlanas(mst, lambda);
        const double msCorte = msDesde(inicio);
        const int regioes = contarRegioes(r);

        std::cout << std::setw(12) << textoNumero(lambda) << std::setw(12) << regioes
                  << std::setw(14) << msCorte << std::setw(13)
                  << (msMst > 0 ? 100.0 * msCorte / msMst : 0.0) << "%\n";

        // As visualizações usam a imagem recebida (em cinza no modo cinza), sem a mediana.
        inicio = Relogio::now();
        const struct {
            const char* tipo;
            Imagem imagem;
        } saidas[] = {
            {"regioes", coresAleatorias(r, img.largura, img.altura)},
            {"media", corMedia(r, img)},
            {"contornos", contornos(r, img)},
        };
        for (const auto& s : saidas) {
            if (!salvar(s.imagem,
                        caminhoSaida(op.saida, nome, "cousty", cinza, parametros[i], s.tipo))) {
                return 1;
            }
        }

        Medicao m;
        m.imagem = nome;
        m.metodo = "cousty";
        m.modo = op.modo;
        m.parametros = parametros[i];
        m.largura = img.largura;
        m.altura = img.altura;
        m.vizinhanca = op.vizinhanca;
        m.regioes = regioes;
        m.msLeitura = msLeitura;
        m.msPreproc = msPreproc;
        m.msGrafo = msGrafo;
        m.msSegmentacao = msMst + msCorte;  // a partição deste λ a partir do grafo
        m.msSaida = msDesde(inicio);
        medicoes.push_back(m);
    }

    // Árvore de partições e mapa de saliência (uma vez, para a hierarquia inteira).
    inicio = Relogio::now();
    const ArvoreParticoes t = arvoreDeParticoes(mst);
    const std::vector<double> sal = mapaSaliencia(g, t);
    const double msSaliencia = msDesde(inicio);
    std::cout << "\nArvore de particoes + saliencia: " << msSaliencia << " ms\n";

    const std::string caminhoSaliencia =
        caminhoSaida(op.saida, nome, "cousty", cinza, textoParametrosHierarquia(op), "saliencia");
    if (!salvar(imagemSaliencia(g, sal), caminhoSaliencia)) {
        return 1;
    }
    std::cout << "Saidas em: "
              << std::filesystem::path(caminhoSaliencia).parent_path().generic_string() << "\n";

    // Curva regiões × λ da mesma MST: n − #{arestas da MST com w ≤ λ}, sem montar rótulos.
    if (!op.curva.empty()) {
        try {
            const std::vector<double> lambdas = lambdasDaCurva();
            registrarCurva(op.curva, nome, op, lambdas, curvaRegioes(mst, lambdas));
        } catch (const std::exception& e) {
            std::cerr << "Erro ao registrar a curva: " << e.what() << "\n";
            return 1;
        }
        std::cout << "Curva regioes x lambda (lambda = 0..255) em: " << op.curva << "\n";
    }

    if (!op.metricas.empty()) {
        try {
            for (const Medicao& m : medicoes) {
                registrarMedicao(op.metricas, m);
            }
        } catch (const std::exception& e) {
            std::cerr << "Erro ao registrar as metricas: " << e.what() << "\n";
            return 1;
        }
    }
    return 0;
}
