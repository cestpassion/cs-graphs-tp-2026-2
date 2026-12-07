#pragma once
#include <string>

// Monta o caminho de um PNG de saída a partir dos seus identificadores.
std::string caminhoSaida(const std::string& pasta, const std::string& imagem,
                         const std::string& metodo, bool cinza, const std::string& parametros,
                         const std::string& tipo);
struct Medicao {
    std::string imagem, metodo, modo, parametros;
    int largura, altura, vizinhanca, regioes;
    double msLeitura, msPreproc, msGrafo, msSegmentacao, msSaida;
};
// Acrescenta medição ao CSV e cria o cabeçalho quando necessário.
void registrarMedicao(const std::string& arquivoCsv, const Medicao& m);
