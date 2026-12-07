#include "app/Opcoes.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
// verifica se o metodo existe
bool metodoValido(const std::string& metodo) {
    return metodo == "copia" || metodo == "fh" || metodo == "cousty" || metodo == "ift" ||
           metodo == "arborescencia";
}

// converte um texto em numero real nao negativo
double lerReal(const std::string& texto) {
    try {
        std::size_t pos = 0;
        double valor = std::stod(texto, &pos);
        if (pos == texto.size() && std::isfinite(valor) && valor >= 0) {
            return valor;
        }
    } catch (const std::exception&) {
    }

    throw std::runtime_error("Numero real invalido: " + texto);
}

// converte o valor de uma opcao em real decimal finito nao negativo, citando a opcao no
// erro; recusa o hexadecimal que lerReal aceitaria (0x10 seria lido como 16)
double lerRealDaOpcao(const std::string& opcao, const std::string& texto) {
    try {
        if (texto.find_first_of("xX") == std::string::npos) {
            return lerReal(texto);
        }
    } catch (const std::runtime_error&) {
    }
    throw std::runtime_error("Valor invalido para " + opcao + ": " + texto +
                             " (use um numero decimal >= 0, por exemplo 30 ou 0.5)");
}

// converte um texto em inteiro positivo
int lerInteiro(const std::string& texto) {
    try {
        std::size_t pos = 0;
        int valor = std::stoi(texto, &pos);
        if (pos == texto.size() && valor > 0) {
            return valor;
        }
    } catch (const std::exception&) {
    }

    throw std::runtime_error("Inteiro positivo invalido: " + texto);
}

// converte o valor de uma opcao em inteiro positivo, citando a opcao no erro
int lerInteiroDaOpcao(const std::string& opcao, const std::string& texto) {
    try {
        return lerInteiro(texto);
    } catch (const std::runtime_error&) {
    }
    throw std::runtime_error("Valor invalido para " + opcao + ": " + texto +
                             " (use um inteiro >= 1)");
}

// converte uma lista de lambdas em vetor
std::vector<double> lerLambdas(const std::string& texto) {
    std::vector<double> lambdas;
    std::size_t inicio = 0;

    while (true) {
        std::size_t fim = texto.find(',', inicio);

        std::string parte =
            texto.substr(inicio, fim == std::string::npos ? std::string::npos : fim - inicio);
        if (parte.empty()) {
            throw std::runtime_error("Lista de lambdas invalida: " + texto);
        }

        lambdas.push_back(lerRealDaOpcao("--lambdas", parte));

        if (fim == std::string::npos) {
            break;
        }
        inicio = fim + 1;
    }
    return lambdas;
}

// interpreta uma grade LxC (linhas x colunas, inteiros positivos)
void lerGrade(const std::string& texto, Opcoes& op) {
    const std::string erroFormato =
        "Grade invalida: " + texto + ". Utilize o formato LxC, por exemplo 3x3";

    const std::size_t pos = texto.find('x');
    if (pos == std::string::npos) {
        throw std::runtime_error(erroFormato);
    }

    // uma parte vazia (3x, x3) ou não positiva também é erro de formato da grade
    try {
        op.gradeY = lerInteiro(texto.substr(0, pos));
        op.gradeX = lerInteiro(texto.substr(pos + 1));
    } catch (const std::runtime_error&) {
        throw std::runtime_error(erroFormato);
    }
}

// Verifica se uma opcao pertence ao metodo escolhido
void exigirMetodo(const Opcoes& op, const std::string& metodo, const std::string& opcao) {
    if (op.metodo != metodo) {
        throw std::runtime_error(opcao + " pertence ao metodo " + metodo);
    }
}

// verifica se um arquivo existe
bool arquivoExiste(const std::string& caminho) {
    std::error_code erro;
    return std::filesystem::is_regular_file(caminho, erro);
}
}  // namespace

// Interpreta os argumentos recebidos pelo terminal
std::optional<Opcoes> interpretarOpcoes(int argc, const char* const argv[], std::string& erro) {
    Opcoes op;
    erro.clear();

    try {
        // permite executar somente --ajuda
        if (argc == 2 && std::string(argv[1]) == "--ajuda") {
            op.ajuda = true;
            return op;
        }

        if (argc < 3) {
            throw std::runtime_error("Informe o metodo e a imagem. Utilize --ajuda");
        }

        op.metodo = argv[1];

        if (!metodoValido(op.metodo)) {
            throw std::runtime_error("Metodo desconhecido: " + op.metodo);
        }

        if (argc == 3 && std::string(argv[2]) == "--ajuda") {
            op.ajuda = true;
            return op;
        }

        op.imagem = argv[2];

        bool informouGrade = false;
        bool informouSementes = false;

        // percorre as opcoes informadas
        for (int i = 3; i < argc; i++) {
            std::string opcao = argv[i];

            // obtem o argumento seguinte
            auto proximoValor = [&]() -> std::string {
                if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                    throw std::runtime_error("Valor ausente para " + opcao);
                }

                std::string valor = argv[++i];

                if (valor.empty()) {
                    throw std::runtime_error("Valor vazio para " + opcao);
                }
                return valor;
            };

            // opcoes comuns
            if (opcao == "--ajuda") {
                op.ajuda = true;
                return op;
            }

            else if (opcao == "--modo") {
                op.modo = proximoValor();

                if (op.modo != "cinza" && op.modo != "cor") {
                    throw std::runtime_error("Modo deve ser cinza ou cor");
                }
            }

            else if (opcao == "--vizinhanca") {
                const std::string valor = proximoValor();
                if (valor != "4" && valor != "8") {
                    throw std::runtime_error("Vizinhanca deve ser 4 ou 8: " + valor);
                }
                op.vizinhanca = valor == "4" ? 4 : 8;
            }

            else if (opcao == "--saida") {
                op.saida = proximoValor();
            }

            else if (opcao == "--mediana") {
                op.mediana = true;
            }

            else if (opcao == "--metricas") {
                op.metricas = proximoValor();
            }

            // Felzenszwalb e Huttenlocher
            else if (opcao == "--k") {
                exigirMetodo(op, "fh", opcao);
                op.k = lerRealDaOpcao(opcao, proximoValor());
            }

            else if (opcao == "--tam-min") {
                exigirMetodo(op, "fh", opcao);
                op.tamMin = lerInteiroDaOpcao(opcao, proximoValor());
            }

            else if (opcao == "--sigma") {
                exigirMetodo(op, "fh", opcao);
                op.sigma = lerRealDaOpcao(opcao, proximoValor());
            }

            else if (opcao == "--estrategia-cor") {
                exigirMetodo(op, "fh", opcao);
                op.estrategiaCor = proximoValor();

                if (op.estrategiaCor != "canais" && op.estrategiaCor != "rgb") {
                    throw std::runtime_error("Estrategia de cor deve ser canais ou rgb");
                }
            }

            // Cousty
            else if (opcao == "--lambdas") {
                exigirMetodo(op, "cousty", opcao);
                op.lambdas = lerLambdas(proximoValor());
            }

            else if (opcao == "--curva") {
                exigirMetodo(op, "cousty", opcao);
                op.curva = proximoValor();
            }

            // Image Foresting Transform
            else if (opcao == "--sementes") {
                exigirMetodo(op, "ift", opcao);
                op.sementes = proximoValor();
                informouSementes = true;
            }

            else if (opcao == "--grade") {
                exigirMetodo(op, "ift", opcao);
                lerGrade(proximoValor(), op);
                informouGrade = true;
            }

            else if (opcao == "--custo") {
                exigirMetodo(op, "ift", opcao);
                op.custoIFT = proximoValor();
                if (op.custoIFT != "max" && op.custoIFT != "soma") {
                    throw std::runtime_error("Custo da IFT deve ser max ou soma");
                }
            }

            // Arborescencia
            else if (opcao == "--lambda") {
                exigirMetodo(op, "arborescencia", opcao);
                op.lambda = lerRealDaOpcao(opcao, proximoValor());
            }

            else if (opcao == "--alfa") {
                exigirMetodo(op, "arborescencia", opcao);
                op.alfa = lerRealDaOpcao(opcao, proximoValor());
            }

            // Opcao desconhecida
            else {
                throw std::runtime_error("Opcao desconhecida: " + opcao);
            }
        }

        // a mediana e as metricas valem para os metodos de segmentacao, nao para o copia
        if (op.metodo == "copia" && (op.mediana || !op.metricas.empty())) {
            throw std::runtime_error("--mediana e --metricas nao valem no metodo copia");
        }

        std::error_code erroImagem;
        if (!std::filesystem::exists(op.imagem, erroImagem)) {
            throw std::runtime_error("Imagem inexistente: " + op.imagem);
        }
        if (!arquivoExiste(op.imagem)) {
            throw std::runtime_error("Nao e um arquivo: " + op.imagem);
        }

        // sementes e grade sao alternativas
        if (informouGrade && informouSementes) {
            throw std::runtime_error("Utilize --sementes ou --grade, nao ambos");
        }

        if (informouSementes) {
            std::error_code erroSementes;
            if (!std::filesystem::exists(op.sementes, erroSementes)) {
                throw std::runtime_error("Arquivo de sementes inexistente: " + op.sementes);
            }
            if (!arquivoExiste(op.sementes)) {
                throw std::runtime_error("Sementes nao sao um arquivo: " + op.sementes);
            }
        }

        return op;
    } catch (const std::exception& e) {
        erro = e.what();
        return std::nullopt;
    }
}

// exibe as instruções de utilização
void mostrarAjuda() {
    std::cout << "Uso: grafoseg <metodo> <imagem> [opcoes]\n"
                 "\n"
                 "Metodos:\n"
                 "  copia          Leitura e escrita de imagem\n"
                 "  fh             Felzenszwalb e Huttenlocher\n"
                 "  cousty         Segmentacao hierarquica\n"
                 "  ift            Image Foresting Transform\n"
                 "  arborescencia  Arborescencia geradora minima (grafo direcionado)\n"
                 "\n"
                 "Opcoes comuns:\n"
                 "  --modo cinza|cor       (padrao: cor)\n"
                 "  --vizinhanca 4|8       (padrao: 8)\n"
                 "  --saida <pasta>        (padrao: saida)\n"
                 "  --mediana              (padrao: desativado; nao vale no copia)\n"
                 "  --metricas <csv>       (padrao: nenhum; nao vale no copia)\n"
                 "  --ajuda                Exibe esta ajuda\n"
                 "\n"
                 "Opcoes de fh:\n"
                 "  --k <real>             (padrao: 300)\n"
                 "  --tam-min <inteiro>    (padrao: 20)\n"
                 "  --sigma <real>         (padrao: 0.8)\n"
                 "  --estrategia-cor canais|rgb (padrao: canais)\n"
                 "\n"
                 "Opcoes de cousty:\n"
                 "  --lambdas <lista>      (padrao: 10,20,40,80)\n"
                 "  --curva <csv>          Acrescenta a curva regioes x lambda, com\n"
                 "                         lambda = 0..255, da mesma MST e sem figuras.\n"
                 "                         Colunas: imagem,modo,vizinhanca,mediana,lambda,\n"
                 "                         regioes (mediana: 0 ou 1) (padrao: nenhum)\n"
                 "\n"
                 "Opcoes de ift:\n"
                 "  --sementes <csv>       Arquivo de sementes\n"
                 "  --grade LxC            (padrao: 3x3)\n"
                 "  --custo max|soma       (padrao: max)\n"
                 "\n"
                 "Opcoes de arborescencia:\n"
                 "  --lambda <real>        Custo do arco da raiz virtual (padrao: 30)\n"
                 "  --alfa <real>          Peso da subida de intensidade, 0 = simetrico\n"
                 "                         (padrao: 1.0)\n";
}
