#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "imagem/Imagem.hpp"
#include "stb_image_write.h"
#include "verifica.hpp"

namespace {
void testeLuminancia() {
    Imagem img;
    img.largura = 1;
    img.altura = 1;
    img.canais = 3;
    img.dados = {255, 128, 0};  // laranja

    const Imagem cinza = img.emCinza();
    VERIFICA_IGUAL(cinza.canais, 1);
    VERIFICA_IGUAL(cinza.largura, 1);
    // 0,299*255 + 0,587*128 + 0,114*0 = 151,38
    VERIFICA_IGUAL(static_cast<int>(cinza.valor(0, 0, 0)), 151);
}

// Luminâncias exatas terminadas em ,5 arredondam sempre para cima. Em double,
// 0,587*36 + 0,114*12 dá 22,4999... e 0,299*5 + 0,587*17 + 0,114*9 dá 12,4999...
void testeLuminanciaEmpates() {
    Imagem img;
    img.largura = 3;
    img.altura = 1;
    img.canais = 3;
    img.dados = {0, 0, 250, 0, 36, 12, 5, 17, 9};  // 28,5; 22,5; 12,5

    const Imagem cinza = img.emCinza();
    VERIFICA_IGUAL(static_cast<int>(cinza.valor(0, 0, 0)), 29);
    VERIFICA_IGUAL(static_cast<int>(cinza.valor(1, 0, 0)), 23);
    VERIFICA_IGUAL(static_cast<int>(cinza.valor(2, 0, 0)), 13);
}

void testeValorEDefinir() {
    Imagem img;
    img.largura = 2;
    img.altura = 2;
    img.canais = 3;
    img.dados.assign(2 * 2 * 3, 0);

    img.definir(1, 1, 2, 200);
    VERIFICA_IGUAL(static_cast<int>(img.valor(1, 1, 2)), 200);
    VERIFICA_IGUAL(static_cast<int>(img.valor(1, 1, 1)), 0);
    VERIFICA_IGUAL(static_cast<int>(img.dados[(1 * 2 + 1) * 3 + 2]), 200);
}

void testarSalvarECarregar() {
    Imagem img;
    img.largura = 3;
    img.altura = 2;
    img.canais = 3;
    for (int i = 0; i < 3 * 2 * 3; i++) {
        img.dados.push_back(static_cast<std::uint8_t>(i * 10));
    }

    const std::string caminho = "build/tmp_teste/imagem.png";
    VERIFICA(img.salvar(caminho));

    const auto lida = Imagem::carregar(caminho);
    VERIFICA(lida.has_value());
    if (lida) {
        VERIFICA_IGUAL(lida->largura, 3);
        VERIFICA_IGUAL(lida->altura, 2);
        VERIFICA_IGUAL(lida->canais, 3);
        VERIFICA(lida->dados == img.dados);
    }
    std::filesystem::remove_all("build/tmp_teste");
}

void testeSalvarRecusaDadosIncoerentes() {
    Imagem img;
    img.largura = 2;
    img.altura = 2;
    img.canais = 3;
    const std::string caminho = "build/tmp_teste/incoerente.png";

    img.dados.assign(2 * 2 * 3 - 1, 0);  // falta um byte
    VERIFICA(!img.salvar(caminho));
    img.dados.assign(2 * 2 * 3 + 1, 0);  // sobra um byte
    VERIFICA(!img.salvar(caminho));
    VERIFICA(!std::filesystem::exists(caminho));
    std::filesystem::remove_all("build/tmp_teste");
}

void testeSalvarFalhaNaGravacao() {
    Imagem img;
    img.largura = 2;
    img.altura = 1;
    img.canais = 1;
    img.dados = {0, 255};

    std::filesystem::create_directories("build/tmp_teste");
    std::ofstream("build/tmp_teste/arquivo") << "texto";
    // a pasta-pai é um arquivo: create_directories falha
    VERIFICA(!img.salvar("build/tmp_teste/arquivo/imagem.png"));
    // o destino é uma pasta: a abertura falha
    VERIFICA(!img.salvar("build/tmp_teste"));
    std::filesystem::remove_all("build/tmp_teste");

    // /dev/full (Linux) aceita a abertura e recusa a escrita, como um disco cheio
    if (std::filesystem::exists("/dev/full")) {
        VERIFICA(!img.salvar("/dev/full"));
    }
}

void testeRgbaViraTresCanais() {
    const std::vector<std::uint8_t> rgba = {10, 20, 30, 255, 40, 50, 60, 128};
    std::filesystem::create_directories("build/tmp_teste");
    const std::string caminho = "build/tmp_teste/rgba.png";
    VERIFICA(stbi_write_png(caminho.c_str(), 2, 1, 4, rgba.data(), 2 * 4) != 0);

    const auto lida = Imagem::carregar(caminho);
    VERIFICA(lida.has_value());
    if (lida) {
        VERIFICA_IGUAL(lida->canais, 3);
        VERIFICA_IGUAL(static_cast<int>(lida->valor(1, 0, 0)), 40);
        VERIFICA_IGUAL(static_cast<int>(lida->valor(1, 0, 2)), 60);
    }
    std::filesystem::remove_all("build/tmp_teste");
}
}  // namespace

int main() {
    testeLuminancia();
    testeLuminanciaEmpates();
    testeValorEDefinir();
    testarSalvarECarregar();
    testeSalvarRecusaDadosIncoerentes();
    testeSalvarFalhaNaGravacao();
    testeRgbaViraTresCanais();
    return resultadoVerifica();
}
