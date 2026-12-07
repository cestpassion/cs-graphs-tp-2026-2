#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros da IFT no nome das saídas e na coluna "parametros" do CSV.
std::string textoParametrosIFT(const Opcoes& op);

// Executa grafoseg ift: lê as sementes (--sementes) ou as gera em grade (--grade), segmenta
// img (já no modo pedido) e grava as saídas regioes, media, contornos, custo e sementes; com
// --metricas, acrescenta a medição. msLeitura é o tempo de leitura do arquivo e msConversao
// o da conversão para cinza (0 no modo cor), ambos medidos pelo main; msConversao entra em
// ms_preproc. Devolve o código de saída do programa.
int executarIFT(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao);
