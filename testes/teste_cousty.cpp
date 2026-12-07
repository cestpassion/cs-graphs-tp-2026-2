#include "segmentacao/Cousty.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/AppCousty.hpp"
#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "imagem/Filtros.hpp"
#include "imagem/Visualizacao.hpp"
#include "verifica.hpp"

namespace {

// Componentes do grafo COMPLETO restrito a w ≤ λ, por BFS e sem usar a MST.
// Rótulos na ordem de primeira aparição, como zonasQuasePlanas.
Rotulos componentesPorBusca(const GrafoImagem& g, double lambda) {
    const ListaAdjacencia adj = listaAdjacencia(g);
    Rotulos rotulos(g.numVertices(), -1);
    int proximo = 0;
    for (int s = 0; s < g.numVertices(); ++s) {
        if (rotulos[s] >= 0) {
            continue;
        }
        rotulos[s] = proximo;
        std::queue<int> fila;
        fila.push(s);
        while (!fila.empty()) {
            const int v = fila.front();
            fila.pop();
            for (const Vizinho& u : adj[v]) {
                if (u.peso <= lambda && rotulos[u.vertice] < 0) {
                    rotulos[u.vertice] = proximo;
                    fila.push(u.vertice);
                }
            }
        }
        ++proximo;
    }
    return rotulos;
}

// Pesos inteiros pequenos, para haver muitos empates.
GrafoImagem grafoAleatorio(int largura, int altura, Vizinhanca viz, unsigned semente) {
    std::mt19937 gerador(semente);
    std::uniform_int_distribution<int> dist(0, 9);
    return construirGrafo(largura, altura, viz, [&](int, int) { return double(dist(gerador)); });
}

std::vector<std::string> lerLinhas(const std::filesystem::path& caminho) {
    std::ifstream arquivo(caminho);
    std::vector<std::string> linhas;
    for (std::string linha; std::getline(arquivo, linha);) {
        linhas.push_back(linha);
    }
    return linhas;
}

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

void testeExemploAMao() {
    // Linha 0 —1— 1 —5— 2
    const GrafoImagem g =
        construirGrafo(3, 1, Vizinhanca::Quatro, [](int a, int) { return a == 0 ? 1.0 : 5.0; });
    const ArvoreGeradora mst = kruskal(g);
    const ArvoreParticoes t = arvoreDeParticoes(mst);

    VERIFICA(t.pai == (std::vector<int>{3, 3, 4, 4, -1}));
    VERIFICA(t.altitude == (std::vector<double>{0, 0, 0, 1, 5}));

    VERIFICA(zonasQuasePlanas(mst, 0) == (Rotulos{0, 1, 2}));
    VERIFICA(zonasQuasePlanas(mst, 1) == (Rotulos{0, 0, 1}));
    VERIFICA(zonasQuasePlanas(mst, 4.9) == (Rotulos{0, 0, 1}));
    VERIFICA(zonasQuasePlanas(mst, 5) == (Rotulos{0, 0, 0}));
    VERIFICA_IGUAL(numRegioes(mst, 1), 2);

    VERIFICA(mapaSaliencia(g, t) == (std::vector<double>{1, 5}));

    // Cada pixel recebe a maior saliência das suas arestas, em 3 canais iguais, e s vira
    // 255 · √(s / 5): o pixel 0 tem 255 · √(1/5) ≈ 114, e os pixels 1 e 2 têm 255.
    const Imagem img = imagemSaliencia(g, mapaSaliencia(g, t));
    VERIFICA_IGUAL(img.canais, 3);
    VERIFICA(img.dados == (std::vector<std::uint8_t>{114, 114, 114, 255, 255, 255, 255, 255, 255}));
}

void testeImagemSalienciaExtremos() {
    // Saliência toda 0 (imagem constante): figura toda preta, sem divisão por 0.
    const GrafoImagem plano{3, 1, {Aresta{0, 1, 0.0}, Aresta{1, 2, 0.0}}};
    VERIFICA(imagemSaliencia(plano, {0.0, 0.0}).dados == std::vector<std::uint8_t>(9, 0));

    // +inf vira branco e não entra no máximo: o pixel 0 (saliência 1) recebe 255 · √(1/4).
    const double inf = std::numeric_limits<double>::infinity();
    const GrafoImagem g{4, 1, {Aresta{0, 1, 1.0}, Aresta{1, 2, 4.0}, Aresta{2, 3, 9.0}}};
    const Imagem img = imagemSaliencia(g, {1.0, 4.0, inf});
    VERIFICA(img.dados == (std::vector<std::uint8_t>{128, 128, 128, 255, 255, 255, 255, 255, 255,
                                                     255, 255, 255}));
}

void testeSalienciaMenorQueOPeso() {
    // Quadrado 2×2 (vizinhança 4) em que a aresta {0, 2} pesa 9, mas 0 e 2 se ligam
    // por 0 —1— 1 —2— 3 —3— 2: a saliência dela é 3, o máximo do caminho na MST.
    const GrafoImagem g = construirGrafo(2, 2, Vizinhanca::Quatro, [](int a, int b) {
        if (a == 0 && b == 1) {
            return 1.0;
        }
        if (a == 1 && b == 3) {
            return 2.0;
        }
        if (a == 2 && b == 3) {
            return 3.0;
        }
        return 9.0;  // {0, 2}
    });
    const std::vector<double> sal = mapaSaliencia(g, arvoreDeParticoes(kruskal(g)));
    for (std::size_t i = 0; i < g.arestas.size(); ++i) {
        const Aresta& e = g.arestas[i];
        VERIFICA_PERTO(sal[i], (e.a == 0 && e.b == 2) ? 3.0 : e.peso, 0.0);
    }
}

void testeImagemUnitaria() {
    const GrafoImagem g = construirGrafo(1, 1, Vizinhanca::Oito, [](int, int) { return 0.0; });
    const ArvoreGeradora mst = kruskal(g);
    const ArvoreParticoes t = arvoreDeParticoes(mst);
    VERIFICA(t.pai == (std::vector<int>{-1}));
    VERIFICA(zonasQuasePlanas(mst, 10) == (Rotulos{0}));
    VERIFICA(mapaSaliencia(g, t).empty());
}

void testeTamanhosInvalidos() {
    const GrafoImagem g = grafoAleatorio(4, 3, Vizinhanca::Oito, 7);
    const ArvoreParticoes t = arvoreDeParticoes(kruskal(g));
    VERIFICA_IGUAL(mapaSaliencia(g, t).size(), g.arestas.size());

    // Árvore de uma imagem com mais pixels, com menos pixels, vazia ou com campos de tamanhos
    // diferentes.
    VERIFICA(lancaInvalido([&] { mapaSaliencia(grafoAleatorio(5, 3, Vizinhanca::Oito, 7), t); }));
    VERIFICA(lancaInvalido([&] {
        mapaSaliencia(g, arvoreDeParticoes(kruskal(grafoAleatorio(3, 3, Vizinhanca::Oito, 7))));
    }));
    VERIFICA(lancaInvalido([&] { mapaSaliencia(g, ArvoreParticoes{}); }));
    ArvoreParticoes semAltitude = t;
    semAltitude.altitude.pop_back();
    VERIFICA(lancaInvalido([&] { mapaSaliencia(g, semAltitude); }));

    // Pai fora da ordem (o nó é pai de si mesmo, o pai vem antes do filho ou está além do fim):
    // o número de folhas não muda, e só a conferência da ordem recusa a árvore, da qual o
    // ancestral comum depende para calcular as profundidades.
    ArvoreParticoes laco = t;
    laco.pai[0] = 0;
    VERIFICA(lancaInvalido([&] { mapaSaliencia(g, laco); }));
    ArvoreParticoes invertida = t;
    invertida.pai[g.numVertices()] = 0;
    VERIFICA(lancaInvalido([&] { mapaSaliencia(g, invertida); }));
    ArvoreParticoes alem = t;
    alem.pai[0] = static_cast<int>(alem.pai.size());
    VERIFICA(lancaInvalido([&] { mapaSaliencia(g, alem); }));

    // Floresta de um grafo desconexo (o pixel 2 está isolado): 3 folhas, 1 nó interno e
    // 2 raízes. A árvore é válida, e pixels de componentes diferentes têm saliência +inf.
    const GrafoImagem desconexo{3, 1, {Aresta{0, 1, 4.0}}};
    const ArvoreParticoes floresta = arvoreDeParticoes(kruskal(desconexo));
    VERIFICA(mapaSaliencia(desconexo, floresta) == (std::vector<double>{4.0}));
    const GrafoImagem linha{3, 1, {Aresta{0, 1, 4.0}, Aresta{1, 2, 1.0}}};
    VERIFICA(mapaSaliencia(linha, floresta) ==
             (std::vector<double>{4.0, std::numeric_limits<double>::infinity()}));

    // Mapa de saliência com um valor a menos ou a mais que as arestas.
    const std::vector<double> sal = mapaSaliencia(g, t);
    VERIFICA(lancaInvalido(
        [&] { imagemSaliencia(g, std::vector<double>(sal.begin(), sal.end() - 1)); }));
    std::vector<double> salMais = sal;
    salMais.push_back(0.0);
    VERIFICA(lancaInvalido([&] { imagemSaliencia(g, salMais); }));
}

// Confere curvaRegioes com numRegioes e com o número de rótulos de zonasQuasePlanas.
void verificaCurva(const GrafoImagem& g, const std::vector<double>& lambdas) {
    const ArvoreGeradora mst = kruskal(g);
    const std::vector<int> curva = curvaRegioes(mst, lambdas);
    VERIFICA_IGUAL(curva.size(), lambdas.size());
    for (std::size_t i = 0; i < lambdas.size() && i < curva.size(); ++i) {
        VERIFICA_IGUAL(curva[i], numRegioes(mst, lambdas[i]));
        const Rotulos r = zonasQuasePlanas(mst, lambdas[i]);
        VERIFICA_IGUAL(curva[i], *std::max_element(r.begin(), r.end()) + 1);
    }
    // A ordem das arestas não importa: curvaRegioes ordena os pesos antes da busca binária.
    ArvoreGeradora invertida = mst;
    std::reverse(invertida.arestas.begin(), invertida.arestas.end());
    VERIFICA(curvaRegioes(invertida, lambdas) == curva);
}

void testeCurvaRegioes() {
    // Pesos inteiros pequenos, com muitos empates, e λ fora de ordem, repetidos e não inteiros.
    for (unsigned semente = 1; semente <= 5; ++semente) {
        verificaCurva(grafoAleatorio(6, 5, Vizinhanca::Oito, semente),
                      {-1, 0, 0.5, 1, 2, 3, 4.5, 5, 6, 7, 8, 9, 10, 255, 3, 0});
    }

    // Pesos reais (‖p − q‖ / √3) de uma imagem colorida com platôs, para λ = 0, 1, ..., 255.
    std::mt19937 gerador(3);
    Imagem img{9, 7, 3, std::vector<std::uint8_t>(9 * 7 * 3)};
    for (std::uint8_t& v : img.dados) {
        v = static_cast<std::uint8_t>(gerador() % 4 * 64);
    }
    std::vector<double> lambdas(256);
    for (int lambda = 0; lambda < 256; ++lambda) {
        lambdas[lambda] = lambda;
    }
    const GrafoImagem g = construirGrafo(img, Vizinhanca::Oito);
    verificaCurva(g, lambdas);
    // A curva não cresce com λ e termina numa região: todo peso é ≤ 255.
    const std::vector<int> curva = curvaRegioes(kruskal(g), lambdas);
    VERIFICA(std::is_sorted(curva.rbegin(), curva.rend()));
    VERIFICA_IGUAL(curva.back(), 1);
    VERIFICA(curvaRegioes(kruskal(g), {}).empty());

    // Preto ao lado de branco, em cor: o peso é exatamente 255 (ver pesoCor), e o corte e a
    // curva em λ = 255 dão uma região, como em cinza.
    const Imagem pretoBranco{2, 1, 3, {0, 0, 0, 255, 255, 255}};
    const ArvoreGeradora mstPb = kruskal(construirGrafo(pretoBranco, Vizinhanca::Oito));
    VERIFICA(curvaRegioes(mstPb, {254, 255}) == (std::vector<int>{2, 1}));
    VERIFICA(zonasQuasePlanas(mstPb, 255) == (Rotulos{0, 0}));
}

void testeNomeParametros() {
    // Padrões: vizinhança 8, sem mediana.
    Opcoes op;
    VERIFICA_IGUAL(textoParametrosCousty(op, 40), std::string("lambda40-v8"));
    VERIFICA_IGUAL(textoParametrosCousty(op, 0), std::string("lambda0-v8"));
    VERIFICA_IGUAL(textoParametrosHierarquia(op), std::string("hierarquia-v8"));
    // λ sem notação científica; com 6 algarismos significativos, 1234567 e 1234568 colidiam.
    VERIFICA_IGUAL(textoParametrosCousty(op, 1e6), std::string("lambda1000000-v8"));
    VERIFICA(textoParametrosCousty(op, 1234567) != textoParametrosCousty(op, 1234568));
    op.vizinhanca = 4;
    op.mediana = true;
    VERIFICA_IGUAL(textoParametrosCousty(op, 2.5), std::string("lambda2.5-v4-mediana"));
    VERIFICA_IGUAL(textoParametrosHierarquia(op), std::string("hierarquia-v4-mediana"));
    VERIFICA_IGUAL(caminhoSaida("resultados", "flor", "cousty", false,
                                textoParametrosCousty(op, 2.5), "contornos"),
                   std::string("resultados/flor/cousty/cor/lambda2.5-v4-mediana_contornos.png"));
    VERIFICA_IGUAL(caminhoSaida("resultados", "flor", "cousty", true, textoParametrosHierarquia(op),
                                "saliencia"),
                   std::string("resultados/flor/cousty/cinza/hierarquia-v4-mediana_saliencia.png"));

    // Um nome por λ, na ordem de --lambdas; λ repetidos ou que não cabem no nome (mais de 6
    // casas decimais ou mais de 20 caracteres) são recusados.
    op.lambdas = {2.5, 1e6, 0};
    VERIFICA(parametrosDosLambdas(op) ==
             (std::vector<std::string>{"lambda2.5-v4-mediana", "lambda1000000-v4-mediana",
                                       "lambda0-v4-mediana"}));
    op.lambdas = {40, 40};
    VERIFICA(lancaInvalido([&] { parametrosDosLambdas(op); }));
    op.lambdas = {0.0000001, 0};
    VERIFICA(lancaInvalido([&] { parametrosDosLambdas(op); }));
    op.lambdas = {0.9999999};
    VERIFICA(lancaInvalido([&] { parametrosDosLambdas(op); }));
    op.lambdas = {10, 1e300};
    VERIFICA(lancaInvalido([&] { parametrosDosLambdas(op); }));
    op.lambdas = {};
    VERIFICA(parametrosDosLambdas(op).empty());
}

void testeCurvaCsv() {
    const std::vector<double> lambdas = lambdasDaCurva();
    VERIFICA_IGUAL(lambdas.size(), std::size_t(256));
    VERIFICA_IGUAL(lambdas.front(), 0.0);
    VERIFICA_IGUAL(lambdas.back(), 255.0);

    const auto caminho = std::filesystem::path("build") / "teste_curva.csv";
    std::filesystem::remove(caminho);
    Opcoes op;
    op.modo = "cinza";
    registrarCurva(caminho.string(), "a,b", op, {0, 2.5}, {7, 3});
    op.vizinhanca = 4;
    op.mediana = true;
    registrarCurva(caminho.string(), "flor", op, {255}, {1});  // acrescenta, sem novo cabeçalho

    const std::vector<std::string> linhas = lerLinhas(caminho);
    VERIFICA(linhas ==
             (std::vector<std::string>{"imagem,modo,vizinhanca,mediana,lambda,regioes",
                                       "\"a,b\",\"cinza\",8,0,0,7", "\"a,b\",\"cinza\",8,0,2.5,3",
                                       "\"flor\",\"cinza\",4,1,255,1"}));
    std::filesystem::remove(caminho);

    // Tamanhos diferentes: erro antes de criar o arquivo.
    VERIFICA(lancaInvalido([&] { registrarCurva(caminho.string(), "x", op, {0, 1}, {1}); }));
    VERIFICA(!std::filesystem::exists(caminho));

    // A curva e as métricas no mesmo arquivo: a segunda gravação é recusada, sem misturar
    // colunas, nas duas ordens.
    registrarCurva(caminho.string(), "flor", op, {0}, {5});
    Medicao m{"flor", "cousty", "cinza", "lambda0-v4-mediana", 3, 3, 4, 5, 1, 2, 3, 4, 5};
    VERIFICA(lancaErro([&] { registrarMedicao(caminho.string(), m); }));
    std::filesystem::remove(caminho);
    registrarMedicao(caminho.string(), m);
    VERIFICA(lancaErro([&] { registrarCurva(caminho.string(), "flor", op, {0}, {5}); }));
    VERIFICA_IGUAL(lerLinhas(caminho).size(), std::size_t(2));  // cabeçalho e uma medição
    std::filesystem::remove(caminho);
}

// O app numa imagem pequena, com --mediana, --metricas e --curva: três figuras por λ e o mapa
// de saliência, uma linha de métricas por λ e a curva, todos da MST da imagem filtrada; as
// figuras usam a imagem recebida, sem o filtro.
void testeExecutarCousty() {
    std::mt19937 gerador(5);
    Imagem img{7, 5, 3, std::vector<std::uint8_t>(7 * 5 * 3)};
    for (std::uint8_t& v : img.dados) {
        v = static_cast<std::uint8_t>(gerador() % 3 * 100);
    }
    const auto pasta = std::filesystem::path("build") / "teste_cousty_app";
    std::filesystem::remove_all(pasta);
    Opcoes op;
    op.metodo = "cousty";
    op.imagem = "dados/mini.png";
    op.modo = "cor";
    op.mediana = true;
    op.lambdas = {0, 60};
    op.saida = (pasta / "saida").string();
    op.metricas = (pasta / "metricas.csv").string();
    op.curva = (pasta / "curva.csv").string();

    // A tabela de tempos que o app imprime não interessa aqui.
    std::ostringstream descarte;
    std::streambuf* anterior = std::cout.rdbuf(descarte.rdbuf());
    const int codigo = executarCousty(op, img, 1.0, 0.0);
    std::cout.rdbuf(anterior);
    VERIFICA_IGUAL(codigo, 0);

    const GrafoImagem g = construirGrafo(filtroMediana3x3(img), Vizinhanca::Oito);
    const ArvoreGeradora mst = kruskal(g);
    const std::vector<std::string> metricas = lerLinhas(op.metricas);
    VERIFICA_IGUAL(metricas.size(), 1 + op.lambdas.size());
    for (std::size_t i = 0; i < op.lambdas.size(); ++i) {
        const std::string parametros = textoParametrosCousty(op, op.lambdas[i]);
        const Rotulos r = zonasQuasePlanas(mst, op.lambdas[i]);
        for (const char* tipo : {"regioes", "media", "contornos"}) {
            VERIFICA(std::filesystem::exists(
                caminhoSaida(op.saida, "mini", "cousty", false, parametros, tipo)));
        }
        const auto media =
            Imagem::carregar(caminhoSaida(op.saida, "mini", "cousty", false, parametros, "media"));
        VERIFICA(media && media->dados == corMedia(r, img).dados);
        if (i + 1 < metricas.size()) {
            const std::string esperado =
                "\"" + parametros + "\",8," + std::to_string(numRegioes(mst, op.lambdas[i])) + ",";
            VERIFICA(metricas[i + 1].find(esperado) != std::string::npos);
        }
    }
    const auto saliencia = Imagem::carregar(caminhoSaida(
        op.saida, "mini", "cousty", false, textoParametrosHierarquia(op), "saliencia"));
    VERIFICA(saliencia && saliencia->dados ==
                              imagemSaliencia(g, mapaSaliencia(g, arvoreDeParticoes(mst))).dados);

    const std::vector<std::string> curva = lerLinhas(op.curva);
    VERIFICA_IGUAL(curva.size(), std::size_t(257));
    if (curva.size() == 257) {
        VERIFICA_IGUAL(curva[1], "\"mini\",\"cor\",8,1,0," + std::to_string(numRegioes(mst, 0)));
        VERIFICA_IGUAL(curva[256], std::string("\"mini\",\"cor\",8,1,255,1"));
    }

    // λ repetido: erro antes de qualquer gravação (a mensagem de erro também é descartada).
    op.lambdas = {40, 40};
    op.saida = (pasta / "outra").string();
    std::streambuf* anteriorErro = std::cerr.rdbuf(descarte.rdbuf());
    const int codigoRepetido = executarCousty(op, img, 1.0, 0.0);
    std::cerr.rdbuf(anteriorErro);
    VERIFICA_IGUAL(codigoRepetido, 1);
    VERIFICA(descarte.str().find("lambda repetido") != std::string::npos);
    VERIFICA(!std::filesystem::exists(pasta / "outra"));
    std::filesystem::remove_all(pasta);
}

void testePropriedadesAleatorias() {
    const std::vector<double> lambdas = {-1, 0, 1, 2, 2.5, 3, 4, 5, 6, 7, 8, 9, 10};
    for (unsigned semente = 1; semente <= 20; ++semente) {
        for (Vizinhanca viz : {Vizinhanca::Quatro, Vizinhanca::Oito}) {
            const GrafoImagem g = grafoAleatorio(5 + semente % 3, 4 + semente % 2, viz, semente);
            const int n = g.numVertices();
            const ArvoreGeradora mst = kruskal(g);
            const ArvoreParticoes t = arvoreDeParticoes(mst);

            // Árvore de partições: 2n − 1 nós, uma única raiz, altitude não decresce.
            VERIFICA_IGUAL(int(t.pai.size()), 2 * n - 1);
            VERIFICA_IGUAL(int(std::count(t.pai.begin(), t.pai.end(), -1)), 1);
            for (int v = 0; v < int(t.pai.size()); ++v) {
                if (t.pai[v] >= 0) {
                    VERIFICA(t.altitude[v] <= t.altitude[t.pai[v]]);
                }
            }

            const std::vector<double> sal = mapaSaliencia(g, t);
            VERIFICA_IGUAL(sal.size(), g.arestas.size());

            std::vector<Rotulos> cortes;
            for (double lambda : lambdas) {
                const Rotulos r = zonasQuasePlanas(mst, lambda);
                cortes.push_back(r);

                // MST ⇔ QFZ: o corte da MST coincide com os componentes do grafo completo.
                VERIFICA(r == componentesPorBusca(g, lambda));

                // Rótulos contíguos e contagem pela fórmula.
                const int regioes = *std::max_element(r.begin(), r.end()) + 1;
                VERIFICA_IGUAL(numRegioes(mst, lambda), regioes);

                // x e y na mesma região do corte λ ⇔ sal(x, y) ≤ λ.
                for (std::size_t i = 0; i < g.arestas.size(); ++i) {
                    const Aresta& e = g.arestas[i];
                    VERIFICA((r[e.a] == r[e.b]) == (sal[i] <= lambda));
                }
            }

            // Encaixe: para λ1 < λ2, cada região de λ1 cabe numa única região de λ2.
            for (std::size_t i = 0; i + 1 < cortes.size(); ++i) {
                const Rotulos& fino = cortes[i];
                const Rotulos& grosso = cortes[i + 1];
                std::vector<int> destino(n, -1);
                for (int p = 0; p < n; ++p) {
                    int& d = destino[fino[p]];
                    if (d < 0) {
                        d = grosso[p];
                    }
                    VERIFICA_IGUAL(d, grosso[p]);
                }
            }

            // sal ≤ w em toda aresta: Ψ(w) ≤ w (Propriedade 3 do artigo).
            for (std::size_t i = 0; i < g.arestas.size(); ++i) {
                VERIFICA(sal[i] <= g.arestas[i].peso);
            }

            // Ψ é idempotente (Propriedade 3): a saliência do mapa de saliência é ele mesmo,
            // isto é, Φ(QFZ(G, s)) = s para s = Ψ(w) (Eq. 8).
            GrafoImagem gSal = g;
            for (std::size_t i = 0; i < gSal.arestas.size(); ++i) {
                gSal.arestas[i].peso = sal[i];
            }
            VERIFICA(mapaSaliencia(gSal, arvoreDeParticoes(kruskal(gSal))) == sal);

            // sal = w nas arestas da MST.
            const std::vector<double> salMst =
                mapaSaliencia(GrafoImagem{g.largura, g.altura, mst.arestas}, t);
            for (std::size_t i = 0; i < mst.arestas.size(); ++i) {
                VERIFICA_PERTO(salMst[i], mst.arestas[i].peso, 0.0);
            }
        }
    }
}

}  // namespace

int main() {
    testeExemploAMao();
    testeImagemSalienciaExtremos();
    testeSalienciaMenorQueOPeso();
    testeImagemUnitaria();
    testeTamanhosInvalidos();
    testeCurvaRegioes();
    testeNomeParametros();
    testeCurvaCsv();
    testeExecutarCousty();
    testePropriedadesAleatorias();
    return resultadoVerifica();
}
