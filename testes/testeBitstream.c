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
#include "../bitstream.h"

#define ARQUIVO_TESTE "testeBitstream.bin"

int main(){
    struct gravadorBits g;

    abrirGravador(&g, ARQUIVO_TESTE);
    gravarBits(&g, 194, 8);
    gravarBits(&g, 25, 8);
    gravarBits(&g, 0xC711, 16);
    gravarBits(&g, 5, 3);
    gravarBits(&g, 100, 7);
    fecharGravador(&g);

    FILE *fp;
    if (!(fp = fopen(ARQUIVO_TESTE, "rb"))){
        puts("Erro ao abrir o arquivo de teste");
        exit(1);
    }

    puts("Bytes gravados (esperado: C2 19 C7 11 B9 00):");
    int ch;
    while ((ch = getc(fp)) != EOF){
        printf("%02X ", ch);
    }
    printf("\n");
    fclose(fp);

    struct leitorBits l;

    abrirLeitor(&l, ARQUIVO_TESTE);
    printf("a    = %u (esperado 194)\n", lerBits(&l, 8));
    printf("b    = %u (esperado 25)\n", lerBits(&l, 8));
    printf("mapa = %X (esperado C711)\n", lerBits(&l, 16));
    printf("x    = %u (esperado 5)\n", lerBits(&l, 3));
    printf("y    = %u (esperado 100)\n", lerBits(&l, 7));
    fecharLeitor(&l);

    return 0;
}
