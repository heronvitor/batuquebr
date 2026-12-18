# Arquitetura do BatuqueBR

## Base escolhida

| Base | Situação |
| --- | --- |
| `fm1_open` (oficial) | Compila só no Windows; motor de áudio em binário |
| Felucca | GPLv3; seria preciso retirar o sintetizador existente |
| **`fm1-base`** | **Escolhida.** A camada de plataforma do Felucca, separada e em MPL-2.0; compila no Linux, com simulador e empacotador `.fwsc` |
| Polly | Arranjador GPLv3 sobre a `fm1-base`, com som General MIDI |

## Camadas

```
app.c        tela, controles, MIDI, ajustes salvos        laço principal (~60 quadros/s)
  | pedidos de uma palavra        ^ estado para a tela
seq.c        sequenciador                                 interrupção de áudio
  | perc_toca(...)                  tom_solo_liga(...): direto das teclas e do MIDI
perc.c       a percussão                  tom.c     sanfona e pífano
ritmos.c     dados, sem código
-------------------------------------------------------------------------------
base/        fm1-base: tela, teclas, áudio, USB, memória, atualização, simulador
```

O laço principal nunca altera o estado do sequenciador: ele deixa pedidos, que o áudio atende no começo do bloco
seguinte (256 amostras, 5,8 ms).

## Formato dos padrões

Um ritmo (`ritmo_t`) tem nome, andamento sugerido, passos por compasso, a lista dos seus instrumentos (até 4; a tela, o
SELECT e as teclas do modo bateria seguem essa lista) e cinco seções: introdução, A, B, virada e
final. Uma seção é uma lista de toques de 5 bytes:

| Campo | Valores |
| --- | --- |
| `passo` | Semicolcheia a partir do início da seção |
| `voz` | Maceta, bacalhau, triângulo, alfaia, caixa, gonguê, agbê, surdo, pandeiro, bumbo, caixa eletrônica, chimbal, tom, agogô, 808, tambor grave, tambor agudo, palma |
| `art` | Aberto ou abafado; na alfaia, na caixa e no agbê, forte ou fraco; no gonguê e no agogô, grave ou agudo; no pandeiro, couro com platinelas ou só platinelas; na caixa eletrônica, forte ou fraca; no chimbal, aberto ou fechado; no tom, a altura (0 a 5); no 808, a nota longa ou a curta; nos tambores do funk, aberto ou curto; na palma, com o resto ou seca |
| `forca` | 1 a 127 |
| `desvio` | Microtempo em % de um passo, −25 a +50 (33 é a tercina do xote, 50 o rufo da caixa) |

Vozes novas entram no fim da lista, para não mudar padrões já salvos.
O compasso pode ter outro tamanho (`passos`), até 16 passos por seção: o maracatu é um compasso de 4/4. Seções
maiores pedem aumentar `MAX_PASSOS` e a grade da tela.

## Sequenciador

- O tempo corre em passos, e o render anda de evento em evento: cada toque cai na sua amostra, não no começo do bloco.
- Cada passo é aberto meio passo antes de soar. Por isso um toque pode adiantar, e mudar o andamento vale na hora.
- Posição final do toque = passo + desvio + um pequeno acaso (até 1,5% de um passo). A força varia até 9%.
- Seções e ritmos trocam no próximo compasso. Um ritmo novo entra na variação atual, do começo.
- Relógio externo: o intervalo médio de 24 clocks dá o andamento, e o atraso de fase se desfaz em cerca de 140 ms.

## Síntese

- **Maceta:** seno com queda de afinação, um segundo modo e o baque da baqueta. O segundo modo existe porque o grave
  puro, a 62 Hz, dificilmente aparece num alto-falante pequeno.
- **Bacalhau:** seco e aberto, como um tiro: um estalo de banda larga, um estouro de ruído de cerca de 10 ms e um soco
  que despenca de afinação. Nada fica soando.
- **Triângulo:** seis modos inarmônicos. O toque abafado corta o que o aberto deixou soando, como a mão faz.
- **Alfaia:** três modos de pele que caem de afinação, a partir de 70 Hz, e a baqueta grossa de madeira.
- **Caixa:** pele curta e esteira de ruído, mais longa no acento. O rufo do maracatu é um segundo toque meio passo depois; o do
  frevo são quatro toques por semicolcheia (desvios −25, 0, 25 e 50), e a esteira não chega a calar.
- **Gonguê:** cinco modos metálicos para o grave e cinco para o agudo, que soam juntos.
- **Agogô:** de plástico, como o clique de um metrônomo: dois tons (935 e 1320 Hz de fundamental), quatro modos que
  calam em poucos milissegundos e o estalo seco da vareta. Mais ou menos no nível do triângulo, um pouco à esquerda.
- **Agbê:** chiado agudo de ataque macio, com um pouco da cabaça no toque forte.
- **Surdo:** dois modos de pele a partir de 78 Hz, ataque de feltro; abafado, a pele presa.
- **Pandeiro:** platinelas (ruído por três modos metálicos) e, no toque aberto, o couro curto.
- **Piseiro (`eletro.c`):** bumbo, caixa, chimbal e tom de caixa de ritmos, sintetizados a partir de medidas de um loop
  de pisadinha (ver o README): para cada instrumento, a média de dezenas de toques alinhados deu a altura, a envoltória e
  o espectro, e a síntese foi ajustada até medir igual. Bumbo: seno de ~150 a ~42 Hz, cheio até 60 ms e cortado, com
  clique de ruído. Caixa: modos em 658, 452 e 284 Hz e esteira de ruído em ~4 kHz, cortada em 90 ms. Chimbal: ruído só
  acima de ~8 kHz; o fechado corta o aberto. Tom: seis alturas (522 a 128 Hz), escolhidas pela articulação do toque, com
  ataque de ruído; dois soam juntos. No groove, o espectro médio fica, em média, a 3,6 dB do loop; a maior diferença
  (+6 dB em 150–200 Hz) é a saturação leve do bumbo, deixada para ele aparecer no alto-falante pequeno.
- **Funk (`funk.c`):** 808, tambor grave, tambor agudo e palma, do mesmo jeito, a partir da média de 34 ciclos de uma
  base de funk (ver o README). 808: seno quase puro que desce de ~240 Hz para a nota, mono; a nota longa (49,7 Hz) soa
  mais de um segundo, a curta (60,2 Hz) é cortada aos ~260 ms. Tambor grave: modos em 254, 197, 132, 358, 427 e 650 Hz,
  cortado aos ~75 ms, com clique e chiado de ruído. Tambor agudo: oito modos, de 150 a 1219 Hz (645 o mais forte), e
  estalo de ruído em ~2 kHz. Palma: três rajadas de ruído de 0,8 a 5 kHz e um resto mais escuro até ~150 ms. Uma
  seção pode ter dois compassos de 16 passos (32 semicolcheias): é o tamanho do ciclo da base. Medido o áudio do
  BatuqueBR como o da base, cada instrumento fica a menos de 2 dB do nível dela, e o espectro médio do ciclo a ±5 dB
  entre 80 Hz e 6 kHz; em volta de 30 e de 60 Hz fica 8 a 9 dB abaixo, e acima de 8 kHz varia mais. O que falta entre
  os toques é a sobra de reverberação da gravação, que não foi imitada.

- **Sanfona:** 18 ondas montadas na partida, harmônico por harmônico, a partir de duas tabelas em `tom.c`: a força pela
  ordem do harmônico (`PALHETA`) e pela frequência (`CAIXA`). Os valores vêm de medidas de uma sanfona de teclado
  arranjador ([vídeo](https://www.youtube.com/watch?v=Pa2C3-MUOPk), de 2:47 em diante); não há áudio gravado no
  firmware. Cada onda traz a nota e a oitava abaixo, e cada tecla toca três cópias a 2 centésimos de semitom
  (`DESAFINA`), que dão o trêmulo. Seis notas ao mesmo tempo.
- **Pífano:** uma voz, com ligado, sopro de ruído afinado na nota e vibrato que entra depois.

## Medidas desta etapa

| Recurso | Uso | Limite |
| --- | --- | --- |
| Flash | 135 KB | 581 KB |
| RAM (`.data` + `.bss`) | 35 KB | 98 KB |
| RAM grande (`pool`) | 143 KB | 344 KB |

CPU: no `fm1-emu` em modo estrito, o baião B e o maracatu B, com seis notas de sanfona, não falham nem a 75 MHz. O frevo B, nas mesmas condições, pede
51,5 milhões de instruções por segundo no áudio, menos que o maracatu B (54,1). O FM-1 roda a 240 MHz,
então o pior caso usa menos de um terço. O piseiro, com as viradas de tons, pede 41,8. O funk B com seis notas de
sanfona, medido pela média da execução inteira, pede 61,7, o mesmo que o maracatu B medido assim (61,9; o piseiro B, 56,0). O baião B com o agogô e seis notas
de sanfona, uns 48. Falta confirmar em um aparelho.

## Próximas etapas

1. **Ajuste de ouvido:** arrasta-pé e coco, que não têm partitura de referência; o frevo; o piseiro; o funk; timbres da sanfona e do pífano.
2. **Teste em um FM-1 real:** som no alto-falante, resposta das teclas, CPU.
3. **O que falta da versão 1:** pandeiro (opcional) e Bluetooth MIDI, pela pilha própria da `fm1-base` (cerca de 45 KB de
   flash, compatível com a GPL, ao contrário das bibliotecas da JieLi). Também a saída de MIDI clock.
4. **Versões futuras:** samba, rabeca (mais um instrumento em `tom.c`) e padrões do usuário, gravados no
   mesmo formato de toque.
