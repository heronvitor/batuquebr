/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os instrumentos do funk (808, tambor grave, tambor agudo e palma). Chamada so pela percussao (perc.c). */
#pragma once
#include <stdint.h>

void funk_inicia(void);
void funk_silencia(void);
int funk_toca(uint32_t voz, uint32_t art, float f);        /* 0: a voz nao e dela */
void funk_render(float *l, float *r, uint32_t n, const float *vol_alvo);    /* soma; vol_alvo indexado pela voz */
