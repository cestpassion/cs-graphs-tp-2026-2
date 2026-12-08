#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros da IFT no nome das saídas e na coluna "parametros" do CSV, com os termos
// separados por "-" (ver caminhoSaida): a origem das sementes, a vizinhança, a função de
// custo ("fmax" ou "fsum") e, com --mediana, "-mediana". A origem é o nome do CSV sem pasta
// nem extensão, com "_" trocado por "-" (dados/sementes/flor_1.csv → "flor-1-v8-fmax"), ou
// a grade LxC ("grade3x3-v8-fmax"). Nada depende do caminho absoluto, então a mesma
// execução gera os mesmos nomes em qualquer pasta ou máquina.
std::string textoParametrosIFT(const Opcoes& op);

// Executa grafoseg ift: lê as sementes (--sementes) ou as gera em grade (--grade), segmenta
// img (já no modo pedido) e grava as saídas regioes, media, contornos, custo e sementes; com
// --metricas, acrescenta a medição. msLeitura é o tempo de leitura do arquivo e msConversao
// o da conversão para cinza (0 no modo cor), ambos medidos pelo main; msConversao entra em
// ms_preproc. Como na F&H, as visualizações usam img sem filtros: no modo cinza, media,
// contornos e sementes são desenhadas sobre a imagem em cinza. O mapa de custo vem de
// mapaEmCinza (sementes em preto, custo máximo em branco e +inf, pixel inalcançável, também
// em branco). Devolve o código de saída do programa.
int executarIFT(const Opcoes& op, const Imagem& img, double msLeitura, double msConversao);
