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
    unsigned char ordenado[PIXELS_BLOCO];
    int posicao[PIXELS_BLOCO];
    int erroGrupo[PIXELS_BLOCO + 1][PIXELS_BLOCO + 1];
    unsigned char nivelGrupo[PIXELS_BLOCO + 1][PIXELS_BLOCO + 1];

    ordenarBloco(bloco, ordenado, posicao);
    calcularGrupos(ordenado, k, erroGrupo, nivelGrupo);

    int menorErro = -1;
    int corte = 1;

    for (int c = 1; c < PIXELS_BLOCO; c++){
        int erro = erroGrupo[0][c] + erroGrupo[c][PIXELS_BLOCO];
        if (menorErro < 0 || erro < menorErro){
            menorErro = erro;
            corte = c;
        }
    }

    pb->b = nivelGrupo[0][corte];
    pb->a = nivelGrupo[corte][PIXELS_BLOCO];
    pb->mapa = 0;

    for (int r = corte; r < PIXELS_BLOCO; r++){
        pb->mapa = pb->mapa | (0x01 << (PIXELS_BLOCO - 1 - posicao[r]));
    }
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

void codificarBlocoQuatroTons(const unsigned char *const bloco, struct blocoQuatroTons *const pq, const unsigned char k){
    unsigned char ordenado[PIXELS_BLOCO];
    int posicao[PIXELS_BLOCO];
    int erroGrupo[PIXELS_BLOCO + 1][PIXELS_BLOCO + 1];
    unsigned char nivelGrupo[PIXELS_BLOCO + 1][PIXELS_BLOCO + 1];

    ordenarBloco(bloco, ordenado, posicao);
    calcularGrupos(ordenado, k, erroGrupo, nivelGrupo);

    int menorErro = -1;
    int corte1 = 1, corte2 = 2, corte3 = 3;

    for (int c1 = 1; c1 < PIXELS_BLOCO - 2; c1++){
        for (int c2 = c1 + 1; c2 < PIXELS_BLOCO - 1; c2++){
            for (int c3 = c2 + 1; c3 < PIXELS_BLOCO; c3++){
                int erro = erroGrupo[0][c1] + erroGrupo[c1][c2] + erroGrupo[c2][c3] + erroGrupo[c3][PIXELS_BLOCO];
                if (menorErro < 0 || erro < menorErro){
                    menorErro = erro;
                    corte1 = c1;
                    corte2 = c2;
                    corte3 = c3;
                }
            }
        }
    }

    pq->nivel[0] = nivelGrupo[0][corte1];
    pq->nivel[1] = nivelGrupo[corte1][corte2];
    pq->nivel[2] = nivelGrupo[corte2][corte3];
    pq->nivel[3] = nivelGrupo[corte3][PIXELS_BLOCO];

    for (int r = 0; r < PIXELS_BLOCO; r++){
        pq->rotulo[posicao[r]] = (r >= corte1) + (r >= corte2) + (r >= corte3);
    }
}

void reconstruirBlocoQuatroTons(const struct blocoQuatroTons *const pq, unsigned char *const bloco, const unsigned char k){
    unsigned char tom[QTD_TONS_QUATRO];
    for (int t = 0; t < QTD_TONS_QUATRO; t++){
        tom[t] = reconstruirTom(pq->nivel[t], k);
    }
    for (int p = 0; p < PIXELS_BLOCO; p++){
        *(bloco + p) = tom[pq->rotulo[p]];
    }
}

void ordenarBloco(const unsigned char *const bloco, unsigned char *const ordenado, int *const posicao){
    for (int p = 0; p < PIXELS_BLOCO; p++){
        *(ordenado + p) = *(bloco + p);
        *(posicao + p) = p;
    }

    for (int i = 1; i < PIXELS_BLOCO; i++){
        unsigned char valor = *(ordenado + i);
        int pos = *(posicao + i);
        int j = i - 1;
        while (j >= 0 && *(ordenado + j) > valor){
            *(ordenado + j + 1) = *(ordenado + j);
            *(posicao + j + 1) = *(posicao + j);
            j--;
        }
        *(ordenado + j + 1) = valor;
        *(posicao + j + 1) = pos;
    }
}

void calcularGrupos(const unsigned char *const ordenado, const unsigned char k, int erroGrupo[][PIXELS_BLOCO + 1], unsigned char nivelGrupo[][PIXELS_BLOCO + 1]){
    int soma[PIXELS_BLOCO + 1];
    int somaQuadrados[PIXELS_BLOCO + 1];
    soma[0] = somaQuadrados[0] = 0;
    for (int p = 0; p < PIXELS_BLOCO; p++){
        soma[p + 1] = soma[p] + *(ordenado + p);
        somaQuadrados[p + 1] = somaQuadrados[p] + *(ordenado + p) * *(ordenado + p);
    }

    for (int inicio = 0; inicio < PIXELS_BLOCO; inicio++){
        for (int fim = inicio + 1; fim <= PIXELS_BLOCO; fim++){
            int qtd = fim - inicio;
            int s = soma[fim] - soma[inicio];
            int q = somaQuadrados[fim] - somaQuadrados[inicio];
            unsigned char nivel = quantizarMedia(s, qtd, k);
            int tom = reconstruirTom(nivel, k);
            nivelGrupo[inicio][fim] = nivel;
            erroGrupo[inicio][fim] = q - 2 * tom * s + qtd * tom * tom;
        }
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
