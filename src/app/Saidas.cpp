#include "app/Saidas.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

namespace {
std::string csv(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '\"')
            out += '\"';
        out += c;
    }
    return out + '\"';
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
    std::filesystem::path p(arquivoCsv);
    if (p.has_parent_path())
        std::filesystem::create_directories(p.parent_path());
    bool cabecalho = !std::filesystem::exists(p) || std::filesystem::file_size(p) == 0;
    std::ofstream f(p, std::ios::app);
    f.imbue(std::locale::classic());
    if (!f)
        throw std::runtime_error("nao foi possivel abrir o CSV de metricas");
    if (cabecalho)
        f << "imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,ms_leitura,ms_"
             "preproc,ms_grafo,ms_segmentacao,ms_saida\n";
    f << csv(m.imagem) << ',' << m.largura << ',' << m.altura << ',' << csv(m.metodo) << ','
      << csv(m.modo) << ',' << csv(m.parametros) << ',' << m.vizinhanca << ',' << m.regioes << ','
      << std::setprecision(12) << m.msLeitura << ',' << m.msPreproc << ',' << m.msGrafo << ','
      << m.msSegmentacao << ',' << m.msSaida << '\n';
    if (!f)
        throw std::runtime_error("erro ao gravar metricas");
}
