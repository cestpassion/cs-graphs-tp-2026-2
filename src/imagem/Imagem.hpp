#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct Imagem {
    int largura = 0, altura = 0, canais = 0;  // canais: 1 (cinza) ou 3 (RGB)
    std::vector<std::uint8_t> dados;          // linha a linha, canais intercalados

    // Lê a imagem com 1 canal, se o arquivo for em cinza, ou 3, nos demais casos; o alfa é
    // descartado. std::nullopt se o arquivo não existe ou não é uma imagem reconhecida.
    static std::optional<Imagem> carregar(const std::string& caminho);

    // Grava em PNG, criando as pastas do caminho. false se a imagem for inválida (canais
    // fora de {1, 3} ou dados.size() != largura * altura * canais) ou se a gravação falhar
    // (o arquivo parcial é apagado).
    bool salvar(const std::string& caminho) const;

    // Luminância 0,299 R + 0,587 G + 0,114 B arredondada, em 1 canal; cópia se já for cinza.
    Imagem emCinza() const;

    // Canal c do pixel (x, y); limites conferidos por assert.
    std::uint8_t valor(int x, int y, int c) const;

    // Atribui v ao canal c do pixel (x, y); limites conferidos por assert.
    void definir(int x, int y, int c, std::uint8_t v);
};
