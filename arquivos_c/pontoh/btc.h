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

#define NUMERO_MAGICO 0xB7
#define MENOR_K 1
#define MAIOR_K 8
#define BITS_CABECALHO 40
#define MAIOR_PARAMETRO_RICE 10

#define QTD_NIVEIS 3
#define LADO_MAIOR 8
#define NIVEL_QUATRO_TONS 1
#define MAX_PIXELS 64
#define PIXELS_QUATRO_TONS 16
#define QTD_TONS_QUATRO 4

#define MODO_UM_TOM 0
#define MODO_DOIS_TONS 1
#define MODO_QUATRO_TONS 2
#define QTD_MODOS 3

struct regiaoDoisTons{
    unsigned char baixo;
    unsigned char alto;
    unsigned long long mapa;
};

struct blocoQuatroTons{
    unsigned char nivel[QTD_TONS_QUATRO];
    unsigned char rotulo[PIXELS_QUATRO_TONS];
};

int calcularLado(const int nivel);
void extrairRegiao(struct pgm *const pimg, const int lin, const int col, const int lado, unsigned char *const regiao);
void inserirRegiao(struct pgm *const pimg, const int lin, const int col, const int lado, const unsigned char *const regiao);
unsigned char codificarUmTom(const unsigned char *const regiao, const int qtdPixels, const unsigned char k);
void reconstruirUmTom(const unsigned char nivel, unsigned char *const regiao, const int qtdPixels, const unsigned char k);
void codificarDoisTons(const unsigned char *const regiao, const int qtdPixels, const unsigned char k, struct regiaoDoisTons *const pd);
void reconstruirDoisTons(const struct regiaoDoisTons *const pd, unsigned char *const regiao, const int qtdPixels, const unsigned char k);
void codificarQuatroTons(const unsigned char *const bloco, struct blocoQuatroTons *const pq, const unsigned char k);
void reconstruirQuatroTons(const struct blocoQuatroTons *const pq, unsigned char *const bloco, const unsigned char k);
void ordenarRegiao(const unsigned char *const regiao, const int qtdPixels, unsigned char *const ordenado, int *const posicao);
void somarAcumulado(const unsigned char *const ordenado, const int qtdPixels, int *const soma, int *const somaQuadrados);
int calcularErroGrupo(const int *const soma, const int *const somaQuadrados, const int inicio, const int fim, const unsigned char k, unsigned char *const pNivel);
int calcularErro(const unsigned char *const original, const unsigned char *const reconstruido, const int qtdPixels);
unsigned char quantizarMedia(const unsigned soma, const unsigned qtd, const unsigned char k);
unsigned char reconstruirTom(const unsigned char nivel, const unsigned char k);
void somarVizinho(const unsigned char valor, unsigned *const pSoma, unsigned *const pQtd, unsigned char *const pMenor);
unsigned char preverBase(const struct pgm *const pimg, const int lin, const int col, const int lado, const int modo, const unsigned char k);

#endif
