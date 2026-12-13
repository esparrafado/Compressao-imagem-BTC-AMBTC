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
#include <string.h>
#include <math.h>
#include "pgm.h"

#define NOME_CSV "resultados.csv"
#define VALOR_MAXIMO 255.0

long tamanhoArquivo(const char *const nomeArquivo);
double calcularMSE(const struct pgm *const po, const struct pgm *const pr);
double calcularPSNR(const double mse);
const char *nomeSemCaminho(const char *const caminho);
void gravarLinhaCSV(const char *const imagem, const struct pgm *const po, const long bytes, const double bpp, const double mse, const double psnr, const char *const parametros);

int main(int argc, char *argv[]){

    if (argc != 4 && argc != 5){
        printf("Uso:\n\t%s <original.pgm> <reconstruida.pgm> <bitstream.bin> [parametros]\n", argv[0]);
        exit(1);
    }

    const char *parametros = (argc == 5) ? argv[4] : "-";
    if (strchr(parametros, ',')){
        puts("Os parâmetros não podem conter vírgula; use ponto e vírgula");
        exit(1);
    }

    struct pgm original, reconstruida;
    readPGMImage(&original, argv[1]);
    readPGMImage(&reconstruida, argv[2]);

    if (original.c != reconstruida.c || original.r != reconstruida.r){
        puts("As duas imagens têm dimensões diferentes");
        exit(2);
    }

    long bytes = tamanhoArquivo(argv[3]);
    double bpp = 8.0 * bytes / ((double) original.c * original.r);
    double mse = calcularMSE(&original, &reconstruida);
    double psnr = calcularPSNR(mse);

    printf("Imagem: %s\n", nomeSemCaminho(argv[1]));
    printf("Bytes: %ld\n", bytes);
    printf("bpp: %.4f\n", bpp);
    printf("MSE: %.2f\n", mse);
    printf("PSNR: %.2f dB\n", psnr);

    gravarLinhaCSV(nomeSemCaminho(argv[1]), &original, bytes, bpp, mse, psnr, parametros);

    free(original.pData);
    free(reconstruida.pData);

    return 0;
}

long tamanhoArquivo(const char *const nomeArquivo){
    FILE *fp;

    if (!(fp = fopen(nomeArquivo, "rb"))){
        printf("Erro ao abrir o arquivo %s\n", nomeArquivo);
        exit(1);
    }

    fseek(fp, 0, SEEK_END);
    long tamanho = ftell(fp);
    fclose(fp);

    return tamanho;
}

double calcularMSE(const struct pgm *const po, const struct pgm *const pr){
    double soma = 0;
    long total = (long) po->c * po->r;

    for (long k = 0; k < total; k++){
        int diferenca = *(po->pData + k) - *(pr->pData + k);
        soma += diferenca * diferenca;
    }

    return soma / total;
}

double calcularPSNR(const double mse){
    if (mse == 0){
        return INFINITY;
    }
    return 10.0 * log10((VALOR_MAXIMO * VALOR_MAXIMO) / mse);
}

const char *nomeSemCaminho(const char *const caminho){
    const char *barra = strrchr(caminho, '/');
    return (barra) ? barra + 1 : caminho;
}

void gravarLinhaCSV(const char *const imagem, const struct pgm *const po, const long bytes, const double bpp, const double mse, const double psnr, const char *const parametros){
    FILE *fp;
    int existe = 0;

    if ((fp = fopen(NOME_CSV, "r"))){
        existe = 1;
        fclose(fp);
    }

    if (!(fp = fopen(NOME_CSV, "a"))){
        printf("Erro ao abrir o arquivo %s\n", NOME_CSV);
        exit(1);
    }

    if (!existe){
        fprintf(fp, "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n");
    }

    fprintf(fp, "%s,%d,%d,%ld,%.4f,%.2f,%.2f,%s\n", imagem, po->c, po->r, bytes, bpp, mse, psnr, parametros);

    fclose(fp);
}
