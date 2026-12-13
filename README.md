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

## Como compilar

(a preencher)

## Como executar

(a preencher)

## Tabela de evolução

| # | Versão / melhoria | Commit | Cat. | bpp máximo | PSNR médio (dB) |
|---|---|---|---|---|---|

## Declaração de uso de IA

*Ferramenta:* Claude (Anthropic), pela interface claude.ai, com os modelos Claude Opus 5.5 e Claude Sonnet 5.

*Finalidades:*

- Entender o enunciado, o AMBTC, as métricas (MSE, PSNR, bpp) e a estrutura do projeto (guia de estudo em PDF).
- Pesquisar e medir estratégias de melhoria nas imagens oficiais (análise em PDF).
- Converter as imagens oficiais de TIFF para PGM (script em Python executado pela IA, fora do projeto).

*Arquivos com contribuição de IA:* (a preencher a cada módulo)

*Verificação e adaptação:* (a preencher a cada módulo)

*Principais prompts:* (a preencher)
