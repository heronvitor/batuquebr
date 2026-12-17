/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: que acorde e este? Reconhece o acorde completo, em qualquer inversao. */
#pragma once
#include <stdint.h>

enum { AC_MAIOR, AC_MENOR, AC_7, AC_M7, AC_7M, AC_DIM, AC_DIM7, AC_MEIODIM, AC_SUS4, AC_7SUS4, AC_AUM, AC_7_9, NTIPOS };
#define SEM_ACORDE 255u
#define ACORDE(raiz, tipo) ((uint32_t)(raiz) | (uint32_t)(tipo) << 4)
#define AC_RAIZ(a) ((a) & 15u)
#define AC_TIPO(a) ((a) >> 4)

uint32_t acorde_le(uint32_t classes, uint32_t grave);    /* as 12 classes de nota (bit 0 = do) e a mais grave: ACORDE ou
                                                          * SEM_ACORDE. Duas leituras possiveis: vence a da nota grave */
uint32_t acorde_notas(uint32_t a, uint8_t nota[4]);      /* as notas MIDI do acompanhamento; quantas */
uint32_t acorde_baixo(uint32_t a, int quinta);           /* a nota MIDI do baixo */
void acorde_nome(uint32_t a, char nome[10]);             /* a cifra: "Am7" */
