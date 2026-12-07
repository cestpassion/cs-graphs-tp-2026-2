#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "app/AppIFT.hpp"
#include "app/Opcoes.hpp"
#include "app/Saidas.hpp"
#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "imagem/Imagem.hpp"
#include "imagem/Visualizacao.hpp"
#include "segmentacao/IFT.hpp"
#include "verifica.hpp"

namespace {

constexpr double EPS = 1e-9;

ListaAdjacencia criarCaminho(const std::vector<double>& pesos) {
    ListaAdjacencia adj(pesos.size() + 1);
    for (std::size_t i = 0; i < pesos.size(); ++i) {
        adj[i].push_back({static_cast<int>(i + 1), pesos[i]});
        adj[i + 1].push_back({static_cast<int>(i), pesos[i]});
    }
    return adj;
}

// Enumerar caminhos simples e minimizar o maior peso de aresta e uma referencia
// independente da fila e da recorrencia de relaxamento usadas pela IFT.
std::vector<double> custosMinimaxReferencia(const ListaAdjacencia& adj, int largura,
                                            const std::vector<Semente>& sementes) {
    std::vector<double> melhores(adj.size(), std::numeric_limits<double>::infinity());
    std::vector<bool> noCaminho(adj.size(), false);

    const auto visitar = [&](const auto& self, int vertice, double custo) -> void {
        melhores[vertice] = std::min(melhores[vertice], custo);
        noCaminho[vertice] = true;
        for (const Vizinho& vizinho : adj[vertice]) {
            if (!noCaminho[vizinho.vertice]) {
                self(self, vizinho.vertice, std::max(custo, vizinho.peso));
            }
        }
        noCaminho[vertice] = false;
    };

    for (const Semente& semente : sementes) {
        const int raiz = indice(semente.x, semente.y, largura);
        visitar(visitar, raiz, 0.0);
    }
    return melhores;
}

void testeInicializacaoDasSementes() {
    const ListaAdjacencia adj = criarCaminho({4.0, 2.0, 7.0, 1.0});
    const std::vector<Semente> sementes = {{0, 0, 8}, {4, 0, 3}};
    const FlorestaOtima floresta = ift(adj, 5, sementes);

    for (const Semente& semente : sementes) {
        const int pixel = indice(semente.x, semente.y, 5);
        VERIFICA_PERTO(floresta.custo[pixel], 0.0, EPS);
        VERIFICA_IGUAL(floresta.predecessor[pixel], -1);
        VERIFICA_IGUAL(floresta.rotulo[pixel], semente.rotulo);
    }
}

void testeSegmentacaoDeDuasRegioes() {
    const std::vector<int> intensidades = {0, 0, 0, 255, 255, 255};
    GrafoImagem grafo = construirGrafo(6, 1, Vizinhanca::Quatro, [&intensidades](int a, int b) {
        return std::abs(intensidades[a] - intensidades[b]);
    });
    const FlorestaOtima floresta = ift(listaAdjacencia(grafo), 6, {{0, 0, 7}, {5, 0, 2}});

    for (int x = 0; x < 3; ++x) {
        VERIFICA_IGUAL(floresta.rotulo[x], 7);
    }
    for (int x = 3; x < 6; ++x) {
        VERIFICA_IGUAL(floresta.rotulo[x], 2);
    }
}

void testePredecessoresEPropriedadeDosCustos() {
    const ListaAdjacencia adj = criarCaminho({2.0, 5.0, 1.0, 4.0, 3.0, 6.0});
    const std::vector<Semente> sementes = {{0, 0, 11}, {6, 0, 4}};
    const FlorestaOtima floresta = ift(adj, 7, sementes);

    for (std::size_t pixel = 0; pixel < adj.size(); ++pixel) {
        int atual = static_cast<int>(pixel);
        std::size_t passos = 0;
        while (floresta.predecessor[atual] != -1 && passos < adj.size()) {
            const int pai = floresta.predecessor[atual];
            VERIFICA(pai >= 0 && pai < static_cast<int>(adj.size()));
            if (pai < 0 || pai >= static_cast<int>(adj.size())) {
                break;
            }
            VERIFICA(floresta.custo[pai] <= floresta.custo[atual]);
            atual = pai;
            ++passos;
        }

        VERIFICA(passos < adj.size());
        VERIFICA_IGUAL(floresta.predecessor[atual], -1);
        const auto raiz = std::find_if(
            sementes.begin(), sementes.end(),
            [atual](const Semente& semente) { return indice(semente.x, semente.y, 7) == atual; });
        VERIFICA(raiz != sementes.end());
        if (raiz != sementes.end()) {
            VERIFICA_IGUAL(floresta.rotulo[pixel], raiz->rotulo);
        }
    }
}

void testeCustosContraReferenciaMinimax() {
    ListaAdjacencia adj(7);
    const auto adicionarAresta = [&adj](int a, int b, double peso) {
        adj[a].push_back({b, peso});
        adj[b].push_back({a, peso});
    };
    adicionarAresta(0, 1, 4.0);
    adicionarAresta(0, 2, 2.0);
    adicionarAresta(1, 2, 1.0);
    adicionarAresta(1, 3, 5.0);
    adicionarAresta(2, 3, 3.0);
    adicionarAresta(2, 4, 7.0);
    adicionarAresta(3, 4, 2.0);
    adicionarAresta(3, 5, 6.0);
    adicionarAresta(4, 5, 1.0);

    const std::vector<Semente> sementes = {{0, 0, 5}, {5, 0, 9}};
    const FlorestaOtima floresta = ift(adj, 7, sementes);
    const std::vector<double> referencia = custosMinimaxReferencia(adj, 7, sementes);

    for (std::size_t pixel = 0; pixel < adj.size(); ++pixel) {
        if (std::isinf(floresta.custo[pixel]) || std::isinf(referencia[pixel])) {
            VERIFICA(std::isinf(floresta.custo[pixel]) && std::isinf(referencia[pixel]));
        } else {
            VERIFICA_PERTO(floresta.custo[pixel], referencia[pixel], EPS);
        }
    }
    VERIFICA(std::isinf(floresta.custo[6]));
}

void testeCustoSomaDijkstra() {
    ListaAdjacencia adj(4);
    const auto adicionarAresta = [&adj](int a, int b, double peso) {
        adj[a].push_back({b, peso});
        adj[b].push_back({a, peso});
    };
    adicionarAresta(0, 1, 3.0);
    adicionarAresta(1, 3, 3.0);
    adicionarAresta(0, 2, 4.0);
    adicionarAresta(2, 3, 1.0);

    const std::vector<Semente> sementes = {{0, 0, 42}};
    const FlorestaOtima soma = ift(adj, 4, sementes, FuncaoCustoIFT::Soma);
    const FlorestaOtima maximoPadrao = ift(adj, 4, sementes);
    const FlorestaOtima maximoExplicito = ift(adj, 4, sementes, FuncaoCustoIFT::Maximo);

    const std::vector<double> custosSomaEsperados = {0.0, 3.0, 4.0, 5.0};
    const std::vector<double> custosMaximosEsperados = {0.0, 3.0, 3.0, 3.0};
    for (std::size_t pixel = 0; pixel < adj.size(); ++pixel) {
        VERIFICA_PERTO(soma.custo[pixel], custosSomaEsperados[pixel], EPS);
        VERIFICA_PERTO(maximoPadrao.custo[pixel], custosMaximosEsperados[pixel], EPS);
        VERIFICA_PERTO(maximoPadrao.custo[pixel], maximoExplicito.custo[pixel], EPS);
        VERIFICA_IGUAL(soma.rotulo[pixel], 42);
    }

    VERIFICA_IGUAL(soma.custo[0], 0.0);
    VERIFICA_IGUAL(soma.predecessor[0], -1);
    VERIFICA_IGUAL(soma.predecessor[3], 2);
    VERIFICA_IGUAL(maximoPadrao.predecessor[3], 1);

    for (std::size_t pixel = 0; pixel < adj.size(); ++pixel) {
        int atual = static_cast<int>(pixel);
        std::size_t passos = 0;
        while (soma.predecessor[atual] != -1 && passos < adj.size()) {
            const int pai = soma.predecessor[atual];
            VERIFICA(pai >= 0 && pai < static_cast<int>(adj.size()));
            if (pai < 0 || pai >= static_cast<int>(adj.size())) {
                break;
            }
            atual = pai;
            ++passos;
        }
        VERIFICA(passos < adj.size());
        VERIFICA_IGUAL(atual, 0);
        VERIFICA_IGUAL(soma.rotulo[pixel], sementes[0].rotulo);
    }
}

void testeSementesDuplicadas() {
    const ListaAdjacencia adj = criarCaminho({1.0, 2.0});
    const FlorestaOtima floresta = ift(adj, 3, {{0, 0, 6}, {0, 0, 6}});
    VERIFICA_IGUAL(floresta.custo[0], 0.0);
    VERIFICA_IGUAL(floresta.predecessor[0], -1);
    VERIFICA_IGUAL(floresta.rotulo[0], 6);

    bool lancou = false;
    try {
        ift(adj, 3, {{0, 0, 6}, {0, 0, 7}});
    } catch (const std::invalid_argument&) {
        lancou = true;
    }
    VERIFICA(lancou);
}

// Grava conteudo num CSV temporário e devolve a mensagem de erro de lerSementes ("" se
// o arquivo foi aceito).
std::string erroCsv(const std::string& conteudo, int largura, int altura) {
    const std::filesystem::path caminho = "build/tmp_teste_ift/sementes.csv";
    std::filesystem::create_directories(caminho.parent_path());
    {
        std::ofstream arquivo(caminho, std::ios::binary);
        arquivo << conteudo;
    }
    std::string erro = "erro anterior";
    const auto sementes = lerSementes(caminho.string(), largura, altura, erro);
    std::filesystem::remove(caminho);
    VERIFICA_IGUAL(sementes.has_value(), erro.empty());
    return sementes ? std::string() : erro;
}

void testeLeituraCsv() {
    const std::filesystem::path caminho = "build/tmp_teste_ift/sementes.csv";
    std::filesystem::create_directories(caminho.parent_path());
    {
        std::ofstream arquivo(caminho, std::ios::binary);
        arquivo << "x,y,rotulo\n0,1,8\n2,3,4\n0,1,8\n";
    }
    std::string erro = "erro anterior";
    const auto sementes = lerSementes(caminho.string(), 4, 5, erro);
    VERIFICA(sementes.has_value());
    VERIFICA(erro.empty());
    if (sementes) {
        VERIFICA_IGUAL(sementes->size(), std::size_t{2});
        VERIFICA_IGUAL((*sementes)[0].x, 0);
        VERIFICA_IGUAL((*sementes)[0].y, 1);
        VERIFICA_IGUAL((*sementes)[0].rotulo, 8);
    }

    VERIFICA_IGUAL(erroCsv("x,y,rotulo\n0,1,8\n", 4, 5), std::string());
    VERIFICA_IGUAL(erroCsv("\xEF\xBB\xBFx,y,rotulo\n0,1,8\n", 4, 5), std::string());
    // Linhas em branco no fim (editores costumam deixá-las) são aceitas, também com \r\n.
    VERIFICA_IGUAL(erroCsv("x,y,rotulo\n0,1,8\n\n\n", 4, 5), std::string());
    VERIFICA_IGUAL(erroCsv("x,y,rotulo\r\n0,1,8\r\n\r\n  \r\n", 4, 5), std::string());

    // Cada CSV inválido com um trecho da mensagem esperada.
    const std::vector<std::pair<std::string, std::string>> csvInvalidos = {
        {"x,y,label\n0,0,1\n", "Cabecalho"},
        {"", "vazio"},
        {"x,y,rotulo\n", "Nenhuma semente"},
        {"x,y,rotulo\n\n", "Nenhuma semente"},
        {"x,y,rotulo\n0,0,1\n\n1,1,2\n", "Linha 3 em branco"},
        {"x,y,rotulo\n0,,1\n", "Valores invalidos na linha 2"},
        {"x,y,rotulo\n0,0,1,\n", "Linha 2 mal formatada"},
        {"x,y,rotulo\n0,0,1,2\n", "Linha 2 mal formatada"},
        {"x,y,rotulo\n0;0;1\n", "Linha 2 mal formatada"},
        {"x,y,rotulo\na,0,1\n", "Valores invalidos na linha 2"},
        {"x,y,rotulo\n0,0,1\n4,0,1\n", "Semente fora da imagem na linha 3"},
        {"x,y,rotulo\n0,-1,1\n", "Semente fora da imagem na linha 2"},
        {"x,y,rotulo\n0,0,-1\n", "Rotulo negativo na linha 2"},
        {"x,y,rotulo\n0,0,1\n0,0,2\n", "conflitantes"},
    };
    for (const auto& [csv, trecho] : csvInvalidos) {
        const std::string erroObtido = erroCsv(csv, 4, 5);
        VERIFICA(!erroObtido.empty());
        if (erroObtido.find(trecho) == std::string::npos) {
            std::cerr << "mensagem inesperada para " << csv << ": " << erroObtido << "\n";
            VERIFICA(erroObtido.find(trecho) != std::string::npos);
        }
    }

    std::filesystem::remove_all("build/tmp_teste_ift");
}

// Entradas inválidas da ift lançam std::invalid_argument em vez de serem ignoradas.
void testeEntradasInvalidasDaIFT() {
    const auto lanca = [](const ListaAdjacencia& adj, int largura,
                          const std::vector<Semente>& sementes) {
        try {
            ift(adj, largura, sementes);
        } catch (const std::invalid_argument&) {
            return true;
        }
        return false;
    };
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinito = std::numeric_limits<double>::infinity();

    VERIFICA(!lanca(criarCaminho({1.0, 2.0}), 3, {{0, 0, 1}}));
    VERIFICA(lanca(criarCaminho({1.0, -2.0}), 3, {{0, 0, 1}}));  // peso negativo
    VERIFICA(lanca(criarCaminho({1.0, nan}), 3, {{0, 0, 1}}));   // peso NaN
    // O arco inválido é recusado mesmo longe das sementes (aqui, inalcançável).
    ListaAdjacencia desconexo = criarCaminho({1.0});
    desconexo.push_back({});
    desconexo.push_back({{2, -1.0}});
    desconexo[2].push_back({3, -1.0});
    VERIFICA(lanca(desconexo, 4, {{0, 0, 1}}));
    ListaAdjacencia foraDoGrafo = criarCaminho({1.0});
    foraDoGrafo[1].push_back({2, 1.0});
    VERIFICA(lanca(foraDoGrafo, 2, {{0, 0, 1}}));
    VERIFICA(lanca(criarCaminho({1.0}), 2, {{0, 0, -1}}));      // rótulo negativo
    VERIFICA(lanca(criarCaminho({1.0}), 2, {{2, 0, 1}}));       // semente fora da grade
    VERIFICA(lanca(criarCaminho({1.0}), 2, {}));                // sem sementes
    VERIFICA(lanca(criarCaminho({1.0, 1.0}), 2, {{0, 0, 1}}));  // 3 vértices, largura 2

    // Peso +inf equivale a não haver o arco: o pixel 2 fica inalcançável.
    const FlorestaOtima floresta = ift(criarCaminho({1.0, infinito}), 3, {{0, 0, 5}});
    VERIFICA(std::isinf(floresta.custo[2]));
    VERIFICA_IGUAL(floresta.predecessor[2], -1);
    VERIFICA_IGUAL(floresta.rotulo[2], -1);
    VERIFICA_IGUAL(floresta.rotulo[1], 5);
}

void testeSementesEmGrade() {
    const std::vector<Semente> sementes = sementesEmGrade(5, 4, 2, 2);
    const std::vector<Semente> esperadas = {{1, 1, 0}, {3, 1, 1}, {1, 3, 2}, {3, 3, 3}};
    VERIFICA_IGUAL(sementes.size(), esperadas.size());

    std::set<std::pair<int, int>> coordenadas;
    std::set<int> rotulos;
    for (std::size_t i = 0; i < sementes.size(); ++i) {
        const Semente& semente = sementes[i];
        VERIFICA_IGUAL(semente.x, esperadas[i].x);
        VERIFICA_IGUAL(semente.y, esperadas[i].y);
        VERIFICA_IGUAL(semente.rotulo, esperadas[i].rotulo);
        VERIFICA(semente.x >= 0 && semente.x < 5);
        VERIFICA(semente.y >= 0 && semente.y < 4);
        coordenadas.insert({semente.x, semente.y});
        rotulos.insert(semente.rotulo);
    }
    VERIFICA_IGUAL(coordenadas.size(), sementes.size());
    VERIFICA_IGUAL(rotulos.size(), sementes.size());

    const std::vector<std::array<int, 4>> casosInvalidos = {
        {{0, 5, 1, 1}}, {{5, 5, 0, 1}}, {{5, 5, 1, 0}}, {{5, 5, 6, 1}}, {{5, 5, 1, 6}}};
    for (const auto& caso : casosInvalidos) {
        bool lancou = false;
        try {
            sementesEmGrade(caso[0], caso[1], caso[2], caso[3]);
        } catch (const std::invalid_argument&) {
            lancou = true;
        }
        VERIFICA(lancou);
    }
}

void testeTextoParametrosIFT() {
    Opcoes op;
    op.metodo = "ift";
    op.imagem = "dados/imagens/flor.png";
    VERIFICA_IGUAL(textoParametrosIFT(op), std::string("grade3x3-v8-fmax"));
    op.gradeY = 2;
    op.gradeX = 5;
    op.vizinhanca = 4;
    op.custoIFT = "soma";
    op.mediana = true;
    VERIFICA_IGUAL(textoParametrosIFT(op), std::string("grade2x5-v4-fsum-mediana"));

    // Com CSV: só o nome do arquivo, com "_" trocado por "-"; a pasta não entra no nome.
    op = Opcoes{};
    op.sementes = "dados/sementes/flor_objeto_fundo.csv";
    VERIFICA_IGUAL(textoParametrosIFT(op), std::string("flor-objeto-fundo-v8-fmax"));
    op.sementes = "/outra/pasta/flor_objeto_fundo.csv";
    VERIFICA_IGUAL(textoParametrosIFT(op), std::string("flor-objeto-fundo-v8-fmax"));
    op.custoIFT = "soma";
    VERIFICA_IGUAL(textoParametrosIFT(op), std::string("flor-objeto-fundo-v8-fsum"));

    // O texto passa pela validação de caminhoSaida e vai para <imagem>/ift/<modo>/.
    op.imagem = "dados/imagens/flor.png";
    VERIFICA_IGUAL(caminhoSaida("resultados", "flor", "ift", true, textoParametrosIFT(op), "custo"),
                   std::string("resultados/flor/ift/cinza/flor-objeto-fundo-v8-fsum_custo.png"));
}

// No modo cinza, media, contornos e sementes são desenhadas sobre a imagem em cinza (como na
// F&H), e não sobre a original colorida; todas as saídas têm 3 canais.
void testeSaidasDoModoCinza() {
    const std::string pasta = "build/tmp_teste_ift_saidas";
    std::filesystem::remove_all(pasta);
    // Metade esquerda avermelhada e metade direita azulada.
    Imagem cor{40, 20, 3, std::vector<std::uint8_t>(40 * 20 * 3)};
    for (int y = 0; y < cor.altura; ++y) {
        for (int x = 0; x < cor.largura; ++x) {
            const bool esquerda = x < cor.largura / 2;
            cor.definir(x, y, 0, esquerda ? 200 : 30);
            cor.definir(x, y, 1, 30);
            cor.definir(x, y, 2, esquerda ? 30 : 200);
        }
    }
    const Imagem cinza = cor.emCinza();

    Opcoes op;
    op.metodo = "ift";
    op.imagem = "dados/imagens/duas.png";
    op.modo = "cinza";
    op.saida = pasta;
    op.gradeY = 1;
    op.gradeX = 2;
    VERIFICA_IGUAL(executarIFT(op, cinza, 0.0, 0.0), 0);

    for (const char* tipo : {"regioes", "media", "contornos", "custo", "sementes"}) {
        const auto saida =
            Imagem::carregar(caminhoSaida(pasta, "duas", "ift", true, "grade1x2-v8-fmax", tipo));
        VERIFICA(saida.has_value());
        if (!saida) {
            continue;
        }
        VERIFICA_IGUAL(saida->canais, 3);
        VERIFICA_IGUAL(saida->largura, cinza.largura);
        VERIFICA_IGUAL(saida->altura, cinza.altura);
    }

    // Cada metade é uma região constante: a média é o próprio cinza do pixel.
    const auto media =
        Imagem::carregar(caminhoSaida(pasta, "duas", "ift", true, "grade1x2-v8-fmax", "media"));
    if (media) {
        for (int y = 0; y < cinza.altura; ++y) {
            for (int x = 0; x < cinza.largura; ++x) {
                for (int c = 0; c < 3; ++c) {
                    VERIFICA_IGUAL(static_cast<int>(media->valor(x, y, c)),
                                   static_cast<int>(cinza.valor(x, y, 0)));
                }
            }
        }
    }
    // Longe das sementes, a imagem de sementes mostra o cinza, não a cor original.
    const auto sementes =
        Imagem::carregar(caminhoSaida(pasta, "duas", "ift", true, "grade1x2-v8-fmax", "sementes"));
    if (sementes) {
        for (const auto& [x, y] : {std::pair<int, int>{0, 0}, {39, 19}, {0, 19}, {39, 0}}) {
            for (int c = 0; c < 3; ++c) {
                VERIFICA_IGUAL(static_cast<int>(sementes->valor(x, y, c)),
                               static_cast<int>(cinza.valor(x, y, 0)));
            }
        }
    }
    std::filesystem::remove_all(pasta);
}

// Raiz da árvore de t na floresta: segue P até um pixel sem predecessor.
int raizDe(const FlorestaOtima& floresta, int t) {
    while (floresta.predecessor[t] != -1) {
        t = floresta.predecessor[t];
    }
    return t;
}

// Vários pixels-semente com o mesmo rótulo (1 = objeto nas pontas, 2 = fundo no meio): cada
// semente é raiz da sua árvore, e as árvores de mesmo rótulo formam uma só região.
void testeSementesDistintasComMesmoRotulo() {
    const std::vector<int> intensidades = {0, 0, 0, 255, 255, 255, 0, 0, 0};
    const GrafoImagem grafo = construirGrafo(9, 1, Vizinhanca::Quatro, [&](int a, int b) {
        return std::abs(intensidades[a] - intensidades[b]);
    });
    const FlorestaOtima floresta =
        ift(listaAdjacencia(grafo), 9, {{0, 0, 1}, {8, 0, 1}, {4, 0, 2}});

    VERIFICA((floresta.rotulo == Rotulos{1, 1, 1, 2, 2, 2, 1, 1, 1}));
    VERIFICA((floresta.predecessor == std::vector<int>{-1, 0, 1, 4, -1, 4, 7, 8, -1}));
    VERIFICA_IGUAL(raizDe(floresta, 2), 0);
    VERIFICA_IGUAL(raizDe(floresta, 6), 8);
    VERIFICA_IGUAL(floresta.rotulo[2], floresta.rotulo[6]);
    VERIFICA_IGUAL(contarRegioes(floresta.rotulo), 2);
    for (double custo : floresta.custo) {
        VERIFICA_IGUAL(custo, 0.0);
    }
}

// Platô (todos os pesos 0): todo pixel tem custo 0 a partir das duas sementes, e quem decide
// é o desempate FIFO da fila. As sementes avançam alternadamente, um pixel por vez, e o
// pixel equidistante fica com a semente inserida primeiro.
void testeDesempateFifoNoPlato() {
    const ListaAdjacencia adj = criarCaminho(std::vector<double>(6, 0.0));

    const FlorestaOtima esquerdaPrimeiro = ift(adj, 7, {{0, 0, 1}, {6, 0, 2}});
    VERIFICA((esquerdaPrimeiro.rotulo == Rotulos{1, 1, 1, 1, 2, 2, 2}));
    VERIFICA((esquerdaPrimeiro.predecessor == std::vector<int>{-1, 0, 1, 2, 5, 6, -1}));

    const FlorestaOtima direitaPrimeiro = ift(adj, 7, {{6, 0, 2}, {0, 0, 1}});
    VERIFICA((direitaPrimeiro.rotulo == Rotulos{1, 1, 1, 2, 2, 2, 2}));
    VERIFICA((direitaPrimeiro.predecessor == std::vector<int>{-1, 0, 1, 4, 5, 6, -1}));

    for (std::size_t t = 0; t < adj.size(); ++t) {
        VERIFICA_IGUAL(esquerdaPrimeiro.custo[t], 0.0);
        VERIFICA_IGUAL(direitaPrimeiro.custo[t], 0.0);
    }
}

// Floresta geradora mínima enraizada nas sementes (ligação com a #11). Uma raiz virtual
// r = n liga-se a cada semente por uma aresta de peso 0, posta antes das arestas do grafo;
// como o Kruskal (#3) desempata pela ordem original, essas arestas entram primeiro, e
// nenhuma outra une duas árvores que já contêm sementes. Sem r, sobra uma árvore por
// semente. Para cada pixel, devolve o maior peso no caminho até a raiz (o gargalo; +inf se
// o pixel não se liga a nenhuma semente) e o rótulo da semente da sua árvore (-1 se não há).
struct FlorestaGeradoraEnraizada {
    std::vector<double> gargalo;
    Rotulos rotulo;
};

FlorestaGeradoraEnraizada florestaGeradoraEnraizada(const GrafoImagem& g,
                                                    const std::vector<Semente>& sementes) {
    const int n = g.numVertices();
    GrafoImagem aumentado;
    aumentado.largura = n + 1;
    aumentado.altura = 1;
    std::vector<int> rotuloDaSemente(n + 1, -1);
    for (const Semente& s : sementes) {
        const int pixel = indice(s.x, s.y, g.largura);
        aumentado.arestas.push_back({n, pixel, 0.0});
        rotuloDaSemente[pixel] = s.rotulo;
    }
    aumentado.arestas.insert(aumentado.arestas.end(), g.arestas.begin(), g.arestas.end());
    const ArvoreGeradora arvore = kruskal(aumentado);

    std::vector<std::vector<Vizinho>> vizinhos(n + 1);
    for (const Aresta& e : arvore.arestas) {
        vizinhos[e.a].push_back({e.b, e.peso});
        vizinhos[e.b].push_back({e.a, e.peso});
    }
    const double infinito = std::numeric_limits<double>::infinity();
    std::vector<double> gargalo(n + 1, infinito);
    Rotulos rotulo(n + 1, -1);
    std::vector<bool> visto(n + 1, false);
    std::vector<int> pilha = {n};
    gargalo[n] = 0.0;
    visto[n] = true;
    while (!pilha.empty()) {
        const int v = pilha.back();
        pilha.pop_back();
        for (const Vizinho& u : vizinhos[v]) {
            if (!visto[u.vertice]) {
                visto[u.vertice] = true;
                gargalo[u.vertice] = std::max(gargalo[v], u.peso);
                rotulo[u.vertice] = v == n ? rotuloDaSemente[u.vertice] : rotulo[v];
                pilha.push_back(u.vertice);
            }
        }
    }
    gargalo.pop_back();
    rotulo.pop_back();
    return {gargalo, rotulo};
}

// Contagem de um grupo de configurações na ligação com a MST. falhas conta os pixels em que
// a IFT contradiz a floresta geradora (deve ficar em 0).
struct ContagemMst {
    int configuracoes = 0;
    long long pixels = 0;
    long long rotulosDiferentes = 0;
    long long falhas = 0;
};

// Custo f_max de t partindo só das sementes de um rótulo (+inf se nenhuma tem esse rótulo).
double custoSoDoRotulo(const ListaAdjacencia& adj, int largura,
                       const std::vector<Semente>& sementes, int rotulo, int t) {
    std::vector<Semente> doRotulo;
    for (const Semente& s : sementes) {
        if (s.rotulo == rotulo) {
            doRotulo.push_back(s);
        }
    }
    return doRotulo.empty() ? std::numeric_limits<double>::infinity()
                            : ift(adj, largura, doRotulo).custo[t];
}

// Segue P a partir de t: o caminho deve terminar numa semente de rótulo L(t) e custar C(t)
// (o maior peso dos arcos (P(u), u) percorridos). Pixel inalcançável: custo +inf, sem
// predecessor e rótulo -1.
bool caminhoDePCoerente(const ListaAdjacencia& adj, int largura,
                        const std::vector<Semente>& sementes, const FlorestaOtima& floresta,
                        int t) {
    if (std::isinf(floresta.custo[t])) {
        return floresta.predecessor[t] == -1 && floresta.rotulo[t] == -1;
    }
    double custo = 0.0;
    int u = t;
    for (std::size_t passos = 0; floresta.predecessor[u] != -1; ++passos) {
        if (passos >= adj.size()) {
            return false;  // ciclo em P
        }
        const int pai = floresta.predecessor[u];
        double peso = std::numeric_limits<double>::infinity();
        for (const Vizinho& v : adj[pai]) {
            if (v.vertice == u) {
                peso = std::min(peso, v.peso);
            }
        }
        custo = std::max(custo, peso);
        u = pai;
    }
    const auto raiz = std::find_if(sementes.begin(), sementes.end(), [&](const Semente& s) {
        return indice(s.x, s.y, largura) == u;
    });
    return raiz != sementes.end() && raiz->rotulo == floresta.rotulo[t] &&
           custo == floresta.custo[t];
}

// Compara a IFT (f_max) com a floresta geradora mínima enraizada num grafo. Em TODO pixel t:
// C_IFT(t) é o gargalo, e o caminho de P leva a uma semente de rótulo L(t) com custo C(t).
// Um rótulo só pode diferir num empate, conferido dos dois lados: as sementes do rótulo da
// IFT e as do rótulo da floresta geradora alcançam t, cada grupo sozinho, com custo C_IFT(t).
void compararComFlorestaGeradora(const GrafoImagem& g, const std::vector<Semente>& sementes,
                                 ContagemMst& contagem) {
    const ListaAdjacencia adj = listaAdjacencia(g);
    const FlorestaOtima floresta = ift(adj, g.largura, sementes);
    const FlorestaGeradoraEnraizada mst = florestaGeradoraEnraizada(g, sementes);
    ++contagem.configuracoes;
    for (int t = 0; t < g.numVertices(); ++t) {
        ++contagem.pixels;
        const bool custoIgual = floresta.custo[t] == mst.gargalo[t];
        const bool caminhoCoerente = caminhoDePCoerente(adj, g.largura, sementes, floresta, t);
        VERIFICA(custoIgual);
        VERIFICA(caminhoCoerente);
        bool empate = true;
        if (floresta.rotulo[t] != mst.rotulo[t]) {
            ++contagem.rotulosDiferentes;
            const double custo = floresta.custo[t];
            const bool empateIft =
                custoSoDoRotulo(adj, g.largura, sementes, floresta.rotulo[t], t) == custo;
            const bool empateMst =
                custoSoDoRotulo(adj, g.largura, sementes, mst.rotulo[t], t) == custo;
            VERIFICA(empateIft);
            VERIFICA(empateMst);
            empate = empateIft && empateMst;
        }
        if (!custoIgual || !caminhoCoerente || !empate) {
            ++contagem.falhas;
        }
    }
}

// Sementes em posições distintas, com rótulos sorteados em 1..numRotulos (vários pixels
// podem ter o mesmo rótulo). O embaralhamento é um Fisher-Yates próprio: o padrão fixa a
// sequência do mt19937, mas não o algoritmo de std::shuffle, e assim as configurações (e a
// contagem impressa na ligação com a MST) são as mesmas com qualquer biblioteca padrão.
std::vector<Semente> sementesAleatorias(int largura, int altura, int quantidade, int numRotulos,
                                        std::mt19937& gerador) {
    std::vector<int> pixels(static_cast<std::size_t>(largura) * altura);
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        pixels[i] = static_cast<int>(i);
    }
    for (std::size_t i = pixels.size(); i > 1; --i) {
        std::swap(pixels[i - 1], pixels[gerador() % i]);
    }
    std::vector<Semente> sementes;
    for (int i = 0; i < quantidade && i < static_cast<int>(pixels.size()); ++i) {
        const int rotulo = 1 + static_cast<int>(gerador() % static_cast<unsigned>(numRotulos));
        sementes.push_back({pixels[i] % largura, pixels[i] / largura, rotulo});
    }
    return sementes;
}

void testeLigacaoComFlorestaGeradoraMinima() {
    std::mt19937 gerador(2026);
    // Grupos: imagens com valores 0..3, imagens com valores 0..255 e grafos quaisquer.
    ContagemMst contagens[3];
    const char* const grupos[3] = {"imagens 0..3", "imagens 0..255", "grafos quaisquer"};

    // Imagens pequenas aleatórias, em cinza e em cor, vizinhança 4 e 8. Valores em 0..3
    // provocam muitos empates de peso; em 0..255, poucos.
    for (int i = 0; i < 400; ++i) {
        const int largura = 1 + static_cast<int>(gerador() % 8);
        const int altura = 1 + static_cast<int>(gerador() % 6);
        const int canais = gerador() % 2 == 0 ? 1 : 3;
        const int valores = i % 2 == 0 ? 4 : 256;
        Imagem img{largura, altura, canais,
                   std::vector<std::uint8_t>(static_cast<std::size_t>(largura) * altura * canais)};
        for (auto& v : img.dados) {
            v = static_cast<std::uint8_t>(gerador() % static_cast<unsigned>(valores));
        }
        const Vizinhanca viz = gerador() % 2 == 0 ? Vizinhanca::Quatro : Vizinhanca::Oito;
        const int quantidade = 1 + static_cast<int>(gerador() % 5);
        compararComFlorestaGeradora(construirGrafo(img, viz),
                                    sementesAleatorias(largura, altura, quantidade, 3, gerador),
                                    contagens[i % 2]);
    }

    // Grafos aleatórios quaisquer (largura n, altura 1), às vezes desconexos: o pixel que
    // nenhuma semente alcança tem custo +inf e rótulo -1 nas duas florestas.
    for (int i = 0; i < 400; ++i) {
        const int n = 2 + static_cast<int>(gerador() % 9);
        GrafoImagem g;
        g.largura = n;
        g.altura = 1;
        for (int a = 0; a < n; ++a) {
            for (int b = a + 1; b < n; ++b) {
                if (gerador() % 10 < 3) {
                    g.arestas.push_back({a, b, static_cast<double>(gerador() % 6)});
                }
            }
        }
        const int quantidade = 1 + static_cast<int>(gerador() % 4);
        compararComFlorestaGeradora(g, sementesAleatorias(n, 1, quantidade, 2, gerador),
                                    contagens[2]);
    }

    // "Todos em empates" só é impresso se nenhuma verificação acima falhou.
    ContagemMst total;
    for (int i = 0; i < 3; ++i) {
        std::cout << "  " << grupos[i] << ": " << contagens[i].configuracoes << " configuracoes, "
                  << contagens[i].pixels << " pixels, " << contagens[i].rotulosDiferentes
                  << " rotulos diferentes\n";
        total.configuracoes += contagens[i].configuracoes;
        total.pixels += contagens[i].pixels;
        total.rotulosDiferentes += contagens[i].rotulosDiferentes;
        total.falhas += contagens[i].falhas;
    }
    std::cout << "Ligacao com a MST: " << total.configuracoes << " configuracoes, " << total.pixels
              << " pixels, " << total.rotulosDiferentes << " rotulos diferentes ("
              << (total.falhas == 0 ? std::string("todos em empates de custo")
                                    : std::to_string(total.falhas) + " pixels com falha")
              << ")\n";
}

// A IFT usa só os arcos (s, t) de adj[s]; com uma lista não simétrica (grafo direcionado),
// o custo é o minimax sobre os caminhos orientados. O artigo define a relação de adjacência
// como irreflexiva e não exige simetria (Seção 3).
void testeGrafoDirecionado() {
    // Arcos só para a direita, 0 → 1 → 2 → 3: com a semente em 1, o pixel 0 é inalcançável.
    ListaAdjacencia adj(4);
    adj[0].push_back({1, 3.0});
    adj[1].push_back({2, 1.0});
    adj[2].push_back({3, 2.0});
    const FlorestaOtima floresta = ift(adj, 4, {{1, 0, 7}});
    VERIFICA(std::isinf(floresta.custo[0]));
    VERIFICA_IGUAL(floresta.custo[1], 0.0);
    VERIFICA_IGUAL(floresta.custo[2], 1.0);
    VERIFICA_IGUAL(floresta.custo[3], 2.0);
    VERIFICA((floresta.rotulo == Rotulos{-1, 7, 7, 7}));
    VERIFICA((floresta.predecessor == std::vector<int>{-1, -1, 1, 2}));

    // Grafos direcionados aleatórios contra o minimax por força bruta.
    std::mt19937 gerador(7);
    for (int i = 0; i < 200; ++i) {
        const int n = 2 + static_cast<int>(gerador() % 6);
        ListaAdjacencia arcos(n);
        for (int s = 0; s < n; ++s) {
            for (int t = 0; t < n; ++t) {
                if (s != t && gerador() % 10 < 4) {
                    arcos[s].push_back({t, static_cast<double>(gerador() % 10)});
                }
            }
        }
        const std::vector<Semente> sementes =
            sementesAleatorias(n, 1, 1 + static_cast<int>(gerador() % 2), 2, gerador);
        const FlorestaOtima resultado = ift(arcos, n, sementes);
        const std::vector<double> referencia = custosMinimaxReferencia(arcos, n, sementes);
        for (int t = 0; t < n; ++t) {
            VERIFICA_IGUAL(resultado.custo[t], referencia[t]);
        }
    }
}

// --custo max e --custo soma gravam em arquivos diferentes: a segunda execução não
// sobrescreve a primeira, e os mapas de custo das duas funções diferem.
void testeSaidasSeparadasPorFuncaoDeCusto() {
    const std::string pasta = "build/tmp_teste_ift_custos";
    std::filesystem::remove_all(pasta);
    // Degradê horizontal: f_sum acumula os passos, f_max fica no maior deles.
    Imagem img{30, 10, 1, std::vector<std::uint8_t>(300)};
    for (int y = 0; y < img.altura; ++y) {
        for (int x = 0; x < img.largura; ++x) {
            img.definir(x, y, 0, static_cast<std::uint8_t>(8 * x));
        }
    }
    Opcoes op;
    op.metodo = "ift";
    op.imagem = "dados/imagens/degrade.png";
    op.modo = "cinza";
    op.saida = pasta;
    op.gradeY = 1;
    op.gradeX = 1;

    const auto lerArquivo = [](const std::string& caminho) {
        std::ifstream arquivo(caminho, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(arquivo), {});
    };
    const std::string custoMax =
        caminhoSaida(pasta, "degrade", "ift", true, "grade1x1-v8-fmax", "custo");
    const std::string custoSoma =
        caminhoSaida(pasta, "degrade", "ift", true, "grade1x1-v8-fsum", "custo");

    op.custoIFT = "max";
    VERIFICA_IGUAL(executarIFT(op, img, 0.0, 0.0), 0);
    const std::string bytesMax = lerArquivo(custoMax);
    VERIFICA(!bytesMax.empty());

    op.custoIFT = "soma";
    VERIFICA_IGUAL(executarIFT(op, img, 0.0, 0.0), 0);
    VERIFICA(custoMax != custoSoma);
    VERIFICA_IGUAL(lerArquivo(custoMax), bytesMax);  // a execução com soma não sobrescreveu
    for (const char* tipo : {"regioes", "media", "contornos", "custo", "sementes"}) {
        VERIFICA(std::filesystem::exists(
            caminhoSaida(pasta, "degrade", "ift", true, "grade1x1-v8-fmax", tipo)));
        VERIFICA(std::filesystem::exists(
            caminhoSaida(pasta, "degrade", "ift", true, "grade1x1-v8-fsum", tipo)));
    }

    // Com uma semente no centro, f_max cresce até o passo 8 e para; f_sum continua crescendo.
    const auto mapaMax = Imagem::carregar(custoMax);
    const auto mapaSoma = Imagem::carregar(custoSoma);
    VERIFICA(mapaMax.has_value() && mapaSoma.has_value());
    if (mapaMax && mapaSoma) {
        VERIFICA(mapaMax->dados != mapaSoma->dados);
        VERIFICA_IGUAL(static_cast<int>(mapaMax->valor(0, 5, 0)), 255);
        VERIFICA_IGUAL(static_cast<int>(mapaMax->valor(10, 5, 0)), 255);
        VERIFICA_IGUAL(static_cast<int>(mapaSoma->valor(0, 5, 0)), 255);
        VERIFICA(mapaSoma->valor(10, 5, 0) < 255);
    }
    std::filesystem::remove_all(pasta);
}

// Com --mediana, o filtro entra só no grafo: as visualizações usam a imagem recebida. Numa
// imagem constante com um pixel de ruído impulsivo e uma única semente, a média da região é
// a da imagem original (o ruído puxa para cima), e não a da filtrada (toda igual a 100).
void testeVisualizacoesSemMediana() {
    const std::string pasta = "build/tmp_teste_ift_mediana";
    std::filesystem::remove_all(pasta);
    Imagem img{9, 9, 1, std::vector<std::uint8_t>(81, 100)};
    img.definir(4, 4, 0, 255);

    Opcoes op;
    op.metodo = "ift";
    op.imagem = "dados/imagens/ruido.png";
    op.modo = "cinza";
    op.saida = pasta;
    op.mediana = true;
    op.gradeY = 1;
    op.gradeX = 1;
    VERIFICA_IGUAL(executarIFT(op, img, 0.0, 0.0), 0);

    const auto media = Imagem::carregar(
        caminhoSaida(pasta, "ruido", "ift", true, "grade1x1-v8-fmax-mediana", "media"));
    VERIFICA(media.has_value());
    if (media) {
        // (80 · 100 + 255) / 81 ≈ 101,9: acima de 100 em todos os pixels e canais.
        for (int y = 0; y < img.altura; ++y)
            for (int x = 0; x < img.largura; ++x)
                for (int c = 0; c < 3; ++c)
                    VERIFICA(media->valor(x, y, c) > 100);
    }
    std::filesystem::remove_all(pasta);
}

}  // namespace

int main() {
    testeInicializacaoDasSementes();
    testeSegmentacaoDeDuasRegioes();
    testePredecessoresEPropriedadeDosCustos();
    testeCustosContraReferenciaMinimax();
    testeCustoSomaDijkstra();
    testeSementesDuplicadas();
    testeLeituraCsv();
    testeEntradasInvalidasDaIFT();
    testeSementesEmGrade();
    testeTextoParametrosIFT();
    testeSaidasDoModoCinza();
    testeSementesDistintasComMesmoRotulo();
    testeDesempateFifoNoPlato();
    testeLigacaoComFlorestaGeradoraMinima();
    testeGrafoDirecionado();
    testeSaidasSeparadasPorFuncaoDeCusto();
    testeVisualizacoesSemMediana();
    return resultadoVerifica();
}
