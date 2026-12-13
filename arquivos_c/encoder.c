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

#define BPP_MAXIMO_A 2
#define BPP_MAXIMO_B 1
#define K_PADRAO_A 8
#define K_PADRAO_B 6

struct infoBloco{
    int indice;
    int ganho;
};

void validarImagem(const struct pgm *const pimg);
unsigned char calcularExpoenteLado(const int lado);
int compararGanhos(const void *x, const void *y);

int main(int argc, char *argv[]){

    if (argc != 4 && argc != 5){
        printf("Uso:\n\t%s <entrada.pgm> <saida.bin> <categoria A ou B> [bits por tom, de %d a %d]\n", argv[0], MENOR_K, MAIOR_K);
        exit(1);
    }

    int bppMaximo, k;
    if (*argv[3] == 'A' && *(argv[3] + 1) == '\0'){
        bppMaximo = BPP_MAXIMO_A;
        k = K_PADRAO_A;
    }
    else if (*argv[3] == 'B' && *(argv[3] + 1) == '\0'){
        bppMaximo = BPP_MAXIMO_B;
        k = K_PADRAO_B;
    }
    else{
        puts("A categoria precisa ser A ou B");
        exit(1);
    }

    if (argc == 5){
        k = atoi(argv[4]);
    }
    if (k < MENOR_K || k > MAIOR_K){
        printf("Os bits por tom precisam estar entre %d e %d\n", MENOR_K, MAIOR_K);
        exit(1);
    }

    struct pgm img;
    readPGMImage(&img, argv[1]);
    validarImagem(&img);

    int blocosPorLado = img.c / TAM_BLOCO;
    int qtdBlocos = blocosPorLado * blocosPorLado;

    struct blocoAMBTC *pDoisTons;
    unsigned char *pUmTom, *pMarcas;
    struct infoBloco *pInfo;

    if (!(pDoisTons = (struct blocoAMBTC *) malloc(qtdBlocos * sizeof(struct blocoAMBTC)))){
        puts("Não há memória disponível");
        exit(1);
    }
    if (!(pUmTom = (unsigned char *) malloc(qtdBlocos * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }
    if (!(pMarcas = (unsigned char *) malloc(qtdBlocos * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }
    if (!(pInfo = (struct infoBloco *) malloc(qtdBlocos * sizeof(struct infoBloco)))){
        puts("Não há memória disponível");
        exit(1);
    }

    unsigned char bloco[PIXELS_BLOCO];
    unsigned char reconstruido[PIXELS_BLOCO];

    for (int lb = 0; lb < blocosPorLado; lb++){
        for (int cb = 0; cb < blocosPorLado; cb++){
            int i = lb * blocosPorLado + cb;
            extrairBloco(&img, lb, cb, bloco);

            codificarBloco(bloco, pDoisTons + i, k);
            reconstruirBloco(pDoisTons + i, reconstruido, k);
            int erroDoisTons = calcularErroBloco(bloco, reconstruido);

            *(pUmTom + i) = codificarBlocoUmTom(bloco, k);
            reconstruirBlocoUmTom(*(pUmTom + i), reconstruido, k);
            int erroUmTom = calcularErroBloco(bloco, reconstruido);

            (pInfo + i)->indice = i;
            (pInfo + i)->ganho = erroUmTom - erroDoisTons;
            *(pMarcas + i) = MARCA_UM_TOM;
        }
    }

    int bitsMaximos = (img.c * img.r * bppMaximo / 8) * 8;
    int bitsLivres = bitsMaximos - BITS_CABECALHO - qtdBlocos * (1 + k);
    if (bitsLivres < 0){
        puts("Esses bits por tom não cabem no limite da categoria");
        exit(1);
    }
    int maxDoisTons = bitsLivres / (k + PIXELS_BLOCO);

    qsort(pInfo, qtdBlocos, sizeof(struct infoBloco), compararGanhos);

    int qtdDoisTons = 0;
    while (qtdDoisTons < maxDoisTons && qtdDoisTons < qtdBlocos && (pInfo + qtdDoisTons)->ganho > 0){
        *(pMarcas + (pInfo + qtdDoisTons)->indice) = MARCA_DOIS_TONS;
        qtdDoisTons++;
    }

    struct gravadorBits g;
    abrirGravador(&g, argv[2]);

    gravarBits(&g, NUMERO_MAGICO, 8);
    gravarBits(&g, calcularExpoenteLado(img.c), 8);
    gravarBits(&g, k, 8);

    for (int i = 0; i < qtdBlocos; i++){
        gravarBit(&g, *(pMarcas + i));
        if (*(pMarcas + i) == MARCA_DOIS_TONS){
            gravarBits(&g, (pDoisTons + i)->a, k);
            gravarBits(&g, (pDoisTons + i)->b, k);
            gravarBits(&g, (pDoisTons + i)->mapa, PIXELS_BLOCO);
        }
        else{
            gravarBits(&g, *(pUmTom + i), k);
        }
    }

    fecharGravador(&g);

    printf("Blocos com dois tons: %d de %d\n", qtdDoisTons, qtdBlocos);

    free(pDoisTons);
    free(pUmTom);
    free(pMarcas);
    free(pInfo);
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

int compararGanhos(const void *x, const void *y){
    const struct infoBloco *p = (const struct infoBloco *) x;
    const struct infoBloco *q = (const struct infoBloco *) y;

    if (p->ganho != q->ganho){
        return (p->ganho > q->ganho) ? -1 : 1;
    }
    return p->indice - q->indice;
}
