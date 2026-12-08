#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros da F&H no nome das saídas e na coluna "parametros" do CSV, com os termos
// separados por "-" (ver caminhoSaida): por exemplo "k300-min20-s0.8-canais-v8", seguido de
// "-mediana" com --mediana. A vizinhança sempre aparece, para que as saídas de v4 e v8 não
// se sobrescrevam. A estratégia de cor só aparece quando a imagem segmentada tem 3 canais
// (canais == 3): no modo cinza e numa imagem de 1 canal ela não tem efeito. Os números saem de
// numeroNoNome: lança std::invalid_argument se k ou sigma não forem finitos, se o texto não os
// representar exatamente (mais de 6 casas decimais, como k 1e-7, que viraria "k0") ou se passar
// de 20 caracteres (k 1e300).
std::string textoParametrosFH(const Opcoes& op, int canais);

// Executa grafoseg fh: segmenta img (já no modo pedido), grava as saídas regioes, media e
// contornos e, com --metricas, acrescenta a medição. msLeitura é o tempo de leitura do
// arquivo e msConversao o da conversão para cinza (0 no modo cor), ambos medidos pelo main;
// msConversao entra em ms_preproc. Se textoParametrosFH recusar k ou sigma, informa no stderr e
// devolve 1 antes de segmentar. Devolve o código de saída do programa.
int executarFH(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao);
