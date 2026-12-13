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

void validarImagem(const struct pgm *const pimg);
unsigned char calcularExpoenteLado(const int lado);

int main(int argc, char *argv[]){

    if (argc != 3){
        printf("Uso:\n\t%s <entrada.pgm> <saida.bin>\n", argv[0]);
        exit(1);
    }

    struct pgm img;
    readPGMImage(&img, argv[1]);
    validarImagem(&img);

    struct gravadorBits g;
    abrirGravador(&g, argv[2]);

    gravarBits(&g, NUMERO_MAGICO, 8);
    gravarBits(&g, calcularExpoenteLado(img.c), 8);

    int blocosPorLado = img.c / TAM_BLOCO;
    unsigned char bloco[PIXELS_BLOCO];
    struct blocoAMBTC b;

    for (int lb = 0; lb < blocosPorLado; lb++){
        for (int cb = 0; cb < blocosPorLado; cb++){
            extrairBloco(&img, lb, cb, bloco);
            codificarBloco(bloco, &b);
            gravarBits(&g, b.a, 8);
            gravarBits(&g, b.b, 8);
            gravarBits(&g, b.mapa, PIXELS_BLOCO);
        }
    }

    fecharGravador(&g);
    free(img.pData);

    return 0;
}

void validarImagem(const struct pgm *const pimg){
    if (pimg->tipo != 2 && pimg->tipo != 5){
        puts("A imagem precisa ser PGM do tipo P2 ou P5");
        exit(2);
    }
    if (pimg->c != pimg->r){
        puts("A imagem precisa ser quadrada");
        exit(2);
    }
    if (pimg->c != 128 && pimg->c != 256 && pimg->c != 512 && pimg->c != 1024){
        puts("O lado da imagem precisa ser 128, 256, 512 ou 1024");
        exit(2);
    }
    if (pimg->mv < 1 || pimg->mv > 255){
        puts("O valor máximo da imagem precisa estar entre 1 e 255");
        exit(2);
    }
}

unsigned char calcularExpoenteLado(const int lado){
    unsigned char expoente = 0;
    while ((1 << expoente) < lado){
        expoente++;
    }
    return expoente;
}
