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

int calcularLado(const int nivel){
    return LADO_MAIOR >> nivel;
}

void extrairRegiao(struct pgm *const pimg, const int lin, const int col, const int lado, unsigned char *const regiao){
    for (int l = 0; l < lado; l++){
        for (int c = 0; c < lado; c++){
            *(regiao + l * lado + c) = *(pimg->pData + (lin + l) * pimg->c + col + c);
        }
    }
}

void inserirRegiao(struct pgm *const pimg, const int lin, const int col, const int lado, const unsigned char *const regiao){
    for (int l = 0; l < lado; l++){
        for (int c = 0; c < lado; c++){
            *(pimg->pData + (lin + l) * pimg->c + col + c) = *(regiao + l * lado + c);
        }
    }
}

unsigned char codificarUmTom(const unsigned char *const regiao, const int qtdPixels, const unsigned char k){
    unsigned soma = 0;
    for (int p = 0; p < qtdPixels; p++){
        soma += *(regiao + p);
    }
    return quantizarMedia(soma, qtdPixels, k);
}

void reconstruirUmTom(const unsigned char nivel, unsigned char *const regiao, const int qtdPixels, const unsigned char k){
    unsigned char tom = reconstruirTom(nivel, k);
    for (int p = 0; p < qtdPixels; p++){
        *(regiao + p) = tom;
    }
}

void codificarDoisTons(const unsigned char *const regiao, const int qtdPixels, const unsigned char k, struct regiaoDoisTons *const pd){
    unsigned char ordenado[MAX_PIXELS];
    int posicao[MAX_PIXELS];
    int soma[MAX_PIXELS + 1];
    int somaQuadrados[MAX_PIXELS + 1];

    ordenarRegiao(regiao, qtdPixels, ordenado, posicao);
    somarAcumulado(ordenado, qtdPixels, soma, somaQuadrados);

    int menorErro = -1;
    int corte = 1;

    for (int c = 1; c < qtdPixels; c++){
        unsigned char nivelBaixo, nivelAlto;
        int erro = calcularErroGrupo(soma, somaQuadrados, 0, c, k, &nivelBaixo) + calcularErroGrupo(soma, somaQuadrados, c, qtdPixels, k, &nivelAlto);
        if (menorErro < 0 || erro < menorErro){
            menorErro = erro;
            corte = c;
            pd->baixo = nivelBaixo;
            pd->alto = nivelAlto;
        }
    }

    pd->mapa = 0;
    for (int r = corte; r < qtdPixels; r++){
        pd->mapa = pd->mapa | (1ULL << (qtdPixels - 1 - posicao[r]));
    }
}

void reconstruirDoisTons(const struct regiaoDoisTons *const pd, unsigned char *const regiao, const int qtdPixels, const unsigned char k){
    unsigned char tomAlto = reconstruirTom(pd->alto, k);
    unsigned char tomBaixo = reconstruirTom(pd->baixo, k);

    for (int p = 0; p < qtdPixels; p++){
        *(regiao + p) = ((pd->mapa >> (qtdPixels - 1 - p)) & 0x01) ? tomAlto : tomBaixo;
    }
}

void codificarQuatroTons(const unsigned char *const bloco, struct blocoQuatroTons *const pq, const unsigned char k){
    unsigned char ordenado[PIXELS_QUATRO_TONS];
    int posicao[PIXELS_QUATRO_TONS];
    int soma[PIXELS_QUATRO_TONS + 1];
    int somaQuadrados[PIXELS_QUATRO_TONS + 1];
    int erroGrupo[PIXELS_QUATRO_TONS + 1][PIXELS_QUATRO_TONS + 1];
    unsigned char nivelGrupo[PIXELS_QUATRO_TONS + 1][PIXELS_QUATRO_TONS + 1];

    ordenarRegiao(bloco, PIXELS_QUATRO_TONS, ordenado, posicao);
    somarAcumulado(ordenado, PIXELS_QUATRO_TONS, soma, somaQuadrados);

    for (int inicio = 0; inicio < PIXELS_QUATRO_TONS; inicio++){
        for (int fim = inicio + 1; fim <= PIXELS_QUATRO_TONS; fim++){
            erroGrupo[inicio][fim] = calcularErroGrupo(soma, somaQuadrados, inicio, fim, k, &nivelGrupo[inicio][fim]);
        }
    }

    int menorErro = -1;
    int corte1 = 1, corte2 = 2, corte3 = 3;

    for (int c1 = 1; c1 < PIXELS_QUATRO_TONS - 2; c1++){
        for (int c2 = c1 + 1; c2 < PIXELS_QUATRO_TONS - 1; c2++){
            for (int c3 = c2 + 1; c3 < PIXELS_QUATRO_TONS; c3++){
                int erro = erroGrupo[0][c1] + erroGrupo[c1][c2] + erroGrupo[c2][c3] + erroGrupo[c3][PIXELS_QUATRO_TONS];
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
    pq->nivel[3] = nivelGrupo[corte3][PIXELS_QUATRO_TONS];

    for (int r = 0; r < PIXELS_QUATRO_TONS; r++){
        pq->rotulo[posicao[r]] = (r >= corte1) + (r >= corte2) + (r >= corte3);
    }
}

void reconstruirQuatroTons(const struct blocoQuatroTons *const pq, unsigned char *const bloco, const unsigned char k){
    unsigned char tom[QTD_TONS_QUATRO];
    for (int t = 0; t < QTD_TONS_QUATRO; t++){
        tom[t] = reconstruirTom(pq->nivel[t], k);
    }
    for (int p = 0; p < PIXELS_QUATRO_TONS; p++){
        *(bloco + p) = tom[pq->rotulo[p]];
    }
}

void ordenarRegiao(const unsigned char *const regiao, const int qtdPixels, unsigned char *const ordenado, int *const posicao){
    for (int p = 0; p < qtdPixels; p++){
        *(ordenado + p) = *(regiao + p);
        *(posicao + p) = p;
    }

    for (int i = 1; i < qtdPixels; i++){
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

void somarAcumulado(const unsigned char *const ordenado, const int qtdPixels, int *const soma, int *const somaQuadrados){
    *soma = *somaQuadrados = 0;
    for (int p = 0; p < qtdPixels; p++){
        *(soma + p + 1) = *(soma + p) + *(ordenado + p);
        *(somaQuadrados + p + 1) = *(somaQuadrados + p) + *(ordenado + p) * *(ordenado + p);
    }
}

int calcularErroGrupo(const int *const soma, const int *const somaQuadrados, const int inicio, const int fim, const unsigned char k, unsigned char *const pNivel){
    int qtd = fim - inicio;
    int s = *(soma + fim) - *(soma + inicio);
    int q = *(somaQuadrados + fim) - *(somaQuadrados + inicio);
    *pNivel = quantizarMedia(s, qtd, k);
    int tom = reconstruirTom(*pNivel, k);
    return q - 2 * tom * s + qtd * tom * tom;
}

int calcularErro(const unsigned char *const original, const unsigned char *const reconstruido, const int qtdPixels){
    int erro = 0;
    for (int p = 0; p < qtdPixels; p++){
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

void somarVizinho(const unsigned char valor, unsigned *const pSoma, unsigned *const pQtd, unsigned char *const pMenor){
    *pSoma += valor;
    (*pQtd)++;
    if (valor < *pMenor){
        *pMenor = valor;
    }
}

unsigned char preverBase(const struct pgm *const pimg, const int lin, const int col, const int lado, const int modo, const unsigned char k){
    unsigned soma = 0;
    unsigned qtd = 0;
    unsigned char menor = 255;

    for (int p = 0; p < lado; p++){
        if (lin > 0){
            somarVizinho(*(pimg->pData + (lin - 1) * pimg->c + col + p), &soma, &qtd, &menor);
        }
        if (col > 0){
            somarVizinho(*(pimg->pData + (lin + p) * pimg->c + col - 1), &soma, &qtd, &menor);
        }
    }

    if (qtd == 0){
        return 1 << (k - 1);
    }
    if (modo == MODO_UM_TOM){
        return quantizarMedia(soma, qtd, k);
    }
    return quantizarMedia(menor, 1, k);
}
