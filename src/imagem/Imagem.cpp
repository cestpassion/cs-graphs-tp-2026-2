#include "imagem/Imagem.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// o indice indica a posição de um valor dentro do vetor de dados
namespace {
// pega número do pixel, vai na posição de início, e escolhe canal
std::size_t indice(const Imagem& img, int x, int y, int c) {
    return (static_cast<std::size_t>(y) * img.largura + x) * img.canais + c;
}

// Callback de stbi_write_png_to_func: acrescenta os bytes recebidos ao std::vector<char>
// apontado por contexto.
void acrescentarBytes(void* contexto, void* bytes, int tamanho) {
    auto& buffer = *static_cast<std::vector<char>*>(contexto);
    const char* inicio = static_cast<const char*>(bytes);
    buffer.insert(buffer.end(), inicio, inicio + tamanho);
}
}  // namespace

// devolve imagem
std::optional<Imagem> Imagem::carregar(const std::string& caminho) {
    int w = 0, h = 0, canaisOriginais = 0;

    // consulta o arquivo para decidir entre 1 e 3 canais
    if (!stbi_info(caminho.c_str(), &w, &h, &canaisOriginais)) {
        return std::nullopt;  // se não existe, dá erro
    }

    // 1 ou 2 canais, viram 1 e os demais viram 3
    const int desired_channels = (canaisOriginais <= 2) ? 1 : 3;

    // carrega os pixels convertidos para canais
    unsigned char* pixels = stbi_load(caminho.c_str(), &w, &h, &canaisOriginais, desired_channels);
    if (pixels == nullptr) {
        return std::nullopt;  // caso de falha
    }

    Imagem img;
    img.largura = w;
    img.altura = h;
    img.canais = desired_channels;
    // copia bytes stb para dados
    img.dados.assign(pixels, pixels + static_cast<std::size_t>(w) * h * desired_channels);
    stbi_image_free(pixels);

    return img;
}

bool Imagem::salvar(const std::string& caminho) const {
    // recusa dimensões inválidas e dados incoerentes com elas (a stb leria fora do vetor)
    if (largura <= 0 || altura <= 0 || (canais != 1 && canais != 3) ||
        dados.size() != static_cast<std::size_t>(largura) * altura * canais) {
        return false;
    }

    const std::filesystem::path destino(caminho);
    if (destino.has_parent_path()) {
        std::error_code erro;
        std::filesystem::create_directories(destino.parent_path(), erro);
        if (erro) {
            return false;
        }
    }

    // codifica o PNG em memória: stbi_write_png ignora as falhas de fwrite e fclose
    std::vector<char> png;
    if (stbi_write_png_to_func(acrescentarBytes, &png, largura, altura, canais, dados.data(),
                               largura * canais) == 0) {
        return false;
    }

    std::ofstream arquivo(destino, std::ios::binary);
    if (!arquivo) {
        return false;
    }
    arquivo.write(png.data(), static_cast<std::streamsize>(png.size()));
    arquivo.close();  // descarrega o buffer: falta de espaço em disco pode aparecer só aqui
    return !arquivo.fail();
}

// converte imagem colorida em tons de cinza
Imagem Imagem::emCinza() const {
    if (canais == 1) {  // se já é cinza retorna ele mesmo
        return *this;
    }

    Imagem cinza;
    cinza.largura = largura;
    cinza.altura = altura;
    cinza.canais = 1;
    // cria imagem com 1 canal
    cinza.dados.resize(static_cast<std::size_t>(largura) * altura);

    for (int y = 0; y < altura; ++y) {  // percorre cada pixel
        for (int x = 0; x < largura; ++x) {
            // fórmula da luminância
            const double lum =
                0.299 * valor(x, y, 0) + 0.587 * valor(x, y, 1) + 0.114 * valor(x, y, 2);
            // grava luminância como pixel em cinza
            cinza.dados[static_cast<std::size_t>(y) * largura + x] =
                static_cast<std::uint8_t>(std::lround(lum));
        }
    }
    return cinza;
}

// devolve valores
std::uint8_t Imagem::valor(int x, int y, int c) const {
    // confere se x, y e c existem na imagem
    assert(x >= 0 && x < largura);
    assert(y >= 0 && y < altura);
    assert(c >= 0 && c < canais);
    // retorna pixel
    return dados[indice(*this, x, y, c)];
}

// grava um valor
void Imagem::definir(int x, int y, int c, std::uint8_t v) {
    // confere se x, y e c existem na imagem
    assert(x >= 0 && x < largura);
    assert(y >= 0 && y < altura);
    assert(c >= 0 && c < canais);
    // coloca v em dados
    dados[indice(*this, x, y, c)] = v;
}
