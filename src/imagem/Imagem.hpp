#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

struct Imagem {
    int largura = 0, altura = 0, canais = 0;    // canais: 1 (cinza) ou 3 (RGB)
    std::vector<std::uint8_t> dados;            // linha a linha, canais intercalados

    static std::optional<Imagem> carregar(const std::string& caminho);  // descarta o alfa
    bool salvar(const std::string& caminho) const;                      // PNG; cria as pastas
    Imagem emCinza() const;                                             // luminância
    std::uint8_t valor(int x, int y, int c) const;
    void definir(int x, int y, int c, std::uint8_t v);
};