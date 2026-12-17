/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os ritmos. Cada linha e um toque: M maceta, B bacalhau, T triangulo; a = aberto, x = abafado.
 *
 * As celulas vem das fontes citadas em cada ritmo, quando ha; as forcas, os desvios (microtempo), as viradas, as
 * introducoes e os finais sao nossos, um ponto de partida para ajustar de ouvido.
 *   Brisolla, T. (ECA-USP, 2022): teses.usp.br/teses/disponiveis/27/27158/tde-20122023-154236
 *   Musica Popular em Revista v. 7 e020009 (Unicamp, 2020) */
#include "ritmo.h"

#define Ma(p, f, d) {p, VOZ_MACETA, ART_ABERTO, f, d}
#define Mx(p, f, d) {p, VOZ_MACETA, ART_ABAFADO, f, d}
#define Ba(p, f, d) {p, VOZ_BACALHAU, ART_ABERTO, f, d}
#define Bx(p, f, d) {p, VOZ_BACALHAU, ART_ABAFADO, f, d}
#define Ta(p, f, d) {p, VOZ_TRIANGULO, ART_ABERTO, f, d}
#define Tx(p, f, d) {p, VOZ_TRIANGULO, ART_ABAFADO, f, d}
#define PADRAO(t, c) {t, sizeof(t) / sizeof(t[0]), c}

/* ---------------------------------------------------------------- baiao, 2/4
 * passo:      0 1 2 3 4 5 6 7
 * triangulo:  x x a x x x a x     o aberto no contratempo
 * maceta:     x . . a . . . .     a segunda, solta, e a que "puxa"
 * bacalhau:   . . . . . . x .     fecha o 3 + 3 + 2 */
#define TRI_TEMPO(p) Tx((p), 82, 0), Tx((p) + 1, 50, 4), Ta((p) + 2, 112, -3), Tx((p) + 3, 58, -6)
#define TRI_COMPASSO(p) TRI_TEMPO(p), TRI_TEMPO((p) + 4)

static const toque_t BAIAO_INTRO[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Ba(12, 70, 0), Ba(14, 92, -2), Ma(15, 88, -4),
};
static const toque_t BAIAO_A[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Mx(0, 98, 0), Ma(3, 120, -4), Ba(6, 100, -2),
    Mx(8, 98, 0), Bx(10, 38, 0), Ma(11, 120, -4), Ba(14, 102, -2), Bx(15, 42, 4),
};
static const toque_t BAIAO_B[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Mx(0, 102, 0), Bx(2, 52, 0), Ma(3, 124, -4), Bx(4, 60, 2), Ba(6, 110, -2), Ma(7, 80, -4),
    Mx(8, 102, 0), Ba(10, 88, -2), Ma(11, 124, -4), Bx(13, 58, 4), Ba(14, 112, -2), Bx(15, 56, 4),
};
static const toque_t BAIAO_VIRADA[] = {
    TRI_TEMPO(0), Ta(4, 88, 0), Ta(5, 94, 2), Ta(6, 106, -2), Ta(7, 116, -4),
    Mx(0, 104, 0), Bx(1, 60, 4), Ba(2, 84, -2), Ma(3, 122, -4),
    Ba(4, 92, 0), Ba(5, 98, 2), Ma(6, 108, -2), Ba(6, 112, -2), Ma(7, 118, -4),
};
static const toque_t BAIAO_FINAL[] = {
    TRI_COMPASSO(0), Ta(8, 122, 0),
    Mx(0, 100, 0), Ba(2, 84, -2), Ma(3, 122, -4), Ba(4, 92, 0), Ba(6, 110, -2), Ma(7, 108, -4),
    Ma(8, 127, 0), Ba(8, 116, 0),
};

/* ----------------------------------------------------------------- xote, 2/4
 * Zabumba: Brisolla (USP, 2022), fig. 10; 70 a 80 BPM; as semicolcheias pares tercinadas (o desvio 33).
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . a a . a .     a habanera
 * bacalhau:   . . x . . . x .     os contratempos */
#define S 33
#define TRI_XOTE(p) Tx((p), 78, 0), Tx((p) + 1, 46, S), Ta((p) + 2, 110, 0), Tx((p) + 3, 56, S), \
                    Tx((p) + 4, 80, 0), Tx((p) + 5, 46, S), Ta((p) + 6, 114, 0), Tx((p) + 7, 56, S)
/* o triangulo da fig. 11: a segunda tambem aberta */
#define TRI_XOTE2(p) Tx((p), 78, 0), Ta((p) + 1, 58, S), Ta((p) + 2, 112, 0), Tx((p) + 3, 60, S), \
                     Tx((p) + 4, 80, 0), Ta((p) + 5, 58, S), Ta((p) + 6, 116, 0), Tx((p) + 7, 60, S)
#define ZAB_XOTE(p) Mx((p), 100, 0), Ba((p) + 2, 92, 0), Ma((p) + 3, 88, S), Ma((p) + 4, 118, 0), \
                    Ma((p) + 6, 98, 0), Ba((p) + 6, 102, 0)

static const toque_t XOTE_INTRO[] = {
    TRI_XOTE(0), TRI_XOTE(8),
    Ba(10, 66, 0), Ba(14, 92, 0), Ma(15, 84, S),
};
static const toque_t XOTE_A[] = {
    TRI_XOTE(0), TRI_XOTE(8),
    ZAB_XOTE(0), ZAB_XOTE(8), Bx(15, 42, S),
};
static const toque_t XOTE_B[] = {
    TRI_XOTE2(0), TRI_XOTE2(8),
    ZAB_XOTE(0), Bx(1, 42, S), Bx(5, 50, S),
    ZAB_XOTE(8), Bx(13, 54, S), Ma(15, 84, S),
};
static const toque_t XOTE_VIRADA[] = {
    TRI_XOTE2(0),
    Mx(0, 102, 0), Ba(2, 92, 0), Ma(3, 96, S), Ma(4, 112, 0), Ba(4, 88, 0), Ba(5, 84, S), Ba(6, 106, 0),
    Ma(7, 110, S), Ba(7, 112, S),
};
static const toque_t XOTE_FINAL[] = {
    TRI_XOTE(0), Ta(8, 120, 0),
    Mx(0, 100, 0), Ba(2, 92, 0), Ma(3, 96, S), Ma(4, 116, 0), Ba(6, 106, 0), Ma(7, 104, S),
    Ma(8, 127, 0), Ba(8, 114, 0),
};

/* ----------------------------------------------------------- arrasta-pe, 2/4
 * A CONFERIR DE OUVIDO: sem partitura a mao. As fontes dizem so "marchinha", dois tempos, andamento acelerado; aqui a
 * maceta marca os dois tempos (o segundo solto) e o bacalhau responde nos contratempos.
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . . a . . .
 * bacalhau:   . . x . . . x . */
#define TRI_MARCHA(p) Tx((p), 84, 0), Tx((p) + 1, 42, 3), Ta((p) + 2, 108, 0), Tx((p) + 3, 48, -2), \
                      Tx((p) + 4, 86, 0), Tx((p) + 5, 42, 3), Ta((p) + 6, 112, 0), Tx((p) + 7, 48, -2)
#define ZAB_MARCHA(p) Mx((p), 104, 0), Ba((p) + 2, 90, 0), Ma((p) + 4, 120, 0), Ba((p) + 6, 100, 0)

static const toque_t ARRASTA_INTRO[] = {
    TRI_MARCHA(0), TRI_MARCHA(8),
    Ba(8, 70, 0), Ba(10, 78, 0), Ba(12, 88, 0), Ba(13, 70, 0), Ba(14, 100, 0), Ma(15, 88, 0),
};
static const toque_t ARRASTA_A[] = {
    TRI_MARCHA(0), TRI_MARCHA(8),
    ZAB_MARCHA(0), ZAB_MARCHA(8), Bx(15, 46, 0),
};
static const toque_t ARRASTA_B[] = {
    TRI_MARCHA(0), TRI_MARCHA(8),
    ZAB_MARCHA(0), Bx(3, 52, 0), Ma(7, 78, 0),
    ZAB_MARCHA(8), Bx(11, 52, 0), Bx(13, 46, 0), Ba(15, 72, 0), Ma(15, 80, 0),
};
static const toque_t ARRASTA_VIRADA[] = {
    TRI_MARCHA(0),
    Mx(0, 106, 0), Ba(0, 84, 0), Ba(2, 90, 0), Ba(3, 72, 0), Ma(4, 118, 0), Ba(4, 96, 0), Ba(5, 80, 0), Ba(6, 106, 0),
    Ba(7, 114, 0), Ma(7, 108, 0),
};
static const toque_t ARRASTA_FINAL[] = {
    TRI_MARCHA(0), Ta(8, 122, 0),
    Mx(0, 104, 0), Ba(2, 92, 0), Ma(4, 120, 0), Ba(4, 96, 0), Ba(6, 110, 0), Ma(6, 110, 0),
    Ma(8, 127, 0), Ba(8, 118, 0),
};

/* --------------------------------------------------------------- xaxado, 2/4
 * Zabumba: Brisolla (USP, 2022), fig. 13, e o Ex. 4 de Musica Popular em Revista 7 (2020); 100 a 106 BPM, reto, sem
 * balanco. Dois toques presos e o terceiro solto: "tum tum TUM".
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . x . . a .     3 + 3 + 2
 * bacalhau A: . x . . x . . .
 * bacalhau B: . . x . . x . .     a outra forma comum (podcast Massa, episodio 11) */
#define TRI_RETO(p) Tx((p), 84, 0), Tx((p) + 1, 52, 0), Ta((p) + 2, 108, 0), Tx((p) + 3, 60, 0), \
                    Tx((p) + 4, 84, 0), Tx((p) + 5, 52, 0), Ta((p) + 6, 116, 0), Tx((p) + 7, 60, 0)
#define MAC_XAXADO(p) Mx((p), 104, 0), Mx((p) + 3, 100, 0), Ma((p) + 6, 124, 0)

static const toque_t XAXADO_INTRO[] = {
    TRI_RETO(0), TRI_RETO(8),
    Ba(9, 76, 0), Ba(12, 88, 0), Ma(14, 112, 0),
};
static const toque_t XAXADO_A[] = {
    TRI_RETO(0), TRI_RETO(8),
    MAC_XAXADO(0), Ba(1, 84, 0), Ba(4, 94, 0),
    MAC_XAXADO(8), Ba(9, 84, 0), Ba(12, 94, 0), Bx(15, 44, 0),
};
static const toque_t XAXADO_B[] = {
    TRI_RETO(0), TRI_RETO(8),
    MAC_XAXADO(0), Ba(2, 94, 0), Ba(5, 102, 0), Bx(7, 50, 0),
    MAC_XAXADO(8), Bx(9, 48, 0), Ba(10, 94, 0), Bx(12, 52, 0), Ba(13, 104, 0), Bx(15, 54, 0),
};
static const toque_t XAXADO_VIRADA[] = {
    TRI_RETO(0),
    Mx(0, 106, 0), Ba(1, 84, 0), Ba(2, 90, 0), Mx(3, 104, 0), Ba(4, 96, 0), Ba(5, 102, 0), Ma(6, 122, 0), Ba(6, 106, 0),
    Ba(7, 112, 0),
};
static const toque_t XAXADO_FINAL[] = {
    TRI_RETO(0), Ta(8, 120, 0),
    MAC_XAXADO(0), Ba(1, 84, 0), Ba(4, 98, 0), Ba(6, 108, 0),
    Ma(8, 127, 0), Ba(8, 116, 0),
};

/* ----------------------------------------------------------------- coco, 2/4
 * A CONFERIR DE OUVIDO: das fontes vem so o 3 + 3 + 2, e que o ganza e as palmas conduzem. Aqui a maceta faz o
 * 3 + 3 + 2 com as duas ultimas soltas, e o bacalhau preenche no lugar do ganza.
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . a . . a .
 * bacalhau:   . . x . a . . x */
#define MAC_COCO(p) Mx((p), 106, 0), Ma((p) + 3, 112, -3), Ma((p) + 6, 120, -2)

static const toque_t COCO_INTRO[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Ba(8, 80, 0), Ba(11, 88, -3), Ba(14, 98, -2), Ma(14, 108, -2),
};
static const toque_t COCO_A[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    MAC_COCO(0), Bx(2, 50, 0), Ba(4, 92, 0), Bx(7, 56, 3),
    MAC_COCO(8), Bx(10, 50, 0), Ba(12, 94, 0), Bx(13, 44, 3), Bx(15, 56, 3),
};
static const toque_t COCO_B[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    MAC_COCO(0), Bx(1, 46, 3), Bx(2, 60, 0), Ba(4, 98, 0), Bx(5, 52, 3), Ba(7, 80, 2),
    MAC_COCO(8), Bx(9, 46, 3), Ba(10, 84, 0), Ba(12, 98, 0), Bx(13, 56, 3), Ba(15, 84, 2),
};
static const toque_t COCO_VIRADA[] = {
    TRI_COMPASSO(0),
    Mx(0, 106, 0), Ba(0, 90, 0), Bx(1, 60, 3), Bx(2, 70, 0), Ma(3, 116, -3), Ba(3, 98, -3), Bx(4, 70, 0), Ba(5, 88, 2),
    Ma(6, 122, -2), Ba(6, 108, -2), Ba(7, 112, 0),
};
static const toque_t COCO_FINAL[] = {
    TRI_COMPASSO(0), Ta(8, 122, 0),
    MAC_COCO(0), Ba(0, 90, 0), Ba(3, 98, -3), Ba(6, 110, -2),
    Ma(8, 127, 0), Ba(8, 118, 0),
};

#define SECOES(R) {[SEC_INTRO] = PADRAO(R##_INTRO, 2), [SEC_A] = PADRAO(R##_A, 2), [SEC_B] = PADRAO(R##_B, 2), \
                   [SEC_VIRADA] = PADRAO(R##_VIRADA, 1), [SEC_FINAL] = PADRAO(R##_FINAL, 2)}

/* ------------------------------------------------------- a sanfona que acompanha
 * F e Q: o baixo na fundamental e na quinta; C: o acorde. Todos nossos, A CONFERIR DE OUVIDO: baixo junto da maceta,
 * acorde no contratempo junto do bacalhau; no baiao B, o resfolego (semicolcheias seguidas, com acento). */
#define F(p, dura, f, d) {p, PAPEL_FUND, dura, f, d}
#define Q(p, dura, f, d) {p, PAPEL_QUINTA, dura, f, d}
#define C(p, dura, f, d) {p, PAPEL_ACORDE, dura, f, d}

#define AC_BAIAO(p) F((p), 10, 104, 0), C((p) + 2, 3, 78, -3), Q((p) + 3, 10, 112, -4), C((p) + 4, 3, 84, 0), \
                    C((p) + 6, 5, 100, -3)
#define AC_FOLE(p) F((p), 10, 104, 0), C((p), 3, 84, 0), C((p) + 1, 2, 52, 4), C((p) + 2, 3, 70, -3), \
                   Q((p) + 3, 10, 112, -4), C((p) + 3, 2, 62, -6), C((p) + 4, 3, 104, 0), C((p) + 5, 2, 54, 4), \
                   C((p) + 6, 3, 96, -3), C((p) + 7, 2, 60, -6)
#define AC_XOTE(p) F((p), 10, 104, 0), C((p) + 2, 5, 96, 0), Q((p) + 4, 7, 112, 0), C((p) + 6, 5, 104, 0)
#define AC_XOTE2(p) AC_XOTE(p), C((p) + 3, 2, 60, S), C((p) + 7, 2, 66, S)
#define AC_MARCHA(p) F((p), 7, 108, 0), C((p) + 2, 5, 94, 0), Q((p) + 4, 7, 112, 0), C((p) + 6, 5, 102, 0)
#define AC_MARCHA2(p) AC_MARCHA(p), C((p) + 3, 2, 62, 0), C((p) + 7, 2, 68, 0)
#define AC_XAXADO(p) F((p), 8, 104, 0), C((p) + 1, 3, 78, 0), F((p) + 3, 8, 100, 0), C((p) + 4, 4, 92, 0), \
                     Q((p) + 6, 7, 120, 0)
#define AC_XAXADO2(p) F((p), 8, 104, 0), C((p) + 2, 3, 92, 0), F((p) + 3, 8, 100, 0), C((p) + 5, 3, 100, 0), \
                      Q((p) + 6, 7, 120, 0), C((p) + 7, 2, 60, 0)
#define AC_COCO(p) F((p), 8, 106, 0), C((p) + 2, 3, 72, 0), Q((p) + 3, 8, 110, -3), C((p) + 4, 4, 96, 0), \
                   F((p) + 6, 6, 114, -2), C((p) + 7, 3, 80, 2)
#define AC_COCO2(p) AC_COCO(p), C((p) + 1, 2, 56, 3), C((p) + 5, 2, 66, 3)
#define AC_VIRA F(0, 10, 106, 0), C(0, 8, 92, 0), Q(3, 10, 112, -3), C(3, 8, 100, -3), F(6, 7, 116, -2), C(6, 7, 110, -2)
#define AC_FIM F(8, 22, 124, 0), C(8, 22, 116, 0)

#define ACOMP(R, A, B) \
    static const toque_ac_t R##_AC_A[] = {A(0), A(8)}, R##_AC_B[] = {B(0), B(8)}, R##_AC_FINAL[] = {A(0), AC_FIM};
static const toque_ac_t AC_VIRADA[] = {AC_VIRA};
ACOMP(BAIAO, AC_BAIAO, AC_FOLE)
ACOMP(XOTE, AC_XOTE, AC_XOTE2)
ACOMP(ARRASTA, AC_MARCHA, AC_MARCHA2)
ACOMP(XAXADO, AC_XAXADO, AC_XAXADO2)
ACOMP(COCO, AC_COCO, AC_COCO2)
#define PAC(t) {t, sizeof(t) / sizeof(t[0])}
#define ACOMPS(R) {[SEC_A] = PAC(R##_AC_A), [SEC_B] = PAC(R##_AC_B), [SEC_VIRADA] = PAC(AC_VIRADA), \
                   [SEC_FINAL] = PAC(R##_AC_FINAL)}

/* a ordem e o numero de cada ritmo sao salvos nos ajustes: os novos entram no fim */
const ritmo_t RITMOS[] = {
    {"BAIÃO", 100, 8, SECOES(BAIAO), ACOMPS(BAIAO)},
    {"XOTE", 76, 8, SECOES(XOTE), ACOMPS(XOTE)},
    {"ARRASTA-PÉ", 140, 8, SECOES(ARRASTA), ACOMPS(ARRASTA)},
    {"XAXADO", 104, 8, SECOES(XAXADO), ACOMPS(XAXADO)},
    {"COCO", 110, 8, SECOES(COCO), ACOMPS(COCO)},
};
const uint32_t NRITMOS = sizeof(RITMOS) / sizeof(RITMOS[0]);
