/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o sequenciador. Roda dentro do render, com precisao de amostra.
 * Quem chama: seq_render e seq_clock/seq_externo na interrupcao de audio; os pedidos (seq_pede_*) e os ajustes, de
 * qualquer lugar (uma escrita de uma palavra cada). */
#pragma once
#include <stdint.h>
#include "ritmo.h"

#define BPM_MIN 60
#define BPM_MAX 200
#define GINGA_MAX 200

typedef struct {                         /* ajustes: o laco principal escreve, o audio le */
    volatile uint32_t ritmo, bpm, ginga, humaniza, com_intro, com_acomp;   /* ginga 0..200 %, humaniza
                                                                                         * 0..100 % */
} seq_ajuste_t;
extern seq_ajuste_t seq_aj;

typedef struct {                         /* o que a tela mostra: o audio escreve */
    volatile uint32_t tocando, externo, ritmo, secao, fila, variacao, passo, bpm10, vez, acorde;   /* vez muda a cada
                                          * passo; acorde: acorde.h */
} seq_estado_t;
extern seq_estado_t seq_es;

void seq_inicia(void);
void seq_pede_toca(int toca);            /* 1 comeca (com a introducao, se armada), 0 para */
void seq_pede_secao(uint32_t s);         /* tocando: no proximo compasso; parado: A ou B escolhe a variacao */
void seq_render(float *l, float *r, float *tl, float *tr, uint32_t n);   /* a percussao em l, r; os tons em tl, tr */
void seq_mao(uint32_t nota, int apertou);   /* a mao esquerda, do render: notas que formam o acorde. Com a sanfona
                                          * acompanhando, muda a harmonia; sem ela (parado, ou desligada), soa */
void seq_mao_solta(void);                /* todas as notas da mao esquerda (o acorde fica) */
void seq_corta(void);                    /* para ja, e em silencio */

/* o relogio MIDI, do render: idade = amostras desde que a mensagem chegou; quando = a chegada, em amostras */
void seq_clock(float idade, float desde_o_ultimo);
void seq_externo(int toca);              /* Start / Continue = 1, Stop = 0 */

#ifdef SEQ_TESTE
extern void (*seq_teste_ac)(const toque_ac_t *t, uint32_t amostra);
extern void (*seq_teste)(const toque_t *t, float forca, uint32_t amostra);   /* cada toque, na amostra em que soa */
#endif
