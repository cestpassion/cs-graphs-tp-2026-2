#include "imagem/Visualizacao.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <unordered_map>

namespace {
void verificarDimensoes(int largura, int altura, std::size_t n) {
    if (largura <= 0 || altura <= 0 ||
        static_cast<std::size_t>(largura) * static_cast<std::size_t>(altura) != n)
        throw std::invalid_argument("dimensoes e dados incompativeis");
}
Imagem emRgb(const Imagem& entrada) {
    verificarDimensoes(entrada.largura, entrada.altura,
                       static_cast<std::size_t>(entrada.largura) * entrada.altura);
    if ((entrada.canais != 1 && entrada.canais != 3) ||
        entrada.dados.size() !=
            static_cast<std::size_t>(entrada.largura) * entrada.altura * entrada.canais)
        throw std::invalid_argument("imagem invalida");
    Imagem saida{
        entrada.largura, entrada.altura, 3,
        std::vector<std::uint8_t>(static_cast<std::size_t>(entrada.largura) * entrada.altura * 3)};
    for (int y = 0; y < entrada.altura; ++y)
        for (int x = 0; x < entrada.largura; ++x)
            for (int c = 0; c < 3; ++c)
                saida.definir(x, y, c, entrada.valor(x, y, entrada.canais == 1 ? 0 : c));
    return saida;
}
}  // namespace
Rotulos compactarRotulos(const Rotulos& r) {
    std::unordered_map<int, int> novoRotulo;
    Rotulos saida;
    saida.reserve(r.size());
    for (int v : r) {
        auto encontrado = novoRotulo.find(v);
        if (encontrado == novoRotulo.end())
            encontrado = novoRotulo.emplace(v, static_cast<int>(novoRotulo.size())).first;
        saida.push_back(encontrado->second);
    }
    return saida;
}
int contarRegioes(const Rotulos& r) {
    auto compactos = compactarRotulos(r);
    return compactos.empty() ? 0 : *std::max_element(compactos.begin(), compactos.end()) + 1;
}
Imagem coresAleatorias(const Rotulos& r, int largura, int altura, unsigned semente) {
    verificarDimensoes(largura, altura, r.size());
    auto compactos = compactarRotulos(r);
    int n = contarRegioes(compactos);
    std::mt19937 gerador(semente);
    std::vector<std::array<std::uint8_t, 3>> cores(n);
    for (auto& cor : cores)
        for (auto& c : cor)
            c = static_cast<std::uint8_t>(gerador() % 256);
    Imagem saida{largura, altura, 3, std::vector<std::uint8_t>(r.size() * 3)};
    for (std::size_t i = 0; i < r.size(); ++i)
        for (int c = 0; c < 3; ++c)
            saida.dados[i * 3 + c] = cores[compactos[i]][c];
    return saida;
}
Imagem corMedia(const Rotulos& r, const Imagem& original) {
    verificarDimensoes(original.largura, original.altura, r.size());
    Imagem saida = emRgb(original);
    auto compactos = compactarRotulos(r);
    int n = contarRegioes(compactos);
    std::vector<std::array<unsigned long long, 3>> soma(n);
    std::vector<std::size_t> quantidade(n);
    for (std::size_t i = 0; i < r.size(); ++i) {
        ++quantidade[compactos[i]];
        for (int c = 0; c < 3; ++c)
            soma[compactos[i]][c] += saida.dados[i * 3 + c];
    }
    for (std::size_t i = 0; i < r.size(); ++i)
        for (int c = 0; c < 3; ++c)
            saida.dados[i * 3 + c] = static_cast<std::uint8_t>(
                (soma[compactos[i]][c] + quantidade[compactos[i]] / 2) / quantidade[compactos[i]]);
    return saida;
}
Imagem contornos(const Rotulos& r, const Imagem& original) {
    verificarDimensoes(original.largura, original.altura, r.size());
    Imagem saida = emRgb(original);
    const int largura = original.largura, altura = original.altura;
    for (int y = 0; y < altura; ++y)
        for (int x = 0; x < largura; ++x) {
            int i = y * largura + x;
            bool borda =
                (x + 1 < largura && r[i] != r[i + 1]) || (y + 1 < altura && r[i] != r[i + largura]);
            if (borda) {
                int brilho = (saida.dados[i * 3] * 299 + saida.dados[i * 3 + 1] * 587 +
                              saida.dados[i * 3 + 2] * 114) /
                             1000;
                auto v = static_cast<std::uint8_t>(brilho > 127 ? 0 : 255);
                for (int c = 0; c < 3; ++c)
                    saida.dados[i * 3 + c] = v;
            }
        }
    return saida;
}
Imagem mapaEmCinza(const std::vector<double>& valores, int largura, int altura) {
    verificarDimensoes(largura, altura, valores.size());
    const double infinito = std::numeric_limits<double>::infinity();
    double minimo = infinito, maximo = -infinito;
    for (double v : valores) {
        if (std::isfinite(v)) {
            minimo = std::min(minimo, v);
            maximo = std::max(maximo, v);
        }
    }
    // Metade da amplitude: finita mesmo quando maximo − minimo estoura (ex.: −1e308 e 1e308).
    // Sem valores finitos ela é −∞, e o ramo da normalização nunca é usado.
    const double meiaAmplitude = maximo / 2 - minimo / 2;
    Imagem saida{largura, altura, 3, std::vector<std::uint8_t>(valores.size() * 3)};
    for (std::size_t i = 0; i < valores.size(); ++i) {
        const double v = valores[i];
        std::uint8_t cinza = 0;  // −∞, NaN e mapa constante
        if (v == infinito) {
            cinza = 255;
        } else if (std::isfinite(v) && meiaAmplitude > 0) {
            const double t = (v / 2 - minimo / 2) / meiaAmplitude;
            cinza = static_cast<std::uint8_t>(std::lround(255 * std::clamp(t, 0.0, 1.0)));
        }
        for (int c = 0; c < 3; ++c) {
            saida.dados[i * 3 + c] = cinza;
        }
    }
    return saida;
}
Imagem desenharSementes(const Imagem& original, const std::vector<Semente>& sementes) {
    Imagem saida = emRgb(original);
    for (const auto& s : sementes) {
        if (s.x < 0 || s.x >= saida.largura || s.y < 0 || s.y >= saida.altura)
            throw std::invalid_argument("semente fora da imagem");
        std::mt19937 gerador(static_cast<unsigned>(s.rotulo));
        std::array<std::uint8_t, 3> cor{};
        for (auto& c : cor)
            c = static_cast<std::uint8_t>(64 + gerador() % 192);
        for (int y = std::max(0, s.y - 1); y <= std::min(saida.altura - 1, s.y + 1); ++y)
            for (int x = std::max(0, s.x - 1); x <= std::min(saida.largura - 1, s.x + 1); ++x)
                for (int c = 0; c < 3; ++c)
                    saida.definir(x, y, c, cor[c]);
    }
    return saida;
}
