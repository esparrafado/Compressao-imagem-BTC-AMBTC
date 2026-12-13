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

void codificarBloco(const unsigned char *const bloco, struct blocoAMBTC *const pb, const unsigned char k){
    unsigned soma = 0;
    for (int p = 0; p < PIXELS_BLOCO; p++){
        soma += *(bloco + p);
    }

    unsigned somaAlto = 0;
    unsigned qtdAlto = 0;
    pb->mapa = 0;

    for (int p = 0; p < PIXELS_BLOCO; p++){
        pb->mapa = pb->mapa << 1;
        if (PIXELS_BLOCO * *(bloco + p) >= soma){
            pb->mapa = pb->mapa | 0x01;
            somaAlto += *(bloco + p);
            qtdAlto++;
        }
    }

    unsigned somaBaixo = soma - somaAlto;
    unsigned qtdBaixo = PIXELS_BLOCO - qtdAlto;

    pb->a = quantizarMedia(somaAlto, qtdAlto, k);
    pb->b = (qtdBaixo) ? quantizarMedia(somaBaixo, qtdBaixo, k) : pb->a;
}

void reconstruirBloco(const struct blocoAMBTC *const pb, unsigned char *const bloco, const unsigned char k){
    unsigned char tomAlto = reconstruirTom(pb->a, k);
    unsigned char tomBaixo = reconstruirTom(pb->b, k);

    for (int p = 0; p < PIXELS_BLOCO; p++){
        *(bloco + p) = ((pb->mapa >> (PIXELS_BLOCO - 1 - p)) & 0x01) ? tomAlto : tomBaixo;
    }
}

unsigned char codificarBlocoUmTom(const unsigned char *const bloco, const unsigned char k){
    unsigned soma = 0;
    for (int p = 0; p < PIXELS_BLOCO; p++){
        soma += *(bloco + p);
    }
    return quantizarMedia(soma, PIXELS_BLOCO, k);
}

void reconstruirBlocoUmTom(const unsigned char nivel, unsigned char *const bloco, const unsigned char k){
    unsigned char tom = reconstruirTom(nivel, k);
    for (int p = 0; p < PIXELS_BLOCO; p++){
        *(bloco + p) = tom;
    }
}

int calcularErroBloco(const unsigned char *const original, const unsigned char *const reconstruido){
    int erro = 0;
    for (int p = 0; p < PIXELS_BLOCO; p++){
        int diferenca = *(original + p) - *(reconstruido + p);
        erro += diferenca * diferenca;
    }
    return erro;
}

unsigned char quantizarMedia(const unsigned soma, const unsigned qtd, const unsigned char k){
    unsigned niveis = (1 << k) - 1;
    return (unsigned char) ((2 * soma * niveis + 255 * qtd) / (2 * 255 * qtd));
}

unsigned char reconstruirTom(const unsigned char nivel, const unsigned char k){
    unsigned niveis = (1 << k) - 1;
    return (unsigned char) ((2 * nivel * 255 + niveis) / (2 * niveis));
}
