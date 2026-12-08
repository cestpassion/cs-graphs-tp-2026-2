#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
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

template <typename F>
bool lancaErro(F f) {
    try {
        f();
    } catch (const std::runtime_error&) {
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

void testeGaussianaIdentidade() {
    // Imagem NÃO constante: σ ≤ 0 devolve uma cópia exata; σ > 0 altera os valores.
    Imagem img{5, 4, 3, std::vector<std::uint8_t>(5 * 4 * 3)};
    for (std::size_t i = 0; i < img.dados.size(); ++i) {
        img.dados[i] = static_cast<std::uint8_t>((i * 37 + 11) % 256);
    }
    const Imagem copia = suavizacaoGaussiana(img, 0);
    VERIFICA(copia.dados == img.dados);
    VERIFICA_IGUAL(copia.canais, 3);
    VERIFICA(suavizacaoGaussiana(img, -1).dados == img.dados);
    VERIFICA(suavizacaoGaussiana(img, 0.8).dados != img.dados);
    VERIFICA(
        lancaInvalido([&] { suavizacaoGaussiana(img, std::numeric_limits<double>::quiet_NaN()); }));
    VERIFICA(
        lancaInvalido([&] { suavizacaoGaussiana(img, std::numeric_limits<double>::infinity()); }));
    VERIFICA(lancaInvalido([&] { suavizacaoGaussiana(img, 1e4); }));
}

// Valor de cinza do pixel i (os 3 canais têm de ser iguais; -1 se não forem).
int cinzaDoPixel(const Imagem& img, int i) {
    const int x = i % img.largura, y = i / img.largura;
    const int v = img.valor(x, y, 0);
    return img.valor(x, y, 1) == v && img.valor(x, y, 2) == v ? v : -1;
}

void testeEmRgb() {
    // Cinza: o valor é repetido nos 3 canais; RGB: cópia; canais inválidos: exceção.
    const Imagem cinza{3, 1, 1, {0, 128, 255}};
    const Imagem rgb = emRgb(cinza);
    VERIFICA_IGUAL(rgb.canais, 3);
    VERIFICA_IGUAL(cinzaDoPixel(rgb, 0), 0);
    VERIFICA_IGUAL(cinzaDoPixel(rgb, 1), 128);
    VERIFICA_IGUAL(cinzaDoPixel(rgb, 2), 255);
    const Imagem cor{2, 1, 3, {1, 2, 3, 4, 5, 6}};
    VERIFICA(emRgb(cor).dados == cor.dados);
    VERIFICA(lancaInvalido([] { emRgb(Imagem{1, 1, 2, {0, 0}}); }));
}

void testeMapaEmCinza() {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    // Finitos normalizados por mín..máx dos finitos; +inf branco; −inf e NaN pretos.
    const Imagem m = mapaEmCinza({1, 2, 1.5, inf, -inf, nan}, 3, 2);
    VERIFICA_IGUAL(m.canais, 3);
    VERIFICA_IGUAL(m.dados.size(), static_cast<std::size_t>(3 * 2 * 3));
    const int esperado[] = {0, 255, 128, 255, 0, 0};
    for (int i = 0; i < 6; ++i) {
        VERIFICA_IGUAL(cinzaDoPixel(m, i), esperado[i]);
    }
    // Constante: sem divisão por zero, tudo em 0; +inf continua branco.
    const Imagem constante = mapaEmCinza({3, 3, inf}, 3, 1);
    VERIFICA_IGUAL(cinzaDoPixel(constante, 0), 0);
    VERIFICA_IGUAL(cinzaDoPixel(constante, 1), 0);
    VERIFICA_IGUAL(cinzaDoPixel(constante, 2), 255);
    // Amplitude que estoura em double (1e308 − (−1e308) = inf).
    const Imagem extremos = mapaEmCinza({-1e308, 1e308, 0}, 3, 1);
    VERIFICA_IGUAL(cinzaDoPixel(extremos, 0), 0);
    VERIFICA_IGUAL(cinzaDoPixel(extremos, 1), 255);
    VERIFICA_IGUAL(cinzaDoPixel(extremos, 2), 128);
    // Nenhum valor finito.
    const Imagem naoFinitos = mapaEmCinza({inf, nan}, 2, 1);
    VERIFICA_IGUAL(cinzaDoPixel(naoFinitos, 0), 255);
    VERIFICA_IGUAL(cinzaDoPixel(naoFinitos, 1), 0);
}

std::array<int, 3> corDoPixel(const Imagem& img, int x, int y) {
    return {img.valor(x, y, 0), img.valor(x, y, 1), img.valor(x, y, 2)};
}

double distanciaRgb(const std::array<int, 3>& a, const std::array<int, 3>& b) {
    double soma = 0;
    for (int c = 0; c < 3; ++c) {
        soma += static_cast<double>(a[c] - b[c]) * (a[c] - b[c]);
    }
    return std::sqrt(soma);
}

void testeCoresDistintas() {
    // Rótulos 0..9: cores duas a duas distintas e afastadas em RGB.
    Rotulos r(10);
    std::iota(r.begin(), r.end(), 0);
    const Imagem cores = coresAleatorias(r, 10, 1);
    VERIFICA_IGUAL(cores.canais, 3);
    double menor = std::numeric_limits<double>::infinity();
    for (int i = 0; i < 10; ++i) {
        for (int j = i + 1; j < 10; ++j) {
            const double d = distanciaRgb(corDoPixel(cores, i, 0), corDoPixel(cores, j, 0));
            VERIFICA(d > 0);
            menor = std::min(menor, d);
        }
    }
    VERIFICA(menor >= 40);
    // Determinístico para a mesma semente; outra semente muda as cores.
    VERIFICA(coresAleatorias(r, 10, 1).dados == cores.dados);
    VERIFICA(coresAleatorias(r, 10, 1, 7).dados != cores.dados);

    // Sementes de rótulos 0, 1 e 4, em quadrados que não se sobrepõem.
    const Imagem fundo{9, 1, 3, std::vector<std::uint8_t>(27, 0)};
    const Imagem s = desenharSementes(fundo, {{1, 0, 0}, {4, 0, 1}, {7, 0, 4}});
    const auto c0 = corDoPixel(s, 1, 0), c1 = corDoPixel(s, 4, 0), c4 = corDoPixel(s, 7, 0);
    VERIFICA(distanciaRgb(c0, c1) >= 40);
    VERIFICA(distanciaRgb(c0, c4) >= 40);
    VERIFICA(distanciaRgb(c1, c4) >= 40);
}

// Marcadores proporcionais à imagem: disco com a cor do rótulo e contorno contrastante.
void testeMarcadoresDasSementes() {
    VERIFICA_IGUAL(raioDasSementes(9, 1), 2);
    VERIFICA_IGUAL(raioDasSementes(512, 512), 5);
    VERIFICA_IGUAL(raioDasSementes(1000, 300), 3);

    const Imagem fundo{512, 512, 1, std::vector<std::uint8_t>(512 * 512, 128)};
    const Imagem s = desenharSementes(fundo, {{100, 200, 3}});
    const std::array<int, 3> cinza{128, 128, 128};
    const auto cor = corDoPixel(s, 100, 200);
    VERIFICA(cor != cinza);
    // Dentro do disco de raio 5 (inclusive a borda, 3² + 4² = 5²): a cor do rótulo.
    for (const auto& [x, y] : {std::array<int, 2>{105, 200}, {95, 200}, {100, 195}, {103, 204}})
        VERIFICA(corDoPixel(s, x, y) == cor);
    // Anel de 1 pixel logo fora do disco: preto ou branco, diferente da cor do rótulo.
    for (const auto& [x, y] : {std::array<int, 2>{106, 200}, {100, 194}, {104, 204}}) {
        const auto anel = corDoPixel(s, x, y);
        VERIFICA(anel == (std::array<int, 3>{0, 0, 0}) ||
                 anel == (std::array<int, 3>{255, 255, 255}));
        VERIFICA(anel != cor);
    }
    // Fora do marcador a imagem não muda.
    VERIFICA(corDoPixel(s, 107, 200) == cinza);
    VERIFICA(corDoPixel(s, 0, 0) == cinza);

    // Marcadores sobrepostos: sementes vizinhas de rótulos diferentes. O disco de uma cobre o
    // pixel da outra, mas cada pixel-semente fica com a cor do próprio rótulo.
    const auto corSozinha = [&](int x, int y, int rotulo) {
        return corDoPixel(desenharSementes(fundo, {{x, y, rotulo}}), x, y);
    };
    const Imagem vizinhas = desenharSementes(fundo, {{300, 300, 1}, {301, 300, 2}});
    VERIFICA(corSozinha(300, 300, 1) != corSozinha(301, 300, 2));
    VERIFICA(corDoPixel(vizinhas, 300, 300) == corSozinha(300, 300, 1));
    VERIFICA(corDoPixel(vizinhas, 301, 300) == corSozinha(301, 300, 2));
    // A ordem das sementes no vetor não muda a cor dos pixels-semente.
    const Imagem invertidas = desenharSementes(fundo, {{301, 300, 2}, {300, 300, 1}});
    VERIFICA(corDoPixel(invertidas, 300, 300) == corSozinha(300, 300, 1));
    VERIFICA(corDoPixel(invertidas, 301, 300) == corSozinha(301, 300, 2));
}

void testeMedicao() {
    const auto caminho = std::filesystem::path("build") / "teste_metricas.csv";
    std::filesystem::remove(caminho);
    Medicao med{"a,b", "fh", "cor", "k300", 3, 3, 8, 2, 1, 2, 3, 4, 5};
    registrarMedicao(caminho.string(), med);
    registrarMedicao(caminho.string(), med);
    // Tempos muito pequenos ou grandes continuam em notação fixa.
    med.msLeitura = 1e-7;
    med.msSegmentacao = 12345678.9;
    registrarMedicao(caminho.string(), med);
    std::ifstream arquivo(caminho);
    std::string cabecalho, linha, linha2, linha3;
    std::getline(arquivo, cabecalho);
    std::getline(arquivo, linha);
    std::getline(arquivo, linha2);
    std::getline(arquivo, linha3);
    VERIFICA_IGUAL(cabecalho, std::string("imagem,largura,altura,metodo,modo,parametros,"
                                          "vizinhanca,regioes,ms_leitura,ms_preproc,ms_grafo,"
                                          "ms_segmentacao,ms_saida"));
    VERIFICA_IGUAL(
        linha,
        std::string("\"a,b\",3,3,\"fh\",\"cor\",\"k300\",8,2,1.000,2.000,3.000,4.000,5.000"));
    VERIFICA(linha == linha2);
    VERIFICA_IGUAL(
        linha3,
        std::string(
            "\"a,b\",3,3,\"fh\",\"cor\",\"k300\",8,2,0.000,2.000,3.000,12345678.900,5.000"));
    arquivo.close();
    std::filesystem::remove(caminho);

    // Falha de abertura: o caminho é uma pasta.
    const auto pasta = std::filesystem::path("build") / "teste_metricas_pasta";
    std::filesystem::create_directories(pasta);
    VERIFICA(lancaErro([&] { registrarMedicao(pasta.string(), med); }));
    std::filesystem::remove(pasta);
#ifdef __linux__
    // Falha de escrita: /dev/full abre, mas toda gravação falha por falta de espaço.
    if (std::filesystem::exists("/dev/full")) {
        VERIFICA(lancaErro([&] { registrarMedicao("/dev/full", med); }));
    }
#endif
}

}  // namespace

int main() {
    testeTextoNumero();
    testeCaminhoSaida();
    testeGaussianaIdentidade();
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
    testeEmRgb();
    testeMapaEmCinza();
    testeCoresDistintas();
    testeMarcadoresDasSementes();
    auto sementes = desenharSementes(img, {{0, 0, 1}});
    VERIFICA_IGUAL(sementes.canais, 3);
    VERIFICA(sementes.valor(0, 0, 0) != 42 || sementes.valor(0, 0, 1) != 42);
    VERIFICA(caminhoSaida("resultados", "img", "fh", true, "k300", "media") !=
             caminhoSaida("resultados", "img", "fh", false, "k300", "media"));
    testeMedicao();
    return resultadoVerifica();
}
