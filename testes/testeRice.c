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
#include "bitstream.h"

#define ARQUIVO_TESTE "testeRice.bin"
#define QTD_VALORES 5
#define PARAMETRO 1

int main(){
    unsigned valores[QTD_VALORES] = {3, 2, 0, 3, 12};
    struct gravadorBits g;

    abrirGravador(&g, ARQUIVO_TESTE);
    for (int i = 0; i < QTD_VALORES; i++){
        gravarRice(&g, valores[i], PARAMETRO);
    }
    fecharGravador(&g);

    FILE *fp;
    if (!(fp = fopen(ARQUIVO_TESTE, "rb"))){
        puts("Erro ao abrir o arquivo de teste");
        exit(1);
    }

    puts("Bytes gravados (esperado: B0 BF 80):");
    int ch;
    while ((ch = getc(fp)) != EOF){
        printf("%02X ", ch);
    }
    printf("\n");
    fclose(fp);

    struct leitorBits l;

    abrirLeitor(&l, ARQUIVO_TESTE);
    for (int i = 0; i < QTD_VALORES; i++){
        printf("valor %d = %u (esperado %u)\n", i + 1, lerRice(&l, PARAMETRO), valores[i]);
    }
    fecharLeitor(&l);

    return 0;
}
