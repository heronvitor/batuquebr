/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: a percussao, toda por sintese. Chamada so pela interrupcao de audio. */
#pragma once
#include <stdint.h>

#define TAXA 44100.0f

void perc_inicia(void);
void perc_toca(uint32_t voz, uint32_t art, float forca);   /* forca 0..1 */
void perc_render(float *l, float *r, uint32_t n);          /* soma n amostras */
void perc_volume(uint32_t voz, float g);                   /* de cada voz, 1 = como foi afinada */
void perc_silencia(void);
