/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os instrumentos com altura, por FM: a sanfona (acompanhamento e solo) e o pifano (solo).
 * Chamado so pela interrupcao de audio. */
#pragma once
#include <stdint.h>

enum { SOLO_SANFONA, SOLO_PIFANO, NSOLOS };   /* a rabeca entra no fim */

void tom_inicia(void);
void tom_baixo(uint32_t nota, float forca);
void tom_baixo_solta(void);
void tom_acorde(const uint8_t *nota, uint32_t n, float forca);
void tom_acorde_muda(const uint8_t *nota, uint32_t n);       /* a harmonia mudou com o acorde soando: sem novo ataque */
void tom_acorde_solta(void);
void tom_solo_liga(uint32_t nota, float forca, uint32_t instrumento);
void tom_solo_desliga(uint32_t nota);
void tom_solo_solta(void);                    /* todas */
void tom_volume(float acomp);                 /* 0..1, o acompanhamento */
void tom_render(float *l, float *r, uint32_t n);             /* soma n amostras */
void tom_silencia(void);
uint32_t tom_soando(void);                    /* quantas vozes ainda soam */
