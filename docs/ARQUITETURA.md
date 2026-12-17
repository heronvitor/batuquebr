# Arquitetura do BatuqueBR

## Base escolhida

| Base | Situação |
| --- | --- |
| `fm1_open` (oficial) | Compila só no Windows; motor de áudio em binário |
| Felucca | GPLv3; seria preciso retirar o sintetizador existente |
| **`fm1-base`** | **Escolhida.** A camada de plataforma do Felucca, separada e em MPL-2.0; compila no Linux, com simulador e empacotador `.fwsc` |
| Polly | Arranjador GPLv3 sobre a `fm1-base`; boa referência para a etapa da sanfona, mas com som General MIDI |

## Camadas

```
app.c        tela, controles, MIDI, ajustes salvos        laço principal (~60 quadros/s)
  | pedidos de uma palavra        ^ estado para a tela
seq.c        sequenciador                                 interrupção de áudio
  | perc_toca(...)  tom_acorde(...)  tom_baixo(...)
perc.c       zabumba e triângulo          tom.c     sanfona e pífano
acorde.c     notas -> acorde -> notas do acompanhamento
ritmos.c     dados, sem código
-------------------------------------------------------------------------------
base/        fm1-base: tela, teclas, áudio, USB, memória, atualização, simulador
```

O laço principal nunca altera o estado do sequenciador: ele deixa pedidos, que o áudio atende no começo do bloco
seguinte (256 amostras, 5,8 ms).

## Formato dos padrões

Um ritmo (`ritmo_t`) tem nome, andamento sugerido, passos por compasso e cinco seções: introdução, A, B, virada e
final. Uma seção é uma lista de toques de 5 bytes:

| Campo | Valores |
| --- | --- |
| `passo` | Semicolcheia a partir do início da seção |
| `voz` | Maceta, bacalhau, triângulo |
| `art` | Aberto ou abafado |
| `forca` | 1 a 127 |
| `desvio` | Microtempo em % de um passo, −25 a +40 (33 é a tercina do xote) |

Um ritmo inteiro ocupa cerca de 600 bytes. Vozes novas entram no fim da lista, para não mudar padrões já salvos.
Compassos de outro tamanho (`passos`) já são aceitos, até 16 passos por seção. Ritmos com mais passos, como um
maracatu de dois compassos em 4/4, pedem aumentar `MAX_PASSOS` e a grade da tela.

O acompanhamento de cada seção é outra lista do mesmo tipo, aberta pelo mesmo relógio. No lugar da voz vem o papel no
acorde (fundamental, quinta ou acorde), e cada toque tem duração. Por isso um padrão serve para qualquer harmonia.

## Acordes

`acorde_le` gira as 12 classes de nota pelas fundamentais possíveis, começando pela nota mais grave, e compara com uma
tabela de 12 tipos. Só uma nota nova muda o acorde; soltar não muda, senão um Am7 viraria C ao levantar o dedo. Se o
acorde chega logo depois de um toque, o que está soando é corrigido sem novo ataque.

## Sequenciador

- O tempo corre em passos, e o render anda de evento em evento: cada toque cai na sua amostra, não no começo do bloco.
- Cada passo é aberto meio passo antes de soar. Por isso um toque pode adiantar, e mudar o andamento ou a ginga vale
  na hora.
- Posição final do toque = passo + desvio × ginga + acaso × humanização.
- Seções e ritmos trocam no próximo compasso. Um ritmo novo entra na variação atual, do começo.
- Relógio externo: o intervalo médio de 24 clocks dá o andamento, e o atraso de fase se desfaz em cerca de 140 ms.

## Síntese

- **Maceta:** seno com queda de afinação, um segundo modo e o baque da baqueta. O segundo modo existe porque o grave
  puro, a 62 Hz, dificilmente aparece num alto-falante pequeno.
- **Bacalhau:** seco e aberto, como um tiro: um estalo de banda larga, um estouro de ruído de cerca de 10 ms e um soco
  que despenca de afinação. Nada fica soando.
- **Triângulo:** seis modos inarmônicos. O toque abafado corta o que o aberto deixou soando, como a mão faz.

- **Sanfona:** FM de dois operadores com realimentação, duas palhetas por nota, levemente desafinadas. Seis vozes de
  solo, quatro de acorde e o baixo, dobrado em oitava.
- **Pífano:** uma voz, com ligado, sopro de ruído afinado na nota e vibrato que entra depois.

## Medidas desta etapa

| Recurso | Uso | Limite |
| --- | --- | --- |
| Flash | 122 KB | 581 KB |
| RAM (`.data` + `.bss`) | 34 KB | 98 KB |
| RAM grande (`pool`) | 69 KB | 344 KB |
| CPU do áudio: baião B com acompanhamento | 24% | 100% |
| CPU do áudio: o mesmo e seis notas de solo | 42% | 100% |

A CPU foi medida no `fm1-emu`, em modo estrito e a 240 MHz. Falta confirmar em um aparelho.

## Próximas etapas

1. **Ajuste de ouvido:** acompanhamento da sanfona em todos os ritmos; arrasta-pé e coco, que não têm partitura de
   referência; timbres da sanfona e do pífano.
2. **Teste em um FM-1 real:** som no alto-falante, resposta das teclas, CPU.
3. **O que falta da versão 1:** pandeiro (opcional) e Bluetooth MIDI, pela pilha própria da `fm1-base` (cerca de 45 KB de
   flash, compatível com a GPL, ao contrário das bibliotecas da JieLi). Também a saída de MIDI clock.
4. **Versões futuras:** Pernambuco, samba, rabeca (mais um instrumento em `tom.c`) e padrões do usuário, gravados no
   mesmo formato de toque.
