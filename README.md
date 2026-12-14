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

Em construção. A equipe participa da competição na **Categoria A** (no máximo 2,0 bpp). O codificador também aceita a Categoria B, mas ela não está inscrita.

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
| `bitstream.c`, `bitstream.h` | Gravação e leitura bit a bit e códigos de Rice (equipe, com apoio de IA; ver declaração). |
| `btc.c`, `btc.h` | Codificação e reconstrução das regiões de um, dois e quatro tons, em qualquer tamanho de bloco (equipe, com apoio de IA). |
| `encoder.c`, `decoder.c`, `avaliador.c` | Os três programas (equipe, com apoio de IA). |
| `Makefile`, `rodar_tudo.sh`, `testes/` | Compilação, execução nas 39 imagens e testes (equipe, com apoio de IA). |

## Como compilar

    make

O `make clean` apaga os objetos e os executáveis.

## Como executar

Uma imagem:

    ./encoder imagens/boat.512.pgm boat.bin A
    ./decoder boat.bin boat_reconstruida.pgm
    ./avaliador imagens/boat.512.pgm boat_reconstruida.pgm boat.bin

O terceiro argumento do codificador é a categoria: `A` (no máximo 2,0 bpp) ou `B` (no máximo 1,0 bpp). Sem um quarto argumento, o codificador testa os bits por tom k = 5, 6, 7 e 8 e grava a versão de menor erro; com ele (de 1 a 8), usa esse k fixo. O codificador mostra o k escolhido e quantos blocos ficaram com um, dois e quatro tons.

O avaliador mostra bytes, bpp, MSE e PSNR na tela e acrescenta uma linha ao `resultados.csv` (cria o arquivo, com a linha de cabeçalho, se ele não existir). Um quarto argumento opcional, sem vírgulas, vai para a coluna `parametros`.

As 39 imagens oficiais, do zero:

    ./rodar_tudo.sh

O script compila, apaga o `resultados.csv` e a pasta `resultados/` antigos, processa todas as imagens de `imagens/` na Categoria A (bitstreams e reconstruções em `resultados/`) e mostra o bpp máximo, o PSNR médio e se o resultado é válido na categoria. O `resultados.csv` de cada commit registrado na planilha é o que esse comando gera. Para rodar na Categoria B: `./rodar_tudo.sh B`.

O PSNR médio do script é a média das imagens com PSNR finito. Desde a Melhoria 4, `ruler.512` e `gray21.512` são reconstruídas sem perdas (PSNR infinito) e ficam fora da média, que passa a ser de 37 imagens.

## Formato do bitstream

| Campo | Bits | Conteúdo |
|---|---|---|
| Número mágico | 8 | `0xB7`; o decodificador recusa arquivos que não começam com ele |
| Expoente do lado | 8 | lado = 2^expoente (7 a 10, ou seja, 128 a 1024) |
| Bits por tom `k` | 8 | de 1 a 8 |
| Parâmetro de Rice da base `p1` | 8 | de 0 a 10 |
| Parâmetro de Rice dos incrementos `p2` | 8 | de 0 a 10 |
| Para cada região 8×8, em ordem de varredura | variável | a árvore da região, descrita abaixo |

A imagem é dividida em regiões 8×8, gravadas em ordem de varredura. Cada região é uma árvore com três níveis de bloco: 8×8, 4×4 e 2×2. Um bloco 8×8 ou 4×4 começa com 1 bit: `1` = dividido em quatro blocos do nível de baixo, gravados na ordem superior esquerdo, superior direito, inferior esquerdo, inferior direito; `0` = folha. Um bloco 2×2 é sempre folha e não tem esse bit. Cada folha tem:

| Campo | Bits | Conteúdo |
|---|---|---|
| Código do modo | 1 ou 2 | blocos 8×8 e 2×2: `0` = um tom, `1` = dois tons; blocos 4×4: `0` = um tom, `10` = dois tons, `11` = quatro tons |
| Base | variável | diferença entre o nível base da folha e o nível previsto pelos pixels vizinhos já decodificados, em zigue-zague, com código de Rice de parâmetro `p1` |
| Dois tons | variável + n | incremento (nível do tom alto − nível do tom baixo) com Rice de parâmetro `p2`; mapa com 1 bit por pixel (n = 64, 16 ou 4, primeiro pixel no bit mais significativo) |
| Quatro tons (só 4×4) | variável + 32 | três incrementos (cada tom menos o anterior, do mais escuro ao mais claro) com Rice de parâmetro `p2`; 2 bits por pixel (16 pixels, na ordem de varredura do bloco) com o número do tom do pixel, de 0 a 3 |

O nível base é o tom único, o tom baixo (dois tons) ou o tom mais escuro (quatro tons). O nível previsto usa os pixels já reconstruídos da linha logo acima da folha e da coluna logo à esquerda dela, ao longo do lado da folha (até 2 × lado pixels, só os que estão dentro da imagem). Numa folha de um tom, a previsão é a média desses pixels; numa de dois ou de quatro tons, é o menor deles; nos dois casos, convertida em nível como os tons: arredondar(valor × (2^k − 1) / 255). A primeira folha da imagem não tem vizinhos e é prevista como 2^(k−1). Como as regiões vêm em ordem de varredura e os filhos de cada bloco na ordem superior esquerdo, superior direito, inferior esquerdo, inferior direito, esses vizinhos sempre já foram decodificados. Zigue-zague: a diferença d vira 2d se d ≥ 0 e −2d − 1 se d < 0 (0, −1, 1, −2, 2... viram 0, 1, 2, 3, 4...). Código de Rice de um número v ≥ 0 com parâmetro p: ⌊v / 2^p⌋ bits 1, um bit 0 e os p bits finais de v.

Cada tom é guardado como um nível de 0 a 2^k − 1: nível = arredondar(média do grupo × (2^k − 1) / 255), e o decodificador reconstrói o tom como arredondar(nível × 255 / (2^k − 1)). Com k = 8, nível e tom coincidem.

No fim, o último byte é completado com zeros.

## Tabela de evolução

Versões registradas na planilha (Categoria A):

| # | Versão / melhoria | Commit | bpp máximo | PSNR médio (dB) |
|---|---|---|---|---|
| 0 | AMBTC básico: blocos 4×4, tons de 8 bits, limiar na média | `73fd1b4` | 2,0002 (inválido: passa de 2,0) | 33,28 (38 imagens) |
| 1 | Melhoria 1: tons com 7 bits (30 bits por bloco) | `4c1866e` | 1,8754 | 32,86 (38 imagens) |
| 2 | Melhoria 2: blocos de um tom escolhidos por ordenação do ganho, k = 8 | `1c0bada` | 2,0000 | 33,27 (38 imagens) |
| 3 | Melhorias 3 e 4: blocos de quatro tons, preço do bit (λ) e k por imagem | `e6b4fd0` | 2,0000 | 37,60 (37 imagens) |
| 4 | Melhoria 5: limiar ótimo nos blocos de dois tons | `d485d35` | 2,0000 | 37,74 (37 imagens) |
| 5 | Melhoria 6: tons com predição e código de Rice | `4852a51` | 2,0000 | 38,80 (37 imagens) |
| 6 | Melhoria 7: blocos de tamanho variável (quadtree 8×8, 4×4 e 2×2) | `408200b` | 2,0000 | 39,14 (37 imagens) |
| 7 | Melhoria 8: base prevista pelos pixels vizinhos | (preencher) | 2,0000 | 39,45 (37 imagens) |

Até a linha 2, só `ruler.512` tem PSNR infinito e a média é de 38 imagens; a partir da linha 3, `gray21.512` também fica sem perdas e a média é de 37. Para comparar todas as versões pela mesma régua, o PSNR médio das 37 imagens sem `ruler.512` e `gray21.512` é: 32,43 (linha 0), 32,38 (1), 32,42 (2), 37,60 (3), 37,74 (4), 38,80 (5), 39,14 (6) e 39,45 (7).

Medições na Categoria B (não inscrita, mesmo código): Melhoria 2 com k = 6, 31,30 dB; Melhorias 3 e 4, 33,40 dB; Melhoria 5, 33,56 dB (médias de 37 imagens); Melhoria 6, 34,41 dB (38 imagens: na B, `ruler.512` deixa de ser sem perdas); Melhoria 7, 34,87 dB (37 imagens); Melhoria 8, 35,36 dB (37 imagens). O bpp máximo foi sempre 1,0000.

**Melhoria 1 — tons com k bits.** Com 8 bits por tom, os blocos sozinhos já custam exatamente 2,0 bpp, e qualquer byte de cabeçalho estoura o limite da Categoria A. Guardando cada tom com 7 bits, o bloco cai de 32 para 30 bits (1,875 bpp). Custo na qualidade: o PSNR médio das 37 imagens sem as duas especiais cai só de 32,43 para 32,38 dB; a maior perda é em `gray21.512` (64,53 → 50,76 dB), cujas faixas lisas dependem da precisão do tom.

**Melhoria 2 — blocos de um tom com controle de taxa.** Cada bloco passa a ter uma marca de 1 bit. Um bloco de dois tons custa 1 + 2k + 16 bits; um bloco de um tom guarda só a média, em 1 + k bits. Para cada bloco o codificador calcula o erro quadrático (SSE) das duas opções e o ganho de manter os dois tons, ganho = SSE(um tom) − SSE(dois tons). Primeiro todos os blocos são de um tom; com os bits que sobram até o limite da categoria (descontados os 24 bits do cabeçalho), cabem `(bits que sobram) / (k + 16)` blocos de dois tons. O codificador ordena os blocos pelo ganho, do maior para o menor, e dá dois tons aos primeiros dessa lista (só aos que têm ganho positivo). Assim o arquivo nunca passa do limite, e os blocos que viram um tom são os que menos perdem com isso. Resultados nas 37 imagens sem `ruler.512` e `gray21.512`: Categoria B (k = 6) 31,30 dB; Categoria A (k = 8) 32,42 dB, contra 32,38 dB da Melhoria 1, porque a A volta a usar tons de 8 bits e paga isso com os blocos mais lisos.

**Melhoria 3 — blocos de quatro tons e preço do bit.** Um terceiro modo de bloco guarda quatro tons e, para cada pixel, 2 bits com o número do tom (custo 2 + 4k + 32 bits). Para achar os quatro tons, o codificador ordena os 16 pixels do bloco e testa todas as 455 formas de cortar essa lista em quatro grupos seguidos; cada grupo recebe a própria média, já quantizada em k bits, e fica o corte de menor erro. Com três modos de custos diferentes, a ordenação da Melhoria 2 não basta: o codificador dá um preço λ a cada bit e cada bloco escolhe o modo de menor custo total, erro + λ × bits. Quanto maior λ, menos bits a imagem gasta; uma busca binária (40 passos, entre 0,001 e 100 milhões, sempre pela média geométrica dos extremos, calculada com `sqrt`) acha o menor λ cujo arquivo cabe no limite. Os bits que ainda sobram são gastos bloco a bloco, trocando primeiro os blocos que mais reduzem o erro por bit gasto. Os bits economizados nas regiões lisas (um tom) pagam quatro tons nas bordas e texturas: em `boat.512`, na Categoria A, ficam 5665 blocos de um tom, 4897 de dois e 5822 de quatro.

**Melhoria 4 — k por imagem.** O codificador repete tudo para k = 5, 6, 7 e 8 e grava a versão de menor erro total; o k vai no cabeçalho. As escolhas nas 39 imagens: na A, k = 5 (8 imagens), 6 (16), 7 (7) e 8 (8); na B, k = 5 (19), 6 (16), 7 (3) e 8 (1). Com k = 8, `gray21.512` passa a ser reconstruída sem perdas nas duas categorias.

Resultado das Melhorias 3 e 4 juntas, nas 37 imagens sem `ruler.512` e `gray21.512`: Categoria A, 32,42 → 37,60 dB; Categoria B, 31,30 → 33,40 dB. O codificador leva menos de 1 segundo por imagem, mesmo em 1024×1024.

**Melhoria 5 — limiar ótimo nos blocos de dois tons.** Separar os pixels pela média do bloco nem sempre dá o menor erro. O codificador agora ordena os 16 pixels e testa os 15 cortes possíveis (os t mais escuros no grupo baixo, os demais no alto); cada grupo recebe a própria média quantizada em k bits, e fica o corte de menor erro. É o mesmo cálculo dos quatro tons, com um corte só, e as duas buscas usam as mesmas funções (`ordenarRegiao`, `somarAcumulado` e `calcularErroGrupo`). Muda só o codificador; o formato do arquivo e o decodificador são os mesmos. Como a separação pela média é um desses 15 cortes, o erro de um bloco de dois tons nunca aumenta. Categoria A: 37,60 → 37,74 dB; em `boat.512` ficam 5219 blocos de um tom, 5709 de dois e 5456 de quatro.

**Melhoria 6 — tons com predição e código de Rice.** Blocos vizinhos têm tons parecidos, e os tons de um mesmo bloco estão em ordem. Em vez de k bits fixos por tom, o codificador grava: (1) o nível base do bloco como a diferença para o nível base do bloco anterior, em zigue-zague; (2) os demais tons do bloco como incrementos sobre o tom anterior, que nunca são negativos. Esses números costumam ser pequenos, e o código de Rice dá códigos curtos a números pequenos. O codificador testa os parâmetros p = 0 a 10 e grava no cabeçalho o melhor para as bases e o melhor para os incrementos. Como o tamanho dos tons passa a variar, o controle de taxa conta os bits exatos do arquivo a cada passo da busca de λ (com histogramas dos valores, sem gravar nada); na escolha do modo de cada bloco, o custo de um tom é estimado em k bits numa primeira passada e, numa segunda, pela média de bits por tom obtida na primeira, e fica a passada de menor erro. Nas 39 imagens, um tom passa a custar em média 4,2 bits (antes, k = 5 a 8), e os bits economizados viram mais blocos de dois e de quatro tons: em `boat.512`, 3363 blocos de um tom, 5652 de dois e 7369 de quatro. Categoria A: 37,74 → 38,80 dB. O codificador leva até 1 segundo por imagem de 1024×1024.

**Melhoria 7 — blocos de tamanho variável (quadtree).** Até aqui todo bloco tinha 4×4 pixels. Em regiões lisas, um bloco 8×8 com um ou dois tons cobre a área de quatro blocos 4×4 gastando muito menos; em bordas finas, quatro blocos 2×2 com dois tons cada seguem o detalhe melhor que um 4×4. A imagem passa a ser dividida em regiões 8×8, e cada região pode ficar inteira ou ser dividida em quatro 4×4, e cada 4×4 em quatro 2×2 (1 bit por bloco diz se ele foi dividido). Nos três tamanhos há os modos de um e de dois tons, com limiar ótimo; o de quatro tons fica só no 4×4. A decisão usa o mesmo preço do bit λ, de baixo para cima: para cada bloco, o custo de ficar inteiro (o melhor modo, erro + λ × bits) é comparado com o custo de dividir (λ × 1 bit + a soma dos custos dos quatro filhos), e fica o menor. O controle de taxa, a contagem exata de bits com Rice, as duas passadas e a escolha de k são os mesmos da Melhoria 6; no enchimento final, a unidade de troca é a região 8×8 inteira. Em `boat.512`, na Categoria A: 285 blocos 8×8 de um tom e 611 de dois; 1560 blocos 4×4 de um tom, 2945 de dois e 3439 de quatro; 7838 blocos 2×2 de um tom e 11586 de dois. Categoria A: 38,80 → 39,14 dB; o PSNR subiu em 36 das 37 imagens e caiu 0,01 dB em `4.2.03`. O codificador leva até 4 segundos por imagem.

**Melhoria 8 — base prevista pelos pixels vizinhos.** Desde a Melhoria 6, a base de cada folha era gravada como a diferença para a base da folha anterior no arquivo. Com a quadtree, essa folha nem sempre é vizinha da atual: no começo de cada linha de regiões ela está do outro lado da imagem, e dentro de uma região a ordem salta de um quadrante para outro. Agora a base é prevista pelos pixels já reconstruídos logo acima e logo à esquerda da folha, que o decodificador também tem: a média deles nas folhas de um tom e o menor deles nas de dois e de quatro tons, porque nesses modos a base é o tom mais escuro. A regra foi escolhida medindo, nas 37 imagens, o tamanho das bases com várias previsões (média, mediana, mínimo, percentil 25, com e sem o pixel do canto); média e mínimo deram bases 18% menores do que a folha anterior. O codificador mantém uma cópia da imagem reconstruída e a preenche na ordem de gravação, tanto ao contar os bits (a cada passo da busca de λ) quanto ao gravar; a previsão fica em `preverBase` (`btc.c`), usada pelo codificador e pelo decodificador. Só muda a forma de gravar a base; os modos, os incrementos, os mapas e o controle de taxa são os mesmos. Em `boat.512`, na Categoria A, um tom passa a custar em média 3,75 bits (antes, 4,28), e os bits economizados viram mais blocos de dois e de quatro tons: k = 6; 224 blocos 8×8 de um tom e 570 de dois; 1384 blocos 4×4 de um tom, 2887 de dois e 3552 de quatro; 7574 blocos 2×2 de um tom e 13966 de dois. Categoria A: 39,14 → 39,45 dB; o PSNR subiu em 36 das 37 imagens e ficou igual em `5.1.13`. Categoria B: 34,87 → 35,36 dB. O codificador leva até 5 segundos por imagem de 1024×1024.

## Declaração de uso de IA

*Ferramenta:* Claude (Anthropic), pela interface claude.ai, com os modelos Claude Opus 5.5 e Claude Sonnet 5.

*Finalidades:*

- Entender o enunciado, o AMBTC, as métricas (MSE, PSNR, bpp) e a estrutura do projeto (guia de estudo em PDF).
- Pesquisar e medir estratégias de melhoria nas imagens oficiais (análise em PDF).
- Converter as imagens oficiais de TIFF para PGM (script em Python executado pela IA, fora do projeto).

*Arquivos com contribuição de IA:* `bitstream.c/.h`, `btc.c/.h`, `encoder.c`, `decoder.c`, `avaliador.c`, `Makefile`, `rodar_tudo.sh`, `testes/testeBitstream.c` e `testes/testeRice.c` foram escritos com o Claude, seguindo o estilo dos exemplos de aula, a partir das especificações da equipe (formato do bitstream, regras do AMBTC do enunciado, contrato dos três programas). `pgm.c/.h` são do professor e não têm contribuição de IA.

*Verificação e adaptação:*

- `testes/testeBitstream.c` grava e relê o bloco da Figura 3 do enunciado (bytes esperados `C2 19 C7 11`). Para rodar: `gcc -Wall -Iarquivos_c/pontoh -o testeBitstream testes/testeBitstream.c arquivos_c/bitstream.c && ./testeBitstream`.
- Na versão baseline (k = 8, sem marca por bloco), o codificador, aplicado a uma imagem com o bloco da Figura 3, produziu exatamente esses bytes depois do cabeçalho.
- As 39 reconstruções foram comparadas pixel a pixel com uma implementação independente do AMBTC: todas idênticas.
- Melhoria 1: com k = 8 as reconstruções são idênticas às do baseline; com k = 5, 7 e 8 elas coincidem com a implementação independente.
- Melhoria 2: nas 39 imagens da Categoria B, e em várias imagens nas duas categorias com k = 5, 6 e 8, o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente do mesmo método. Em imagens extremas (ruído, xadrez e imagem constante, em 128×128 e 1024×1024) o bpp nunca passou do limite da categoria.
- Melhorias 3 e 4: nas 39 imagens, nas duas categorias, o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente do mesmo método. Em imagens extremas (ruído, xadrez e imagem constante, em 128×128 e 1024×1024) o bpp nunca passou do limite da categoria.
- Melhoria 5: nas 39 imagens da Categoria A, e em imagens da B, o bitstream e a reconstrução continuam idênticos aos de uma implementação independente (atualizada com o limiar ótimo).
- Melhoria 6: `testes/testeRice.c` grava e relê os valores 3, 2, 0, 3 e 12 com p = 1 (bytes esperados `B0 BF 80`). Para rodar: `gcc -Wall -Iarquivos_c/pontoh -o /tmp/testeRice testes/testeRice.c arquivos_c/bitstream.c && (cd /tmp && ./testeRice)`. Nas 39 imagens da Categoria A o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente. Em imagens extremas (ruído, xadrez e constante, em 128×128 e 1024×1024) o bpp nunca passou do limite. Em 300 bitstreams corrompidos de propósito (bytes trocados ou cortados), o decodificador nunca travou: recusou o arquivo com mensagem ou gerou uma imagem.
- Melhoria 7: nas 39 imagens da Categoria A, e em imagens da B, o bitstream e a reconstrução são idênticos, byte a byte, aos de uma implementação independente da quadtree. Em imagens extremas (ruído, xadrez e constante, em 128×128 e 1024×1024) o bpp nunca passou do limite. Em 300 bitstreams corrompidos de propósito, o decodificador nunca travou.
- Melhoria 8: em 274 combinações de imagem, categoria (A e B) e k (automático e de 1 a 8), com imagens extremas (ruído, xadrez, listras, gradiente e constante, em 128×128 e 1024×1024) e imagens naturais, os bits contados pelo controle de taxa são exatamente os gravados, o erro calculado pelo codificador é exatamente o da imagem decodificada e o bpp nunca passou do limite. Duas execuções seguidas do `rodar_tudo.sh`, compilando do zero, geram o mesmo `resultados.csv` e os mesmos arquivos em `resultados/`.
- Entradas inválidas (imagem não quadrada, lado fora da lista, categoria diferente de A e B, k fora de 1 a 8, bitstream cortado ou de outro formato) são recusadas com mensagem.

*Principais prompts:* (a preencher)
