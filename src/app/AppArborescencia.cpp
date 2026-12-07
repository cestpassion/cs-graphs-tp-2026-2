#include "app/AppArborescencia.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "app/Saidas.hpp"
#include "grafo/GrafoDirecionado.hpp"
#include "grafo/GrafoImagem.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/Arborescencia.hpp"
#include "segmentacao/Rotulos.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

double msDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}

// Maior texto aceito para um número no nome das saídas.
constexpr std::size_t maxCaracteresNumero = 20;

// textoNumero(valor), desde que o texto represente o valor exatamente e seja curto. Sem
// isso, alfa 1e-7 viraria "alfa0" e sobrescreveria as saídas da versão simétrica, e lambda
// 1e300 passaria do tamanho máximo de um nome de arquivo depois de segmentar a imagem toda.
std::string numeroNoNome(const std::string& parametro, double valor) {
    const std::string texto = textoNumero(valor);
    if (texto.size() > maxCaracteresNumero || std::stod(texto) != valor) {
        std::ostringstream lido;
        lido << valor;
        throw std::invalid_argument(parametro + " " + lido.str() +
                                    " nao cabe no nome das saidas (use no maximo 6 casas "
                                    "decimais e 20 caracteres)");
    }
    return texto;
}

}  // namespace

std::string textoParametrosArborescencia(const Opcoes& op) {
    std::string texto =
        "lambda" + numeroNoNome("lambda", op.lambda) + "-alfa" + numeroNoNome("alfa", op.alfa);
    texto += "-v" + std::to_string(op.vizinhanca);
    if (op.mediana) {
        texto += "-mediana";
    }
    return texto;
}

int executarArborescencia(const Opcoes& op, const Imagem& img, double msLeitura,
                          double msConversao) {
    const std::string nome = std::filesystem::path(op.imagem).stem().string();
    const bool cinza = op.modo == "cinza";
    const Vizinhanca viz = op.vizinhanca == 4 ? Vizinhanca::Quatro : Vizinhanca::Oito;

    // Parâmetros que o nome das saídas não representa (não finitos, com mais de 6 casas
    // decimais ou longos demais) são recusados antes de qualquer processamento.
    std::string parametros;
    try {
        parametros = textoParametrosArborescencia(op);
    } catch (const std::exception& e) {
        std::cerr << "Erro nos parametros da arborescencia: " << e.what() << "\n";
        return 1;
    }

    // Lambda ou alfa negativos e falhas do grafo ou da segmentação chegam aqui como exceções
    // e terminam o programa com código 1.
    Rotulos r;
    double msMediana = 0, msGrafo = 0, msSegmentacao = 0;
    try {
        // A mediana é um experimento adicional, aplicado antes de construir o grafo.
        auto inicio = Relogio::now();
        const Imagem entrada = op.mediana ? filtroMediana3x3(img) : img;
        msMediana = msDesde(inicio);

        inicio = Relogio::now();
        const GrafoDirecionado g = construirGrafoDirecionado(entrada, viz, op.alfa);
        msGrafo = msDesde(inicio);

        // Segmentação: arcos da raiz virtual, arborescência mínima (Tarjan) e rótulos.
        inicio = Relogio::now();
        r = segmentarArborescencia(g, op.lambda);
        msSegmentacao = msDesde(inicio);
    } catch (const std::exception& e) {
        std::cerr << "Erro na segmentacao por arborescencia: " << e.what() << "\n";
        return 1;
    }
    const int regioes = contarRegioes(r);
    // Pré-processamento: conversão para cinza (main) e mediana.
    const double msPreproc = msConversao + msMediana;

    // As visualizações usam a imagem lida (em cinza no modo cinza), sem filtros.
    auto inicio = Relogio::now();
    const struct {
        const char* tipo;
        Imagem imagem;
    } saidas[] = {
        {"regioes", coresAleatorias(r, img.largura, img.altura)},
        {"media", corMedia(r, img)},
        {"contornos", contornos(r, img)},
    };
    for (const auto& s : saidas) {
        const std::string caminho =
            caminhoSaida(op.saida, nome, "arborescencia", cinza, parametros, s.tipo);
        if (!s.imagem.salvar(caminho)) {
            std::cerr << "Erro ao salvar imagem: " << caminho << "\n";
            return 1;
        }
    }
    const double msSaida = msDesde(inicio);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Imagem " << nome << " (" << img.largura << "x" << img.altura << ", modo "
              << op.modo << ", vizinhanca " << op.vizinhanca << "): " << parametros << "\n";
    std::cout << "Regioes: " << regioes << " | segmentacao: " << msSegmentacao
              << " ms | grafo: " << msGrafo << " ms | preproc: " << msPreproc << " ms\n";
    std::cout << "Saidas em: "
              << std::filesystem::path(
                     caminhoSaida(op.saida, nome, "arborescencia", cinza, parametros, "x"))
                     .parent_path()
                     .generic_string()
              << "\n";

    if (!op.metricas.empty()) {
        Medicao m;
        m.imagem = nome;
        m.metodo = "arborescencia";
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
