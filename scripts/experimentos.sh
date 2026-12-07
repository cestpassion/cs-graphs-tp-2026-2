#!/usr/bin/env bash
# Experimentos da issue #9: apaga e regenera resultados/ a partir de dados/.
# É a única forma de produzir resultados/. Uso: make experimentos
# (ou bash scripts/experimentos.sh [executável], a partir da raiz do repositório).
#
# Parâmetros fixos, sempre em cinza e em cor, com vizinhança 8:
#   fh             k ∈ {100, 300, 1000}, tam-min 20, σ 0,8; em cor, estratégias canais e rgb
#   cousty         curva regiões × λ (λ = 0..255) e, em cada imagem e modo, os menores λ
#                  inteiros com no máximo 1000, 100 e 10 regiões, mais o mapa de saliência
#   ift            sementes de dados/sementes/<imagem>.csv com f_max (principal) e f_sum;
#                  grade 3×3 com f_max como comparação sem conhecimento do conteúdo
#   arborescencia  λ = 30 com α = 0 (simétrica) e α = 1 (assimétrica)
# Comparações extras, para comentar no relatório:
#   vizinhança 4 × 8   fh com k = 300 em coffee
#   mediana            fh com k = 300 e ift com as sementes em formas_ruido
#   arborescência      camera em cinza com λ = 60 e α = 1, par de lambda30-alfa0 (#7):
#                      em cinza, α = 0 com λ/(1+α) é a simetrização por max de α = 1
set -euo pipefail

cd "$(dirname "$0")/.."

BIN="${1:-build/grafoseg}"
if [ ! -x "$BIN" ] && [ -x "$BIN.exe" ]; then
    BIN="$BIN.exe"
fi
if [ ! -x "$BIN" ]; then
    echo "Executável não encontrado: $BIN (rode make antes)" >&2
    exit 1
fi

DADOS=dados
RES=resultados
METRICAS="$RES/metricas.csv"
CURVA="$RES/curva_cousty.csv"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Apaga tudo, menos o README.md, que scripts/figuras.py regenera a partir dos resultados.
mkdir -p "$RES"
find "$RES" -mindepth 1 -maxdepth 1 ! -name README.md -exec rm -rf {} +

# Executa um método, grava as figuras em resultados/ e acrescenta a linha de métricas.
# A saída do programa fica em $TMP/ultima.txt.
roda() {
    echo "grafoseg $*"
    "$BIN" "$@" --saida "$RES" --metricas "$METRICAS" > "$TMP/ultima.txt"
}

# Menor λ inteiro da curva com no máximo $4 regiões para a imagem $1, o modo $2 e a
# vizinhança $3 (sem mediana). A curva chega a 1 região em λ = 255.
lambdaPara() {
    awk -F, -v img="\"$1\"" -v modo="\"$2\"" -v viz="$3" -v alvo="$4" '
        NR > 1 && $1 == img && $2 == modo && $3 == viz && $4 == 0 && $6 <= alvo {
            print $5; exit
        }' "$CURVA"
}

shopt -s nullglob
imagens=("$DADOS"/imagens/*.png)
if [ ${#imagens[@]} -eq 0 ]; then
    echo "Nenhuma imagem em $DADOS/imagens" >&2
    exit 1
fi

for img in "${imagens[@]}"; do
    nome="$(basename "$img" .png)"
    sementes="$DADOS/sementes/$nome.csv"

    for modo in cinza cor; do
        # Felzenszwalb e Huttenlocher
        for k in 100 300 1000; do
            if [ "$modo" = cinza ]; then
                roda fh "$img" --modo cinza --k "$k"
            else
                roda fh "$img" --modo cor --k "$k" --estrategia-cor canais
                # Numa imagem de 1 canal (camera) a estratégia não se aplica nem entra no
                # nome: rgb repetiria a execução e sobrescreveria as figuras.
                if grep -q -- '-canais-' "$TMP/ultima.txt"; then
                    roda fh "$img" --modo cor --k "$k" --estrategia-cor rgb
                fi
            fi
        done

        # Cousty et al.: a curva sai de uma execução à parte, sem figuras em resultados/
        echo "grafoseg cousty $img --modo $modo --curva $CURVA"
        "$BIN" cousty "$img" --modo "$modo" --lambdas 0 --saida "$TMP" --curva "$CURVA" > /dev/null
        lambdas="$(for alvo in 1000 100 10; do lambdaPara "$nome" "$modo" 8 "$alvo"; done |
            sort -n -u | paste -sd, -)"
        roda cousty "$img" --modo "$modo" --lambdas "$lambdas"

        # Image Foresting Transform
        if [ -f "$sementes" ]; then
            roda ift "$img" --modo "$modo" --sementes "$sementes" --custo max
            roda ift "$img" --modo "$modo" --sementes "$sementes" --custo soma
        else
            echo "Aviso: sem sementes para $nome; só a grade" >&2
        fi
        roda ift "$img" --modo "$modo" --grade 3x3 --custo max

        # Arborescência geradora mínima com raiz virtual
        roda arborescencia "$img" --modo "$modo" --lambda 30 --alfa 0
        roda arborescencia "$img" --modo "$modo" --lambda 30 --alfa 1
    done
done

for modo in cinza cor; do
    if [ -f "$DADOS/imagens/coffee.png" ]; then
        roda fh "$DADOS/imagens/coffee.png" --modo "$modo" --k 300 --vizinhanca 4
    fi
    if [ -f "$DADOS/imagens/formas_ruido.png" ]; then
        roda fh "$DADOS/imagens/formas_ruido.png" --modo "$modo" --k 300 --mediana
        roda ift "$DADOS/imagens/formas_ruido.png" --modo "$modo" \
            --sementes "$DADOS/sementes/formas_ruido.csv" --mediana
    fi
done
if [ -f "$DADOS/imagens/camera.png" ]; then
    roda arborescencia "$DADOS/imagens/camera.png" --modo cinza --lambda 60 --alfa 1
fi

# Toda imagem tem saídas em cinza/ e em cor/ para os quatro métodos.
faltando=0
for img in "${imagens[@]}"; do
    nome="$(basename "$img" .png)"
    for metodo in fh cousty ift arborescencia; do
        for modo in cinza cor; do
            if [ -z "$(ls -A "$RES/$nome/$metodo/$modo" 2> /dev/null)" ]; then
                echo "Faltam saídas em $RES/$nome/$metodo/$modo" >&2
                faltando=1
            fi
        done
    done
done
# Cada execução tem nome próprio: duas linhas com a mesma imagem, método, modo e
# parâmetros indicariam figuras sobrescritas.
repetidas="$(awk -F, 'NR > 1 { print $1 "," $4 "," $5 "," $6 }' "$METRICAS" | sort | uniq -d)"
if [ -n "$repetidas" ]; then
    echo "Execuções repetidas em $METRICAS:" >&2
    echo "$repetidas" >&2
    faltando=1
fi
if [ "$faltando" -ne 0 ]; then
    exit 1
fi

echo "Resultados em $RES/: $(($(wc -l < "$METRICAS") - 1)) linhas em $METRICAS" \
    "(uma por execução; no cousty, uma por λ), curva em $CURVA"
echo "Para atualizar $RES/README.md e relatorio/figuras/: python3 scripts/figuras.py"
