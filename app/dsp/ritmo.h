/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o formato dos ritmos. Um ritmo e dado, nunca audio: uma lista de toques por secao. */
#pragma once
#include <stdint.h>

/* vozes e articulacoes. Novas vozes (agogo, tamborim...) entram no fim: os numeros ficam salvos em padroes */
enum { VOZ_MACETA, VOZ_BACALHAU, VOZ_TRIANGULO, VOZ_ALFAIA, VOZ_CAIXA, VOZ_GONGUE, VOZ_AGBE, VOZ_SURDO, VOZ_PANDEIRO,
       VOZ_BUMBO, VOZ_CAIXA_ELET, VOZ_CHIMBAL, VOZ_TOM, VOZ_AGOGO, VOZ_808, VOZ_TUM, VOZ_TA, VOZ_PALMA, NVOZES };
enum { ART_ABERTO, ART_ABAFADO, NARTS };  /* alfaia e caixa: o toque forte e o fraco; gongue e agogo: grave e agudo;
                                          * pandeiro: o couro com as platinelas, e so as platinelas;
                                          * bumbo: longo e curto; caixa eletronica: forte e fraca;
                                          * chimbal: aberto e fechado; 808: a nota longa e a curta;
                                          * tambores do funk: aberto e curto; palma: com o resto e seca */
#define NTONS 6                          /* no tom a articulacao e a altura: 0 o mais agudo, NTONS - 1 o mais grave */
#define MAX_VOZES 4                      /* num mesmo ritmo: o que cabe na tela */

typedef struct {
    uint8_t passo;                       /* semicolcheia a partir do inicio da secao */
    uint8_t voz, art;
    uint8_t forca;                       /* 1..127 */
    int8_t desvio;                       /* microtempo, em % de um passo (- adianta, + atrasa) */
} toque_t;

#define DESVIO_ADIANTA 25                /* o mais que um toque adianta; o sequenciador enxerga meio passo a frente
                                          * (seq.c ADIANTE) */
#define DESVIO_ATRASA 50                 /* e o mais que atrasa; 33 e a tercina do xote, 50 o rufo da caixa */

typedef struct {
    const toque_t *toques;
    uint8_t n;
    uint8_t compassos;                   /* 1 ou 2 */
} padrao_t;

enum { SEC_INTRO, SEC_A, SEC_B, SEC_VIRADA, SEC_FINAL, NSECOES, SEC_NENHUMA = 255 };

typedef struct {
    const char *nome;                    /* UTF-8, maiusculas */
    uint8_t bpm;                         /* andamento sugerido */
    uint8_t passos;                      /* passos por compasso: 8 em 2/4, 16 em 4/4 */
    uint8_t nvozes, vozes[MAX_VOZES];    /* os instrumentos dele, do grave ao agudo */
    padrao_t secao[NSECOES];
} ritmo_t;

#define MAX_PASSOS 32                    /* uma secao: 2 compassos de 16 */

extern const ritmo_t RITMOS[];
extern const uint32_t NRITMOS;
