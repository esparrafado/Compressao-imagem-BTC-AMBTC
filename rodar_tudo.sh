#!/bin/bash

K=7
PARAMETROS="ambtc;bloco=4;k=$K"

make || exit 1

rm -f resultados.csv
mkdir -p resultados

for arquivo in imagens/*.pgm; do
    nome=$(basename "$arquivo" .pgm)
    ./encoder "$arquivo" "resultados/$nome.bin" $K > /dev/null || exit 1
    ./decoder "resultados/$nome.bin" "resultados/$nome.pgm" > /dev/null || exit 1
    ./avaliador "$arquivo" "resultados/$nome.pgm" "resultados/$nome.bin" "$PARAMETROS" > /dev/null || exit 1
done

awk -F, 'NR > 1 {
    if ($5 + 0 > maximo) { maximo = $5 + 0; pior = $1 }
    if ($7 == "inf") { infinitas++ } else { soma += $7; quantidade++ }
}
END {
    printf "Imagens processadas: %d\n", quantidade + infinitas
    printf "bpp maximo: %.4f (%s)\n", maximo, pior
    printf "PSNR medio: %.2f dB (media de %d imagens)\n", soma / quantidade, quantidade
    printf "Imagens com PSNR infinito (fora da media): %d\n", infinitas
}' resultados.csv
