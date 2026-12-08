#pragma once

#include <vector>

#include "grafo/GrafoImagem.hpp"
#include "grafo/Kruskal.hpp"
#include "imagem/Imagem.hpp"
#include "segmentacao/Rotulos.hpp"

// Segmentação hierárquica de Cousty, Najman, Kenmochi e Guimarães (JMIV, 2018).
//
// Para um limiar λ, as λ-quasi-flat zones (λ-QFZ) são os componentes conexos do grafo que
// mantém só as arestas leves: dois pixels estão na mesma zona se EXISTE um caminho entre eles
// cujas arestas pesam todas no máximo λ (convenção do código, ver abaixo), mesmo que outros
// caminhos passem por arestas pesadas. Aumentar λ só acrescenta arestas; logo, as partições
// são encaixadas e formam uma hierarquia. Pelo Teorema 4 do artigo, uma MST tem a mesma
// hierarquia de quasi-flat zones que o grafo, e nenhum subgrafo próprio dela a preserva: por
// isso basta trabalhar com as n − 1 arestas da MST.
//
// Convenção de λ em relação ao artigo. O artigo usa desigualdade estrita: o conjunto de nível
// λ é w_λ = {u ∈ E | w(u) < λ} (Eq. 1), com λ inteiro, a partição de nível λ é a dos
// componentes conexos de (V, w_λ) (Eq. 2) e a hierarquia é a sequência dessas partições
// (Eq. 3). Aqui o corte λ usa w ≤ λ. Com pesos inteiros (modo cinza), w ≤ λ ⇔ w < λ + 1, e o
// corte λ do código é a partição de nível λ + 1 do artigo: λ = 0 aqui dá as zonas planas
// (componentes das arestas de peso 0), que no artigo são o nível 1; o nível 0 do artigo só tem
// singletons, pois todo peso é ≥ 0, e corresponde aqui a qualquer λ < 0. A saliência do artigo
// (Eq. 6) é min{λ | x e y na mesma região do nível λ} − 1; esse mínimo é m + 1, em que m é o
// maior peso do caminho de x a y na MST, e a saliência daqui é o menor λ com x e y no mesmo
// corte w ≤ λ, que é m: os valores coincidem, porque o −1 compensa o "<". Com pesos reais
// (modo cor), o artigo troca os pesos pelos seus postos por uma bijeção crescente (Seção 3):
// a hierarquia é a mesma, e a saliência daqui é o peso original no lugar do posto.

// Árvore de partições binária (a binary partition tree by altitude ordering citada no artigo):
// cada união do Kruskal cria um nó com altitude = peso da aresta. Folhas 0..n−1 são os pixels;
// nós internos n..2n−2. Raiz: pai = −1.
struct ArvoreParticoes {
    std::vector<int> pai;
    std::vector<double> altitude;  // 0 nas folhas; não decresce do filho para o pai
};

// Árvore de partições de mst: percorre as arestas em ordem não decrescente de peso e cria
// um nó interno por união, com altitude = peso da aresta. O(n log n).
ArvoreParticoes arvoreDeParticoes(const ArvoreGeradora& mst);

// Corte λ: componentes da MST restrita às arestas com w ≤ λ, rotulados de 0 a R − 1
// na ordem em que aparecem na imagem.
Rotulos zonasQuasePlanas(const ArvoreGeradora& mst, double lambda);

// Número de regiões do corte λ sem montar os rótulos: n − #{arestas da MST com w ≤ λ}.
int numRegioes(const ArvoreGeradora& mst, double lambda);

// Curva regiões × λ: numRegioes(mst, λ) para cada λ de lambdas, na mesma ordem. Os pesos da
// MST são ordenados uma única vez, e cada λ custa uma busca binária: O(n log n + L log n) para
// L valores de λ, em vez de O(L · n).
std::vector<int> curvaRegioes(const ArvoreGeradora& mst, const std::vector<double>& lambdas);

// Mapa de saliência Ψ(w) = Φ(QFZ(G, w)) (Eq. 9 do artigo): um valor por aresta de g, na mesma
// ordem de g.arestas. A saliência de {x, y} é o menor λ em que x e y ficam na mesma λ-QFZ, ou
// seja, a altitude do ancestral comum mais baixo de x e y na árvore de partições, que é o maior
// peso do caminho de x a y na MST (+inf se x e y estiverem em componentes diferentes de um
// grafo desconexo). Vale para TODAS as arestas de g: nas da MST é o próprio peso, e nas demais
// pode ser menor (Ψ(w) ≤ w, Propriedade 3 do artigo). Lança std::invalid_argument se t não for
// a árvore de partições de um grafo com g.numVertices() pixels.
std::vector<double> mapaSaliencia(const GrafoImagem& g, const ArvoreParticoes& t);

// Visualização do mapa de saliência em 3 canais iguais (RGB, como as demais saídas): cada pixel
// recebe a maior saliência s das suas arestas, e o valor finito s vira 255 · √(s / máx), com
// máx = maior saliência finita; +inf vira 255 (branco), como em mapaEmCinza.
// - É só uma visualização: quem determina a hierarquia (Teorema 1 do artigo) é o mapa nas
//   ARESTAS, e o máximo por pixel perde informação. Numa linha de 4 pixels, as saliências
//   (5, 0, 5) e (5, 5, 5) dão a mesma figura, mas o corte λ = 0 tem 3 regiões na primeira e 4
//   na segunda. A representação fiel do artigo, na vizinhança 4, usa um complexo cúbico (grade
//   de Khalimsky, Fig. 5(e, f)): cada pixel é um quadrado de valor 0, cada aresta é o lado
//   comum de dois quadrados, com a saliência, e cada canto recebe o maior valor dos seus lados.
// - A escala começa em 0, e não no menor valor como em mapaEmCinza, porque a saliência 0 tem
//   significado: o pixel está no interior de uma zona plana (todas as suas arestas ligam pixels
//   já unidos em λ = 0) e fica preto.
// - A raiz quadrada é só um realce da figura: é crescente, então preserva a ordem das
//   saliências (e a hierarquia que a figura mostra), com 0 → 0 e máx → 255. Na escala linear a
//   figura ficava quase toda preta: alguns pixels isolados de saliência alta definem o máximo,
//   e em coffee, camera e astronaut de 77% a 91% dos pixels ficavam abaixo de 32; com a raiz,
//   os contornos dos objetos ficam visíveis.
// Lança std::invalid_argument se saliencia.size() != g.arestas.size().
Imagem imagemSaliencia(const GrafoImagem& g, const std::vector<double>& saliencia);
