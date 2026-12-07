#pragma once

#include <string>

#include "app/Opcoes.hpp"
#include "imagem/Imagem.hpp"

// Parâmetros da arborescência no nome das saídas e na coluna "parametros" do CSV, com os
// termos separados por "-" (ver caminhoSaida): por exemplo "lambda30-alfa1-v8", seguido de
// "-mediana" com --mediana ("lambda12.5-alfa0-v4-mediana"). Os números saem de textoNumero.
// A vizinhança sempre aparece, para que as saídas de v4 e v8 não se sobrescrevam, e alfa
// também, para que a versão simétrica (alfa0) e a assimétrica fiquem lado a lado. Lança
// std::invalid_argument se lambda ou alfa não forem finitos ou se o texto não os
// representar exatamente (mais de 6 casas decimais, como alfa 1e-7, que viraria "alfa0")
// ou passar de 20 caracteres (lambda 1e300).
std::string textoParametrosArborescencia(const Opcoes& op);

// Executa grafoseg arborescencia: constrói o grafo direcionado de img (já no modo pedido)
// com op.alfa, segmenta pela arborescência geradora mínima com raiz virtual de custo
// op.lambda, grava as saídas regioes, media e contornos e, com --metricas, acrescenta a
// medição. msLeitura é o tempo de leitura do arquivo e msConversao o da conversão para
// cinza (0 no modo cor), ambos medidos pelo main; msConversao entra em ms_preproc. Erros
// nos parâmetros, no grafo, na segmentação ou nas saídas são informados no stderr e
// devolvem 1. Devolve o código de saída do programa.
int executarArborescencia(const Opcoes& op, const Imagem& img, double msLeitura,
                          double msConversao);
