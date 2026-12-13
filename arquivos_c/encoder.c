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
#include <math.h>
#include "pgm.h"
#include "bitstream.h"
#include "btc.h"

#define BPP_MAXIMO_A 2
#define BPP_MAXIMO_B 1
#define MENOR_K_AUTOMATICO 5
#define MAIOR_K_AUTOMATICO 8
#define LAMBDA_MINIMO 1e-3
#define LAMBDA_MAXIMO 1e8
#define ITERACOES_BUSCA 40

struct analiseBloco{
    unsigned char umTom;
    struct blocoAMBTC doisTons;
    struct blocoQuatroTons quatroTons;
    int erro[QTD_MODOS];
};

struct troca{
    int indice;
    int ganho;
    int custo;
};

void validarImagem(const struct pgm *const pimg);
unsigned char calcularExpoenteLado(const int lado);
void analisarImagem(struct pgm *const pimg, struct analiseBloco *const pAnalise, const unsigned char k);
int calcularBitsModo(const int modo, const unsigned char k);
int escolherModos(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const double lambda, unsigned char *const pModos);
int controlarTaxa(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, unsigned char *const pModos);
int aproveitarSobra(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, int bits, unsigned char *const pModos, const unsigned char *const pModosBaixo);
int compararTrocas(const void *x, const void *y);
long long somarErros(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char *const pModos);
void gravarBitstream(const char *const nomeArquivo, const struct analiseBloco *const pAnalise, const unsigned char *const pModos, const int qtdBlocos, const unsigned char expoente, const unsigned char k);

int main(int argc, char *argv[]){

    if (argc != 4 && argc != 5){
        printf("Uso:\n\t%s <entrada.pgm> <saida.bin> <categoria A ou B> [bits por tom, de %d a %d]\n", argv[0], MENOR_K, MAIOR_K);
        exit(1);
    }

    int bppMaximo;
    if (*argv[3] == 'A' && *(argv[3] + 1) == '\0'){
        bppMaximo = BPP_MAXIMO_A;
    }
    else if (*argv[3] == 'B' && *(argv[3] + 1) == '\0'){
        bppMaximo = BPP_MAXIMO_B;
    }
    else{
        puts("A categoria precisa ser A ou B");
        exit(1);
    }

    int menorK = MENOR_K_AUTOMATICO;
    int maiorK = MAIOR_K_AUTOMATICO;
    if (argc == 5){
        menorK = maiorK = atoi(argv[4]);
        if (menorK < MENOR_K || menorK > MAIOR_K){
            printf("Os bits por tom precisam estar entre %d e %d\n", MENOR_K, MAIOR_K);
            exit(1);
        }
    }

    struct pgm img;
    readPGMImage(&img, argv[1]);
    validarImagem(&img);

    int blocosPorLado = img.c / TAM_BLOCO;
    int qtdBlocos = blocosPorLado * blocosPorLado;
    int bitsMaximos = (img.c * img.r * bppMaximo / 8) * 8;

    struct analiseBloco *pAnalise;
    unsigned char *pModos;

    if (!(pAnalise = (struct analiseBloco *) malloc(qtdBlocos * sizeof(struct analiseBloco)))){
        puts("Não há memória disponível");
        exit(1);
    }
    if (!(pModos = (unsigned char *) malloc(qtdBlocos * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int melhorK = menorK;
    long long menorErro = -1;

    for (int k = menorK; k <= maiorK; k++){
        analisarImagem(&img, pAnalise, k);
        controlarTaxa(pAnalise, qtdBlocos, k, bitsMaximos, pModos);
        long long erro = somarErros(pAnalise, qtdBlocos, pModos);
        if (menorErro < 0 || erro < menorErro){
            menorErro = erro;
            melhorK = k;
        }
    }

    analisarImagem(&img, pAnalise, melhorK);
    controlarTaxa(pAnalise, qtdBlocos, melhorK, bitsMaximos, pModos);
    gravarBitstream(argv[2], pAnalise, pModos, qtdBlocos, calcularExpoenteLado(img.c), melhorK);

    int qtdPorModo[QTD_MODOS] = {0, 0, 0};
    for (int i = 0; i < qtdBlocos; i++){
        qtdPorModo[*(pModos + i)]++;
    }
    printf("k escolhido: %d\n", melhorK);
    printf("Blocos de um tom: %d; de dois tons: %d; de quatro tons: %d\n", qtdPorModo[MODO_UM_TOM], qtdPorModo[MODO_DOIS_TONS], qtdPorModo[MODO_QUATRO_TONS]);

    free(pAnalise);
    free(pModos);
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

void analisarImagem(struct pgm *const pimg, struct analiseBloco *const pAnalise, const unsigned char k){
    int blocosPorLado = pimg->c / TAM_BLOCO;
    unsigned char bloco[PIXELS_BLOCO];
    unsigned char reconstruido[PIXELS_BLOCO];

    for (int lb = 0; lb < blocosPorLado; lb++){
        for (int cb = 0; cb < blocosPorLado; cb++){
            struct analiseBloco *pa = pAnalise + lb * blocosPorLado + cb;
            extrairBloco(pimg, lb, cb, bloco);

            pa->umTom = codificarBlocoUmTom(bloco, k);
            reconstruirBlocoUmTom(pa->umTom, reconstruido, k);
            pa->erro[MODO_UM_TOM] = calcularErroBloco(bloco, reconstruido);

            codificarBloco(bloco, &pa->doisTons, k);
            reconstruirBloco(&pa->doisTons, reconstruido, k);
            pa->erro[MODO_DOIS_TONS] = calcularErroBloco(bloco, reconstruido);

            codificarBlocoQuatroTons(bloco, &pa->quatroTons, k);
            reconstruirBlocoQuatroTons(&pa->quatroTons, reconstruido, k);
            pa->erro[MODO_QUATRO_TONS] = calcularErroBloco(bloco, reconstruido);
        }
    }
}

int calcularBitsModo(const int modo, const unsigned char k){
    if (modo == MODO_UM_TOM){
        return 1 + k;
    }
    if (modo == MODO_DOIS_TONS){
        return 2 + 2 * k + PIXELS_BLOCO;
    }
    return 2 + QTD_TONS_QUATRO * k + 2 * PIXELS_BLOCO;
}

int escolherModos(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const double lambda, unsigned char *const pModos){
    int bits = BITS_CABECALHO;

    for (int i = 0; i < qtdBlocos; i++){
        int melhorModo = MODO_UM_TOM;
        double menorCusto = (pAnalise + i)->erro[MODO_UM_TOM] + lambda * calcularBitsModo(MODO_UM_TOM, k);

        for (int modo = MODO_DOIS_TONS; modo < QTD_MODOS; modo++){
            double custo = (pAnalise + i)->erro[modo] + lambda * calcularBitsModo(modo, k);
            if (custo < menorCusto){
                menorCusto = custo;
                melhorModo = modo;
            }
        }

        *(pModos + i) = melhorModo;
        bits += calcularBitsModo(melhorModo, k);
    }

    return bits;
}

int controlarTaxa(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, unsigned char *const pModos){
    int bits = escolherModos(pAnalise, qtdBlocos, k, LAMBDA_MINIMO, pModos);
    if (bits <= bitsMaximos){
        return bits;
    }

    double lambdaBaixo = LAMBDA_MINIMO;
    double lambdaAlto = LAMBDA_MAXIMO;

    if (escolherModos(pAnalise, qtdBlocos, k, lambdaAlto, pModos) > bitsMaximos){
        puts("Não foi possível respeitar o limite da categoria");
        exit(3);
    }

    for (int iteracao = 0; iteracao < ITERACOES_BUSCA; iteracao++){
        double lambdaMeio = sqrt(lambdaBaixo * lambdaAlto);
        if (escolherModos(pAnalise, qtdBlocos, k, lambdaMeio, pModos) <= bitsMaximos){
            lambdaAlto = lambdaMeio;
        }
        else{
            lambdaBaixo = lambdaMeio;
        }
    }

    unsigned char *pModosBaixo;
    if (!(pModosBaixo = (unsigned char *) malloc(qtdBlocos * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }

    escolherModos(pAnalise, qtdBlocos, k, lambdaBaixo, pModosBaixo);
    bits = escolherModos(pAnalise, qtdBlocos, k, lambdaAlto, pModos);
    bits = aproveitarSobra(pAnalise, qtdBlocos, k, bitsMaximos, bits, pModos, pModosBaixo);

    free(pModosBaixo);
    return bits;
}

int aproveitarSobra(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, int bits, unsigned char *const pModos, const unsigned char *const pModosBaixo){
    struct troca *pTrocas;
    if (!(pTrocas = (struct troca *) malloc(qtdBlocos * sizeof(struct troca)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int qtdTrocas = 0;
    for (int i = 0; i < qtdBlocos; i++){
        int modoAtual = *(pModos + i);
        int modoNovo = *(pModosBaixo + i);
        if (modoAtual == modoNovo){
            continue;
        }

        int ganho = (pAnalise + i)->erro[modoAtual] - (pAnalise + i)->erro[modoNovo];
        int custo = calcularBitsModo(modoNovo, k) - calcularBitsModo(modoAtual, k);

        if (ganho >= 0 && custo <= 0){
            *(pModos + i) = modoNovo;
            bits += custo;
        }
        else if (ganho > 0 && custo > 0){
            (pTrocas + qtdTrocas)->indice = i;
            (pTrocas + qtdTrocas)->ganho = ganho;
            (pTrocas + qtdTrocas)->custo = custo;
            qtdTrocas++;
        }
    }

    qsort(pTrocas, qtdTrocas, sizeof(struct troca), compararTrocas);

    for (int t = 0; t < qtdTrocas; t++){
        if (bits + (pTrocas + t)->custo <= bitsMaximos){
            *(pModos + (pTrocas + t)->indice) = *(pModosBaixo + (pTrocas + t)->indice);
            bits += (pTrocas + t)->custo;
        }
    }

    free(pTrocas);
    return bits;
}

int compararTrocas(const void *x, const void *y){
    const struct troca *p = (const struct troca *) x;
    const struct troca *q = (const struct troca *) y;

    long long ladoP = (long long) p->ganho * q->custo;
    long long ladoQ = (long long) q->ganho * p->custo;

    if (ladoP != ladoQ){
        return (ladoP > ladoQ) ? -1 : 1;
    }
    return p->indice - q->indice;
}

long long somarErros(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char *const pModos){
    long long erro = 0;
    for (int i = 0; i < qtdBlocos; i++){
        erro += (pAnalise + i)->erro[*(pModos + i)];
    }
    return erro;
}

void gravarBitstream(const char *const nomeArquivo, const struct analiseBloco *const pAnalise, const unsigned char *const pModos, const int qtdBlocos, const unsigned char expoente, const unsigned char k){
    struct gravadorBits g;
    abrirGravador(&g, nomeArquivo);

    gravarBits(&g, NUMERO_MAGICO, 8);
    gravarBits(&g, expoente, 8);
    gravarBits(&g, k, 8);

    for (int i = 0; i < qtdBlocos; i++){
        const struct analiseBloco *pa = pAnalise + i;

        if (*(pModos + i) == MODO_UM_TOM){
            gravarBit(&g, 0);
            gravarBits(&g, pa->umTom, k);
        }
        else if (*(pModos + i) == MODO_DOIS_TONS){
            gravarBits(&g, 2, 2);
            gravarBits(&g, pa->doisTons.a, k);
            gravarBits(&g, pa->doisTons.b, k);
            gravarBits(&g, pa->doisTons.mapa, PIXELS_BLOCO);
        }
        else{
            gravarBits(&g, 3, 2);
            for (int t = 0; t < QTD_TONS_QUATRO; t++){
                gravarBits(&g, pa->quatroTons.nivel[t], k);
            }
            for (int p = 0; p < PIXELS_BLOCO; p++){
                gravarBits(&g, pa->quatroTons.rotulo[p], 2);
            }
        }
    }

    fecharGravador(&g);
}
