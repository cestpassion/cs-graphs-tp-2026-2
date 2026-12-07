#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Imagem.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/IFT.hpp"

#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

using Relogio = std::chrono::steady_clock;

double milissegundosDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

std::string identificadorCaminho(const std::string& caminho) {
    const std::string normalizado =
        std::filesystem::absolute(caminho).lexically_normal().generic_string();
    std::uint64_t hash = 14695981039346656037ULL;
    for (char caractere : normalizado) {
        hash ^= static_cast<unsigned char>(caractere);
        hash *= 1099511628211ULL;
    }
    return std::to_string(hash);
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        // interpreta e valida argumentos
        std::string erro;
        const auto op = interpretarOpcoes(argc, argv, erro);

        if (!op) {
            std::cerr << "Erro: " << erro << "\n";
            return 1;
        }

        // exibe ajuda, se solicitado
        if (op->ajuda) {
            mostrarAjuda();
            return 0;
        }

        // carrega a imagem
        const auto inicioLeitura = Relogio::now();
        auto img = Imagem::carregar(op->imagem);

        if (!img) {
            std::cerr << "Erro ao carregar a imagem: " << op->imagem << "\n";
            return 1;
        }
        const double msLeitura = milissegundosDesde(inicioLeitura);

        const auto inicioPreprocessamento = Relogio::now();
        std::optional<Imagem> imagemOriginal;
        if (op->metodo == "ift") {
            imagemOriginal = *img;
        }

        // converte para escala cinza
        if (op->modo == "cinza") {
            img = img->emCinza();
        }
        double msPreproc = milissegundosDesde(inicioPreprocessamento);

        // metodo copia
        if (op->metodo == "copia") {
            // filtros e metricas ainda nao integrados
            if (op->mediana || !op->metricas.empty()) {
                std::cerr << "Filtros e metricas ainda nao integrados\n";
                return 1;
            }

            // obtem nome da imagem sem extensao
            const std::string nome = std::filesystem::path(op->imagem).stem().string();

            // define o caminho de saida
            const std::filesystem::path destino = std::filesystem::path(op->saida) / nome /
                                                  op->metodo / op->modo / "original_copia.png";

            // salva imagem
            if (!img->salvar(destino.string())) {
                std::cerr << "Erro ao salvar imagem: " << destino.string() << "\n";
                return 1;
            }

            std::cout << "Imagem salva em: " << destino.string() << "\n";
            return 0;
        }

        if (op->metodo == "ift") {
            if (op->mediana) {
                const auto inicioMediana = Relogio::now();
                img = filtroMediana3x3(*img);
                msPreproc += milissegundosDesde(inicioMediana);
            }

            const std::string nome = std::filesystem::path(op->imagem).stem().string();
            const std::string diretorioImagem = nome + "_" + identificadorCaminho(op->imagem);
            std::string parametros = op->sementes.empty()
                                         ? "grade" + std::to_string(op->gradeY) + "x" +
                                               std::to_string(op->gradeX)
                                         : std::filesystem::path(op->sementes).stem().string() + "_" +
                                               identificadorCaminho(op->sementes);
            parametros += "_v" + std::to_string(op->vizinhanca);
            if (op->mediana) {
                parametros += "_mediana";
            }
            const FuncaoCustoIFT funcaoCusto =
                op->custoIFT == "soma" ? FuncaoCustoIFT::Soma : FuncaoCustoIFT::Maximo;
            parametros += (funcaoCusto == FuncaoCustoIFT::Maximo) ? "_fmax" : "_fsum";

            std::vector<Semente> sementes;
            if (!op->sementes.empty()) {
                const auto sementesLidas =
                    lerSementes(op->sementes, img->largura, img->altura, erro);
                if (!sementesLidas) {
                    std::cerr << "Erro ao ler sementes: " << erro << "\n";
                    return 1;
                }
                sementes = *sementesLidas;
            } else {
                sementes = sementesEmGrade(img->largura, img->altura, op->gradeY, op->gradeX);
            }
            const Vizinhanca vizinhanca =
                op->vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;
            const auto inicioGrafo = Relogio::now();
            const GrafoImagem grafo = construirGrafo(*img, vizinhanca);
            const ListaAdjacencia adj = listaAdjacencia(grafo);
            const double msGrafo = milissegundosDesde(inicioGrafo);

            const auto inicioSegmentacao = Relogio::now();
            const FlorestaOtima floresta = ift(adj, img->largura, sementes, funcaoCusto);
            const double msSegmentacao = milissegundosDesde(inicioSegmentacao);

            const auto salvarResultado = [&](const std::string& tipo, const Imagem& resultado) {
                const std::string caminho = caminhoSaida(op->saida, diretorioImagem, op->metodo,
                                                         op->modo == "cinza", parametros, tipo);
                if (!resultado.salvar(caminho)) {
                    std::cerr << "Erro ao salvar imagem: " << caminho << "\n";
                    return false;
                }
                std::cout << "Imagem salva em: " << caminho << "\n";
                return true;
            };

            const auto inicioSaida = Relogio::now();
            if (!salvarResultado("regioes", coresAleatorias(floresta.rotulo, img->largura,
                                                              img->altura)) ||
                !salvarResultado("media", corMedia(floresta.rotulo, *imagemOriginal)) ||
                !salvarResultado("contornos", contornos(floresta.rotulo, *imagemOriginal)) ||
                !salvarResultado("custo", mapaEmCinza(floresta.custo, img->largura, img->altura)) ||
                !salvarResultado("sementes", desenharSementes(*imagemOriginal, sementes))) {
                return 1;
            }

            if (!op->metricas.empty()) {
                const double msSaida = milissegundosDesde(inicioSaida);
                const Medicao medicao{nome,
                                      op->metodo,
                                      op->modo,
                                      parametros,
                                      img->largura,
                                      img->altura,
                                      op->vizinhanca,
                                      contarRegioes(floresta.rotulo),
                                      msLeitura,
                                      msPreproc,
                                      msGrafo,
                                      msSegmentacao,
                                      msSaida};
                registrarMedicao(op->metricas, medicao);
            }
            return 0;
        }

        // metodos ainda nao implementados
        std::cerr << "Metodo ainda nao implementado: " << op->metodo << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
}
