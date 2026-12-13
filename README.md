# Trabalho Final — Compressão de Imagens com BTC/AMBTC

IFCE Maracanaú — Laboratório de Programação — Avaliação 04 (04.505.23 — 2026.2)
Prof. Daniel Ferreira

## Equipe

| Nome | Matrícula |
|---|---|
| Lívio Oliveira de Sousa | 20261045050507 |
| Gabriel Rodrigues Lemos | 20261045050132 |
| Ricardo Hatus Lima Baia | 20261045050345 |
| José Eudes Gomes de Moura Júnior | 20261045050183 |

## Situação

Em construção.

## Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| `imagens/` | As 39 imagens oficiais em PGM binário (P5) |
| `resultados/` | Bitstreams (`.bin`) e imagens reconstruídas (`.pgm`) da versão registrada |
| `resultados.csv` | Uma linha por imagem oficial, gerada pelo avaliador |

## Imagens oficiais

As imagens foram obtidas no formato TIFF (banco USC-SIPI). As 25 imagens em tons de cinza foram gravadas em PGM sem alteração. As 14 imagens coloridas (`4.1.01` a `4.1.08`, `4.2.01`, `4.2.03`, `4.2.05` a `4.2.07` e `house`) foram convertidas para tons de cinza com a fórmula de luminância

    Y = arredondar(0,299 R + 0,587 G + 0,114 B)

A conversão foi feita uma única vez, fora do projeto, e não faz parte do código entregue.

## Origem do código

| Arquivo | Origem |
|---|---|
| `pgm.c`, `pgm.h` | Funções de leitura e gravação de PGM fornecidas pelo professor. O corpo das funções não foi alterado; a equipe apenas separou o código em `.h` e `.c` (sem o `main`) para usá-lo nos três programas. |
| `bitstream.c`, `bitstream.h` | Gravação e leitura bit a bit (equipe, com apoio de IA; ver declaração). |
| `btc.c`, `btc.h` | Divisão em blocos, codificação e reconstrução AMBTC (equipe, com apoio de IA). |
| `encoder.c`, `decoder.c`, `avaliador.c` | Os três programas (equipe, com apoio de IA). |
| `Makefile`, `rodar_tudo.sh`, `testes/` | Compilação, execução nas 39 imagens e testes (equipe, com apoio de IA). |

## Como compilar

    make

O `make clean` apaga os objetos e os executáveis.

## Como executar

Uma imagem:

    ./encoder imagens/boat.512.pgm boat.bin
    ./decoder boat.bin boat_reconstruida.pgm
    ./avaliador imagens/boat.512.pgm boat_reconstruida.pgm boat.bin

O avaliador mostra bytes, bpp, MSE e PSNR na tela e acrescenta uma linha ao `resultados.csv` (cria o arquivo, com a linha de cabeçalho, se ele não existir). Um quarto argumento opcional, sem vírgulas, vai para a coluna `parametros`.

As 39 imagens oficiais, do zero:

    ./rodar_tudo.sh

O script compila, apaga o `resultados.csv` antigo, processa todas as imagens de `imagens/` (bitstreams e reconstruções em `resultados/`) e mostra o bpp máximo e o PSNR médio.

## Formato do bitstream

| Campo | Bits | Conteúdo |
|---|---|---|
| Número mágico | 8 | `0xB7`; o decodificador recusa arquivos que não começam com ele |
| Expoente do lado | 8 | lado = 2^expoente (7 a 10, ou seja, 128 a 1024) |
| Para cada bloco 4×4, em ordem de varredura | 32 | tom alto `a` (8 bits), tom baixo `b` (8 bits), mapa (16 bits, primeiro pixel no bit mais significativo) |

No fim, o último byte é completado com zeros.

## Tabela de evolução

| # | Versão / melhoria | Commit | Cat. | bpp máximo | PSNR médio (dB) |
|---|---|---|---|---|---|
| 0 | AMBTC básico: blocos 4×4, tons de 8 bits, limiar na média | (preencher) | — (inválido na A: passa de 2,0) | 2,0002 | 33,28 (38 imagens; `ruler.512` tem PSNR infinito) |

## Declaração de uso de IA

*Ferramenta:* Claude (Anthropic), pela interface claude.ai, com os modelos Claude Opus 5.5 e Claude Sonnet 5.

*Finalidades:*

- Entender o enunciado, o AMBTC, as métricas (MSE, PSNR, bpp) e a estrutura do projeto (guia de estudo em PDF).
- Pesquisar e medir estratégias de melhoria nas imagens oficiais (análise em PDF).
- Converter as imagens oficiais de TIFF para PGM (script em Python executado pela IA, fora do projeto).

*Arquivos com contribuição de IA:* `bitstream.c/.h`, `btc.c/.h`, `encoder.c`, `decoder.c`, `avaliador.c`, `Makefile`, `rodar_tudo.sh` e `testes/testeBitstream.c` foram escritos com o Claude, seguindo o estilo dos exemplos de aula, a partir das especificações da equipe (formato do bitstream, regras do AMBTC do enunciado, contrato dos três programas). `pgm.c/.h` são do professor e não têm contribuição de IA.

*Verificação e adaptação:*

- `testes/testeBitstream.c` grava e relê o bloco da Figura 3 do enunciado (bytes esperados `C2 19 C7 11`).
- O codificador, aplicado a uma imagem com o bloco da Figura 3, produz exatamente esses bytes depois do cabeçalho.
- As 39 reconstruções foram comparadas pixel a pixel com uma implementação independente do AMBTC: todas idênticas.
- Entradas inválidas (imagem não quadrada, lado fora da lista, bitstream cortado ou de outro formato) são recusadas com mensagem.

*Principais prompts:* (a preencher)
