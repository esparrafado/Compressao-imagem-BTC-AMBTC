/*********************************************************/
/* Aluno: Lívio Oliveira de Sousa                        */
/* Matricula: 20261045050507                             */
/* Aluno: Gabriel Rodrigues Lemos                        */
/* Matricula: 20261045050132                             */
/* Aluno: Ricardo Hatus Lima Baia                        */
/* Matricula: 20261045050345                             */
/* Aluno: José Eudes Gomes de Moura Júnior               */
/* Matricula: 20261045050183                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0                         */
/*********************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "pgm.h"
#include "bitstream.h"
#include "btc.h"

#define MENOR_EXPOENTE 7
#define MAIOR_EXPOENTE 10

int main(int argc, char *argv[]){

    if (argc != 3){
        printf("Uso:\n\t%s <entrada.bin> <reconstruida.pgm>\n", argv[0]);
        exit(1);
    }

    struct leitorBits l;
    abrirLeitor(&l, argv[1]);

    if (lerBits(&l, 8) != NUMERO_MAGICO){
        puts("O arquivo não é um bitstream deste codificador");
        exit(2);
    }

    unsigned expoente = lerBits(&l, 8);
    if (expoente < MENOR_EXPOENTE || expoente > MAIOR_EXPOENTE){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    unsigned char k = lerBits(&l, 8);
    if (k < MENOR_K || k > MAIOR_K){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    struct pgm img;
    img.tipo = 5;
    img.c = img.r = 1 << expoente;
    img.mv = 255;

    if (!(img.pData = (unsigned char *) malloc(img.c * img.r * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int blocosPorLado = img.c / TAM_BLOCO;
    unsigned char bloco[PIXELS_BLOCO];
    struct blocoAMBTC b;
    struct blocoQuatroTons q;

    for (int lb = 0; lb < blocosPorLado; lb++){
        for (int cb = 0; cb < blocosPorLado; cb++){
            if (lerBit(&l) == 0){
                reconstruirBlocoUmTom(lerBits(&l, k), bloco, k);
            }
            else if (lerBit(&l) == 0){
                b.a = lerBits(&l, k);
                b.b = lerBits(&l, k);
                b.mapa = lerBits(&l, PIXELS_BLOCO);
                reconstruirBloco(&b, bloco, k);
            }
            else{
                for (int t = 0; t < QTD_TONS_QUATRO; t++){
                    q.nivel[t] = lerBits(&l, k);
                }
                for (int p = 0; p < PIXELS_BLOCO; p++){
                    q.rotulo[p] = lerBits(&l, 2);
                }
                reconstruirBlocoQuatroTons(&q, bloco, k);
            }
            inserirBloco(&img, lb, cb, bloco);
        }
    }

    fecharLeitor(&l);
    writePGMImage(&img, argv[2]);
    free(img.pData);

    return 0;
}
