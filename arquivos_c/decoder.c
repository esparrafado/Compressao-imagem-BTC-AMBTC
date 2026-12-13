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

struct leitura{
    struct leitorBits *pl;
    struct pgm *pimg;
    unsigned char k;
    unsigned char parametroBase;
    unsigned char parametroIncremento;
    int previsto;
    int maiorNivel;
};

void lerNo(struct leitura *const pr, const int nivel, const int lin, const int col);
int lerModo(struct leitorBits *const pl, const int nivel);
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

    struct leitura r;
    r.pl = &l;
    r.k = lerBits(&l, 8);
    if (r.k < MENOR_K || r.k > MAIOR_K){
        puts("Cabeçalho do bitstream inválido");
        exit(2);
    }

    r.parametroBase = lerBits(&l, 8);
    r.parametroIncremento = lerBits(&l, 8);
    if (r.parametroBase > MAIOR_PARAMETRO_RICE || r.parametroIncremento > MAIOR_PARAMETRO_RICE){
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

    r.pimg = &img;
    r.previsto = 1 << (r.k - 1);
    r.maiorNivel = (1 << r.k) - 1;

    int regioesPorLado = img.c / LADO_MAIOR;
    for (int lin = 0; lin < regioesPorLado; lin++){
        for (int col = 0; col < regioesPorLado; col++){
            lerNo(&r, 0, lin, col);
        }
    }

    fecharLeitor(&l);
    writePGMImage(&img, argv[2]);
    free(img.pData);

    return 0;
}

void lerNo(struct leitura *const pr, const int nivel, const int lin, const int col){
    if (nivel + 1 < QTD_NIVEIS && lerBit(pr->pl) == 1){
        for (int filho = 0; filho < 4; filho++){
            lerNo(pr, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2);
        }
        return;
    }

    int lado = calcularLado(nivel);
    int qtdPixels = lado * lado;
    unsigned char regiao[MAX_PIXELS];

    int modo = lerModo(pr->pl, nivel);
    int base = pr->previsto + desfazerZigueZague(lerRice(pr->pl, pr->parametroBase));
    validarNivel(base, pr->maiorNivel);
    pr->previsto = base;

    if (modo == MODO_UM_TOM){
        reconstruirUmTom(base, regiao, qtdPixels, pr->k);
    }
    else if (modo == MODO_DOIS_TONS){
        struct regiaoDoisTons d;
        int alto = base + lerRice(pr->pl, pr->parametroIncremento);
        validarNivel(alto, pr->maiorNivel);
        d.baixo = base;
        d.alto = alto;
        d.mapa = 0;
        for (int p = 0; p < qtdPixels; p++){
            d.mapa = (d.mapa << 1) | lerBit(pr->pl);
        }
        reconstruirDoisTons(&d, regiao, qtdPixels, pr->k);
    }
    else{
        struct blocoQuatroTons q;
        int nivelTom = base;
        q.nivel[0] = base;
        for (int t = 1; t < QTD_TONS_QUATRO; t++){
            nivelTom += lerRice(pr->pl, pr->parametroIncremento);
            validarNivel(nivelTom, pr->maiorNivel);
            q.nivel[t] = nivelTom;
        }
        for (int p = 0; p < PIXELS_QUATRO_TONS; p++){
            q.rotulo[p] = lerBits(pr->pl, 2);
        }
        reconstruirQuatroTons(&q, regiao, pr->k);
    }

    inserirRegiao(pr->pimg, lin * lado, col * lado, lado, regiao);
}

int lerModo(struct leitorBits *const pl, const int nivel){
    if (lerBit(pl) == 0){
        return MODO_UM_TOM;
    }
    if (nivel != NIVEL_QUATRO_TONS){
        return MODO_DOIS_TONS;
    }
    return (lerBit(pl) == 0) ? MODO_DOIS_TONS : MODO_QUATRO_TONS;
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
