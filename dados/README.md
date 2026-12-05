# Imagens e sementes para os experimentos

Conjunto inicial da issue #9. Todas as imagens têm até 800 pixels no lado maior, são PNG sem alfa e mantêm suas dimensões originais. As duas imagens de 96 × 96 também servem para experimentos com arborescência. Os dados ainda não são resultados de segmentação.

| Arquivo | Tamanho, canais | Uso sugerido | Origem e licença |
| --- | --- | --- | --- |
| `formas_ruido.png` | 96 × 96, RGB | Duas formas contra o fundo, com ruído; tem gabarito | Gerada por `scripts/gerar_sinteticas.py` para este projeto; disponibilizada sob a licença MIT do repositório |
| `isoluminante.png` | 96 × 96, RGB | Contraste cromático que desaparece na conversão de luminância; tem gabarito | Gerada por `scripts/gerar_sinteticas.py` para este projeto; disponibilizada sob a licença MIT do repositório |
| `astronaut.png` | 512 × 512, RGB | Pessoa e fundo distintos | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/astronaut.png); NASA, sem restrições conhecidas, domínio público segundo a [documentação](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/_fetchers.py) |
| `coffee.png` | 600 × 400, RGB | Xícara, café e texturas | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/coffee.png); foto de Rachel Michetti, CC0 segundo a documentação acima |
| `chelsea.png` | 451 × 300, RGB | Textura e contornos de um gato | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/chelsea.png); foto de Stefan van der Walt, CC0 segundo a documentação acima |
| `camera.png` | 512 × 512, cinza | Imagem originalmente em níveis de cinza | [scikit-image 0.25.2](https://github.com/scikit-image/scikit-image/blob/v0.25.2/skimage/data/camera.png); foto de Lav Varshney, CC0 segundo a documentação acima |

As fotografias foram obtidas dos arquivos da versão indicada, sem redimensionamento ou alterações. São amostras de conveniência, não um benchmark abrangente. O conjunto não inclui uma fotografia especificamente selecionada como exemplo de baixo contraste; ela pode ser acrescentada pela equipe.

## Imagens sintéticas

Execute `python scripts/gerar_sinteticas.py` na raiz, com Pillow instalado. O gerador usa semente aleatória fixa 2026. Ele sobrescreve somente as duas imagens sintéticas e seus gabaritos.

Os gabaritos em `gabaritos/` são PNG de um canal com valores inteiros **0 e 1**, sem transparência: 0 representa fundo ou metade esquerda, e 1 representa as formas ou metade direita. Na imagem com ruído, as duas formas compartilham a classe 1; o gabarito descreve classes, não identificadores únicos de componentes.

Na imagem isoluminante, as metades RGB `(255, 0, 0)` e `(0, 130, 0)` têm luminâncias 76,245 e 76,31 pela fórmula do projeto. Com arredondamento, ambas se tornam 76. A segmentação real depende do método, parâmetros, sementes e critério de desempate; a imagem não garante por si só o resultado de qualquer método.

## Sementes para IFT

Cada imagem tem um CSV com o mesmo nome em `sementes/`, cabeçalho `x,y,rotulo` e coordenadas inteiras, com origem `(0,0)` no canto superior esquerdo. São pontos escolhidos visualmente; use os mesmos arquivos nos modos cinza e cor. Os rótulos são 1 e 2:

| Imagem | Rótulo 1 | Rótulo 2 |
| --- | --- | --- |
| formas_ruido | formas | fundo |
| isoluminante | metade esquerda | metade direita |
| astronaut | roupa laranja | fundo cinza-claro |
| coffee | café dentro da xícara | mesa de madeira |
| chelsea | pelagem do rosto | fundo à direita |
| camera | roupa escura do fotógrafo | céu |

Esses pontos são uma proposta inicial e devem ser conferidos com o responsável pela IFT após a integração. As imagens naturais não têm gabarito de segmentação; as sementes não são uma avaliação de precisão.
