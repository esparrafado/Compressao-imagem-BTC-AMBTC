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

#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <stdio.h>

#define MAIOR_QUOCIENTE_RICE 1024

struct gravadorBits{
    FILE *fp;
    unsigned char byteAtual;
    unsigned char qtdBitsNoByte;
};

struct leitorBits{
    FILE *fp;
    unsigned char byteAtual;
    unsigned char qtdBitsRestantes;
};

void abrirGravador(struct gravadorBits *const pg, const char *const nomeArquivo);
void gravarBit(struct gravadorBits *const pg, const unsigned char bit);
void gravarBits(struct gravadorBits *const pg, const unsigned valor, const unsigned char quantidade);
void gravarRice(struct gravadorBits *const pg, const unsigned valor, const unsigned char parametro);
void fecharGravador(struct gravadorBits *const pg);

void abrirLeitor(struct leitorBits *const pl, const char *const nomeArquivo);
unsigned char lerBit(struct leitorBits *const pl);
unsigned lerBits(struct leitorBits *const pl, const unsigned char quantidade);
unsigned lerRice(struct leitorBits *const pl, const unsigned char parametro);
void fecharLeitor(struct leitorBits *const pl);

#endif
