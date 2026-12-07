#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros da F&H no nome das saídas e na coluna "parametros" do CSV, com os termos
// separados por "-" (ver caminhoSaida): por exemplo "k300-min20-s0.8-canais-v8", seguido de
// "-mediana" com --mediana. A vizinhança sempre aparece, para que as saídas de v4 e v8 não
// se sobrescrevam. A estratégia de cor só aparece quando a imagem segmentada tem 3 canais
// (canais == 3): no modo cinza e numa imagem de 1 canal ela não tem efeito.
std::string textoParametrosFH(const Opcoes& op, int canais);

// Executa grafoseg fh: segmenta img (já no modo pedido), grava as saídas regioes, media e
// contornos e, com --metricas, acrescenta a medição. msLeitura é o tempo de leitura do
// arquivo e msConversao o da conversão para cinza (0 no modo cor), ambos medidos pelo main;
// msConversao entra em ms_preproc. Devolve o código de saída do programa.
int executarFH(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao);
