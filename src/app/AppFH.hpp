#pragma once

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Executa grafoseg fh: segmenta img (já no modo pedido), grava as saídas regioes, media e
// contornos e, com --metricas, acrescenta a medição. msLeitura é o tempo de leitura da
// imagem medido pelo main. Devolve o código de saída do programa.
int executarFH(const Opcoes& op, const Imagem& img, double msLeitura);
