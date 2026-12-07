#include "app/Saidas.hpp"
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace {
// Maior texto aceito para um número no nome das saídas.
constexpr std::size_t maxCaracteresNumero = 20;

// Parâmetros e tipo formam o nome do arquivo e não podem criar pastas nem ambiguidade.
void validarTermo(const std::string& valor, const std::string& nome) {
    if (valor.empty() || valor.find_first_of("_/\\") != std::string::npos) {
        throw std::invalid_argument(nome + " invalido no nome de saida: \"" + valor +
                                    "\" (nao pode ser vazio nem conter '_', '/' ou '\\')");
    }
}
}  // namespace

std::string textoNumero(double valor) {
    if (!std::isfinite(valor)) {
        throw std::invalid_argument("numero nao finito no nome de saida");
    }
    std::ostringstream fluxo;
    fluxo.imbue(std::locale::classic());
    fluxo << std::fixed << std::setprecision(6) << valor;
    std::string texto = fluxo.str();
    // std::fixed sempre escreve o ponto e 6 casas: tira os zeros finais e o ponto que sobrar.
    texto.erase(texto.find_last_not_of('0') + 1);
    if (texto.back() == '.') {
        texto.pop_back();
    }
    return texto == "-0" ? "0" : texto;
}

std::string numeroNoNome(const std::string& parametro, double valor) {
    const std::string texto = textoNumero(valor);
    if (texto.size() > maxCaracteresNumero || std::stod(texto) != valor) {
        // Menor precisão que reproduz o valor, para a mensagem mostrar o número digitado.
        std::string lido;
        for (int precisao = 1; precisao <= 17; ++precisao) {
            std::ostringstream fluxo;
            fluxo.imbue(std::locale::classic());
            fluxo << std::setprecision(precisao) << valor;
            lido = fluxo.str();
            if (std::strtod(lido.c_str(), nullptr) == valor) {
                break;
            }
        }
        throw std::invalid_argument(parametro + " " + lido +
                                    " nao cabe no nome das saidas (use no maximo 6 casas "
                                    "decimais e 20 caracteres)");
    }
    return texto;
}

std::string caminhoSaida(const std::string& pasta, const std::string& imagem,
                         const std::string& metodo, bool cinza, const std::string& parametros,
                         const std::string& tipo) {
    validarTermo(parametros, "parametros");
    validarTermo(tipo, "tipo");
    return (std::filesystem::path(pasta) / imagem / metodo / (cinza ? "cinza" : "cor") /
            (parametros + "_" + tipo + ".png"))
        .generic_string();
}
std::string campoCsv(const std::string& valor) {
    std::string texto = "\"";
    for (char c : valor) {
        if (c == '\"')
            texto += '\"';
        texto += c;
    }
    return texto + '\"';
}

void acrescentarCsv(const std::string& arquivoCsv, const std::string& cabecalho,
                    const std::string& linhas) {
    const std::filesystem::path caminho(arquivoCsv);
    if (caminho.has_parent_path()) {
        std::filesystem::create_directories(caminho.parent_path());
    }
    // Sem tamanho legível (arquivo ausente, pasta, dispositivo): escreve o cabeçalho; se o
    // caminho não puder ser aberto, o erro aparece logo abaixo.
    std::error_code erro;
    const auto tamanho = std::filesystem::file_size(caminho, erro);
    const bool escreverCabecalho = erro || tamanho == 0;

    // Num arquivo que já tem linhas, o cabeçalho tem de ser o mesmo, para não misturar colunas
    // (por exemplo, --curva e --metricas apontando para o mesmo arquivo).
    if (!escreverCabecalho) {
        std::ifstream existente(caminho);
        std::string primeira;
        std::getline(existente, primeira);
        if (!primeira.empty() && primeira.back() == '\r') {
            primeira.pop_back();
        }
        if (primeira != cabecalho) {
            throw std::runtime_error("o CSV " + arquivoCsv + " tem outras colunas: \"" + primeira +
                                     "\"");
        }
    }

    std::ofstream arquivo(caminho, std::ios::app);
    if (!arquivo) {
        throw std::runtime_error("nao foi possivel abrir o CSV: " + arquivoCsv);
    }
    if (escreverCabecalho) {
        arquivo << cabecalho << '\n';
    }
    arquivo << linhas;
    // Disco cheio ou sem permissão só aparecem ao descarregar o buffer e fechar o arquivo.
    arquivo.flush();
    arquivo.close();
    if (arquivo.fail()) {
        throw std::runtime_error("erro ao gravar o CSV: " + arquivoCsv);
    }
}

void registrarMedicao(const std::string& arquivoCsv, const Medicao& m) {
    // Tempos em ms com 3 casas fixas, sem notação científica.
    std::ostringstream linha;
    linha.imbue(std::locale::classic());
    linha << campoCsv(m.imagem) << ',' << m.largura << ',' << m.altura << ',' << campoCsv(m.metodo)
          << ',' << campoCsv(m.modo) << ',' << campoCsv(m.parametros) << ',' << m.vizinhanca << ','
          << m.regioes << std::fixed << std::setprecision(3) << ',' << m.msLeitura << ','
          << m.msPreproc << ',' << m.msGrafo << ',' << m.msSegmentacao << ',' << m.msSaida << '\n';
    acrescentarCsv(arquivoCsv,
                   "imagem,largura,altura,metodo,modo,parametros,vizinhanca,regioes,"
                   "ms_leitura,ms_preproc,ms_grafo,ms_segmentacao,ms_saida",
                   linha.str());
}
