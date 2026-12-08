#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "app/Opcoes.hpp"
#include "verifica.hpp"

namespace {

std::optional<Opcoes> analisarOpcoes(const std::vector<std::string>& argumentos,
                                     std::string& erro) {
    std::vector<const char*> argv;
    argv.reserve(argumentos.size());
    for (const std::string& argumento : argumentos) {
        argv.push_back(argumento.c_str());
    }
    return interpretarOpcoes(static_cast<int>(argv.size()), argv.data(), erro);
}

void testeOpcaoCustoIFT() {
    const std::filesystem::path pasta = "build/tmp_teste_opcoes";
    const std::filesystem::path arquivoExistente = pasta / "arquivo_existente";
    std::filesystem::create_directories(pasta);
    {
        std::ofstream arquivo(arquivoExistente, std::ios::binary);
        arquivo << "fixture";
    }

    std::string erro;
    const auto padrao = analisarOpcoes({"grafoseg", "ift", arquivoExistente.string()}, erro);
    VERIFICA(padrao.has_value());
    VERIFICA(erro.empty());
    if (padrao) {
        VERIFICA_IGUAL(padrao->custoIFT, "max");
    }

    const auto maximo =
        analisarOpcoes({"grafoseg", "ift", arquivoExistente.string(), "--custo", "max"}, erro);
    VERIFICA(maximo.has_value());
    if (maximo) {
        VERIFICA_IGUAL(maximo->custoIFT, "max");
    }

    const auto soma =
        analisarOpcoes({"grafoseg", "ift", arquivoExistente.string(), "--custo", "soma"}, erro);
    VERIFICA(soma.has_value());
    if (soma) {
        VERIFICA_IGUAL(soma->custoIFT, "soma");
    }

    const auto invalido =
        analisarOpcoes({"grafoseg", "ift", arquivoExistente.string(), "--custo", "media"}, erro);
    VERIFICA(!invalido.has_value());
    VERIFICA(!erro.empty());

    const auto outroMetodo =
        analisarOpcoes({"grafoseg", "copia", arquivoExistente.string(), "--custo", "soma"}, erro);
    VERIFICA(!outroMetodo.has_value());
    VERIFICA(!erro.empty());

    std::filesystem::remove_all(pasta);
}

// Valores aceitos e recusados das opções da F&H, da vizinhança, do copia, da imagem e das
// sementes.
void testeValidacoes() {
    const std::filesystem::path pasta = "build/tmp_teste_opcoes_validacoes";
    const std::filesystem::path arquivo = pasta / "imagem";
    std::filesystem::create_directories(pasta);
    {
        std::ofstream saida(arquivo, std::ios::binary);
        saida << "fixture";
    }
    const std::string imagem = arquivo.string();

    std::string erro;
    const auto aceito = analisarOpcoes(
        {"grafoseg", "fh", imagem, "--k", "2.5", "--sigma", "0.8", "--vizinhanca", "4"}, erro);
    VERIFICA(aceito.has_value());
    if (aceito) {
        VERIFICA_IGUAL(aceito->k, 2.5);
        VERIFICA_IGUAL(aceito->sigma, 0.8);
        VERIFICA_IGUAL(aceito->vizinhanca, 4);
    }

    VERIFICA(!analisarOpcoes({"grafoseg", "fh", imagem, "--vizinhanca", "04"}, erro));
    VERIFICA(!analisarOpcoes({"grafoseg", "fh", imagem, "--k", "0x10"}, erro));
    VERIFICA(erro.find("--k") != std::string::npos);
    VERIFICA(!analisarOpcoes({"grafoseg", "fh", imagem, "--tam-min", "0"}, erro));
    VERIFICA(erro.find("--tam-min") != std::string::npos);
    VERIFICA(!analisarOpcoes({"grafoseg", "copia", imagem, "--mediana"}, erro));
    VERIFICA(!analisarOpcoes({"grafoseg", "copia", imagem, "--metricas", "m.csv"}, erro));
    VERIFICA(!analisarOpcoes({"grafoseg", "fh", pasta.string()}, erro));
    VERIFICA(erro.find("Nao e um arquivo") != std::string::npos);
    VERIFICA(!analisarOpcoes({"grafoseg", "ift", imagem, "--sementes", pasta.string()}, erro));
    VERIFICA(erro.find("Sementes nao sao um arquivo") != std::string::npos);

    std::filesystem::remove_all(pasta);
}

}  // namespace

int main() {
    testeOpcaoCustoIFT();
    testeValidacoes();
    return resultadoVerifica();
}
