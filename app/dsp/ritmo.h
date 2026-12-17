/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o formato dos ritmos. Um ritmo e dado, nunca audio: uma lista de toques por secao. */
#pragma once
#include <stdint.h>

/* vozes e articulacoes. Novas vozes (alfaia, surdo, agogo...) entram no fim: os numeros ficam salvos em padroes */
enum { VOZ_MACETA, VOZ_BACALHAU, VOZ_TRIANGULO, NVOZES };
enum { ART_ABERTO, ART_ABAFADO, NARTS };

typedef struct {
    uint8_t passo;                       /* semicolcheia a partir do inicio da secao */
    uint8_t voz, art;
    uint8_t forca;                       /* 1..127 */
    int8_t desvio;                       /* microtempo, em % de um passo (- adianta, + atrasa), com a ginga em 100 % */
} toque_t;

#define DESVIO_ADIANTA 25                /* o mais que um toque adianta: com a ginga em 200 % da meio passo, o que o
                                          * sequenciador enxerga a frente (seq.c ADIANTE) */
#define DESVIO_ATRASA 40                 /* e o mais que atrasa; 33 e a tercina do xote */

typedef struct {
    const toque_t *toques;
    uint8_t n;
    uint8_t compassos;                   /* 1 ou 2 */
} padrao_t;

enum { SEC_INTRO, SEC_A, SEC_B, SEC_VIRADA, SEC_FINAL, NSECOES, SEC_NENHUMA = 255 };

/* o acompanhamento da sanfona: os mesmos passos, com o papel no acorde em vez da voz */
enum { PAPEL_FUND, PAPEL_QUINTA, PAPEL_ACORDE };
typedef struct {
    uint8_t passo, papel;
    uint8_t dura;                        /* em quartos de passo */
    uint8_t forca;
    int8_t desvio;
} toque_ac_t;
typedef struct {
    const toque_ac_t *toques;
    uint8_t n;                           /* 0: a sanfona espera */
} acomp_t;

typedef struct {
    const char *nome;                    /* UTF-8, maiusculas */
    uint8_t bpm;                         /* andamento sugerido */
    uint8_t passos;                      /* passos por compasso: 8 em 2/4 */
    padrao_t secao[NSECOES];
    acomp_t acomp[NSECOES];
} ritmo_t;

#define MAX_PASSOS 16                    /* uma secao: 2 compassos de 8 */

extern const ritmo_t RITMOS[];
extern const uint32_t NRITMOS;
