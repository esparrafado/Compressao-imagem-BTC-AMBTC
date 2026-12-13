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

#define MENOR_EXPOENTE 7
#define MAIOR_EXPOENTE 10

int desfazerZigueZague(const unsigned valor);
void validarNivel(const int nivel, const int maiorNivel);

int main(int argc, char *argv[]){

    if (argc != 3){
        printf("Uso:\n\t%s <entrada.bin> <reconstruida.pgm>\n", argv[0]);
        exit(1);
    }

    struct leitorBits l;
    abrirLeitor(&l, argv[1]);

    if (lerBits(&l, 8) != NUMERO_MAGICO){
        puts("O arquivo não é um bitstream deste codificador");
        exit(2);
    }

    unsigned expoente = lerBits(&l, 8);
    if (expoente < MENOR_EXPOENTE || expoente > MAIOR_EXPOENTE){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    unsigned char k = lerBits(&l, 8);
    if (k < MENOR_K || k > MAIOR_K){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    unsigned char parametroBase = lerBits(&l, 8);
    unsigned char parametroIncremento = lerBits(&l, 8);
    if (parametroBase > MAIOR_PARAMETRO_RICE || parametroIncremento > MAIOR_PARAMETRO_RICE){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    struct pgm img;
    img.tipo = 5;
    img.c = img.r = 1 << expoente;
    img.mv = 255;

    if (!(img.pData = (unsigned char *) malloc(img.c * img.r * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int blocosPorLado = img.c / TAM_BLOCO;
    int maiorNivel = (1 << k) - 1;
    int previsto = 1 << (k - 1);
    unsigned char bloco[PIXELS_BLOCO];
    struct blocoAMBTC b;
    struct blocoQuatroTons q;

    for (int lb = 0; lb < blocosPorLado; lb++){
        for (int cb = 0; cb < blocosPorLado; cb++){
            int modo = MODO_UM_TOM;
            if (lerBit(&l) == 1){
                modo = (lerBit(&l) == 0) ? MODO_DOIS_TONS : MODO_QUATRO_TONS;
            }

            int base = previsto + desfazerZigueZague(lerRice(&l, parametroBase));
            validarNivel(base, maiorNivel);
            previsto = base;

            if (modo == MODO_UM_TOM){
                reconstruirBlocoUmTom(base, bloco, k);
            }
            else if (modo == MODO_DOIS_TONS){
                int alto = base + lerRice(&l, parametroIncremento);
                validarNivel(alto, maiorNivel);
                b.b = base;
                b.a = alto;
                b.mapa = lerBits(&l, PIXELS_BLOCO);
                reconstruirBloco(&b, bloco, k);
            }
            else{
                int nivel = base;
                q.nivel[0] = base;
                for (int t = 1; t < QTD_TONS_QUATRO; t++){
                    nivel += lerRice(&l, parametroIncremento);
                    validarNivel(nivel, maiorNivel);
                    q.nivel[t] = nivel;
                }
                for (int p = 0; p < PIXELS_BLOCO; p++){
                    q.rotulo[p] = lerBits(&l, 2);
                }
                reconstruirBlocoQuatroTons(&q, bloco, k);
            }
            inserirBloco(&img, lb, cb, bloco);
        }
    }

    fecharLeitor(&l);
    writePGMImage(&img, argv[2]);
    free(img.pData);

    return 0;
}

int desfazerZigueZague(const unsigned valor){
    if (valor % 2 == 0){
        return valor / 2;
    }
    return -(int) ((valor + 1) / 2);
}

void validarNivel(const int nivel, const int maiorNivel){
    if (nivel < 0 || nivel > maiorNivel){
        puts("Nível de tom inválido no bitstream");
        exit(2);
    }
}
