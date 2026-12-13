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
#include "btc.h"

void extrairBloco(struct pgm *const pimg, const int linBloco, const int colBloco, unsigned char *const bloco){
    for (int l = 0; l < TAM_BLOCO; l++){
        for (int c = 0; c < TAM_BLOCO; c++){
            *(bloco + l * TAM_BLOCO + c) = *(pimg->pData + (linBloco * TAM_BLOCO + l) * pimg->c + colBloco * TAM_BLOCO + c);
        }
    }
}

void inserirBloco(struct pgm *const pimg, const int linBloco, const int colBloco, const unsigned char *const bloco){
    for (int l = 0; l < TAM_BLOCO; l++){
        for (int c = 0; c < TAM_BLOCO; c++){
            *(pimg->pData + (linBloco * TAM_BLOCO + l) * pimg->c + colBloco * TAM_BLOCO + c) = *(bloco + l * TAM_BLOCO + c);
        }
    }
}

void codificarBloco(const unsigned char *const bloco, struct blocoAMBTC *const pb){
    unsigned soma = 0;
    for (int k = 0; k < PIXELS_BLOCO; k++){
        soma += *(bloco + k);
    }

    unsigned somaAlto = 0;
    unsigned qtdAlto = 0;
    pb->mapa = 0;

    for (int k = 0; k < PIXELS_BLOCO; k++){
        pb->mapa = pb->mapa << 1;
        if (PIXELS_BLOCO * *(bloco + k) >= soma){
            pb->mapa = pb->mapa | 0x01;
            somaAlto += *(bloco + k);
            qtdAlto++;
        }
    }

    unsigned somaBaixo = soma - somaAlto;
    unsigned qtdBaixo = PIXELS_BLOCO - qtdAlto;

    pb->a = arredondarDivisao(somaAlto, qtdAlto);
    pb->b = (qtdBaixo) ? arredondarDivisao(somaBaixo, qtdBaixo) : pb->a;
}

void reconstruirBloco(const struct blocoAMBTC *const pb, unsigned char *const bloco){
    for (int k = 0; k < PIXELS_BLOCO; k++){
        *(bloco + k) = ((pb->mapa >> (PIXELS_BLOCO - 1 - k)) & 0x01) ? pb->a : pb->b;
    }
}

unsigned char arredondarDivisao(const unsigned numerador, const unsigned denominador){
    return (unsigned char) ((2 * numerador + denominador) / (2 * denominador));
}
