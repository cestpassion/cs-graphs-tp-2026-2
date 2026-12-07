#include "imagem/Visualizacao.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <unordered_map>

namespace {
void dimensoes(int w, int h, std::size_t n) {
    if (w <= 0 || h <= 0 || static_cast<std::size_t>(w) * static_cast<std::size_t>(h) != n)
        throw std::invalid_argument("dimensoes e dados incompativeis");
}
Imagem rgb(const Imagem& in) {
    dimensoes(in.largura, in.altura, static_cast<std::size_t>(in.largura) * in.altura);
    if ((in.canais != 1 && in.canais != 3) ||
        in.dados.size() != static_cast<std::size_t>(in.largura) * in.altura * in.canais)
        throw std::invalid_argument("imagem invalida");
    Imagem out{in.largura, in.altura, 3,
               std::vector<std::uint8_t>(static_cast<std::size_t>(in.largura) * in.altura * 3)};
    for (int y = 0; y < in.altura; ++y)
        for (int x = 0; x < in.largura; ++x)
            for (int c = 0; c < 3; ++c)
                out.definir(x, y, c, in.valor(x, y, in.canais == 1 ? 0 : c));
    return out;
}
}  // namespace
Rotulos compactarRotulos(const Rotulos& r) {
    std::unordered_map<int, int> map;
    Rotulos out;
    out.reserve(r.size());
    for (int v : r) {
        auto it = map.find(v);
        if (it == map.end())
            it = map.emplace(v, static_cast<int>(map.size())).first;
        out.push_back(it->second);
    }
    return out;
}
int contarRegioes(const Rotulos& r) {
    auto c = compactarRotulos(r);
    return c.empty() ? 0 : *std::max_element(c.begin(), c.end()) + 1;
}
Imagem coresAleatorias(const Rotulos& r, int w, int h, unsigned semente) {
    dimensoes(w, h, r.size());
    auto labels = compactarRotulos(r);
    int n = contarRegioes(labels);
    std::mt19937 gen(semente);
    std::vector<std::array<std::uint8_t, 3>> cores(n);
    for (auto& cor : cores)
        for (auto& c : cor)
            c = static_cast<std::uint8_t>(gen() % 256);
    Imagem out{w, h, 3, std::vector<std::uint8_t>(r.size() * 3)};
    for (std::size_t i = 0; i < r.size(); ++i)
        for (int c = 0; c < 3; ++c)
            out.dados[i * 3 + c] = cores[labels[i]][c];
    return out;
}
Imagem corMedia(const Rotulos& r, const Imagem& original) {
    dimensoes(original.largura, original.altura, r.size());
    Imagem out = rgb(original);
    auto labels = compactarRotulos(r);
    int n = contarRegioes(labels);
    std::vector<std::array<unsigned long long, 3>> soma(n);
    std::vector<std::size_t> qtd(n);
    for (std::size_t i = 0; i < r.size(); ++i) {
        ++qtd[labels[i]];
        for (int c = 0; c < 3; ++c)
            soma[labels[i]][c] += out.dados[i * 3 + c];
    }
    for (std::size_t i = 0; i < r.size(); ++i)
        for (int c = 0; c < 3; ++c)
            out.dados[i * 3 + c] = static_cast<std::uint8_t>(
                (soma[labels[i]][c] + qtd[labels[i]] / 2) / qtd[labels[i]]);
    return out;
}
Imagem contornos(const Rotulos& r, const Imagem& original) {
    dimensoes(original.largura, original.altura, r.size());
    Imagem out = rgb(original);
    int w = original.largura, h = original.altura;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int i = y * w + x;
            bool borda = (x + 1 < w && r[i] != r[i + 1]) || (y + 1 < h && r[i] != r[i + w]);
            if (borda) {
                int brilho = (out.dados[i * 3] * 299 + out.dados[i * 3 + 1] * 587 +
                              out.dados[i * 3 + 2] * 114) /
                             1000;
                auto v = static_cast<std::uint8_t>(brilho > 127 ? 0 : 255);
                for (int c = 0; c < 3; ++c)
                    out.dados[i * 3 + c] = v;
            }
        }
    return out;
}
Imagem mapaEmCinza(const std::vector<double>& valores, int w, int h) {
    dimensoes(w, h, valores.size());
    double minimo = std::numeric_limits<double>::infinity(), maximo = -minimo;
    for (double v : valores)
        if (std::isfinite(v)) {
            minimo = std::min(minimo, v);
            maximo = std::max(maximo, v);
        }
    Imagem out{w, h, 3, std::vector<std::uint8_t>(valores.size() * 3)};
    for (std::size_t i = 0; i < valores.size(); ++i) {
        std::uint8_t v = 0;
        if (std::isfinite(valores[i]) && maximo > minimo)
            v = static_cast<std::uint8_t>(
                std::lround(255 * ((valores[i] - minimo) / (maximo - minimo))));
        for (int c = 0; c < 3; ++c)
            out.dados[i * 3 + c] = v;
    }
    return out;
}
Imagem desenharSementes(const Imagem& original, const std::vector<Semente>& sementes) {
    Imagem out = rgb(original);
    for (const auto& s : sementes) {
        if (s.x < 0 || s.x >= out.largura || s.y < 0 || s.y >= out.altura)
            throw std::invalid_argument("semente fora da imagem");
        std::mt19937 g(static_cast<unsigned>(s.rotulo));
        std::array<std::uint8_t, 3> cor{};
        for (auto& c : cor)
            c = static_cast<std::uint8_t>(64 + g() % 192);
        for (int y = std::max(0, s.y - 1); y <= std::min(out.altura - 1, s.y + 1); ++y)
            for (int x = std::max(0, s.x - 1); x <= std::min(out.largura - 1, s.x + 1); ++x)
                for (int c = 0; c < 3; ++c)
                    out.definir(x, y, c, cor[c]);
    }
    return out;
}
