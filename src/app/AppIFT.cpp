#include "app/AppIFT.hpp"

#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/IFT.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

}  // namespace

std::string textoParametrosIFT(const Opcoes& op) {
    std::string texto;
    if (op.sementes.empty()) {
        texto = "grade" + std::to_string(op.gradeY) + "x" + std::to_string(op.gradeX);
    } else {
        // Só o nome do arquivo, sem a pasta: o mesmo CSV dá o mesmo nome em qualquer máquina.
        texto = std::filesystem::path(op.sementes).stem().string();
        std::replace(texto.begin(), texto.end(), '_', '-');
    }
    texto += "-v" + std::to_string(op.vizinhanca);
    texto += op.custoIFT == "soma" ? "-fsum" : "-fmax";
    if (op.mediana) {
        texto += "-mediana";
    }
    return texto;
}

int executarIFT(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    const std::string parametros = textoParametrosIFT(op);
    const bool cinza = op.modo == "cinza";
    const FuncaoCustoIFT funcaoCusto =
        op.custoIFT == "soma" ? FuncaoCustoIFT::Soma : FuncaoCustoIFT::Maximo;
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

    // Confere o nome das saídas antes de qualquer cálculo: um CSV com barra invertida no nome,
    // por exemplo, só falharia na gravação, depois da IFT.
    try {
        (void)caminhoSaida(op.saida, nome, "ift", cinza, parametros, "regioes");
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }

    std::vector<Semente> sementes;
    if (op.sementes.empty()) {
        sementes = sementesEmGrade(img.largura, img.altura, op.gradeY, op.gradeX);
    } else {
        std::string erro;
        const auto lidas = lerSementes(op.sementes, img.largura, img.altura, erro);
        if (!lidas) {
            std::cerr << "Erro ao ler as sementes: " << erro << "\n";
            return 1;
        }
        sementes = *lidas;
    }

    // A mediana é um experimento adicional, aplicado antes de construir o grafo.
    auto inicio = Relogio::now();
    std::optional<Imagem> filtrada;
    if (op.mediana) {
        filtrada = filtroMediana3x3(img);
    }
    const Imagem& entrada = filtrada ? *filtrada : img;
    // Pré-processamento: conversão para cinza (main) e mediana.
    const double msPreproc = msConversao + msDesde(inicio);

    inicio = Relogio::now();
    const ListaAdjacencia adj = listaAdjacencia(construirGrafo(entrada, viz));
    const double msGrafo = msDesde(inicio);

    inicio = Relogio::now();
    const FlorestaOtima floresta = ift(adj, entrada.largura, sementes, funcaoCusto);
    const double msSegmentacao = msDesde(inicio);
    const int regioes = contarRegioes(floresta.rotulo);

    // As visualizações usam a imagem recebida (no modo pedido), sem filtros.
    inicio = Relogio::now();
    const struct {
        const char* tipo;
        Imagem imagem;
    } saidas[] = {
        {"regioes", coresAleatorias(floresta.rotulo, img.largura, img.altura)},
        {"media", corMedia(floresta.rotulo, img)},
        {"contornos", contornos(floresta.rotulo, img)},
        {"custo", mapaEmCinza(floresta.custo, img.largura, img.altura)},
        {"sementes", desenharSementes(img, sementes)},
    };
    for (const auto& s : saidas) {
        const std::string caminho = caminhoSaida(op.saida, nome, "ift", cinza, parametros, s.tipo);
        if (!s.imagem.salvar(caminho)) {
            std::cerr << "Erro ao salvar imagem: " << caminho << "\n";
            return 1;
        }
    }
    const double msSaida = msDesde(inicio);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Imagem " << nome << " (" << img.largura << "x" << img.altura << ", modo "
              << op.modo << ", vizinhanca " << op.vizinhanca << "): " << parametros << "\n";
    std::cout << "Sementes: " << sementes.size() << " | regioes: " << regioes
              << " | segmentacao: " << msSegmentacao << " ms | grafo: " << msGrafo
              << " ms | preproc: " << msPreproc << " ms\n";
    std::cout << "Saidas em: "
              << std::filesystem::path(caminhoSaida(op.saida, nome, "ift", cinza, parametros, "x"))
                     .parent_path()
                     .generic_string()
              << "\n";

    if (!op.metricas.empty()) {
        Medicao m;
        m.imagem = nome;
        m.metodo = "ift";
        m.modo = op.modo;
        m.parametros = parametros;
        m.largura = img.largura;
        m.altura = img.altura;
        m.vizinhanca = op.vizinhanca;
        m.regioes = regioes;
        m.msLeitura = msLeitura;
        m.msPreproc = msPreproc;
        m.msGrafo = msGrafo;
        m.msSegmentacao = msSegmentacao;
        m.msSaida = msSaida;
        try {
            registrarMedicao(op.metricas, m);
        } catch (const std::exception& e) {
            std::cerr << "Erro ao registrar as metricas: " << e.what() << "\n";
            return 1;
        }
    }
    return 0;
}
