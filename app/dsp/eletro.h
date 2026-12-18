/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: a bateria eletronica do piseiro (bumbo, caixa, chimbal e tom). Chamada so pela percussao (perc.c). */
#pragma once
#include <stdint.h>

void eletro_inicia(void);
void eletro_silencia(void);
int eletro_toca(uint32_t voz, uint32_t art, float f);      /* 0: a voz nao e dela */
void eletro_render(float *l, float *r, uint32_t n, const float *vol_alvo);   /* soma; vol_alvo indexado pela voz */
