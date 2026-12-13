#!/bin/bash

CATEGORIA=${1:-A}
if [ "$CATEGORIA" = "A" ]; then
    LIMITE=2.0
elif [ "$CATEGORIA" = "B" ]; then
    LIMITE=1.0
else
    echo "Uso: $0 [A ou B]"
    exit 1
fi
PARAMETROS="btc;quadtree=8-4-2;modos=1-2-4-tons;limiar-otimo;lambda;k-por-imagem;rice;categoria=$CATEGORIA"

make || exit 1

rm -f resultados.csv
rm -rf resultados
mkdir -p resultados

for arquivo in imagens/*.pgm; do
    nome=$(basename "$arquivo" .pgm)
    ./encoder "$arquivo" "resultados/$nome.bin" $CATEGORIA > /dev/null || exit 1
    ./decoder "resultados/$nome.bin" "resultados/$nome.pgm" > /dev/null || exit 1
    ./avaliador "$arquivo" "resultados/$nome.pgm" "resultados/$nome.bin" "$PARAMETROS" > /dev/null || exit 1
done

awk -F, -v categoria=$CATEGORIA -v limite=$LIMITE 'NR > 1 {
    if ($5 + 0 > maximo) { maximo = $5 + 0; pior = $1 }
    if ($7 == "inf") { infinitas++ } else { soma += $7; quantidade++ }
}
END {
    printf "Categoria: %s (limite de %.1f bpp)\n", categoria, limite
    printf "Imagens processadas: %d\n", quantidade + infinitas
    printf "bpp maximo: %.4f (%s)\n", maximo, pior
    printf "PSNR medio: %.2f dB (media de %d imagens)\n", soma / quantidade, quantidade
    printf "Imagens com PSNR infinito (fora da media): %d\n", infinitas
    if (maximo <= limite) print "Resultado VALIDO na categoria " categoria
    else print "Resultado INVALIDO na categoria " categoria
}' resultados.csv
