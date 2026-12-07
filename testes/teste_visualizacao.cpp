#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include "app/Saidas.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "verifica.hpp"

namespace {

template <typename F>
bool lancaInvalido(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testeTextoNumero() {
    VERIFICA_IGUAL(textoNumero(300), std::string("300"));
    VERIFICA_IGUAL(textoNumero(0.8), std::string("0.8"));
    VERIFICA_IGUAL(textoNumero(1e9), std::string("1000000000"));
    VERIFICA_IGUAL(textoNumero(2.5), std::string("2.5"));
    VERIFICA_IGUAL(textoNumero(0), std::string("0"));
    VERIFICA_IGUAL(textoNumero(-0.0), std::string("0"));
    VERIFICA_IGUAL(textoNumero(0.1 + 0.2), std::string("0.3"));
    VERIFICA_IGUAL(textoNumero(1.0 / 3), std::string("0.333333"));
    VERIFICA(lancaInvalido([] { textoNumero(std::numeric_limits<double>::infinity()); }));
    VERIFICA(lancaInvalido([] { textoNumero(std::numeric_limits<double>::quiet_NaN()); }));
}

void testeCaminhoSaida() {
    VERIFICA_IGUAL(
        caminhoSaida("resultados", "flor", "fh", false, "k300-min20-s0.8-canais-v8", "regioes"),
        std::string("resultados/flor/fh/cor/k300-min20-s0.8-canais-v8_regioes.png"));
    VERIFICA_IGUAL(
        caminhoSaida("resultados", "formas_ruido", "cousty", true, "lambda40-v8", "contornos"),
        std::string("resultados/formas_ruido/cousty/cinza/lambda40-v8_contornos.png"));
    for (const char* ruim : {"", "k300_min20", "k300/min20", "k300\\min20"}) {
        VERIFICA(lancaInvalido(
            [&] { caminhoSaida("resultados", "flor", "fh", false, ruim, "regioes"); }));
        VERIFICA(
            lancaInvalido([&] { caminhoSaida("resultados", "flor", "fh", false, "k300", ruim); }));
    }
}

}  // namespace

int main() {
    testeTextoNumero();
    testeCaminhoSaida();
    Imagem img{3, 3, 1, std::vector<std::uint8_t>(9, 42)};
    VERIFICA(suavizacaoGaussiana(img, 0).dados == img.dados);
    VERIFICA(suavizacaoGaussiana(img, 0.8).dados == img.dados);
    auto ruido = img;
    ruido.definir(1, 1, 0, 255);
    VERIFICA_IGUAL(filtroMediana3x3(ruido).valor(1, 1, 0), 42);
    auto g = suavizacaoGaussiana(ruido, 0.8);
    VERIFICA(g.valor(1, 1, 0) < 255 && g.valor(1, 1, 0) > 42 && g.valor(1, 0, 0) > 42);
    Rotulos r{7, 7, 3, 7, 7, 3, 7, 7, 3};
    VERIFICA((compactarRotulos(r) == Rotulos{0, 0, 1, 0, 0, 1, 0, 0, 1}));
    VERIFICA_IGUAL(contarRegioes(r), 2);
    auto bordas = contornos(r, img);
    VERIFICA_IGUAL(bordas.canais, 3);
    for (int y = 0; y < 3; ++y) {
        VERIFICA_IGUAL(bordas.valor(1, y, 0), 255);
        VERIFICA_IGUAL(bordas.valor(0, y, 0), 42);
        VERIFICA_IGUAL(bordas.valor(2, y, 0), 42);
    }
    auto media = corMedia(r, img);
    VERIFICA_IGUAL(media.canais, 3);
    for (auto v : media.dados)
        VERIFICA_IGUAL(v, 42);
    auto a = coresAleatorias(r, 3, 3);
    auto b = coresAleatorias(r, 3, 3);
    VERIFICA(a.dados == b.dados);
    VERIFICA_IGUAL(a.canais, 3);
    auto m = mapaEmCinza({1, 2, std::numeric_limits<double>::infinity()}, 3, 1);
    VERIFICA_IGUAL(m.valor(0, 0, 0), 0);
    VERIFICA_IGUAL(m.valor(1, 0, 0), 255);
    VERIFICA_IGUAL(m.valor(2, 0, 0), 0);
    auto constante = mapaEmCinza({3, 3}, 2, 1);
    VERIFICA_IGUAL(constante.valor(0, 0, 0), 0);
    auto sementes = desenharSementes(img, {{0, 0, 1}});
    VERIFICA_IGUAL(sementes.canais, 3);
    VERIFICA(sementes.valor(0, 0, 0) != 42 || sementes.valor(0, 0, 1) != 42);
    VERIFICA(caminhoSaida("resultados", "img", "fh", true, "k300", "media") !=
             caminhoSaida("resultados", "img", "fh", false, "k300", "media"));
    const auto caminho = std::filesystem::path("build") / "teste_metricas.csv";
    std::filesystem::remove(caminho);
    Medicao med{"a,b", "fh", "cor", "k300", 3, 3, 8, 2, 1, 2, 3, 4, 5};
    registrarMedicao(caminho.string(), med);
    registrarMedicao(caminho.string(), med);
    std::ifstream arquivo(caminho);
    std::string cabecalho, linha, linha2;
    std::getline(arquivo, cabecalho);
    std::getline(arquivo, linha);
    std::getline(arquivo, linha2);
    VERIFICA(cabecalho.find("ms_segmentacao") != std::string::npos);
    VERIFICA(linha.find("\"a,b\"") == 0);
    VERIFICA(linha == linha2);
    arquivo.close();
    std::filesystem::remove(caminho);
    return resultadoVerifica();
}
