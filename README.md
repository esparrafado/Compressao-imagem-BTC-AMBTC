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

Em construção. Versão atual válida nas duas categorias (A e B).

## Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| `arquivos_c/` | Código-fonte (`.c`) |
| `arquivos_c/pontoh/` | Cabeçalhos (`.h`) |
| `pontoo/` | Objetos gerados pelo `make` (fora do repositório) |
| `testes/` | Programas de teste |
| `Makefile`, `rodar_tudo.sh` | Compilação e execução nas 39 imagens |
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

    ./encoder imagens/boat.512.pgm boat.bin B
    ./decoder boat.bin boat_reconstruida.pgm
    ./avaliador imagens/boat.512.pgm boat_reconstruida.pgm boat.bin

O terceiro argumento do codificador é a categoria: `A` (no máximo 2,0 bpp) ou `B` (no máximo 1,0 bpp). Sem um quarto argumento, o codificador testa os bits por tom k = 5, 6, 7 e 8 e grava a versão de menor erro; com ele (de 1 a 8), usa esse k fixo. O codificador mostra o k escolhido e quantos blocos ficaram com um, dois e quatro tons.

O avaliador mostra bytes, bpp, MSE e PSNR na tela e acrescenta uma linha ao `resultados.csv` (cria o arquivo, com a linha de cabeçalho, se ele não existir). Um quarto argumento opcional, sem vírgulas, vai para a coluna `parametros`.

As 39 imagens oficiais, do zero:

    ./rodar_tudo.sh A
    ./rodar_tudo.sh B

O script compila, apaga o `resultados.csv` e a pasta `resultados/` antigos, processa todas as imagens de `imagens/` na categoria pedida (bitstreams e reconstruções em `resultados/`) e mostra o bpp máximo, o PSNR médio e se o resultado é válido na categoria.

O `resultados.csv` de cada commit é o da categoria indicada na mensagem do commit. Para conferir um commit registrado na planilha, rode `./rodar_tudo.sh` com essa categoria e compare com o `resultados.csv` do commit.

## Formato do bitstream

| Campo | Bits | Conteúdo |
|---|---|---|
| Número mágico | 8 | `0xB7`; o decodificador recusa arquivos que não começam com ele |
| Expoente do lado | 8 | lado = 2^expoente (7 a 10, ou seja, 128 a 1024) |
| Bits por tom `k` | 8 | de 1 a 8 |
| Para cada bloco 4×4, em ordem de varredura | 1 ou 2 | código do modo: `0` = um tom, `10` = dois tons, `11` = quatro tons |
| Modo `0` (um tom) | k | nível do tom único (a média do bloco); os 16 pixels recebem esse tom |
| Modo `10` (dois tons) | 2k + 16 | nível do tom alto (k bits), nível do tom baixo (k bits), mapa (16 bits, primeiro pixel no bit mais significativo) |
| Modo `11` (quatro tons) | 4k + 32 | níveis dos quatro tons, do mais escuro ao mais claro (k bits cada), e 2 bits por pixel (16 pixels, na ordem de varredura do bloco) com o número do tom do pixel, de 0 a 3 |

Cada tom é guardado como um nível de 0 a 2^k − 1: nível = arredondar(média do grupo × (2^k − 1) / 255), e o decodificador reconstrói o tom como arredondar(nível × 255 / (2^k − 1)). Com k = 8, nível e tom coincidem.

No fim, o último byte é completado com zeros.

## Tabela de evolução

| # | Versão / melhoria | Commit | Cat. | bpp máximo | PSNR médio (dB) |
|---|---|---|---|---|---|
| 0 | AMBTC básico: blocos 4×4, tons de 8 bits, limiar na média | `73fd1b4` | — (inválido na A: passa de 2,0) | 2,0002 | 33,28 (38 imagens; `ruler.512` tem PSNR infinito) |
| 1 | Melhoria 1: tons com 7 bits (quantização dos tons); 30 bits por bloco | (hash da linha 1) | A | 1,8754 | 32,86 (38 imagens; `ruler.512` tem PSNR infinito) |
| 2 | Melhoria 2: blocos de um tom escolhidos por ordenação do ganho, k = 6 | (hash da linha 2) | B | 1,0000 | 31,67 (38 imagens; `ruler.512` tem PSNR infinito) |
| 3 | Melhoria 2 na Categoria A, k = 8 (mesmo código da linha 2) | (hash da linha 3) | A | 2,0000 | 33,27 (38 imagens; `ruler.512` tem PSNR infinito) |
| 4 | Melhorias 3 e 4: blocos de quatro tons, escolha do modo pelo preço do bit (λ) e k por imagem | (preencher) | B | 1,0000 | 33,40 (37 imagens; `ruler.512` e `gray21.512` têm PSNR infinito) |
| 5 | Melhorias 3 e 4 na Categoria A (mesmo código da linha 4) | (preencher) | A | 2,0000 | 37,60 (37 imagens; `ruler.512` e `gray21.512` têm PSNR infinito) |

**Melhoria 1 — tons com k bits.** Com 8 bits por tom, os blocos sozinhos já custam exatamente 2,0 bpp, e qualquer byte de cabeçalho estoura o limite da Categoria A. Guardando cada tom com 7 bits, o bloco cai de 32 para 30 bits (1,875 bpp). Custo na qualidade: o PSNR médio das 37 imagens sem as duas especiais cai só de 32,43 para 32,38 dB; a maior perda é em `gray21.512` (64,53 → 50,76 dB), cujas faixas lisas dependem da precisão do tom.

**Melhoria 2 — blocos de um tom com controle de taxa.** Cada bloco passa a ter uma marca de 1 bit. Um bloco de dois tons custa 1 + 2k + 16 bits; um bloco de um tom guarda só a média, em 1 + k bits. Para cada bloco o codificador calcula o erro quadrático (SSE) das duas opções e o ganho de manter os dois tons, ganho = SSE(um tom) − SSE(dois tons). Primeiro todos os blocos são de um tom; com os bits que sobram até o limite da categoria (descontados os 24 bits do cabeçalho), cabem `(bits que sobram) / (k + 16)` blocos de dois tons. O codificador ordena os blocos pelo ganho, do maior para o menor, e dá dois tons aos primeiros dessa lista (só aos que têm ganho positivo). Assim o arquivo nunca passa do limite, e os blocos que viram um tom são os que menos perdem com isso. Resultados nas 37 imagens sem `ruler.512` e `gray21.512`: Categoria B (k = 6) 31,30 dB; Categoria A (k = 8) 32,42 dB, contra 32,38 dB da Melhoria 1, porque a A volta a usar tons de 8 bits e paga isso com os blocos mais lisos.

**Melhoria 3 — blocos de quatro tons e preço do bit.** Um terceiro modo de bloco guarda quatro tons e, para cada pixel, 2 bits com o número do tom (custo 2 + 4k + 32 bits). Para achar os quatro tons, o codificador ordena os 16 pixels do bloco e testa todas as 455 formas de cortar essa lista em quatro grupos seguidos; cada grupo recebe a própria média, já quantizada em k bits, e fica o corte de menor erro. Com três modos de custos diferentes, a ordenação da Melhoria 2 não basta: o codificador dá um preço λ a cada bit e cada bloco escolhe o modo de menor custo total, erro + λ × bits. Quanto maior λ, menos bits a imagem gasta; uma busca binária (40 passos, entre 0,001 e 100 milhões, sempre pela média geométrica dos extremos, calculada com `sqrt`) acha o menor λ cujo arquivo cabe no limite. Os bits que ainda sobram são gastos bloco a bloco, trocando primeiro os blocos que mais reduzem o erro por bit gasto. Os bits economizados nas regiões lisas (um tom) pagam quatro tons nas bordas e texturas: em `boat.512`, na Categoria A, ficam 5665 blocos de um tom, 4897 de dois e 5822 de quatro.

**Melhoria 4 — k por imagem.** O codificador repete tudo para k = 5, 6, 7 e 8 e grava a versão de menor erro total; o k vai no cabeçalho. As escolhas nas 39 imagens: na A, k = 5 (8 imagens), 6 (16), 7 (7) e 8 (8); na B, k = 5 (19), 6 (16), 7 (3) e 8 (1). Com k = 8, `gray21.512` passa a ser reconstruída sem perdas nas duas categorias.

Resultado das Melhorias 3 e 4 juntas, nas 37 imagens sem `ruler.512` e `gray21.512`: Categoria A, 32,42 → 37,60 dB; Categoria B, 31,30 → 33,40 dB. O codificador leva menos de 1 segundo por imagem, mesmo em 1024×1024.

## Declaração de uso de IA

*Ferramenta:* Claude (Anthropic), pela interface claude.ai, com os modelos Claude Opus 5.5 e Claude Sonnet 5.

*Finalidades:*

- Entender o enunciado, o AMBTC, as métricas (MSE, PSNR, bpp) e a estrutura do projeto (guia de estudo em PDF).
- Pesquisar e medir estratégias de melhoria nas imagens oficiais (análise em PDF).
- Converter as imagens oficiais de TIFF para PGM (script em Python executado pela IA, fora do projeto).

*Arquivos com contribuição de IA:* `bitstream.c/.h`, `btc.c/.h`, `encoder.c`, `decoder.c`, `avaliador.c`, `Makefile`, `rodar_tudo.sh` e `testes/testeBitstream.c` foram escritos com o Claude, seguindo o estilo dos exemplos de aula, a partir das especificações da equipe (formato do bitstream, regras do AMBTC do enunciado, contrato dos três programas). `pgm.c/.h` são do professor e não têm contribuição de IA.

*Verificação e adaptação:*

- `testes/testeBitstream.c` grava e relê o bloco da Figura 3 do enunciado (bytes esperados `C2 19 C7 11`). Para rodar: `gcc -Wall -Iarquivos_c/pontoh -o testeBitstream testes/testeBitstream.c arquivos_c/bitstream.c && ./testeBitstream`.
- Na versão baseline (k = 8, sem marca por bloco), o codificador, aplicado a uma imagem com o bloco da Figura 3, produziu exatamente esses bytes depois do cabeçalho.
- As 39 reconstruções foram comparadas pixel a pixel com uma implementação independente do AMBTC: todas idênticas.
- Melhoria 1: com k = 8 as reconstruções são idênticas às do baseline; com k = 5, 7 e 8 elas coincidem com a implementação independente.
- Melhoria 2: nas 39 imagens da Categoria B, e em várias imagens nas duas categorias com k = 5, 6 e 8, o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente do mesmo método. Em imagens extremas (ruído, xadrez e imagem constante, em 128×128 e 1024×1024) o bpp nunca passou do limite da categoria.
- Melhorias 3 e 4: nas 39 imagens, nas duas categorias, o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente do mesmo método. Em imagens extremas (ruído, xadrez e imagem constante, em 128×128 e 1024×1024) o bpp nunca passou do limite da categoria.
- Entradas inválidas (imagem não quadrada, lado fora da lista, categoria diferente de A e B, k fora de 1 a 8, bitstream cortado ou de outro formato) são recusadas com mensagem.

*Principais prompts:* (a preencher)
