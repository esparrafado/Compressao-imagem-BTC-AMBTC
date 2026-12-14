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
#define TAM_HISTOGRAMA 512
#define PASSADAS 2

struct analiseRegiao{
    unsigned char umTom;
    struct regiaoDoisTons doisTons;
    struct blocoQuatroTons quatroTons;
    int erro[QTD_MODOS];
};

struct arvore{
    int nosPorLado[QTD_NIVEIS];
    int qtdNos[QTD_NIVEIS];
    struct analiseRegiao *pAnalise[QTD_NIVEIS];
    double *pCusto[QTD_NIVEIS];
    struct pgm *pReconstrucao;
};

struct decisao{
    unsigned char *pDivide[QTD_NIVEIS];
    unsigned char *pModo[QTD_NIVEIS];
};

struct contagemBits{
    int total;
    int bitsFixos;
    int bitsTons;
    int qtdTons;
    int histogramaBase[TAM_HISTOGRAMA];
    int histogramaIncremento[TAM_HISTOGRAMA];
    unsigned char parametroBase;
    unsigned char parametroIncremento;
};

struct troca{
    int indice;
    int ganho;
    double custo;
};

void validarImagem(const struct pgm *const pimg);
unsigned char calcularExpoenteLado(const int lado);
void criarArvore(struct arvore *const pa, const int ladoImagem);
void liberarArvore(struct arvore *const pa);
void criarDecisao(struct decisao *const pd, const struct arvore *const pa);
void liberarDecisao(struct decisao *const pd);
void copiarDecisao(struct decisao *const pDestino, const struct decisao *const pOrigem, const struct arvore *const pa);
void copiarSubarvore(struct decisao *const pDestino, const struct decisao *const pOrigem, const struct arvore *const pa, const int nivel, const int lin, const int col);
int calcularIndice(const struct arvore *const pa, const int nivel, const int lin, const int col);
void analisarImagem(struct pgm *const pimg, struct arvore *const pa, const unsigned char k);
int calcularQtdModos(const int nivel);
int calcularBitsFixos(const int nivel, const int modo);
int calcularQtdTons(const int modo);
double estimarBitsFolha(const int nivel, const int modo, const double custoTom);
void escolherDecisao(struct arvore *const pa, const double lambda, const double custoTom, struct decisao *const pd);
unsigned zigueZague(const int diferenca);
unsigned char nivelBase(const struct analiseRegiao *const pr, const int modo);
int calcularBitsRice(const unsigned valor, const int parametro);
unsigned char escolherParametroRice(const int *const histograma, int *const pBits);
void contarNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const unsigned char k, struct contagemBits *const pc);
void reconstruirFolha(const struct analiseRegiao *const pr, const int nivel, const int modo, const int lin, const int col, const unsigned char k, struct pgm *const pimg);
void contarBits(const struct arvore *const pa, const struct decisao *const pd, const unsigned char k, struct contagemBits *const pc);
void medirNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const double custoTom, int *const pErro, double *const pBits);
int controlarTaxa(struct arvore *const pa, const unsigned char k, const int bitsMaximos, const double custoTom, struct decisao *const pd);
int aproveitarSobra(struct arvore *const pa, const unsigned char k, const int bitsMaximos, const double custoTom, int bits, struct decisao *const pd, const struct decisao *const pdBaixo);
void aplicarTrocas(const struct arvore *const pa, const struct troca *const pTrocas, const int qtdAplicadas, const struct decisao *const pdBaixo, struct decisao *const pd);
int compararTrocas(const void *x, const void *y);
long long somarErros(const struct arvore *const pa, const struct decisao *const pd);
void gravarNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const unsigned char k, struct contagemBits *const pc, struct gravadorBits *const pg);
void gravarBitstream(const char *const nomeArquivo, const struct arvore *const pa, const struct decisao *const pd, const unsigned char expoente, const unsigned char k, struct contagemBits *const pc);
void contarFolhas(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, int folhas[][QTD_MODOS]);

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

    int bitsMaximos = (img.c * img.r * bppMaximo / 8) * 8;

    struct arvore a;
    struct decisao d;
    criarArvore(&a, img.c);
    criarDecisao(&d, &a);

    int melhorK = menorK;
    double melhorCustoTom = menorK;
    long long menorErro = -1;
    struct contagemBits contagem;

    for (int k = menorK; k <= maiorK; k++){
        analisarImagem(&img, &a, k);
        double custoTom = k;

        for (int passada = 0; passada < PASSADAS; passada++){
            controlarTaxa(&a, k, bitsMaximos, custoTom, &d);
            long long erro = somarErros(&a, &d);
            if (menorErro < 0 || erro < menorErro){
                menorErro = erro;
                melhorK = k;
                melhorCustoTom = custoTom;
            }

            contarBits(&a, &d, k, &contagem);
            custoTom = (double) contagem.bitsTons / contagem.qtdTons;
            if (custoTom < 1){
                custoTom = 1;
            }
        }
    }

    analisarImagem(&img, &a, melhorK);
    controlarTaxa(&a, melhorK, bitsMaximos, melhorCustoTom, &d);
    contarBits(&a, &d, melhorK, &contagem);
    if (contagem.total > bitsMaximos){
        puts("Não foi possível respeitar o limite da categoria");
        exit(3);
    }
    gravarBitstream(argv[2], &a, &d, calcularExpoenteLado(img.c), melhorK, &contagem);

    int folhas[QTD_NIVEIS][QTD_MODOS] = {{0}};
    for (int lin = 0; lin < a.nosPorLado[0]; lin++){
        for (int col = 0; col < a.nosPorLado[0]; col++){
            contarFolhas(&a, &d, 0, lin, col, folhas);
        }
    }
    printf("k escolhido: %d\n", melhorK);
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        int lado = calcularLado(nivel);
        printf("Blocos %dx%d de um tom: %d; de dois tons: %d", lado, lado, folhas[nivel][MODO_UM_TOM], folhas[nivel][MODO_DOIS_TONS]);
        if (nivel == NIVEL_QUATRO_TONS){
            printf("; de quatro tons: %d", folhas[nivel][MODO_QUATRO_TONS]);
        }
        printf("\n");
    }
    printf("Bits por tom, em media: %.2f\n", (double) contagem.bitsTons / contagem.qtdTons);

    liberarDecisao(&d);
    liberarArvore(&a);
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

void criarArvore(struct arvore *const pa, const int ladoImagem){
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        pa->nosPorLado[nivel] = ladoImagem / calcularLado(nivel);
        pa->qtdNos[nivel] = pa->nosPorLado[nivel] * pa->nosPorLado[nivel];

        if (!(pa->pAnalise[nivel] = (struct analiseRegiao *) malloc(pa->qtdNos[nivel] * sizeof(struct analiseRegiao)))){
            puts("Não há memória disponível");
            exit(1);
        }
        if (!(pa->pCusto[nivel] = (double *) malloc(pa->qtdNos[nivel] * sizeof(double)))){
            puts("Não há memória disponível");
            exit(1);
        }
    }

    if (!(pa->pReconstrucao = (struct pgm *) malloc(sizeof(struct pgm)))){
        puts("Não há memória disponível");
        exit(1);
    }
    pa->pReconstrucao->tipo = 5;
    pa->pReconstrucao->c = ladoImagem;
    pa->pReconstrucao->r = ladoImagem;
    pa->pReconstrucao->mv = 255;
    if (!(pa->pReconstrucao->pData = (unsigned char *) malloc(ladoImagem * ladoImagem * sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }
}

void liberarArvore(struct arvore *const pa){
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        free(pa->pAnalise[nivel]);
        free(pa->pCusto[nivel]);
    }
    free(pa->pReconstrucao->pData);
    free(pa->pReconstrucao);
}

void criarDecisao(struct decisao *const pd, const struct arvore *const pa){
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        if (!(pd->pDivide[nivel] = (unsigned char *) calloc(pa->qtdNos[nivel], sizeof(unsigned char)))){
            puts("Não há memória disponível");
            exit(1);
        }
        if (!(pd->pModo[nivel] = (unsigned char *) calloc(pa->qtdNos[nivel], sizeof(unsigned char)))){
            puts("Não há memória disponível");
            exit(1);
        }
    }
}

void liberarDecisao(struct decisao *const pd){
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        free(pd->pDivide[nivel]);
        free(pd->pModo[nivel]);
    }
}

void copiarDecisao(struct decisao *const pDestino, const struct decisao *const pOrigem, const struct arvore *const pa){
    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        for (int i = 0; i < pa->qtdNos[nivel]; i++){
            *(pDestino->pDivide[nivel] + i) = *(pOrigem->pDivide[nivel] + i);
            *(pDestino->pModo[nivel] + i) = *(pOrigem->pModo[nivel] + i);
        }
    }
}

void copiarSubarvore(struct decisao *const pDestino, const struct decisao *const pOrigem, const struct arvore *const pa, const int nivel, const int lin, const int col){
    int i = calcularIndice(pa, nivel, lin, col);
    *(pDestino->pDivide[nivel] + i) = *(pOrigem->pDivide[nivel] + i);
    *(pDestino->pModo[nivel] + i) = *(pOrigem->pModo[nivel] + i);

    if (nivel + 1 < QTD_NIVEIS){
        for (int filho = 0; filho < 4; filho++){
            copiarSubarvore(pDestino, pOrigem, pa, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2);
        }
    }
}

int calcularIndice(const struct arvore *const pa, const int nivel, const int lin, const int col){
    return lin * pa->nosPorLado[nivel] + col;
}

void analisarImagem(struct pgm *const pimg, struct arvore *const pa, const unsigned char k){
    unsigned char regiao[MAX_PIXELS];
    unsigned char reconstruida[MAX_PIXELS];

    for (int nivel = 0; nivel < QTD_NIVEIS; nivel++){
        int lado = calcularLado(nivel);
        int qtdPixels = lado * lado;

        for (int lin = 0; lin < pa->nosPorLado[nivel]; lin++){
            for (int col = 0; col < pa->nosPorLado[nivel]; col++){
                struct analiseRegiao *pr = pa->pAnalise[nivel] + calcularIndice(pa, nivel, lin, col);
                extrairRegiao(pimg, lin * lado, col * lado, lado, regiao);

                pr->umTom = codificarUmTom(regiao, qtdPixels, k);
                reconstruirUmTom(pr->umTom, reconstruida, qtdPixels, k);
                pr->erro[MODO_UM_TOM] = calcularErro(regiao, reconstruida, qtdPixels);

                codificarDoisTons(regiao, qtdPixels, k, &pr->doisTons);
                reconstruirDoisTons(&pr->doisTons, reconstruida, qtdPixels, k);
                pr->erro[MODO_DOIS_TONS] = calcularErro(regiao, reconstruida, qtdPixels);

                if (nivel == NIVEL_QUATRO_TONS){
                    codificarQuatroTons(regiao, &pr->quatroTons, k);
                    reconstruirQuatroTons(&pr->quatroTons, reconstruida, k);
                    pr->erro[MODO_QUATRO_TONS] = calcularErro(regiao, reconstruida, qtdPixels);
                }
            }
        }
    }
}

int calcularQtdModos(const int nivel){
    return (nivel == NIVEL_QUATRO_TONS) ? 3 : 2;
}

int calcularBitsFixos(const int nivel, const int modo){
    int lado = calcularLado(nivel);
    int bits = (nivel + 1 < QTD_NIVEIS) ? 1 : 0;

    if (modo == MODO_UM_TOM){
        bits += 1;
    }
    else if (modo == MODO_DOIS_TONS){
        bits += (nivel == NIVEL_QUATRO_TONS) ? 2 : 1;
        bits += lado * lado;
    }
    else{
        bits += 2 + 2 * PIXELS_QUATRO_TONS;
    }

    return bits;
}

int calcularQtdTons(const int modo){
    if (modo == MODO_UM_TOM){
        return 1;
    }
    if (modo == MODO_DOIS_TONS){
        return 2;
    }
    return QTD_TONS_QUATRO;
}

double estimarBitsFolha(const int nivel, const int modo, const double custoTom){
    return calcularBitsFixos(nivel, modo) + calcularQtdTons(modo) * custoTom;
}

void escolherDecisao(struct arvore *const pa, const double lambda, const double custoTom, struct decisao *const pd){
    for (int nivel = QTD_NIVEIS - 1; nivel >= 0; nivel--){
        for (int lin = 0; lin < pa->nosPorLado[nivel]; lin++){
            for (int col = 0; col < pa->nosPorLado[nivel]; col++){
                int i = calcularIndice(pa, nivel, lin, col);
                const struct analiseRegiao *pr = pa->pAnalise[nivel] + i;

                int melhorModo = MODO_UM_TOM;
                double menorCusto = pr->erro[MODO_UM_TOM] + lambda * estimarBitsFolha(nivel, MODO_UM_TOM, custoTom);

                for (int modo = MODO_DOIS_TONS; modo < calcularQtdModos(nivel); modo++){
                    double custo = pr->erro[modo] + lambda * estimarBitsFolha(nivel, modo, custoTom);
                    if (custo < menorCusto){
                        menorCusto = custo;
                        melhorModo = modo;
                    }
                }

                *(pd->pModo[nivel] + i) = melhorModo;
                *(pd->pDivide[nivel] + i) = 0;

                if (nivel + 1 < QTD_NIVEIS){
                    double custoDividir = lambda;
                    for (int filho = 0; filho < 4; filho++){
                        custoDividir += *(pa->pCusto[nivel + 1] + calcularIndice(pa, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2));
                    }
                    if (custoDividir < menorCusto){
                        menorCusto = custoDividir;
                        *(pd->pDivide[nivel] + i) = 1;
                    }
                }

                *(pa->pCusto[nivel] + i) = menorCusto;
            }
        }
    }
}

unsigned zigueZague(const int diferenca){
    if (diferenca >= 0){
        return 2 * diferenca;
    }
    return -2 * diferenca - 1;
}

unsigned char nivelBase(const struct analiseRegiao *const pr, const int modo){
    if (modo == MODO_UM_TOM){
        return pr->umTom;
    }
    if (modo == MODO_DOIS_TONS){
        return pr->doisTons.baixo;
    }
    return pr->quatroTons.nivel[0];
}

int calcularBitsRice(const unsigned valor, const int parametro){
    return (valor >> parametro) + 1 + parametro;
}

unsigned char escolherParametroRice(const int *const histograma, int *const pBits){
    unsigned char melhorParametro = 0;
    int menorTotal = -1;

    for (int parametro = 0; parametro <= MAIOR_PARAMETRO_RICE; parametro++){
        int total = 0;
        for (int valor = 0; valor < TAM_HISTOGRAMA; valor++){
            total += *(histograma + valor) * calcularBitsRice(valor, parametro);
        }
        if (menorTotal < 0 || total < menorTotal){
            menorTotal = total;
            melhorParametro = parametro;
        }
    }

    *pBits = menorTotal;
    return melhorParametro;
}

void contarNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const unsigned char k, struct contagemBits *const pc){
    int i = calcularIndice(pa, nivel, lin, col);

    if (nivel + 1 < QTD_NIVEIS && *(pd->pDivide[nivel] + i)){
        pc->bitsFixos += 1;
        for (int filho = 0; filho < 4; filho++){
            contarNo(pa, pd, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2, k, pc);
        }
        return;
    }

    const struct analiseRegiao *pr = pa->pAnalise[nivel] + i;
    int modo = *(pd->pModo[nivel] + i);
    int base = nivelBase(pr, modo);
    int lado = calcularLado(nivel);

    pc->bitsFixos += calcularBitsFixos(nivel, modo);
    pc->qtdTons += calcularQtdTons(modo);
    pc->histogramaBase[zigueZague(base - preverBase(pa->pReconstrucao, lin * lado, col * lado, lado, modo, k))]++;
    reconstruirFolha(pr, nivel, modo, lin, col, k, pa->pReconstrucao);

    if (modo == MODO_DOIS_TONS){
        pc->histogramaIncremento[pr->doisTons.alto - pr->doisTons.baixo]++;
    }
    else if (modo == MODO_QUATRO_TONS){
        for (int t = 1; t < QTD_TONS_QUATRO; t++){
            pc->histogramaIncremento[pr->quatroTons.nivel[t] - pr->quatroTons.nivel[t - 1]]++;
        }
    }
}

void reconstruirFolha(const struct analiseRegiao *const pr, const int nivel, const int modo, const int lin, const int col, const unsigned char k, struct pgm *const pimg){
    int lado = calcularLado(nivel);
    unsigned char regiao[MAX_PIXELS];

    if (modo == MODO_UM_TOM){
        reconstruirUmTom(pr->umTom, regiao, lado * lado, k);
    }
    else if (modo == MODO_DOIS_TONS){
        reconstruirDoisTons(&pr->doisTons, regiao, lado * lado, k);
    }
    else{
        reconstruirQuatroTons(&pr->quatroTons, regiao, k);
    }

    inserirRegiao(pimg, lin * lado, col * lado, lado, regiao);
}

void contarBits(const struct arvore *const pa, const struct decisao *const pd, const unsigned char k, struct contagemBits *const pc){
    for (int v = 0; v < TAM_HISTOGRAMA; v++){
        pc->histogramaBase[v] = 0;
        pc->histogramaIncremento[v] = 0;
    }
    pc->bitsFixos = BITS_CABECALHO;
    pc->qtdTons = 0;

    for (int lin = 0; lin < pa->nosPorLado[0]; lin++){
        for (int col = 0; col < pa->nosPorLado[0]; col++){
            contarNo(pa, pd, 0, lin, col, k, pc);
        }
    }

    int bitsBase, bitsIncremento;
    pc->parametroBase = escolherParametroRice(pc->histogramaBase, &bitsBase);
    pc->parametroIncremento = escolherParametroRice(pc->histogramaIncremento, &bitsIncremento);
    pc->bitsTons = bitsBase + bitsIncremento;
    pc->total = pc->bitsFixos + pc->bitsTons;
}

void medirNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const double custoTom, int *const pErro, double *const pBits){
    int i = calcularIndice(pa, nivel, lin, col);

    if (nivel + 1 < QTD_NIVEIS && *(pd->pDivide[nivel] + i)){
        *pBits += 1;
        for (int filho = 0; filho < 4; filho++){
            medirNo(pa, pd, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2, custoTom, pErro, pBits);
        }
        return;
    }

    int modo = *(pd->pModo[nivel] + i);
    *pErro += (pa->pAnalise[nivel] + i)->erro[modo];
    *pBits += estimarBitsFolha(nivel, modo, custoTom);
}

int controlarTaxa(struct arvore *const pa, const unsigned char k, const int bitsMaximos, const double custoTom, struct decisao *const pd){
    struct contagemBits contagem;

    escolherDecisao(pa, LAMBDA_MINIMO, custoTom, pd);
    contarBits(pa, pd, k, &contagem);
    if (contagem.total <= bitsMaximos){
        return contagem.total;
    }

    double lambdaBaixo = LAMBDA_MINIMO;
    double lambdaAlto = LAMBDA_MAXIMO;

    escolherDecisao(pa, lambdaAlto, custoTom, pd);
    contarBits(pa, pd, k, &contagem);
    if (contagem.total > bitsMaximos){
        puts("Não foi possível respeitar o limite da categoria");
        exit(3);
    }

    for (int iteracao = 0; iteracao < ITERACOES_BUSCA; iteracao++){
        double lambdaMeio = sqrt(lambdaBaixo * lambdaAlto);
        escolherDecisao(pa, lambdaMeio, custoTom, pd);
        contarBits(pa, pd, k, &contagem);
        if (contagem.total <= bitsMaximos){
            lambdaAlto = lambdaMeio;
        }
        else{
            lambdaBaixo = lambdaMeio;
        }
    }

    struct decisao dBaixo;
    criarDecisao(&dBaixo, pa);

    escolherDecisao(pa, lambdaBaixo, custoTom, &dBaixo);
    escolherDecisao(pa, lambdaAlto, custoTom, pd);
    contarBits(pa, pd, k, &contagem);
    int bits = aproveitarSobra(pa, k, bitsMaximos, custoTom, contagem.total, pd, &dBaixo);

    liberarDecisao(&dBaixo);
    return bits;
}

int aproveitarSobra(struct arvore *const pa, const unsigned char k, const int bitsMaximos, const double custoTom, int bits, struct decisao *const pd, const struct decisao *const pdBaixo){
    int qtdRegioes = pa->qtdNos[0];
    struct troca *pTrocas;
    if (!(pTrocas = (struct troca *) malloc(qtdRegioes * sizeof(struct troca)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int qtdLivres = 0;
    int qtdTrocas = 0;

    for (int etapa = 0; etapa < 2; etapa++){
        for (int lin = 0; lin < pa->nosPorLado[0]; lin++){
            for (int col = 0; col < pa->nosPorLado[0]; col++){
                int erroAtual = 0, erroNovo = 0;
                double bitsAtual = 0, bitsNovo = 0;
                medirNo(pa, pd, 0, lin, col, custoTom, &erroAtual, &bitsAtual);
                medirNo(pa, pdBaixo, 0, lin, col, custoTom, &erroNovo, &bitsNovo);

                int ganho = erroAtual - erroNovo;
                double custo = bitsNovo - bitsAtual;
                int livre = (ganho >= 0 && custo <= 0 && (ganho > 0 || custo < 0));
                int candidata = (ganho > 0 && custo > 0);

                if ((etapa == 0 && livre) || (etapa == 1 && candidata)){
                    (pTrocas + qtdTrocas)->indice = calcularIndice(pa, 0, lin, col);
                    (pTrocas + qtdTrocas)->ganho = ganho;
                    (pTrocas + qtdTrocas)->custo = custo;
                    qtdTrocas++;
                }
            }
        }
        if (etapa == 0){
            qtdLivres = qtdTrocas;
        }
    }

    qsort(pTrocas + qtdLivres, qtdTrocas - qtdLivres, sizeof(struct troca), compararTrocas);

    struct decisao dTeste;
    struct contagemBits contagem;
    criarDecisao(&dTeste, pa);

    copiarDecisao(&dTeste, pd, pa);
    aplicarTrocas(pa, pTrocas, qtdLivres, pdBaixo, &dTeste);
    contarBits(pa, &dTeste, k, &contagem);

    if (contagem.total <= bitsMaximos){
        int menor = 0;
        int maior = qtdTrocas - qtdLivres;

        while (menor < maior){
            int meio = (menor + maior + 1) / 2;
            copiarDecisao(&dTeste, pd, pa);
            aplicarTrocas(pa, pTrocas, qtdLivres + meio, pdBaixo, &dTeste);
            contarBits(pa, &dTeste, k, &contagem);
            if (contagem.total <= bitsMaximos){
                menor = meio;
            }
            else{
                maior = meio - 1;
            }
        }

        aplicarTrocas(pa, pTrocas, qtdLivres + menor, pdBaixo, pd);
        contarBits(pa, pd, k, &contagem);
        bits = contagem.total;
    }

    liberarDecisao(&dTeste);
    free(pTrocas);
    return bits;
}

void aplicarTrocas(const struct arvore *const pa, const struct troca *const pTrocas, const int qtdAplicadas, const struct decisao *const pdBaixo, struct decisao *const pd){
    for (int t = 0; t < qtdAplicadas; t++){
        int i = (pTrocas + t)->indice;
        copiarSubarvore(pd, pdBaixo, pa, 0, i / pa->nosPorLado[0], i % pa->nosPorLado[0]);
    }
}

int compararTrocas(const void *x, const void *y){
    const struct troca *p = (const struct troca *) x;
    const struct troca *q = (const struct troca *) y;

    double ladoP = p->ganho * q->custo;
    double ladoQ = q->ganho * p->custo;

    if (ladoP != ladoQ){
        return (ladoP > ladoQ) ? -1 : 1;
    }
    return p->indice - q->indice;
}

long long somarErros(const struct arvore *const pa, const struct decisao *const pd){
    long long erro = 0;
    for (int lin = 0; lin < pa->nosPorLado[0]; lin++){
        for (int col = 0; col < pa->nosPorLado[0]; col++){
            int erroRegiao = 0;
            double bits = 0;
            medirNo(pa, pd, 0, lin, col, 0, &erroRegiao, &bits);
            erro += erroRegiao;
        }
    }
    return erro;
}

void gravarNo(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, const unsigned char k, struct contagemBits *const pc, struct gravadorBits *const pg){
    int i = calcularIndice(pa, nivel, lin, col);

    if (nivel + 1 < QTD_NIVEIS){
        gravarBit(pg, *(pd->pDivide[nivel] + i));
        if (*(pd->pDivide[nivel] + i)){
            for (int filho = 0; filho < 4; filho++){
                gravarNo(pa, pd, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2, k, pc, pg);
            }
            return;
        }
    }

    const struct analiseRegiao *pr = pa->pAnalise[nivel] + i;
    int modo = *(pd->pModo[nivel] + i);
    int lado = calcularLado(nivel);
    int base = nivelBase(pr, modo);

    if (modo == MODO_UM_TOM){
        gravarBit(pg, 0);
    }
    else if (nivel != NIVEL_QUATRO_TONS){
        gravarBit(pg, 1);
    }
    else if (modo == MODO_DOIS_TONS){
        gravarBits(pg, 2, 2);
    }
    else{
        gravarBits(pg, 3, 2);
    }

    gravarRice(pg, zigueZague(base - preverBase(pa->pReconstrucao, lin * lado, col * lado, lado, modo, k)), pc->parametroBase);
    reconstruirFolha(pr, nivel, modo, lin, col, k, pa->pReconstrucao);

    if (modo == MODO_DOIS_TONS){
        gravarRice(pg, pr->doisTons.alto - pr->doisTons.baixo, pc->parametroIncremento);
        for (int p = 0; p < lado * lado; p++){
            gravarBit(pg, (pr->doisTons.mapa >> (lado * lado - 1 - p)) & 0x01);
        }
    }
    else if (modo == MODO_QUATRO_TONS){
        for (int t = 1; t < QTD_TONS_QUATRO; t++){
            gravarRice(pg, pr->quatroTons.nivel[t] - pr->quatroTons.nivel[t - 1], pc->parametroIncremento);
        }
        for (int p = 0; p < PIXELS_QUATRO_TONS; p++){
            gravarBits(pg, pr->quatroTons.rotulo[p], 2);
        }
    }
}

void gravarBitstream(const char *const nomeArquivo, const struct arvore *const pa, const struct decisao *const pd, const unsigned char expoente, const unsigned char k, struct contagemBits *const pc){
    struct gravadorBits g;
    abrirGravador(&g, nomeArquivo);

    gravarBits(&g, NUMERO_MAGICO, 8);
    gravarBits(&g, expoente, 8);
    gravarBits(&g, k, 8);
    gravarBits(&g, pc->parametroBase, 8);
    gravarBits(&g, pc->parametroIncremento, 8);

    for (int lin = 0; lin < pa->nosPorLado[0]; lin++){
        for (int col = 0; col < pa->nosPorLado[0]; col++){
            gravarNo(pa, pd, 0, lin, col, k, pc, &g);
        }
    }

    fecharGravador(&g);
}

void contarFolhas(const struct arvore *const pa, const struct decisao *const pd, const int nivel, const int lin, const int col, int folhas[][QTD_MODOS]){
    int i = calcularIndice(pa, nivel, lin, col);

    if (nivel + 1 < QTD_NIVEIS && *(pd->pDivide[nivel] + i)){
        for (int filho = 0; filho < 4; filho++){
            contarFolhas(pa, pd, nivel + 1, 2 * lin + filho / 2, 2 * col + filho % 2, folhas);
        }
        return;
    }

    folhas[nivel][*(pd->pModo[nivel] + i)]++;
}
