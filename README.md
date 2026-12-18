# BatuqueBR

Firmware de ritmos brasileiros para o M-VAVE FM-1. Nesta etapa: **baião, forró, xote, arrasta-pé,
xaxado e coco**, com zabumba (maceta e bacalhau), agogô de plástico e triângulo, **maracatu de baque virado**, com alfaia, caixa, gonguê e agbê, e
**frevo de rua**, com surdo, caixa e pandeiro, **piseiro** e **arrocha**, com bumbo, caixa, chimbal e tons de caixa de ritmos, e **funk**, com 808,
tambor grave, tambor agudo e palma. Solos de sanfona, pífano, steel drum, buzina, órgão e guitarra,
introdução, variações A e B, virada e final. Tudo por síntese.

**Estado:** testado no simulador e no emulador `fm1-emu`. Ainda não foi testado em um FM-1 de verdade.

## Experimentar

```sh
./fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc app/build/batuquebr.fwsc    # painel, tela e som no computador
```

No emulador o volume é o botão MASTER.

## Os dois modos (HOME)

- **Solo:** as 27 teclas tocam a melodia, na sanfona, no pífano, no steel drum, na buzina, no órgão ou na guitarra.
- **Bateria:** as 27 teclas tocam a percussão.

## Controles

| Controle | O que faz |
| --- | --- |
| PLAY | Começa (com a introdução, se armada) e para |
| FX | INTRO. Parado: liga ou desliga a introdução. Tocando: entra no próximo compasso |
| SEL · ENV | Variação A · variação B, no próximo compasso |
| LFO | VIRADA: um compasso, e volta à variação |
| EDIT | FINAL: encerra a música |
| PRESETS | Escolhe o ritmo. Parado, carrega também o andamento dele; tocando, o ritmo entra no próximo compasso e o andamento fica |
| KNOB 1 | Andamento, 30 a 200 BPM |
| KNOB 3 | Volume da percussão inteira |
| SELECT | Escolhe o instrumento que o KNOB 4 ajusta: os do ritmo (maceta, bacalhau, agogô e triângulo; no maracatu, alfaia, caixa, gonguê e agbê; no frevo, surdo, caixa e pandeiro; no piseiro, bumbo, tom, caixa e chimbal; no funk, 808, tambor grave, tambor agudo e palma), sanfona, pífano, steel drum, buzina, órgão ou guitarra. Num solo, as teclas passam a tocá-lo |
| KNOB 4 | Volume do instrumento escolhido, 0 a 200% (100% é o volume de fábrica) |
| ALGORITHM | Instrumento solo: sanfona, pífano, steel drum, buzina, órgão ou guitarra |
| OCT− · OCT+ | Oitava do solo, de −1 a +2 |
| HOME | Modo: solo ou bateria |
| SAVE | Salva os ajustes; fica aceso quando há algo por salvar |
| Teclas no modo bateria | Da esquerda para a direita: maceta aberta (5), maceta abafada (4), bacalhau (6), agogô grave (3) e agudo (3), triângulo abafado (3) e aberto (3). No maracatu: alfaia forte (5) e fraca (4), caixa forte (3) e fraca (3), gonguê grave (3) e agudo (3), agbê forte (3) e fraco (3). No frevo, 5 fortes e 4 fracas de cada: surdo, caixa, pandeiro (forte: couro e platinelas; fraca: só platinelas). No piseiro: bumbo longo (5) e curto (4), tom (6, um por altura, do grave ao agudo), caixa forte (3) e fraca (3), chimbal aberto (3) e fechado (3). No funk: 808 longo (5) e curto (4), tambor grave aberto (3) e curto (3), tambor agudo aberto (3) e curto (3), palma com resto (3) e seca (3) |

KNOB 2, ARP, GLO, SEQ e REC ainda não fazem nada.

Na grade da tela, barra cheia é toque aberto, contorno é abafado, e a altura é a força.

**MIDI (USB e TRS).** Start, Stop e Clock comandam o ritmo; Continue recomeça do início; sem clock por meio segundo,
para. No canal 10, as notas 35/36 (maceta), 37/38 (bacalhau), 80/81 (triângulo), 41/43 (alfaia), 40/39 (caixa),
68/67 (gonguê no maracatu, agogô grave e agudo nos outros ritmos), 70/82 (agbê), 87/86 (surdo), 54/42 (pandeiro), 33/34 (bumbo), 31/32 (caixa do piseiro), 46/44 (chimbal), 50, 48, 47, 45, 29 e 30 (os tons do piseiro, do agudo ao grave), 25/26 (808 longo e curto), 64/66 (tambor grave do funk), 63/62 (tambor agudo) e 28/27 (palma) tocam a percussão. Os outros canais
tocam a melodia. Ainda não há
saída de clock nem Bluetooth.

## De onde vem cada ritmo

| Ritmo | BPM | Células |
| --- | --- | --- |
| Baião | 100 | Aprovado de ouvido; a maceta é a das partituras abaixo |
| Forró | 106 | O forró pé-de-serra, de Jackson do Pandeiro. Partitura [1, 2]: os graves do baião trocados (o primeiro solto, o segundo preso), o bacalhau acentuado no tempo 2 e mais um grave na última semicolcheia; 96 a 106 BPM. Variação A: a levada mais comum nas duas fontes; B: as levadas 1 e 3 de Santos [2], uma em cada compasso. O leve balanço é nosso. **Falta conferir de ouvido** |
| Xote | 76 | Partitura [1]: habanera na maceta, bacalhau no contratempo, balanço tercinado |
| Xaxado | 104 | Partitura [1, 2]: 3+3+2, dois toques presos e um solto, reto. A variação B vem de [3] |
| Arrasta-pé | 140 | **A conferir.** Só se achou a descrição: marchinha de dois tempos, acelerada |
| Coco | 110 | **A conferir.** Só se achou o 3+3+2 [3]; o resto é proposta nossa |
| Maracatu | 98 | Andamento, gonguê e variação A (baque de marcação): partitura [4]. Variação B (baque imalê), caixa e agbê: Nação Estrela Brilhante do Recife [5]. Virada: "viração" da Nação Porto Rico [6] |
| Piseiro | 82 (4/4) | Transcrito, toque por toque, de um loop de pisadinha [9], medindo o áudio: andamento, grade, padrões, a virada de tons, o breque e o final. Os timbres (altura, envoltória e espectro de cada instrumento) também foram medidos e sintetizados para chegar perto deles; nenhum áudio do vídeo está no firmware. A variação B (o mesmo groove com o chimbal sempre fechado) é nossa: o loop tem uma levada só. **Falta conferir de ouvido** |
| Arrocha | 72 (4/4) | **Tudo proposta nossa, a conferir de ouvido:** não se achou partitura. No jeito das levadas de teclado do arrocha, com a bateria do piseiro: bumbo em 3+3+2, caixa no 2 e no 4 com toques fantasmas, chimbal em semicolcheias e um toque de tom na última semicolcheia do terceiro tempo, o acento do arrocha; na B o chimbal abre no fim do compasso |
| Funk | 130 (4/4) | Transcrito de uma base de funk [10], medindo o áudio: um ciclo de dois compassos que se repete igual a base inteira; andamento, cada toque, as forças e o microtempo (o balanço vem de atrasos de 5 a 25 ms). Timbres medidos e sintetizados, e a síntese medida do mesmo jeito até ficar perto: no ciclo médio, cada instrumento a menos de 2 dB do nível da base. O 808 é a exceção: ganhou harmônicos e 5,4 dB, para a nota grave aparecer num alto-falante pequeno. Nenhum áudio do vídeo está no firmware. A base não tem introdução, virada, final nem segunda levada: esses (e a B, com a palma também no primeiro compasso) são nossos. **Falta conferir de ouvido** |
| Frevo | 150 | Andamento (140 a 160) e variação A, o padrão tradicional: partitura [7]. Variação B, a caixa sincopada de dois compassos: partitura [8]. Introdução e virada partem de "Curisco" e "Chapéu de Couro" [7]. **Falta conferir de ouvido** |

As viradas, introduções, finais, forças e microtempos são nossos, a conferir de ouvido. O agogô dos seis ritmos de forró
também é proposta nossa, **a conferir de ouvido**: as fontes não trazem partitura dele. Ele segue a célula da zabumba (a
campana grave onde a maceta prende, a aguda onde ela solta ou o bacalhau responde) e ganha toques fracos na variação B. No forró ele faz a habanera: grave nos dois graves da maceta, aguda nos dois toques do bacalhau.

1. Brisolla, T. [Dissertação, ECA-USP](https://www.teses.usp.br/teses/disponiveis/27/27158/tde-20122023-154236/publico/ThiagoBrisollaCorrigida.pdf), figuras 10 a 13 e 15.
2. [Música Popular em Revista, v. 7, 2020](https://econtents.sbu.unicamp.br/inpec/index.php/muspop/article/download/14304/9837), exemplos 4 e 14 (este, a partir de Santos, 2013, p. 105).
3. [Massa, episódio 11: Xaxado](https://massapodcast.org/episodes/11-xaxado).
4. Galvão, C. L. [Per Musi 42, 2022](https://periodicos.ufmg.br/index.php/permusi/article/download/39810/30761/130526), figuras 1, 2 e 4, a partir do *Batuque Book Maracatu* (Santos e Resende, 2005).
5. [Anais da ANPPOM 2025, artigo 84](https://anppom.org.br/anais/anaiscongresso_anppom_2025/papers/84.pdf), figuras 13, 14 e 16, a partir de Barbosa (2023).
6. [Anais do III SIMPOM, 2014](https://seer.unirio.br/simpom/article/download/4720/4212/24233), exemplo 4.
7. Melo, N. R. [Dissertação, UFPB](https://repositorio.ufpb.br/jspui/bitstream/123456789/19646/1/NiraldoRiannDeMelo_Dissert.pdf), figuras 8, 9 e 24 e p. 98; a 24 vem de Benck Filho (2008).
8. Osmianski, A. [That Drum Blog, 2020](https://thatdrumblog.blogspot.com/2020/05/frevo.html), "Traditional orchestration".
9. Brum, J. [Loop pisadinha com viradas - piseiro - 82 BPM](https://www.youtube.com/watch?v=FdNrrinpxGs), YouTube.
10. Gasó DJ. [Base de funk pra rimar na hora](https://www.youtube.com/watch?v=c53Ifm3Ob3M), canal Profissão DJ, YouTube.

## Compilar e testar

```sh
./build.sh            # app/build/batuquebr.fwsc
sh tests/roda.sh      # sequenciador isolado + aplicativo inteiro no simulador; gera telas e WAVs em app/build/host/
```

## Pastas

| Pasta | O que tem |
| --- | --- |
| `app/dsp/` | `ritmos.c` (os padrões: é aqui que se ajusta o groove), `seq.c` (sequenciador), `perc.c` (percussão), `eletro.c` (a bateria eletrônica do piseiro), `funk.c` (os instrumentos do funk), `tom.c` (os solos: sanfona, pífano, steel drum, buzina, órgão e guitarra) |
| `app/app.c` | Tela, controles, MIDI, ajustes salvos |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) no commit `aa90426`, sem alterações |
| `docs/ARQUITETURA.md` | Como funciona e como as próximas etapas se encaixam |

## Licença

GPL-3.0-only (`LICENSE`). A `fm1-base` e a `felucca-bsp`, em `base/`, são MPL-2.0 e continuam assim; elas descendem do
[Felucca](https://github.com/hugelton/Felucca), de Leo Kuroshita. Os detalhes estão em `base/LICENSING.md`.
BatuqueBR é independente da M-VAVE.
