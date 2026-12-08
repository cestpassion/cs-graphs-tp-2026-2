# Imagens e sementes para os experimentos

Conjunto de imagens dos experimentos (issue #9). Todas as imagens têm até 800 pixels no lado maior, são PNG sem alfa e mantêm suas dimensões originais. Todos os métodos, inclusive a arborescência, rodam nas seis imagens. Os números da seção [Validação das sementes](#validação-das-sementes) servem só para conferir as sementes; não são os resultados do relatório.

| Arquivo | Tamanho, canais | Uso sugerido | Origem e licença |
| --- | --- | --- | --- |
| `formas_ruido.png` | 96 × 96, RGB | Duas formas contra o fundo, com ruído; contraste quase só cromático; tem gabarito | Gerada por `scripts/gerar_sinteticas.py` para este projeto; disponibilizada sob a licença MIT do repositório |
| `isoluminante.png` | 96 × 96, RGB | Contraste cromático que desaparece na conversão de luminância; tem gabarito | Gerada por `scripts/gerar_sinteticas.py` para este projeto; disponibilizada sob a licença MIT do repositório |
| `astronaut.png` | 512 × 512, RGB | Pessoa e fundo distintos | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/astronaut.png); NASA, sem restrições conhecidas, domínio público segundo a [documentação](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/_fetchers.py) |
| `coffee.png` | 600 × 400, RGB | Xícara, café e texturas | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/coffee.png); foto de Rachel Michetti, CC0 segundo a documentação acima |
| `chelsea.png` | 451 × 300, RGB | Textura e contornos de um gato; foto de menor contraste do conjunto | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/chelsea.png); foto de Stefan van der Walt, CC0 segundo a documentação acima |
| `camera.png` | 512 × 512, 1 canal (cinza) | Imagem originalmente em níveis de cinza | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/camera.png); foto de Lav Varshney, CC0 segundo a documentação acima |

As fotografias foram obtidas dos arquivos da versão indicada, sem redimensionamento ou alterações. São amostras de conveniência, não um benchmark abrangente.

**Contraste.** Desvio-padrão da luminância (`0,299 R + 0,587 G + 0,114 B`) sobre todos os pixels: astronaut 75,1; camera 73,6; coffee 58,1; **chelsea 32,1**. A chelsea é a fotografia de menor contraste do conjunto: o gato ocupa quase toda a foto e o fundo é desfocado, com bordas difusas. As sintéticas têm contraste de luminância ainda menor por construção (formas_ruido 7,9; isoluminante 0,03), por isso ficam fora dessa comparação. Nenhuma foto foi escolhida só por esse critério.

**camera tem 1 canal.** A imagem é lida com um canal só, e o grafo usa o peso `|p − q|` nos dois modos. Por isso cinza e cor dão o mesmo resultado; na validação abaixo, as saídas da IFT nos dois modos são idênticas.

## Imagens sintéticas

Execute `python3 scripts/gerar_sinteticas.py` (no Windows, `python`) na raiz, com Pillow instalado. O gerador usa semente aleatória fixa 2026. Ele sobrescreve somente as duas imagens sintéticas e seus gabaritos.

Os gabaritos em `gabaritos/` são PNG de um canal com valores inteiros **0 e 1**, sem transparência: 0 representa fundo ou metade esquerda, e 1 representa as formas ou metade direita. Na imagem com ruído, as duas formas compartilham a classe 1; o gabarito descreve classes, não identificadores únicos de componentes.

Na imagem com ruído, as cores-base `(190, 65, 50)` das formas e `(45, 105, 160)` do fundo têm luminâncias 100,7 e 93,3: **diferença de 7,3**. O ruído uniforme de ±18 por canal dá à luminância desvio-padrão de **7,1** (medido: 7,2 nas formas e 7,1 no fundo). Em cinza, portanto, o salto na fronteira tem o tamanho das variações do ruído dentro de cada classe, e um método que só compara a luminância de vizinhos não tem como separar as formas. Em cor, a distância entre as cores-base é cerca de 108 na escala dos pesos, muito acima do ruído. A imagem mostra a informação perdida na conversão para cinza; não é um caso em que se espere acerto em cinza.

Na imagem isoluminante, as metades RGB `(255, 0, 0)` e `(0, 130, 0)` têm luminâncias 76,245 e 76,31 pela fórmula do projeto. Com arredondamento, ambas se tornam 76, e todas as arestas do grafo em cinza têm peso 0. A segmentação em cinza fica decidida pelo critério de desempate e pela posição das sementes, não pelo conteúdo da imagem.

## Sementes para IFT

Cada imagem tem um CSV com o mesmo nome em `sementes/`, cabeçalho `x,y,rotulo` e coordenadas inteiras, com origem `(0,0)` no canto superior esquerdo, sem linha em branco no fim. Os pontos foram escolhidos visualmente, longe das bordas difusas entre objeto e fundo; alguns ficam perto de bordas internas do objeto, como a do olho da chelsea e a do emblema da astronaut. Use os mesmos arquivos nos modos cinza e cor. Os rótulos são 1 (objeto) e 2 (fundo); na isoluminante, que não tem objeto, marcam as duas metades:

| Imagem | Rótulo 1 | Rótulo 2 |
| --- | --- | --- |
| formas_ruido | as duas formas, 2 pontos em cada | fundo azul, 4 pontos |
| isoluminante | metade esquerda (vermelha), 3 pontos | metade direita (verde), 3 pontos |
| astronaut | astronauta: cabelo, rosto, gola preta, traje laranja e borda do emblema do peito, 8 pontos | parede cinza-clara e bandeira, 8 pontos |
| coffee | xícara (borda branca e corpo), café e pires, 6 pontos | mesa de madeira, canto escuro superior esquerdo e sombra abaixo do pires, 8 pontos |
| chelsea | gato: as duas orelhas, canto interno e íris do olho à direita na imagem, dorso do focinho, face abaixo desse olho, queixo e pelo do canto inferior esquerdo, 8 pontos | fundo desfocado do canto superior esquerdo e do lado direito, 6 pontos |
| camera | casaco escuro do fotógrafo, 3 pontos | céu e gramado, inclusive entre as pernas do tripé, 7 pontos |

Correspondência entre rótulo de semente e classe do gabarito:

| Imagem | Rótulo 1 | Rótulo 2 |
| --- | --- | --- |
| formas_ruido | classe 1 (formas) | classe 0 (fundo) |
| isoluminante | classe 0 (metade esquerda) | classe 1 (metade direita) |

## Validação das sementes

IFT com custo `f_max`, vizinhança 8, nos dois modos, com a implementação da PR #18. A fração é a parte dos pixels da imagem que recebe o rótulo 1. A acurácia é a fração de pixels cujo rótulo corresponde à classe do gabarito, pela tabela acima. As imagens naturais não têm gabarito; nelas a conferência foi visual.

| Imagem | Rótulo 1, cinza | Rótulo 1, cor | Acurácia cinza | Acurácia cor | Observação |
| --- | --- | --- | --- | --- | --- |
| formas_ruido | 51,7% | 30,9% | 70,9% | 100,0% | Gabarito: 30,9% na classe 1. Em cinza a fronteira atravessa formas e fundo |
| isoluminante | 50,9% | 50,0% | 91,2% | 100,0% | Em cinza a fronteira em degraus vem do desempate; a acurácia reflete a posição das sementes |
| astronaut | 53,6% | 54,3% | | | Astronauta e capacete (sem semente) no rótulo 1 nos dois modos; a ponta inferior esquerda da bandeira fica no rótulo 1 e, em cinza, o bolso transparente da manga vai para o fundo |
| coffee | 46,6% | 48,1% | | | Xícara, café, pires e colher (sem semente) no rótulo 1 nos dois modos, exceto a ponta do cabo da colher em cinza; uma faixa estreita da mesa, à esquerda do pires, também entra |
| chelsea | 70,9% | 71,5% | | | Gato reconhecível nos dois modos com estas coordenadas exatas; o fundo invade a face em volta do olho à direita na imagem e o lado direito do focinho, onde a borda é difusa. Resultado instável: ver a nota abaixo |
| camera | 35,0% | 35,0% | | | Fotógrafo, câmera e duas pernas do tripé no rótulo 1; a perna direita do tripé e a luva que segura a câmera ficam no fundo |

As falhas de formas_ruido e isoluminante em cinza são limitação da informação de luminância, não das sementes: as mesmas sementes separam as classes sem erro em cor.

**Instabilidade da chelsea.** Os números da chelsea valem só para as coordenadas exatas do CSV. O fundo desfocado entra no gato por bordas difusas, com passos de poucos níveis de luminância, e alcança a maior parte do gato com o mesmo custo `f_max` que as sementes do gato. Calculando o custo de cada rótulo em separado, 82,8% dos pixels em cinza e 52,0% em cor ficam empatados; só 3,8% da imagem em cinza e 28,7% em cor têm custo estritamente menor a partir das sementes do gato. Nos pixels empatados decide o desempate da fila (quem chega primeiro), e não uma diferença de custo. Por isso, deslocar uma semente do gato 1 ou 2 pixels muda muito o resultado:

| Mudança nas sementes do gato | Rótulo 1, cinza | Rótulo 1, cor |
| --- | --- | --- |
| nenhuma | 70,9% | 71,5% |
| orelha esquerda (60,15) → (58,15) | 37,0% | 71,5% |
| queixo (265,285) → (263,285) | 70,3% | 64,3% |
| canto do olho (290,140) → (289,140) | 67,6% | 68,0% |
| sem a orelha esquerda (60,15) | 31,6% | 30,9% |

O lado esquerdo do gato (orelha, testa, olho, bochecha e pelo de baixo) só fica no rótulo 1 por causa da semente (60,15): sem ela, essa área vai para o fundo nos dois modos, e a semente (30,250), que fica nessa área, não a segura. Retiradas uma de cada vez, as sementes (30,250) e (270,175) não mudam o resultado. Mais sementes no gato só tirariam do empate os pixels ligados a elas por passos ainda menores que os do fundo. Na comparação entre cinza e cor da chelsea, portanto, parte da diferença pode vir da posição das sementes, e não do modo. Nas outras fotos, deslocar cada semente 2 pixels em cada uma das quatro direções, uma de cada vez, muda a fração do rótulo 1 em no máximo 0,6 ponto percentual na astronaut, 1,7 na coffee e 4,1 na camera; na chelsea, em até 33,9.
