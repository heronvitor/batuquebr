# Projeto: Pé de Serra (nome provisório): firmware de ritmos brasileiros para o M-VAVE FM-1

## Objetivo
Criar um firmware alternativo para o sintetizador M-VAVE FM-1 que funcione como
groovebox/arranjador de ritmos brasileiros, com foco em forró. O aparelho toca a
base de percussão em cada ritmo, gera acompanhamento harmônico (sanfona) a partir
de acordes tocados pelo usuário e permite solar a melodia com pífano, sanfona ou rabeca.

## Hardware (restrições)
- Chip JieLi AC791N (CPU 32 bits, 2 núcleos, 240 MHz), cerca de 512 KB de RAM, 1 MB de flash para tudo.
- Tela colorida de 240x240, 27 teclas, knobs, alto-falante, saída de áudio de 3,5 mm.
- MIDI via USB, Bluetooth BLE e entrada de 3,5 mm.
- A memória é a principal limitação: priorizar síntese e amostras curtas e comprimidas.

## Base de código
- Partir do projeto oficial m-vave/fm1_open (GitHub, GPLv3 com exceção para o SDK)
  ou do framework comunitário Felucca. Antes de escrever código, estudar a estrutura,
  a API de áudio, de teclas, de knobs e de tela, e o processo de build.
- Licença do projeto: GPLv3.
- Entregáveis: pacote .fwsc instalável (pelo The Firmware Hub ou pelo atualizador
  oficial) e, se a base permitir, uma versão para simulador no navegador.

## Versão 1: núcleo forró
Ritmos: baião, xote, arrasta-pé, xaxado e coco.
Instrumentos de percussão:
- Zabumba com duas vozes: maceta (grave) e bacalhau (agudo, por baixo).
- Triângulo com duas articulações: aberto e abafado.
- Pandeiro (opcional na v1).
Instrumentos melódicos/harmônicos (por síntese, preferencialmente usando o motor FM):
- Sanfona: acompanhamento (baixo + acordes) e solo.
- Pífano: solo.

## Groove
- Cada ritmo é um padrão de 1 ou 2 compassos guardado como dados (não como áudio),
  com, por passo: instrumento, articulação, intensidade e deslocamento de tempo.
- Controle de "ginga" (intensidade do swing/microtempo) e de humanização leve.
- Para cada ritmo: variação A, variação B, virada e introdução/final.
- Andamento ajustável (sugestão: 60–200 BPM) e sincronização via MIDI clock.

## Modos de uso (sugestão, ajustar ao hardware)
1. Modo arranjador: teclas da esquerda reconhecem o acorde; a sanfona faz a baixaria
   e o acompanhamento no estilo do ritmo; teclas da direita tocam a melodia.
2. Modo solo: todas as teclas tocam o instrumento melódico, com a base rodando.
3. Modo bateria: cada tecla dispara um som de percussão, para tocar ao vivo.
Knobs: andamento, ginga, volume da percussão, volume do acompanhamento,
seleção de ritmo e de instrumento solo.
Tela: ritmo atual, andamento, acorde detectado, compasso/passo atual e instrumento.

## Versões futuras (planejar a arquitetura para isso, não implementar agora)
- Pacote Pernambuco: maracatu (alfaia, caixa, gonguê, agbê) e frevo.
- Pacote samba: surdo, tamborim, agogô, pandeiro, cuíca.
- Rabeca como instrumento solo.
- Editor de padrões no próprio aparelho e salvamento de padrões do usuário.

## Forma de trabalho
1. Estudar a base de código e propor a arquitetura (motor de áudio, sequenciador,
   formato dos padrões, interface) antes de implementar.
2. Implementar primeiro o sequenciador e a percussão do baião, com sons simples.
3. Ajustar timbres e groove; depois adicionar os demais ritmos.
4. Adicionar sanfona (acompanhamento), modo arranjador e, por último, os solos.
5. Medir uso de flash, RAM e CPU a cada etapa e manter folga.