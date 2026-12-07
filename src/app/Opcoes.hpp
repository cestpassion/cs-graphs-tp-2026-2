#pragma once

#include <optional>
#include <string>
#include <vector>

struct Opcoes {
    // Argumentos principais
    std::string metodo;
    std::string imagem;

    // Opcoes comuns
    std::string modo = "cor";
    int vizinhanca = 8;
    std::string saida = "saida";
    bool mediana = false;
    std::string metricas;
    bool ajuda = false;

    // Felzenszwalb e Huttenlocher
    double k = 300.0;
    int tamMin = 20;
    double sigma = 0.8;
    std::string estrategiaCor = "canais";

    // Cousty
    std::vector<double> lambdas = {10, 20, 40, 80};
    std::string curva;  // CSV da curva regioes x lambda (vazio: nao grava)

    // Image Foresting Transform
    std::string sementes;
    int gradeX = 3;
    int gradeY = 3;
    std::string custoIFT = "max";

    // Arborescencia
    double lambda = 30.0;
    double alfa = 1.0;
};

// interpreta e valida os argumentos da linha de comando
std::optional<Opcoes> interpretarOpcoes(int argc, const char* const argv[], std::string& erro);

// mostra as instruções de utilização
void mostrarAjuda();
