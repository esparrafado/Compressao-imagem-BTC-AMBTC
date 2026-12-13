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

#ifndef BTC_H
#define BTC_H

#include "pgm.h"

#define TAM_BLOCO 4
#define PIXELS_BLOCO 16
#define NUMERO_MAGICO 0xB7
#define MENOR_K 1
#define MAIOR_K 8
#define BITS_CABECALHO 40
#define MAIOR_PARAMETRO_RICE 10
#define QTD_TONS_QUATRO 4
#define MODO_UM_TOM 0
#define MODO_DOIS_TONS 1
#define MODO_QUATRO_TONS 2
#define QTD_MODOS 3

struct blocoAMBTC{
    unsigned char a;
    unsigned char b;
    unsigned short mapa;
};

struct blocoQuatroTons{
    unsigned char nivel[QTD_TONS_QUATRO];
    unsigned char rotulo[PIXELS_BLOCO];
};

void extrairBloco(struct pgm *const pimg, const int linBloco, const int colBloco, unsigned char *const bloco);
void inserirBloco(struct pgm *const pimg, const int linBloco, const int colBloco, const unsigned char *const bloco);
void codificarBloco(const unsigned char *const bloco, struct blocoAMBTC *const pb, const unsigned char k);
void reconstruirBloco(const struct blocoAMBTC *const pb, unsigned char *const bloco, const unsigned char k);
unsigned char codificarBlocoUmTom(const unsigned char *const bloco, const unsigned char k);
void reconstruirBlocoUmTom(const unsigned char nivel, unsigned char *const bloco, const unsigned char k);
void codificarBlocoQuatroTons(const unsigned char *const bloco, struct blocoQuatroTons *const pq, const unsigned char k);
void reconstruirBlocoQuatroTons(const struct blocoQuatroTons *const pq, unsigned char *const bloco, const unsigned char k);
void ordenarBloco(const unsigned char *const bloco, unsigned char *const ordenado, int *const posicao);
void calcularGrupos(const unsigned char *const ordenado, const unsigned char k, int erroGrupo[][PIXELS_BLOCO + 1], unsigned char nivelGrupo[][PIXELS_BLOCO + 1]);
int calcularErroBloco(const unsigned char *const original, const unsigned char *const reconstruido);
unsigned char quantizarMedia(const unsigned soma, const unsigned qtd, const unsigned char k);
unsigned char reconstruirTom(const unsigned char nivel, const unsigned char k);

#endif
