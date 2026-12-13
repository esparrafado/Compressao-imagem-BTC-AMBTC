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

void abrirGravador(struct gravadorBits *const pg, const char *const nomeArquivo){
    if (!(pg->fp = fopen(nomeArquivo, "wb"))){
        printf("Erro ao criar o arquivo %s\n", nomeArquivo);
        exit(1);
    }
    pg->byteAtual = 0;
    pg->qtdBitsNoByte = 0;
}

void gravarBit(struct gravadorBits *const pg, const unsigned char bit){
    unsigned char mask = 0x01;

    if (bit){
        mask = mask << (7 - pg->qtdBitsNoByte);
        pg->byteAtual = pg->byteAtual | mask;
    }

    pg->qtdBitsNoByte++;

    if (pg->qtdBitsNoByte == 8){
        putc(pg->byteAtual, pg->fp);
        pg->byteAtual = 0;
        pg->qtdBitsNoByte = 0;
    }
}

void gravarBits(struct gravadorBits *const pg, const unsigned valor, const unsigned char quantidade){
    for (int k = quantidade - 1; k >= 0; k--){
        gravarBit(pg, (valor >> k) & 0x01);
    }
}

void gravarRice(struct gravadorBits *const pg, const unsigned valor, const unsigned char parametro){
    unsigned quociente = valor >> parametro;

    for (unsigned u = 0; u < quociente; u++){
        gravarBit(pg, 1);
    }
    gravarBit(pg, 0);
    gravarBits(pg, valor, parametro);
}

void fecharGravador(struct gravadorBits *const pg){
    while (pg->qtdBitsNoByte != 0){
        gravarBit(pg, 0);
    }
    fclose(pg->fp);
}

void abrirLeitor(struct leitorBits *const pl, const char *const nomeArquivo){
    if (!(pl->fp = fopen(nomeArquivo, "rb"))){
        printf("Erro ao abrir o arquivo %s\n", nomeArquivo);
        exit(1);
    }
    pl->byteAtual = 0;
    pl->qtdBitsRestantes = 0;
}

unsigned char lerBit(struct leitorBits *const pl){
    if (pl->qtdBitsRestantes == 0){
        int ch = getc(pl->fp);
        if (ch == EOF){
            puts("O bitstream terminou antes do esperado");
            exit(4);
        }
        pl->byteAtual = (unsigned char) ch;
        pl->qtdBitsRestantes = 8;
    }

    pl->qtdBitsRestantes--;

    unsigned char mask = 0x01;
    mask = mask << pl->qtdBitsRestantes;

    return (pl->byteAtual & mask) ? 1 : 0;
}

unsigned lerBits(struct leitorBits *const pl, const unsigned char quantidade){
    unsigned valor = 0;

    for (int k = 0; k < quantidade; k++){
        valor = (valor << 1) | lerBit(pl);
    }

    return valor;
}

unsigned lerRice(struct leitorBits *const pl, const unsigned char parametro){
    unsigned quociente = 0;

    while (lerBit(pl) == 1){
        quociente++;
        if (quociente > MAIOR_QUOCIENTE_RICE){
            puts("Código de Rice inválido no bitstream");
            exit(2);
        }
    }

    return (quociente << parametro) | lerBits(pl, parametro);
}

void fecharLeitor(struct leitorBits *const pl){
    fclose(pl->fp);
}
