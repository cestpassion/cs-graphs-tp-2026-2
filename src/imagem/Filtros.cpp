#include "imagem/Filtros.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

Imagem suavizacaoGaussiana(const Imagem& img, double sigma) {
    if (!std::isfinite(sigma))
        throw std::invalid_argument("sigma deve ser finito");
    if (sigma <= 0)
        return img;
    if (sigma > 2500)
        throw std::invalid_argument("sigma muito grande");
    const int raio = static_cast<int>(std::ceil(4 * sigma));
    std::vector<double> kernel(2 * raio + 1);
    double soma = 0;
    for (int i = -raio; i <= raio; ++i) {
        double v = std::exp(-0.5 * (i / sigma) * (i / sigma));
        kernel[i + raio] = v;
        soma += v;
    }
    for (auto& v : kernel)
        v /= soma;
    std::vector<double> tmp(img.dados.size());
    auto idx = [&](int x, int y, int c) { return (y * img.largura + x) * img.canais + c; };
    for (int y = 0; y < img.altura; ++y)
        for (int x = 0; x < img.largura; ++x)
            for (int c = 0; c < img.canais; ++c)
                for (int i = -raio; i <= raio; ++i)
                    tmp[idx(x, y, c)] +=
                        kernel[i + raio] * img.valor(std::clamp(x + i, 0, img.largura - 1), y, c);
    Imagem saida = img;
    for (int y = 0; y < img.altura; ++y)
        for (int x = 0; x < img.largura; ++x)
            for (int c = 0; c < img.canais; ++c) {
                double v = 0;
                for (int i = -raio; i <= raio; ++i)
                    v += kernel[i + raio] * tmp[idx(x, std::clamp(y + i, 0, img.altura - 1), c)];
                saida.definir(x, y, c,
                              static_cast<std::uint8_t>(std::clamp(std::lround(v), 0L, 255L)));
            }
    return saida;
}

Imagem filtroMediana3x3(const Imagem& img) {
    Imagem out = img;
    for (int y = 0; y < img.altura; ++y)
        for (int x = 0; x < img.largura; ++x)
            for (int c = 0; c < img.canais; ++c) {
                std::array<std::uint8_t, 9> v{};
                int n = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx)
                        v[n++] = img.valor(std::clamp(x + dx, 0, img.largura - 1),
                                           std::clamp(y + dy, 0, img.altura - 1), c);
                std::nth_element(v.begin(), v.begin() + 4, v.end());
                out.definir(x, y, c, v[4]);
            }
    return out;
}
