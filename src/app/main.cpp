#include "app/AppArborescencia.hpp"
#include "app/AppCousty.hpp"
#include "app/AppFH.hpp"
#include "app/AppIFT.hpp"
#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "imagem/Imagem.hpp"
#include "imagem/Visualizacao.hpp"

#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>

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

        // carrega a imagem (ms_leitura mede só a leitura do arquivo)
        const auto inicioLeitura = std::chrono::steady_clock::now();
        auto img = Imagem::carregar(op->imagem);
        const double msLeitura = std::chrono::duration<double, std::milli>(
                                     std::chrono::steady_clock::now() - inicioLeitura)
                                     .count();

        if (!img) {
            std::cerr << "Erro ao carregar a imagem: " << op->imagem << "\n";
            return 1;
        }

        // converte para escala cinza (pré-processamento, somado a ms_preproc)
        const auto inicioConversao = std::chrono::steady_clock::now();
        if (op->modo == "cinza") {
            img = img->emCinza();
        }
        const double msConversao = std::chrono::duration<double, std::milli>(
                                       std::chrono::steady_clock::now() - inicioConversao)
                                       .count();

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
            const std::string destino =
                caminhoSaida(op->saida, nome, "copia", op->modo == "cinza", "original", "copia");

            // salva a imagem, sempre em RGB, como as demais saidas
            if (!emRgb(*img).salvar(destino)) {
                std::cerr << "Erro ao salvar imagem: " << destino << "\n";
                return 1;
            }

            std::cout << "Imagem salva em: " << destino << "\n";
            return 0;
        }

        // segmentacao de Felzenszwalb e Huttenlocher
        if (op->metodo == "fh") {
            return executarFH(*op, *img, msLeitura, msConversao);
        }

        // segmentacao hierarquica de Cousty et al.
        if (op->metodo == "cousty") {
            return executarCousty(*op, *img, msLeitura, msConversao);
        }

        // segmentacao por caminho minimo (Image Foresting Transform)
        if (op->metodo == "ift") {
            return executarIFT(*op, *img, msLeitura, msConversao);
        }

        // segmentacao pela arborescencia geradora minima do grafo direcionado
        if (op->metodo == "arborescencia") {
            return executarArborescencia(*op, *img, msLeitura, msConversao);
        }

        // metodos ainda nao implementados
        std::cerr << "Metodo ainda nao implementado: " << op->metodo << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
}