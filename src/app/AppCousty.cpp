#include "app/AppCousty.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "segmentacao/Cousty.hpp"
#include "segmentacao/Rotulos.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

// λ no nome do arquivo: "10", "2.5" (ponto decimal, independente do locale).
std::string textoLambda(double lambda) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << lambda;
    return s.str();
}

// ---------------------------------------------------------------------------------------
// Visualizações PROVISÓRIAS. TODO(#8): trocar por coresAleatorias, corMedia, contornos e
// caminhoSaida (src/imagem/Visualizacao.hpp e src/app/Saidas.hpp) quando a #8 entrar na
// develop. Os rótulos de zonasQuasePlanas já são contíguos (0..R−1).

Imagem vazia3(int largura, int altura) {
    Imagem out;
    out.largura = largura;
    out.altura = altura;
    out.canais = 3;
    out.dados.assign(static_cast<std::size_t>(largura) * altura * 3, 0);
    return out;
}

std::uint8_t canal(const Imagem& img, int p, int c) {
    return img.dados[static_cast<std::size_t>(p) * img.canais + (img.canais == 1 ? 0 : c)];
}

Imagem visCoresAleatorias(const Rotulos& r, int regioes, int largura, int altura) {
    std::mt19937 gerador(2026);
    std::vector<std::array<std::uint8_t, 3>> cores(regioes);
    for (auto& cor : cores) {
        for (auto& c : cor) {
            c = static_cast<std::uint8_t>(gerador() % 256);
        }
    }
    Imagem out = vazia3(largura, altura);
    for (std::size_t p = 0; p < r.size(); ++p) {
        for (int c = 0; c < 3; ++c) {
            out.dados[p * 3 + c] = cores[r[p]][c];
        }
    }
    return out;
}

Imagem visCorMedia(const Rotulos& r, int regioes, const Imagem& img) {
    std::vector<std::array<unsigned long long, 3>> soma(regioes, {0, 0, 0});
    std::vector<unsigned long long> qtd(regioes, 0);
    const int n = img.largura * img.altura;
    for (int p = 0; p < n; ++p) {
        ++qtd[r[p]];
        for (int c = 0; c < 3; ++c) {
            soma[r[p]][c] += canal(img, p, c);
        }
    }
    Imagem out = vazia3(img.largura, img.altura);
    for (int p = 0; p < n; ++p) {
        for (int c = 0; c < 3; ++c) {
            out.dados[static_cast<std::size_t>(p) * 3 + c] =
                static_cast<std::uint8_t>((soma[r[p]][c] + qtd[r[p]] / 2) / qtd[r[p]]);
        }
    }
    return out;
}

// Pixel de borda (rótulo diferente à direita ou abaixo) pintado de vermelho.
Imagem visContornos(const Rotulos& r, const Imagem& img) {
    Imagem out = vazia3(img.largura, img.altura);
    const int w = img.largura, h = img.altura;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int p = y * w + x;
            const bool borda = (x + 1 < w && r[p] != r[p + 1]) || (y + 1 < h && r[p] != r[p + w]);
            for (int c = 0; c < 3; ++c) {
                out.dados[static_cast<std::size_t>(p) * 3 + c] =
                    borda ? (c == 0 ? 255 : 0) : canal(img, p, c);
            }
        }
    }
    return out;
}
// ---------------------------------------------------------------------------------------

bool salvar(const Imagem& img, const std::filesystem::path& caminho) {
    if (!img.salvar(caminho.string())) {
        std::cerr << "Erro ao salvar imagem: " << caminho.string() << "\n";
        return false;
    }
    return true;
}

}  // namespace

int executarCousty(const Opcoes& op, const Imagem& img) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    const std::filesystem::path pasta =
        std::filesystem::path(op.saida) / nome / "cousty" / op.modo;
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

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
    for (double lambda : op.lambdas) {
        inicio = Relogio::now();
        const Rotulos r = zonasQuasePlanas(mst, lambda);
        const double msCorte = msDesde(inicio);
        const int regioes = numRegioes(mst, lambda);

        std::cout << std::setw(12) << textoLambda(lambda) << std::setw(12) << regioes
                  << std::setw(14) << msCorte << std::setw(13)
                  << (msMst > 0 ? 100.0 * msCorte / msMst : 0.0) << "%\n";

        const std::string prefixo = "lambda-" + textoLambda(lambda) + "_";
        if (!salvar(visCoresAleatorias(r, regioes, img.largura, img.altura),
                    pasta / (prefixo + "regioes.png")) ||
            !salvar(visCorMedia(r, regioes, img), pasta / (prefixo + "media.png")) ||
            !salvar(visContornos(r, img), pasta / (prefixo + "contornos.png"))) {
            return 1;
        }
    }

    // Árvore de partições e mapa de saliência (uma vez, representa a hierarquia inteira).
    inicio = Relogio::now();
    const ArvoreParticoes t = arvoreDeParticoes(mst);
    const std::vector<double> sal = mapaSaliencia(g, t);
    const double msSaliencia = msDesde(inicio);
    std::cout << "\nArvore de particoes + saliencia: " << msSaliencia << " ms\n";

    if (!salvar(imagemSaliencia(g, sal), pasta / "saliencia.png")) {
        return 1;
    }
    std::cout << "Saidas em: " << pasta.string() << "\n";
    return 0;
}
