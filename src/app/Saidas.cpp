#include "app/Saidas.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

namespace {
std::string campoCsv(const std::string& valor) {
    std::string texto = "\"";
    for (char c : valor) {
        if (c == '\"')
            texto += '\"';
        texto += c;
    }
    return texto + '\"';
}
}  // namespace
std::string caminhoSaida(const std::string& pasta, const std::string& imagem,
                         const std::string& metodo, bool cinza, const std::string& parametros,
                         const std::string& tipo) {
    return (std::filesystem::path(pasta) / imagem / metodo / (cinza ? "cinza" : "cor") /
            (parametros + "_" + tipo + ".png"))
        .generic_string();
}
void registrarMedicao(const std::string& arquivoCsv, const Medicao& m) {
    const std::filesystem::path caminho(arquivoCsv);
    if (caminho.has_parent_path())
        std::filesystem::create_directories(caminho.parent_path());
    bool cabecalho = !std::filesystem::exists(caminho) || std::filesystem::file_size(caminho) == 0;
    std::ofstream arquivo(caminho, std::ios::app);
    arquivo.imbue(std::locale::classic());
    if (!arquivo)
        throw std::runtime_error("nao foi possivel abrir o CSV de metricas");
    if (cabecalho)
        arquivo << "imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,ms_leitura,ms_"
                   "preproc,ms_grafo,ms_segmentacao,ms_saida\n";
    arquivo << campoCsv(m.imagem) << ',' << m.largura << ',' << m.altura << ','
            << campoCsv(m.metodo) << ',' << campoCsv(m.modo) << ',' << campoCsv(m.parametros) << ','
            << m.vizinhanca << ',' << m.regioes << ',' << std::setprecision(12) << m.msLeitura
            << ',' << m.msPreproc << ',' << m.msGrafo << ',' << m.msSegmentacao << ',' << m.msSaida
            << '\n';
    if (!arquivo)
        throw std::runtime_error("erro ao gravar metricas");
}
