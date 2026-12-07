#include "app/AppCousty.hpp"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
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

int executarCousty(const Opcoes& op, const Imagem& img) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    const bool cinza = op.modo == "cinza";
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

    // Os nomes são conferidos antes de qualquer cálculo: dois λ que textoNumero escreve do mesmo
    // jeito (repetidos ou com diferença abaixo de 1e-6) gravariam as mesmas figuras.
    std::vector<std::string> parametros;
    std::set<std::string> nomesUsados;
    for (double lambda : op.lambdas) {
        parametros.push_back(textoParametrosCousty(op, lambda));
        if (!nomesUsados.insert(parametros.back()).second) {
            std::cerr << "Erro: lambda repetido em --lambdas: " << textoNumero(lambda) << "\n";
            return 1;
        }
    }

    // Grafo e MST: construídos UMA única vez para todos os níveis da hierarquia.
    auto inicio = Relogio::now();
    const GrafoImagem g = construirGrafo(img, viz);
    const double msGrafo = msDesde(inicio);

    inicio = Relogio::now();
    const ArvoreGeradora mst = kruskal(g);
    const double msMst = msDesde(inicio);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Imagem " << nome << " (" << img.largura << "x" << img.altura << ", modo "
              << op.modo << ", vizinhanca " << op.vizinhanca << "): " << g.numVertices()
              << " pixels, " << g.arestas.size() << " arestas\n";
    std::cout << "Grafo: " << msGrafo << " ms | MST (Kruskal): " << msMst << " ms\n\n";
    std::cout << std::setw(12) << "lambda" << std::setw(12) << "regioes" << std::setw(14)
              << "corte (ms)" << std::setw(14) << "corte/MST" << "\n";

    // Cortes λ: cada um só percorre as n − 1 arestas da MST.
    for (std::size_t i = 0; i < op.lambdas.size(); ++i) {
        const double lambda = op.lambdas[i];
        inicio = Relogio::now();
        const Rotulos r = zonasQuasePlanas(mst, lambda);
        const double msCorte = msDesde(inicio);
        const int regioes = contarRegioes(r);

        std::cout << std::setw(12) << textoNumero(lambda) << std::setw(12) << regioes
                  << std::setw(14) << msCorte << std::setw(13)
                  << (msMst > 0 ? 100.0 * msCorte / msMst : 0.0) << "%\n";

        // As visualizações usam a imagem recebida (em cinza no modo cinza).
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
    }

    // Árvore de partições e mapa de saliência (uma vez, representa a hierarquia inteira).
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
    return 0;
}
