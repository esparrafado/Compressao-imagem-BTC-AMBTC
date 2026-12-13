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

struct analiseBloco{
    unsigned char umTom;
    struct blocoAMBTC doisTons;
    struct blocoQuatroTons quatroTons;
    int erro[QTD_MODOS];
};

struct troca{
    int indice;
    int ganho;
    double custo;
};

struct contagemBits{
    int total;
    int bitsTons;
    int qtdTons;
    unsigned char parametroBase;
    unsigned char parametroIncremento;
};

void validarImagem(const struct pgm *const pimg);
unsigned char calcularExpoenteLado(const int lado);
void analisarImagem(struct pgm *const pimg, struct analiseBloco *const pAnalise, const unsigned char k);
int calcularBitsFixos(const int modo);
int calcularQtdTons(const int modo);
double estimarBitsModo(const int modo, const double custoTom);
void escolherModos(const struct analiseBloco *const pAnalise, const int qtdBlocos, const double lambda, const double custoTom, unsigned char *const pModos);
unsigned zigueZague(const int diferenca);
unsigned char nivelBase(const struct analiseBloco *const pa, const int modo);
int calcularBitsRice(const unsigned valor, const int parametro);
unsigned char escolherParametroRice(const int *const histograma, int *const pBits);
void contarBits(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const unsigned char *const pModos, struct contagemBits *const pc);
int controlarTaxa(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, const double custoTom, unsigned char *const pModos);
int aproveitarSobra(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, const double custoTom, int bits, unsigned char *const pModos, const unsigned char *const pModosBaixo);
void aplicarTrocas(const struct troca *const pTrocas, const int qtdLivres, const int qtdAplicadas, const unsigned char *const pModosBaixo, unsigned char *const pModos);
int compararTrocas(const void *x, const void *y);
long long somarErros(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char *const pModos);
void gravarBitstream(const char *const nomeArquivo, const struct analiseBloco *const pAnalise, const unsigned char *const pModos, const int qtdBlocos, const unsigned char expoente, const unsigned char k, const struct contagemBits *const pc);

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
    double melhorCustoTom = menorK;
    long long menorErro = -1;
    struct contagemBits contagem;

    for (int k = menorK; k <= maiorK; k++){
        analisarImagem(&img, pAnalise, k);
        double custoTom = k;

        for (int passada = 0; passada < PASSADAS; passada++){
            controlarTaxa(pAnalise, qtdBlocos, k, bitsMaximos, custoTom, pModos);
            long long erro = somarErros(pAnalise, qtdBlocos, pModos);
            if (menorErro < 0 || erro < menorErro){
                menorErro = erro;
                melhorK = k;
                melhorCustoTom = custoTom;
            }

            contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
            custoTom = (double) contagem.bitsTons / contagem.qtdTons;
            if (custoTom < 1){
                custoTom = 1;
            }
        }
    }

    analisarImagem(&img, pAnalise, melhorK);
    controlarTaxa(pAnalise, qtdBlocos, melhorK, bitsMaximos, melhorCustoTom, pModos);
    contarBits(pAnalise, qtdBlocos, melhorK, pModos, &contagem);
    if (contagem.total > bitsMaximos){
        puts("Não foi possível respeitar o limite da categoria");
        exit(3);
    }
    gravarBitstream(argv[2], pAnalise, pModos, qtdBlocos, calcularExpoenteLado(img.c), melhorK, &contagem);

    int qtdPorModo[QTD_MODOS] = {0, 0, 0};
    for (int i = 0; i < qtdBlocos; i++){
        qtdPorModo[*(pModos + i)]++;
    }
    printf("k escolhido: %d\n", melhorK);
    printf("Blocos de um tom: %d; de dois tons: %d; de quatro tons: %d\n", qtdPorModo[MODO_UM_TOM], qtdPorModo[MODO_DOIS_TONS], qtdPorModo[MODO_QUATRO_TONS]);
    printf("Bits por tom, em media: %.2f\n", (double) contagem.bitsTons / contagem.qtdTons);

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

int calcularBitsFixos(const int modo){
    if (modo == MODO_UM_TOM){
        return 1;
    }
    if (modo == MODO_DOIS_TONS){
        return 2 + PIXELS_BLOCO;
    }
    return 2 + 2 * PIXELS_BLOCO;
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

double estimarBitsModo(const int modo, const double custoTom){
    return calcularBitsFixos(modo) + calcularQtdTons(modo) * custoTom;
}

void escolherModos(const struct analiseBloco *const pAnalise, const int qtdBlocos, const double lambda, const double custoTom, unsigned char *const pModos){
    for (int i = 0; i < qtdBlocos; i++){
        int melhorModo = MODO_UM_TOM;
        double menorCusto = (pAnalise + i)->erro[MODO_UM_TOM] + lambda * estimarBitsModo(MODO_UM_TOM, custoTom);

        for (int modo = MODO_DOIS_TONS; modo < QTD_MODOS; modo++){
            double custo = (pAnalise + i)->erro[modo] + lambda * estimarBitsModo(modo, custoTom);
            if (custo < menorCusto){
                menorCusto = custo;
                melhorModo = modo;
            }
        }

        *(pModos + i) = melhorModo;
    }
}

unsigned zigueZague(const int diferenca){
    if (diferenca >= 0){
        return 2 * diferenca;
    }
    return -2 * diferenca - 1;
}

unsigned char nivelBase(const struct analiseBloco *const pa, const int modo){
    if (modo == MODO_UM_TOM){
        return pa->umTom;
    }
    if (modo == MODO_DOIS_TONS){
        return pa->doisTons.b;
    }
    return pa->quatroTons.nivel[0];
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

void contarBits(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const unsigned char *const pModos, struct contagemBits *const pc){
    int histogramaBase[TAM_HISTOGRAMA] = {0};
    int histogramaIncremento[TAM_HISTOGRAMA] = {0};
    int bitsFixos = BITS_CABECALHO;
    int previsto = 1 << (k - 1);

    pc->qtdTons = 0;

    for (int i = 0; i < qtdBlocos; i++){
        const struct analiseBloco *pa = pAnalise + i;
        int modo = *(pModos + i);
        int base = nivelBase(pa, modo);

        histogramaBase[zigueZague(base - previsto)]++;
        previsto = base;
        bitsFixos += calcularBitsFixos(modo);
        pc->qtdTons += calcularQtdTons(modo);

        if (modo == MODO_DOIS_TONS){
            histogramaIncremento[pa->doisTons.a - pa->doisTons.b]++;
        }
        else if (modo == MODO_QUATRO_TONS){
            for (int t = 1; t < QTD_TONS_QUATRO; t++){
                histogramaIncremento[pa->quatroTons.nivel[t] - pa->quatroTons.nivel[t - 1]]++;
            }
        }
    }

    int bitsBase, bitsIncremento;
    pc->parametroBase = escolherParametroRice(histogramaBase, &bitsBase);
    pc->parametroIncremento = escolherParametroRice(histogramaIncremento, &bitsIncremento);
    pc->bitsTons = bitsBase + bitsIncremento;
    pc->total = bitsFixos + pc->bitsTons;
}

int controlarTaxa(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, const double custoTom, unsigned char *const pModos){
    struct contagemBits contagem;

    escolherModos(pAnalise, qtdBlocos, LAMBDA_MINIMO, custoTom, pModos);
    contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
    if (contagem.total <= bitsMaximos){
        return contagem.total;
    }

    double lambdaBaixo = LAMBDA_MINIMO;
    double lambdaAlto = LAMBDA_MAXIMO;

    escolherModos(pAnalise, qtdBlocos, lambdaAlto, custoTom, pModos);
    contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
    if (contagem.total > bitsMaximos){
        puts("Não foi possível respeitar o limite da categoria");
        exit(3);
    }

    for (int iteracao = 0; iteracao < ITERACOES_BUSCA; iteracao++){
        double lambdaMeio = sqrt(lambdaBaixo * lambdaAlto);
        escolherModos(pAnalise, qtdBlocos, lambdaMeio, custoTom, pModos);
        contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
        if (contagem.total <= bitsMaximos){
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

    escolherModos(pAnalise, qtdBlocos, lambdaBaixo, custoTom, pModosBaixo);
    escolherModos(pAnalise, qtdBlocos, lambdaAlto, custoTom, pModos);
    contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
    int bits = aproveitarSobra(pAnalise, qtdBlocos, k, bitsMaximos, custoTom, contagem.total, pModos, pModosBaixo);

    free(pModosBaixo);
    return bits;
}

int aproveitarSobra(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char k, const int bitsMaximos, const double custoTom, int bits, unsigned char *const pModos, const unsigned char *const pModosBaixo){
    struct troca *pTrocas;
    unsigned char *pTeste;
    if (!(pTrocas = (struct troca *) malloc(qtdBlocos * sizeof(struct troca)))){
        puts("Não há memória disponível");
        exit(1);
    }
    if (!(pTeste = (unsigned char *) calloc(qtdBlocos, sizeof(unsigned char)))){
        puts("Não há memória disponível");
        exit(1);
    }

    int qtdLivres = 0;
    for (int i = 0; i < qtdBlocos; i++){
        int modoAtual = *(pModos + i);
        int modoNovo = *(pModosBaixo + i);
        int ganho = (pAnalise + i)->erro[modoAtual] - (pAnalise + i)->erro[modoNovo];
        double custo = estimarBitsModo(modoNovo, custoTom) - estimarBitsModo(modoAtual, custoTom);
        if (modoAtual != modoNovo && ganho >= 0 && custo <= 0){
            (pTrocas + qtdLivres)->indice = i;
            qtdLivres++;
        }
    }

    int qtdTrocas = qtdLivres;
    for (int i = 0; i < qtdBlocos; i++){
        int modoAtual = *(pModos + i);
        int modoNovo = *(pModosBaixo + i);
        int ganho = (pAnalise + i)->erro[modoAtual] - (pAnalise + i)->erro[modoNovo];
        double custo = estimarBitsModo(modoNovo, custoTom) - estimarBitsModo(modoAtual, custoTom);
        if (modoAtual != modoNovo && ganho > 0 && custo > 0){
            (pTrocas + qtdTrocas)->indice = i;
            (pTrocas + qtdTrocas)->ganho = ganho;
            (pTrocas + qtdTrocas)->custo = custo;
            qtdTrocas++;
        }
    }

    qsort(pTrocas + qtdLivres, qtdTrocas - qtdLivres, sizeof(struct troca), compararTrocas);

    struct contagemBits contagem;
    for (int i = 0; i < qtdBlocos; i++){
        *(pTeste + i) = *(pModos + i);
    }
    aplicarTrocas(pTrocas, qtdLivres, 0, pModosBaixo, pTeste);
    contarBits(pAnalise, qtdBlocos, k, pTeste, &contagem);

    if (contagem.total <= bitsMaximos){
        int menor = 0;
        int maior = qtdTrocas - qtdLivres;
        bits = contagem.total;

        while (menor < maior){
            int meio = (menor + maior + 1) / 2;
            for (int i = 0; i < qtdBlocos; i++){
                *(pTeste + i) = *(pModos + i);
            }
            aplicarTrocas(pTrocas, qtdLivres, meio, pModosBaixo, pTeste);
            contarBits(pAnalise, qtdBlocos, k, pTeste, &contagem);
            if (contagem.total <= bitsMaximos){
                menor = meio;
            }
            else{
                maior = meio - 1;
            }
        }

        aplicarTrocas(pTrocas, qtdLivres, menor, pModosBaixo, pModos);
        contarBits(pAnalise, qtdBlocos, k, pModos, &contagem);
        bits = contagem.total;
    }

    free(pTrocas);
    free(pTeste);
    return bits;
}

void aplicarTrocas(const struct troca *const pTrocas, const int qtdLivres, const int qtdAplicadas, const unsigned char *const pModosBaixo, unsigned char *const pModos){
    for (int t = 0; t < qtdLivres + qtdAplicadas; t++){
        int i = (pTrocas + t)->indice;
        *(pModos + i) = *(pModosBaixo + i);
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

long long somarErros(const struct analiseBloco *const pAnalise, const int qtdBlocos, const unsigned char *const pModos){
    long long erro = 0;
    for (int i = 0; i < qtdBlocos; i++){
        erro += (pAnalise + i)->erro[*(pModos + i)];
    }
    return erro;
}

void gravarBitstream(const char *const nomeArquivo, const struct analiseBloco *const pAnalise, const unsigned char *const pModos, const int qtdBlocos, const unsigned char expoente, const unsigned char k, const struct contagemBits *const pc){
    struct gravadorBits g;
    abrirGravador(&g, nomeArquivo);

    gravarBits(&g, NUMERO_MAGICO, 8);
    gravarBits(&g, expoente, 8);
    gravarBits(&g, k, 8);
    gravarBits(&g, pc->parametroBase, 8);
    gravarBits(&g, pc->parametroIncremento, 8);

    int previsto = 1 << (k - 1);

    for (int i = 0; i < qtdBlocos; i++){
        const struct analiseBloco *pa = pAnalise + i;
        int modo = *(pModos + i);
        int base = nivelBase(pa, modo);

        if (modo == MODO_UM_TOM){
            gravarBit(&g, 0);
        }
        else if (modo == MODO_DOIS_TONS){
            gravarBits(&g, 2, 2);
        }
        else{
            gravarBits(&g, 3, 2);
        }

        gravarRice(&g, zigueZague(base - previsto), pc->parametroBase);
        previsto = base;

        if (modo == MODO_DOIS_TONS){
            gravarRice(&g, pa->doisTons.a - pa->doisTons.b, pc->parametroIncremento);
            gravarBits(&g, pa->doisTons.mapa, PIXELS_BLOCO);
        }
        else if (modo == MODO_QUATRO_TONS){
            for (int t = 1; t < QTD_TONS_QUATRO; t++){
                gravarRice(&g, pa->quatroTons.nivel[t] - pa->quatroTons.nivel[t - 1], pc->parametroIncremento);
            }
            for (int p = 0; p < PIXELS_BLOCO; p++){
                gravarBits(&g, pa->quatroTons.rotulo[p], 2);
            }
        }
    }

    fecharGravador(&g);
}
