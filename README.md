# BatuqueBR

Firmware de ritmos brasileiros para o M-VAVE FM-1. Nesta etapa: **baião, xote, arrasta-pé, xaxado e
coco**, com zabumba (maceta e bacalhau) e triângulo, sanfona que acompanha os acordes tocados, solos de sanfona e pífano,
ginga ajustável, introdução, variações A e B, virada e final. Tudo por síntese.

**Estado:** testado no simulador e no emulador `fm1-emu`. Ainda não foi testado em um FM-1 de verdade.

## Experimentar

```sh
./fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc app/build/batuquebr.fwsc    # painel, tela e som no computador
```

No emulador o volume é o botão MASTER.

## Os três modos (HOME)

- **Arranjador:** as 12 teclas da esquerda (F3 a E4) formam o acorde, e a sanfona acompanha no estilo do ritmo. As 15
  da direita (F4 a G5) tocam a melodia.
- **Solo:** as 27 teclas tocam a melodia; o último acorde continua acompanhando.
- **Bateria:** as 27 teclas tocam a percussão.

**Os acordes** são os realmente tocados, em qualquer inversão, com três notas ou mais: maior, menor, 7, m7, 7M, dim,
dim7, m7(b5), sus4, 7sus4, (#5) e 7(9). Os com sétima valem também sem a quinta. O acorde fica valendo depois de
soltar as teclas. Com o ritmo parado, ele soa enquanto as teclas estiverem presas. C6 e Am7 têm as mesmas notas: aparece
Am7.

## Controles

| Controle | O que faz |
| --- | --- |
| PLAY | Começa (com a introdução, se armada) e para |
| FX | INTRO. Parado: liga ou desliga a introdução. Tocando: entra no próximo compasso |
| SEL · ENV | Variação A · variação B, no próximo compasso |
| LFO | VIRADA: um compasso, e volta à variação |
| EDIT | FINAL: encerra a música |
| SELECT | Escolhe o ritmo. Parado, carrega também o andamento dele; tocando, o ritmo entra no próximo compasso e o andamento fica |
| KNOB 1 | Andamento, 60 a 200 BPM |
| KNOB 2 | Ginga: 0% é tudo na grade, 100% é o microtempo escrito no ritmo, 200% é o dobro |
| KNOB 3 | Volume da percussão |
| KNOB 4 | Volume do acompanhamento |
| ALGORITHM | Instrumento solo: sanfona ou pífano |
| OCT− · OCT+ | Oitava do solo, de −1 a +2 |
| HOME | Modo: arranjador, solo, bateria |
| ARP | Liga e desliga a sanfona que acompanha |
| PRESETS | Humanização: pequenas variações de tempo e força |
| SAVE | Salva os ajustes; fica aceso quando há algo por salvar |
| Teclas no modo bateria | Da esquerda para a direita: maceta aberta (5), maceta abafada (4), bacalhau (6), triângulo abafado (6), triângulo aberto (6) |

GLO, SEQ e REC ainda não fazem nada.

Na grade da tela, barra cheia é toque aberto, contorno é abafado, e a altura é a força.

**MIDI (USB e TRS).** Start, Stop e Clock comandam o ritmo; Continue recomeça do início; sem clock por meio segundo,
para. No canal 10, as notas 35/36 (maceta), 37/38 (bacalhau) e 80/81 (triângulo) tocam a percussão. Os outros canais
funcionam como as teclas: no arranjador, acorde abaixo de F4 e melodia dali para cima. Ainda não há
saída de clock nem Bluetooth.

## De onde vem cada ritmo

| Ritmo | BPM | Células |
| --- | --- | --- |
| Baião | 100 | Aprovado de ouvido; a maceta é a das partituras abaixo |
| Xote | 76 | Partitura [1]: habanera na maceta, bacalhau no contratempo, balanço tercinado |
| Xaxado | 104 | Partitura [1, 2]: 3+3+2, dois toques presos e um solto, reto. A variação B vem de [3] |
| Arrasta-pé | 140 | **A conferir.** Só se achou a descrição: marchinha de dois tempos, acelerada |
| Coco | 110 | **A conferir.** Só se achou o 3+3+2 [3]; o resto é proposta nossa |

As viradas, introduções, finais, forças, microtempos e **todo o acompanhamento da sanfona** são nossos, a conferir de
ouvido.

1. Brisolla, T. [Dissertação, ECA-USP](https://www.teses.usp.br/teses/disponiveis/27/27158/tde-20122023-154236/publico/ThiagoBrisollaCorrigida.pdf), figuras 10 a 13.
2. [Música Popular em Revista, v. 7, 2020](https://econtents.sbu.unicamp.br/inpec/index.php/muspop/article/download/14304/9837), exemplo 4.
3. [Massa, episódio 11: Xaxado](https://massapodcast.org/episodes/11-xaxado).

## Compilar e testar

```sh
./build.sh            # app/build/batuquebr.fwsc
sh tests/roda.sh      # sequenciador isolado + aplicativo inteiro no simulador; gera telas e WAVs em app/build/host/
```

## Pastas

| Pasta | O que tem |
| --- | --- |
| `app/dsp/` | `ritmos.c` (os padrões: é aqui que se ajusta o groove), `seq.c` (sequenciador), `perc.c` (percussão), `tom.c` (sanfona e pífano), `acorde.c` (reconhecimento) |
| `app/app.c` | Tela, controles, MIDI, ajustes salvos |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) no commit `aa90426`, sem alterações |
| `docs/ARQUITETURA.md` | Como funciona e como as próximas etapas se encaixam |

## Licença

GPL-3.0-only (`LICENSE`). A `fm1-base` e a `felucca-bsp`, em `base/`, são MPL-2.0 e continuam assim; elas descendem do
[Felucca](https://github.com/hugelton/Felucca), de Leo Kuroshita. Os detalhes estão em `base/LICENSING.md`.
BatuqueBR é independente da M-VAVE.
