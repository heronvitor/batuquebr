/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os instrumentos com altura: os solos (sanfona, pifano, steel drum, buzina, orgao,
 * guitarra).
 * Chamado so pela interrupcao de audio. */
#pragma once
#include <stdint.h>

enum { SOLO_SANFONA, SOLO_PIFANO, SOLO_STEEL, SOLO_BUZINA, SOLO_ORGAO, SOLO_GUITARRA, NSOLOS };   /* novos solos (a rabeca) entram no fim */

void tom_inicia(void);
void tom_solo_liga(uint32_t nota, float forca, uint32_t instrumento);
void tom_solo_desliga(uint32_t nota);
void tom_solo_solta(void);                    /* todas */
void tom_volume(uint32_t instrumento, float g);              /* 1 = como foi afinado */
void tom_render(float *l, float *r, uint32_t n);             /* soma n amostras */
void tom_silencia(void);
uint32_t tom_soando(void);                    /* quantas vozes ainda soam */
