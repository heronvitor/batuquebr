/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o sequenciador. Roda dentro do render, com precisao de amostra.
 * Quem chama: seq_render e seq_clock/seq_externo na interrupcao de audio; os pedidos (seq_pede_*) e os ajustes, de
 * qualquer lugar (uma escrita de uma palavra cada). */
#pragma once
#include <stdint.h>
#include "ritmo.h"

#define BPM_MIN 30
#define BPM_MAX 200

typedef struct {                         /* ajustes: o laco principal escreve, o audio le */
    volatile uint32_t ritmo, bpm, com_intro;
} seq_ajuste_t;
extern seq_ajuste_t seq_aj;

typedef struct {                         /* o que a tela mostra: o audio escreve */
    volatile uint32_t tocando, externo, ritmo, secao, fila, variacao, passo, bpm10, vez;   /* vez muda a cada
                                          * passo */
} seq_estado_t;
extern seq_estado_t seq_es;

void seq_inicia(void);
void seq_pede_toca(int toca);            /* 1 comeca (com a introducao, se armada), 0 para */
void seq_pede_secao(uint32_t s);         /* tocando: no proximo compasso; parado: A ou B escolhe a variacao */
void seq_render(float *l, float *r, float *tl, float *tr, uint32_t n);   /* a percussao em l, r; os tons em tl, tr */
void seq_corta(void);                    /* para ja, e em silencio */

/* o relogio MIDI, do render: idade = amostras desde que a mensagem chegou; quando = a chegada, em amostras */
void seq_clock(float idade, float desde_o_ultimo);
void seq_externo(int toca);              /* Start / Continue = 1, Stop = 0 */

#ifdef SEQ_TESTE
extern int seq_teste_exato;              /* 1: sem o acaso no tempo e na forca */
extern void (*seq_teste)(const toque_t *t, float forca, uint32_t amostra);   /* cada toque, na amostra em que soa */
#endif
