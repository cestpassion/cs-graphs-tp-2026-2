#pragma once
#include <string>

// Número em texto para os nomes de saída: locale clássico (ponto decimal), sem notação
// científica, com no máximo 6 casas decimais e sem zeros à direita nem ponto final. Por
// exemplo, 300 → "300", 0.8 → "0.8", 2.5 → "2.5" e 1e9 → "1000000000". Como o valor é
// arredondado para 6 casas, módulos abaixo de 5e-7 viram "0" (e 1e-7 tem o mesmo nome que 0).
// Todos os métodos usam esta função para escrever os seus parâmetros. Lança
// std::invalid_argument se o valor não for finito.
std::string textoNumero(double valor);

// textoNumero(valor) para o nome das saídas, validado antes de segmentar: lança
// std::invalid_argument, citando o parametro, se o texto não representar o valor
// exatamente (mais de 6 casas decimais) ou passar de 20 caracteres. Sem isso, alfa 1e-7
// viraria "alfa0" e sobrescreveria outra saída, e um valor enorme geraria um nome de
// arquivo longo demais só depois de segmentar a imagem toda.
std::string numeroNoNome(const std::string& parametro, double valor);

// Monta o caminho <pasta>/<imagem>/<metodo>/<cinza|cor>/<parametros>_<tipo>.png. Dentro de
// parametros os termos são separados por "-" (ex.: "k300-min20-s0.8-canais-v8"), porque o
// "_" separa os parâmetros do tipo. Lança std::invalid_argument se parametros ou tipo
// forem vazios ou contiverem "_", "/" ou "\".
std::string caminhoSaida(const std::string& pasta, const std::string& imagem,
                         const std::string& metodo, bool cinza, const std::string& parametros,
                         const std::string& tipo);
// Campo de texto do CSV: entre aspas, com as aspas internas duplicadas.
std::string campoCsv(const std::string& valor);

// Acrescenta linhas (cada uma terminada por '\n') ao CSV, criando as pastas e escrevendo antes
// o cabeçalho (sem '\n') quando o arquivo não existe ou está vazio. Lança std::runtime_error se
// o arquivo já tiver outro cabeçalho (outras colunas), sem gravar nada, ou se não puder ser
// aberto ou gravado (por exemplo, disco cheio). Não deve ser chamada por vários processos ao
// mesmo tempo no mesmo arquivo.
void acrescentarCsv(const std::string& arquivoCsv, const std::string& cabecalho,
                    const std::string& linhas);

// Uma linha do CSV de métricas; os tempos são em milissegundos.
struct Medicao {
    std::string imagem, metodo, modo, parametros;
    int largura, altura, vizinhanca, regioes;
    double msLeitura, msPreproc, msGrafo, msSegmentacao, msSaida;
};

// Acrescenta m como uma linha ao CSV, criando as pastas e o cabeçalho quando necessário.
// Os tempos são gravados com 3 casas decimais fixas, sem notação científica. Lança
// std::runtime_error se o arquivo já tiver outras colunas ou não puder ser aberto ou gravado
// (por exemplo, disco cheio). Não deve ser chamada por vários processos ao mesmo tempo no
// mesmo arquivo.
void registrarMedicao(const std::string& arquivoCsv, const Medicao& m);
