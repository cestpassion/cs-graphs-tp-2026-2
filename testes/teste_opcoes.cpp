#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "verifica.hpp"

namespace {

std::optional<Opcoes> analisarOpcoes(std::vector<std::string> argumentos, std::string& erro) {
    std::vector<char*> argv;
    argv.reserve(argumentos.size());
    for (std::string& argumento : argumentos) {
        argv.push_back(argumento.data());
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

void testeSaidasSeparadasPorFuncaoDeCusto() {
    const std::string pastaSaida = "saida";
    const std::string imagem = "imagem_12345";
    const std::string parametros = "sementes_67890_v8";

    const std::string regioesMax =
        caminhoSaida(pastaSaida, imagem, "ift", false, parametros + "_fmax", "regioes");
    const std::string regioesSoma =
        caminhoSaida(pastaSaida, imagem, "ift", false, parametros + "_fsum", "regioes");
    const std::string custosMax =
        caminhoSaida(pastaSaida, imagem, "ift", false, parametros + "_fmax", "custo");
    const std::string custosSoma =
        caminhoSaida(pastaSaida, imagem, "ift", false, parametros + "_fsum", "custo");

    VERIFICA(regioesMax != regioesSoma);
    VERIFICA(custosMax != custosSoma);
}

}  // namespace

int main() {
    testeOpcaoCustoIFT();
    testeSaidasSeparadasPorFuncaoDeCusto();
    return resultadoVerifica();
}
