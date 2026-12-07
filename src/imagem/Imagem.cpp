#include "imagem/Imagem.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace {
// Posição do canal c do pixel (x, y) em dados: linha a linha, canais intercalados.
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

std::optional<Imagem> Imagem::carregar(const std::string& caminho) {
    int w = 0, h = 0, canaisOriginais = 0;

    // lê só o cabeçalho, para escolher entre 1 e 3 canais; falha se o arquivo não existe
    // ou não é uma imagem reconhecida
    if (!stbi_info(caminho.c_str(), &w, &h, &canaisOriginais)) {
        return std::nullopt;
    }

    // cinza e cinza com alfa viram 1 canal; RGB e RGBA viram 3 (o alfa é descartado)
    const int canaisLidos = (canaisOriginais <= 2) ? 1 : 3;

    unsigned char* pixels = stbi_load(caminho.c_str(), &w, &h, &canaisOriginais, canaisLidos);
    if (pixels == nullptr) {
        return std::nullopt;
    }

    Imagem img;
    img.largura = w;
    img.altura = h;
    img.canais = canaisLidos;
    img.dados.assign(pixels, pixels + static_cast<std::size_t>(w) * h * canaisLidos);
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
    if (arquivo.fail()) {
        // apaga o PNG truncado; só se for um arquivo regular, para não remover um dispositivo
        // como /dev/full
        std::error_code erro;
        if (std::filesystem::is_regular_file(destino, erro)) {
            std::filesystem::remove(destino, erro);
        }
        return false;
    }
    return true;
}

Imagem Imagem::emCinza() const {
    if (canais == 1) {
        return *this;  // já está em cinza: devolve uma cópia
    }

    Imagem cinza;
    cinza.largura = largura;
    cinza.altura = altura;
    cinza.canais = 1;
    cinza.dados.resize(static_cast<std::size_t>(largura) * altura);

    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < largura; ++x) {
            // luminância 0,299 R + 0,587 G + 0,114 B em milésimos, com aritmética inteira:
            // o + 500 arredonda para o inteiro mais próximo (empates para cima) sem depender
            // do erro de representação do double
            const int milesimos =
                299 * valor(x, y, 0) + 587 * valor(x, y, 1) + 114 * valor(x, y, 2);
            cinza.definir(x, y, 0, static_cast<std::uint8_t>((milesimos + 500) / 1000));
        }
    }
    return cinza;
}

std::uint8_t Imagem::valor(int x, int y, int c) const {
    assert(x >= 0 && x < largura);
    assert(y >= 0 && y < altura);
    assert(c >= 0 && c < canais);
    return dados[indice(*this, x, y, c)];
}

void Imagem::definir(int x, int y, int c, std::uint8_t v) {
    assert(x >= 0 && x < largura);
    assert(y >= 0 && y < altura);
    assert(c >= 0 && c < canais);
    dados[indice(*this, x, y, c)] = v;
}
