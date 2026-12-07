#include "app/AppFH.hpp"

#include <chrono>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>

#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/Felzenszwalb.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

}  // namespace

std::string textoParametrosFH(const Opcoes& op, int canais) {
    std::string texto = "k" + numeroNoNome("k", op.k) + "-min" + std::to_string(op.tamMin) + "-s" +
                        numeroNoNome("sigma", op.sigma);
    if (canais == 3) {
        texto += "-" + op.estrategiaCor;
    }
    texto += "-v" + std::to_string(op.vizinhanca);
    if (op.mediana) {
        texto += "-mediana";
    }
    return texto;
}

int executarFH(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    // k ou sigma que o nome das saídas não representa são recusados antes de segmentar.
    std::string parametros;
    try {
        parametros = textoParametrosFH(op, img.canais);
    } catch (const std::exception& e) {
        std::cerr << "Erro nos parametros da fh: " << e.what() << "\n";
        return 1;
    }
    const bool cinza = op.modo == "cinza";

    ParametrosFH p;
    p.k = op.k;
    p.tamanhoMinimo = op.tamMin;
    p.sigma = op.sigma;
    p.cor = op.estrategiaCor == "rgb" ? EstrategiaCor::Rgb : EstrategiaCor::Canais;
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

    // A mediana é um experimento adicional, aplicado antes da gaussiana do método.
    auto inicio = Relogio::now();
    std::optional<Imagem> filtrada;
    if (op.mediana) {
        filtrada = filtroMediana3x3(img);
    }
    const Imagem& entrada = filtrada ? *filtrada : img;
    const double msMediana = msDesde(inicio);

    TemposFH t;
    const Rotulos r = segmentarFH(entrada, viz, p, &t);
    const int regioes = contarRegioes(r);
    // Pré-processamento: conversão para cinza (main), mediana e gaussiana (segmentarFH).
    const double msPreproc = msConversao + msMediana + t.msPreproc;

    // As visualizações usam a imagem lida, sem filtros.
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
        const std::string caminho = caminhoSaida(op.saida, nome, "fh", cinza, parametros, s.tipo);
        if (!s.imagem.salvar(caminho)) {
            std::cerr << "Erro ao salvar imagem: " << caminho << "\n";
            return 1;
        }
    }
    const double msSaida = msDesde(inicio);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Imagem " << nome << " (" << img.largura << "x" << img.altura << ", modo "
              << op.modo << ", vizinhanca " << op.vizinhanca << "): " << parametros << "\n";
    std::cout << "Regioes: " << regioes << " | segmentacao: " << t.msSegmentacao
              << " ms | grafo: " << t.msGrafo << " ms | preproc: " << msPreproc << " ms\n";
    std::cout << "Saidas em: "
              << std::filesystem::path(caminhoSaida(op.saida, nome, "fh", cinza, parametros, "x"))
                     .parent_path()
                     .generic_string()
              << "\n";

    if (!op.metricas.empty()) {
        Medicao m;
        m.imagem = nome;
        m.metodo = "fh";
        m.modo = op.modo;
        m.parametros = parametros;
        m.largura = img.largura;
        m.altura = img.altura;
        m.vizinhanca = op.vizinhanca;
        m.regioes = regioes;
        m.msLeitura = msLeitura;
        m.msPreproc = msPreproc;
        m.msGrafo = t.msGrafo;
        m.msSegmentacao = t.msSegmentacao;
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
