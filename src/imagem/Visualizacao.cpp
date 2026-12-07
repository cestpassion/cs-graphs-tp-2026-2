#include "imagem/Visualizacao.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <unordered_map>

namespace {
void verificarDimensoes(int largura, int altura, std::size_t n) {
    if (largura <= 0 || altura <= 0 ||
        static_cast<std::size_t>(largura) * static_cast<std::size_t>(altura) != n)
        throw std::invalid_argument("dimensoes e dados incompativeis");
}

// Função de mistura do splitmix64: entradas próximas dão saídas sem relação aparente.
std::uint64_t misturar(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

// Fração em [0, 1) a partir dos 53 bits mais altos.
double fracao(std::uint64_t x) {
    return static_cast<double>(x >> 11) / 9007199254740992.0;  // 2^53
}

std::uint8_t canal8Bits(double v) {
    return static_cast<std::uint8_t>(std::lround(255 * std::clamp(v, 0.0, 1.0)));
}

// HSV → RGB, com matiz, saturação e brilho em [0, 1].
std::array<std::uint8_t, 3> hsvParaRgb(double matiz, double saturacao, double brilho) {
    const double h = 6 * (matiz - std::floor(matiz));
    const int setor = static_cast<int>(h) % 6;
    const double f = h - std::floor(h);
    const double p = brilho * (1 - saturacao);
    const double q = brilho * (1 - saturacao * f);
    const double t = brilho * (1 - saturacao * (1 - f));
    const double rgb[6][3] = {{brilho, t, p}, {q, brilho, p}, {p, brilho, t},
                              {p, q, brilho}, {t, p, brilho}, {brilho, p, q}};
    return {canal8Bits(rgb[setor][0]), canal8Bits(rgb[setor][1]), canal8Bits(rgb[setor][2])};
}

// Cor de um rótulo, determinística. A matiz avança 1/φ de volta por rótulo (ângulo áureo,
// ≈ 137,5°): rótulos consecutivos ficam longe no círculo de cores e os n primeiros se
// espalham por ele. Saturação e brilho vêm de splitmix64 em faixas vivas, para separar
// também rótulos de matiz parecida. A semente desloca a matiz inicial.
std::array<std::uint8_t, 3> corDoRotulo(std::uint64_t rotulo, unsigned semente) {
    const double inversoAureo = 0.6180339887498949;  // 1/φ
    const double matiz = fracao(misturar(semente)) + static_cast<double>(rotulo) * inversoAureo;
    const std::uint64_t sorteio = misturar((static_cast<std::uint64_t>(semente) << 32) ^ rotulo);
    const double saturacao = 0.55 + 0.45 * static_cast<double>(sorteio & 0xFF) / 255;
    const double brilho = 0.6 + 0.4 * static_cast<double>((sorteio >> 8) & 0xFF) / 255;
    return hsvParaRgb(matiz, saturacao, brilho);
}

// Semente fixa das cores de desenharSementes (a mesma de coresAleatorias por padrão).
constexpr unsigned sementeCoresSementes = 2026;
}  // namespace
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
    const int n = contarRegioes(compactos);
    std::vector<std::array<std::uint8_t, 3>> cores(n);
    for (int rotulo = 0; rotulo < n; ++rotulo) {
        cores[rotulo] = corDoRotulo(static_cast<std::uint64_t>(rotulo), semente);
    }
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
int raioDasSementes(int largura, int altura) {
    return std::max(2, std::min(largura, altura) / 100);
}

Imagem desenharSementes(const Imagem& original, const std::vector<Semente>& sementes) {
    Imagem saida = emRgb(original);
    for (const auto& s : sementes) {
        if (s.x < 0 || s.x >= saida.largura || s.y < 0 || s.y >= saida.altura)
            throw std::invalid_argument("semente fora da imagem");
    }
    const int raio = raioDasSementes(saida.largura, saida.altura);
    const auto corDe = [](const Semente& s) {
        return corDoRotulo(static_cast<std::uint64_t>(s.rotulo), sementeCoresSementes);
    };
    // Pinta os pixels a uma distância euclidiana d da semente com raioInterno < d <= raioExterno
    // (raioInterno < 0 pinta o disco inteiro).
    const auto pintarAnel = [&saida](const Semente& s, int raioInterno, int raioExterno,
                                     const std::array<std::uint8_t, 3>& cor) {
        const int interno2 = raioInterno < 0 ? -1 : raioInterno * raioInterno;
        for (int y = std::max(0, s.y - raioExterno);
             y <= std::min(saida.altura - 1, s.y + raioExterno); ++y)
            for (int x = std::max(0, s.x - raioExterno);
                 x <= std::min(saida.largura - 1, s.x + raioExterno); ++x) {
                const int d2 = (x - s.x) * (x - s.x) + (y - s.y) * (y - s.y);
                if (d2 > interno2 && d2 <= raioExterno * raioExterno)
                    for (int c = 0; c < 3; ++c)
                        saida.definir(x, y, c, cor[c]);
            }
    };
    // Três passadas, para que marcadores próximos não se apaguem: primeiro todos os
    // contornos (preto ou branco, o que contrastar com a cor do rótulo), depois todos os
    // discos e, por fim, o pixel exato de cada semente com a cor do seu rótulo.
    for (const auto& s : sementes) {
        const auto cor = corDe(s);
        const int brilho = (cor[0] * 299 + cor[1] * 587 + cor[2] * 114) / 1000;
        const std::uint8_t tom = brilho > 127 ? 0 : 255;
        pintarAnel(s, raio, raio + 1, {tom, tom, tom});
    }
    for (const auto& s : sementes)
        pintarAnel(s, -1, raio, corDe(s));
    for (const auto& s : sementes) {
        const auto cor = corDe(s);
        for (int c = 0; c < 3; ++c)
            saida.definir(s.x, s.y, c, cor[c]);
    }
    return saida;
}
