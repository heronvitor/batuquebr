/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os ritmos. Cada linha e um toque: M maceta, B bacalhau, T triangulo; a = aberto, x = abafado. O agogo:
 * Og a campana grave, Oa a aguda.
 *
 * As celulas vem das fontes citadas em cada ritmo, quando ha; as forcas, os desvios (microtempo), as viradas, as
 * introducoes e os finais sao nossos, um ponto de partida para ajustar de ouvido.
 *   Brisolla, T. (ECA-USP, 2022): teses.usp.br/teses/disponiveis/27/27158/tde-20122023-154236
 *   Musica Popular em Revista v. 7 e020009 (Unicamp, 2020)
 *   Santos, C. (2013), p. 105, e Dias e Dupan (2017), p. 17: o forro, pelas duas fontes acima
 *   Galvao, C. L. Per Musi 42 e224215 (UFMG, 2022), que transcreve o Batuque Book Maracatu (Santos e Resende, 2005)
 *   Anais da ANPPOM 2025, artigo 84, que transcreve Barbosa (2023): a Nacao Estrela Brilhante do Recife
 *   Anais do III SIMPOM (2014), p. 1180: a Nacao Porto Rico
 *   Melo, N. R. (UFPB, 2019): repositorio.ufpb.br/jspui/handle/123456789/19646, que reproduz Benck Filho (2008)
 *   Osmianski, A. That Drum Blog (2020): thatdrumblog.blogspot.com/2020/05/frevo.html
 *   Brum, J. Loop pisadinha com viradas - piseiro - 82 BPM: youtube.com/watch?v=FdNrrinpxGs (o piseiro, medido)
 *   Gaso DJ. Base de funk pra rimar na hora, canal Profissao DJ: youtube.com/watch?v=c53Ifm3Ob3M (o funk, medido) */
#include "ritmo.h"

#define Ma(p, f, d) {p, VOZ_MACETA, ART_ABERTO, f, d}
#define Mx(p, f, d) {p, VOZ_MACETA, ART_ABAFADO, f, d}
#define Ba(p, f, d) {p, VOZ_BACALHAU, ART_ABERTO, f, d}
#define Bx(p, f, d) {p, VOZ_BACALHAU, ART_ABAFADO, f, d}
#define Ta(p, f, d) {p, VOZ_TRIANGULO, ART_ABERTO, f, d}
#define Tx(p, f, d) {p, VOZ_TRIANGULO, ART_ABAFADO, f, d}
#define La(p, f, d) {p, VOZ_ALFAIA, ART_ABERTO, f, d}
#define Lx(p, f, d) {p, VOZ_ALFAIA, ART_ABAFADO, f, d}
#define Ca(p, f, d) {p, VOZ_CAIXA, ART_ABERTO, f, d}
#define Cx(p, f, d) {p, VOZ_CAIXA, ART_ABAFADO, f, d}
#define Gg(p, f, d) {p, VOZ_GONGUE, ART_ABERTO, f, d}        /* grave */
#define Ga(p, f, d) {p, VOZ_GONGUE, ART_ABAFADO, f, d}       /* agudo */
#define Aa(p, f, d) {p, VOZ_AGBE, ART_ABERTO, f, d}
#define Ax(p, f, d) {p, VOZ_AGBE, ART_ABAFADO, f, d}
#define Sa(p, f, d) {p, VOZ_SURDO, ART_ABERTO, f, d}
#define Sx(p, f, d) {p, VOZ_SURDO, ART_ABAFADO, f, d}
#define Pa(p, f, d) {p, VOZ_PANDEIRO, ART_ABERTO, f, d}      /* couro e platinelas */
#define Px(p, f, d) {p, VOZ_PANDEIRO, ART_ABAFADO, f, d}     /* so as platinelas */
#define Og(p, f, d) {p, VOZ_AGOGO, ART_ABERTO, f, d}         /* agogo: a campana grave */
#define Oa(p, f, d) {p, VOZ_AGOGO, ART_ABAFADO, f, d}        /* e a aguda */
/* O agogo do forro e todo nosso, A CONFERIR DE OUVIDO: nenhuma das fontes traz partitura dele. Em cada ritmo ele segue
 * a celula da zabumba (a grave onde a maceta prende, a aguda onde ela solta ou onde o bacalhau responde), com o mesmo
 * microtempo, e na variacao B ganha toques fracos no meio. */
#define PADRAO(t, c) {t, sizeof(t) / sizeof(t[0]), c}

/* ---------------------------------------------------------------- baiao, 2/4
 * passo:      0 1 2 3 4 5 6 7
 * triangulo:  x x a x x x a x     o aberto no contratempo
 * maceta:     x . . a . . . .     a segunda, solta, e a que "puxa"
 * bacalhau:   . . . . . . x .     fecha o 3 + 3 + 2
 * agogo:      G . . A . . A .     o 3 + 3 + 2 de novo; no segundo compasso G . A A . . A . */
#define TRI_TEMPO(p) Tx((p), 82, 0), Tx((p) + 1, 50, 4), Ta((p) + 2, 112, -3), Tx((p) + 3, 58, -6)
#define TRI_COMPASSO(p) TRI_TEMPO(p), TRI_TEMPO((p) + 4)
#define AGO_BAIAO Og(0, 96, 0), Oa(3, 86, -4), Oa(6, 92, -2), Og(8, 94, 0), Oa(10, 66, 0), Oa(11, 86, -4), Oa(14, 94, -2)

static const toque_t BAIAO_INTRO[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Ba(12, 70, 0), Ba(14, 92, -2), Ma(15, 88, -4),
    Og(8, 70, 0), Oa(11, 74, -4), Oa(14, 84, -2),
};
static const toque_t BAIAO_A[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8), AGO_BAIAO,
    Mx(0, 98, 0), Ma(3, 120, -4), Ba(6, 100, -2),
    Mx(8, 98, 0), Bx(10, 38, 0), Ma(11, 120, -4), Ba(14, 102, -2), Bx(15, 42, 4),
};
static const toque_t BAIAO_B[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8), AGO_BAIAO, Oa(4, 58, 2), Oa(7, 60, -4), Oa(13, 58, 4),
    Mx(0, 102, 0), Bx(2, 52, 0), Ma(3, 124, -4), Bx(4, 60, 2), Ba(6, 110, -2), Ma(7, 80, -4),
    Mx(8, 102, 0), Ba(10, 88, -2), Ma(11, 124, -4), Bx(13, 58, 4), Ba(14, 112, -2), Bx(15, 56, 4),
};
static const toque_t BAIAO_VIRADA[] = {
    TRI_TEMPO(0), Ta(4, 88, 0), Ta(5, 94, 2), Ta(6, 106, -2), Ta(7, 116, -4),
    Mx(0, 104, 0), Bx(1, 60, 4), Ba(2, 84, -2), Ma(3, 122, -4),
    Ba(4, 92, 0), Ba(5, 98, 2), Ma(6, 108, -2), Ba(6, 112, -2), Ma(7, 118, -4),
    Og(0, 96, 0), Oa(3, 86, -4), Oa(4, 80, 0), Oa(5, 86, 2), Og(6, 100, -2), Og(7, 106, -4),
};
static const toque_t BAIAO_FINAL[] = {
    TRI_COMPASSO(0), Ta(8, 122, 0),
    Mx(0, 100, 0), Ba(2, 84, -2), Ma(3, 122, -4), Ba(4, 92, 0), Ba(6, 110, -2), Ma(7, 108, -4),
    Ma(8, 127, 0), Ba(8, 116, 0),
    Og(0, 96, 0), Oa(3, 86, -4), Oa(6, 92, -2), Og(8, 112, 0),
};

/* ----------------------------------------------------------------- xote, 2/4
 * Zabumba: Brisolla (USP, 2022), fig. 10; 70 a 80 BPM; as semicolcheias pares tercinadas (o desvio 33).
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . a a . a .     a habanera
 * bacalhau:   . . x . . . x .     os contratempos
 * agogo:      G . . . A . . .     um toque por tempo, na metade da frequencia dos outros: G . . . A . . . no
 *                                  primeiro compasso e de novo no segundo, as mesmas forcas
 * agogo B:    . A . A . G G .     "ta-ta --- tu-tu"; o segundo tu com o bacalhau, o segundo ta no passo depois dele */
#define S 33
#define TRI_XOTE(p) Tx((p), 78, 0), Tx((p) + 1, 46, S), Ta((p) + 2, 110, 0), Tx((p) + 3, 56, S), \
                    Tx((p) + 4, 80, 0), Tx((p) + 5, 46, S), Ta((p) + 6, 114, 0), Tx((p) + 7, 56, S)
/* o triangulo da fig. 11: a segunda tambem aberta */
#define TRI_XOTE2(p) Tx((p), 78, 0), Ta((p) + 1, 58, S), Ta((p) + 2, 112, 0), Tx((p) + 3, 60, S), \
                     Tx((p) + 4, 80, 0), Ta((p) + 5, 58, S), Ta((p) + 6, 116, 0), Tx((p) + 7, 60, S)
#define ZAB_XOTE(p) Mx((p), 100, 0), Ba((p) + 2, 92, 0), Ma((p) + 3, 88, S), Ma((p) + 4, 118, 0), \
                    Ma((p) + 6, 98, 0), Ba((p) + 6, 102, 0)
#define AGO_XOTE Og(0, 92, 0), Oa(4, 82, 0), Og(8, 90, 0), Oa(12, 88, 0)   /* os dois compassos */
/* na B, "ta-ta --- tu-tu": duas agudas, pausa, duas graves; a segunda de cada par junto com o bacalhau aberto */
/* o segundo ta vai para o passo seguinte ao do bacalhau, a pedido, com o balanco do xote como os outros desse passo */
#define AGO_XOTE_B(p) Oa((p) + 1, 70, S), Oa((p) + 3, 86, S), Og((p) + 5, 72, S), Og((p) + 6, 92, 0)

static const toque_t XOTE_INTRO[] = {
    TRI_XOTE(0), TRI_XOTE(8),
    Ba(10, 66, 0), Ba(14, 92, 0), Ma(15, 84, S),
    Og(8, 72, 0), Oa(12, 82, 0),
};
static const toque_t XOTE_A[] = {
    TRI_XOTE(0), TRI_XOTE(8), AGO_XOTE,
    ZAB_XOTE(0), ZAB_XOTE(8), Bx(15, 42, S),
};
static const toque_t XOTE_B[] = {
    TRI_XOTE2(0), TRI_XOTE2(8), AGO_XOTE_B(0), AGO_XOTE_B(8),
    ZAB_XOTE(0), Bx(1, 42, S), Bx(5, 50, S),
    ZAB_XOTE(8), Bx(13, 54, S), Ma(15, 84, S),
};
static const toque_t XOTE_VIRADA[] = {
    TRI_XOTE2(0),
    Mx(0, 102, 0), Ba(2, 92, 0), Ma(3, 96, S), Ma(4, 112, 0), Ba(4, 88, 0), Ba(5, 84, S), Ba(6, 106, 0),
    Ma(7, 110, S), Ba(7, 112, S),
    Og(0, 92, 0), Oa(4, 84, 0), Og(6, 100, 0),
};
static const toque_t XOTE_FINAL[] = {
    TRI_XOTE(0), Ta(8, 120, 0),
    Mx(0, 100, 0), Ba(2, 92, 0), Ma(3, 96, S), Ma(4, 116, 0), Ba(6, 106, 0), Ma(7, 104, S),
    Ma(8, 127, 0), Ba(8, 114, 0),
    Og(0, 92, 0), Oa(4, 82, 0), Og(8, 110, 0),
};

/* ----------------------------------------------------------- arrasta-pe, 2/4
 * A CONFERIR DE OUVIDO: sem partitura a mao. As fontes dizem so "marchinha", dois tempos, andamento acelerado; aqui a
 * maceta marca os dois tempos (o segundo solto) e o bacalhau responde nos contratempos.
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . . a . . .
 * bacalhau:   . . x . . . x .
 * agogo:      G . A . G . A A     o "tum-ti" da marchinha; o ultimo agudo puxa o compasso seguinte */
#define TRI_MARCHA(p) Tx((p), 84, 0), Tx((p) + 1, 42, 3), Ta((p) + 2, 108, 0), Tx((p) + 3, 48, -2), \
                      Tx((p) + 4, 86, 0), Tx((p) + 5, 42, 3), Ta((p) + 6, 112, 0), Tx((p) + 7, 48, -2)
#define ZAB_MARCHA(p) Mx((p), 104, 0), Ba((p) + 2, 90, 0), Ma((p) + 4, 120, 0), Ba((p) + 6, 100, 0)
#define AGO_MARCHA(p) Og((p), 94, 0), Oa((p) + 2, 84, 0), Og((p) + 4, 92, 0), Oa((p) + 6, 88, 0), Oa((p) + 7, 62, 0)

static const toque_t ARRASTA_INTRO[] = {
    TRI_MARCHA(0), TRI_MARCHA(8),
    Ba(8, 70, 0), Ba(10, 78, 0), Ba(12, 88, 0), Ba(13, 70, 0), Ba(14, 100, 0), Ma(15, 88, 0),
    Og(12, 74, 0), Oa(14, 84, 0), Oa(15, 66, 0),
};
static const toque_t ARRASTA_A[] = {
    TRI_MARCHA(0), TRI_MARCHA(8), AGO_MARCHA(0), AGO_MARCHA(8),
    ZAB_MARCHA(0), ZAB_MARCHA(8), Bx(15, 46, 0),
};
static const toque_t ARRASTA_B[] = {
    TRI_MARCHA(0), TRI_MARCHA(8), AGO_MARCHA(0), AGO_MARCHA(8), Oa(3, 58, 0), Oa(11, 58, 0),
    ZAB_MARCHA(0), Bx(3, 52, 0), Ma(7, 78, 0),
    ZAB_MARCHA(8), Bx(11, 52, 0), Bx(13, 46, 0), Ba(15, 72, 0), Ma(15, 80, 0),
};
static const toque_t ARRASTA_VIRADA[] = {
    TRI_MARCHA(0),
    Mx(0, 106, 0), Ba(0, 84, 0), Ba(2, 90, 0), Ba(3, 72, 0), Ma(4, 118, 0), Ba(4, 96, 0), Ba(5, 80, 0), Ba(6, 106, 0),
    Ba(7, 114, 0), Ma(7, 108, 0),
    Og(0, 94, 0), Oa(2, 84, 0), Oa(3, 74, 0), Og(4, 92, 0), Oa(5, 82, 0), Og(6, 100, 0), Og(7, 106, 0),
};
static const toque_t ARRASTA_FINAL[] = {
    TRI_MARCHA(0), Ta(8, 122, 0),
    Mx(0, 104, 0), Ba(2, 92, 0), Ma(4, 120, 0), Ba(4, 96, 0), Ba(6, 110, 0), Ma(6, 110, 0),
    Ma(8, 127, 0), Ba(8, 118, 0),
    Og(0, 94, 0), Oa(2, 84, 0), Og(4, 92, 0), Oa(6, 92, 0), Og(8, 112, 0),
};

/* --------------------------------------------------------------- xaxado, 2/4
 * Zabumba: Brisolla (USP, 2022), fig. 13, e o Ex. 4 de Musica Popular em Revista 7 (2020); 100 a 106 BPM, reto, sem
 * balanco. Dois toques presos e o terceiro solto: "tum tum TUM".
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . x . . a .     3 + 3 + 2
 * bacalhau A: . x . . x . . .
 * bacalhau B: . . x . . x . .     a outra forma comum (podcast Massa, episodio 11)
 * agogo:      G . . G . . A .     o "tum tum TUM": a aguda no toque solto */
#define TRI_RETO(p) Tx((p), 84, 0), Tx((p) + 1, 52, 0), Ta((p) + 2, 108, 0), Tx((p) + 3, 60, 0), \
                    Tx((p) + 4, 84, 0), Tx((p) + 5, 52, 0), Ta((p) + 6, 116, 0), Tx((p) + 7, 60, 0)
#define MAC_XAXADO(p) Mx((p), 104, 0), Mx((p) + 3, 100, 0), Ma((p) + 6, 124, 0)
#define AGO_XAXADO(p) Og((p), 92, 0), Og((p) + 3, 86, 0), Oa((p) + 6, 96, 0)

static const toque_t XAXADO_INTRO[] = {
    TRI_RETO(0), TRI_RETO(8),
    Ba(9, 76, 0), Ba(12, 88, 0), Ma(14, 112, 0),
    Og(8, 70, 0), Og(11, 74, 0), Oa(14, 88, 0),
};
static const toque_t XAXADO_A[] = {
    TRI_RETO(0), TRI_RETO(8), AGO_XAXADO(0), AGO_XAXADO(8),
    MAC_XAXADO(0), Ba(1, 84, 0), Ba(4, 94, 0),
    MAC_XAXADO(8), Ba(9, 84, 0), Ba(12, 94, 0), Bx(15, 44, 0),
};
static const toque_t XAXADO_B[] = {
    TRI_RETO(0), TRI_RETO(8), AGO_XAXADO(0), AGO_XAXADO(8), Oa(2, 60, 0), Oa(5, 62, 0), Oa(10, 60, 0), Oa(13, 64, 0),
    MAC_XAXADO(0), Ba(2, 94, 0), Ba(5, 102, 0), Bx(7, 50, 0),
    MAC_XAXADO(8), Bx(9, 48, 0), Ba(10, 94, 0), Bx(12, 52, 0), Ba(13, 104, 0), Bx(15, 54, 0),
};
static const toque_t XAXADO_VIRADA[] = {
    TRI_RETO(0),
    Mx(0, 106, 0), Ba(1, 84, 0), Ba(2, 90, 0), Mx(3, 104, 0), Ba(4, 96, 0), Ba(5, 102, 0), Ma(6, 122, 0), Ba(6, 106, 0),
    Ba(7, 112, 0),
    Og(0, 94, 0), Oa(2, 76, 0), Og(3, 90, 0), Oa(5, 82, 0), Oa(6, 100, 0), Og(7, 104, 0),
};
static const toque_t XAXADO_FINAL[] = {
    TRI_RETO(0), Ta(8, 120, 0),
    MAC_XAXADO(0), Ba(1, 84, 0), Ba(4, 98, 0), Ba(6, 108, 0),
    Ma(8, 127, 0), Ba(8, 116, 0),
    AGO_XAXADO(0), Og(8, 112, 0),
};

/* ----------------------------------------------------------------- coco, 2/4
 * A CONFERIR DE OUVIDO: das fontes vem so o 3 + 3 + 2, e que o ganza e as palmas conduzem. Aqui a maceta faz o
 * 3 + 3 + 2 com as duas ultimas soltas, e o bacalhau preenche no lugar do ganza.
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     x . . a . . a .
 * bacalhau:   . . x . a . . x
 * agogo:      G . A A . . G A     as duas aguda e grave em volta do 3 + 3 + 2 */
#define MAC_COCO(p) Mx((p), 106, 0), Ma((p) + 3, 112, -3), Ma((p) + 6, 120, -2)
#define AGO_COCO(p) Og((p), 94, 0), Oa((p) + 2, 72, 0), Oa((p) + 3, 88, -3), Og((p) + 6, 96, -2), Oa((p) + 7, 66, 3)

static const toque_t COCO_INTRO[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8),
    Ba(8, 80, 0), Ba(11, 88, -3), Ba(14, 98, -2), Ma(14, 108, -2),
    Og(8, 72, 0), Oa(11, 80, -3), Og(14, 88, -2),
};
static const toque_t COCO_A[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8), AGO_COCO(0), AGO_COCO(8),
    MAC_COCO(0), Bx(2, 50, 0), Ba(4, 92, 0), Bx(7, 56, 3),
    MAC_COCO(8), Bx(10, 50, 0), Ba(12, 94, 0), Bx(13, 44, 3), Bx(15, 56, 3),
};
static const toque_t COCO_B[] = {
    TRI_COMPASSO(0), TRI_COMPASSO(8), AGO_COCO(0), AGO_COCO(8), Oa(4, 62, 0), Oa(5, 58, 3), Oa(12, 64, 0), Oa(13, 58, 3),
    MAC_COCO(0), Bx(1, 46, 3), Bx(2, 60, 0), Ba(4, 98, 0), Bx(5, 52, 3), Ba(7, 80, 2),
    MAC_COCO(8), Bx(9, 46, 3), Ba(10, 84, 0), Ba(12, 98, 0), Bx(13, 56, 3), Ba(15, 84, 2),
};
static const toque_t COCO_VIRADA[] = {
    TRI_COMPASSO(0),
    Mx(0, 106, 0), Ba(0, 90, 0), Bx(1, 60, 3), Bx(2, 70, 0), Ma(3, 116, -3), Ba(3, 98, -3), Bx(4, 70, 0), Ba(5, 88, 2),
    Ma(6, 122, -2), Ba(6, 108, -2), Ba(7, 112, 0),
    Og(0, 94, 0), Oa(2, 76, 0), Oa(3, 88, -3), Oa(4, 80, 0), Oa(5, 84, 2), Og(6, 100, -2), Og(7, 106, 0),
};
static const toque_t COCO_FINAL[] = {
    TRI_COMPASSO(0), Ta(8, 122, 0),
    MAC_COCO(0), Ba(0, 90, 0), Ba(3, 98, -3), Ba(6, 110, -2),
    Ma(8, 127, 0), Ba(8, 118, 0),
    Og(0, 94, 0), Oa(2, 72, 0), Oa(3, 88, -3), Og(6, 96, -2), Og(8, 112, 0),
};

/* ---------------------------------------------------------------- forro, 2/4
 * O forro pe-de-serra de Jackson do Pandeiro. Zabumba: Santos (2013, p. 105), transcrito em Musica Popular em
 * Revista 7 (2020), ex. 14, e Dias e Dupan (2017, p. 17), em Brisolla (USP, 2022), fig. 15; 96 a 106 BPM.
 * Parece o baiao, mas os graves trocam: o primeiro solto e o segundo preso (no baiao, o contrario), o bacalhau
 * acentua o tempo 2, e entra mais um grave na ultima semicolcheia. Graves + bacalhau dos passos 4 e 6: a habanera.
 * passo:      0 1 2 3 4 5 6 7
 * maceta:     a . . x . . . a     levada 2 de Santos e a de Dias e Dupan
 * bacalhau:   . . x . A . x .
 * B, 1o:      a x x x A . x x     levada 1 (o ultimo grave sem marca: preso, escolha nossa)
 * B, 2o:      a a . x A . x a     levada 3
 * agogo:      G . . G A . A .     a habanera: grave nos graves da maceta, aguda no bacalhau
 * O balanco (FS, as semicolcheias pares um pouco atrasadas) e nosso, a conferir de ouvido: as fontes dizem so que o
 * forro e "mais suingado" que o baiao. */
#define FS 10
#define TRI_FORRO(p) Tx((p), 82, 0), Tx((p) + 1, 50, FS), Ta((p) + 2, 112, 0), Tx((p) + 3, 58, FS), \
                     Tx((p) + 4, 84, 0), Tx((p) + 5, 50, FS), Ta((p) + 6, 116, 0), Tx((p) + 7, 58, FS)
#define ZAB_FORRO(p) Ma((p), 118, 0), Bx((p) + 2, 58, 0), Mx((p) + 3, 102, FS), Ba((p) + 4, 114, 0), \
                     Ba((p) + 6, 88, 0), Ma((p) + 7, 94, FS)
#define AGO_FORRO(p) Og((p), 94, 0), Og((p) + 3, 82, FS), Oa((p) + 4, 96, 0), Oa((p) + 6, 84, 0)

static const toque_t FORRO_INTRO[] = {
    TRI_FORRO(0), TRI_FORRO(8),
    Ma(8, 104, 0), Mx(11, 96, FS), Ba(12, 106, 0), Ba(14, 92, 0), Ma(15, 98, FS),
    Og(8, 74, 0), Oa(12, 86, 0), Oa(14, 80, 0),
};
static const toque_t FORRO_A[] = {
    TRI_FORRO(0), TRI_FORRO(8), AGO_FORRO(0), AGO_FORRO(8),
    ZAB_FORRO(0), ZAB_FORRO(8), Bx(13, 40, FS),
};
static const toque_t FORRO_B[] = {
    TRI_FORRO(0), TRI_FORRO(8), AGO_FORRO(0), AGO_FORRO(8), Oa(2, 58, 0), Oa(10, 58, 0),
    Ma(0, 118, 0), Bx(1, 50, FS), Bx(2, 62, 0), Mx(3, 102, FS), Ba(4, 116, 0), Ba(6, 90, 0), Mx(7, 88, FS),
    Ma(8, 116, 0), Ma(9, 92, FS), Mx(11, 104, FS), Ba(12, 116, 0), Bx(13, 46, FS), Ba(14, 92, 0), Ma(15, 98, FS),
};
static const toque_t FORRO_VIRADA[] = {
    TRI_FORRO(0),
    Ma(0, 118, 0), Bx(1, 62, FS), Ba(2, 84, 0), Mx(3, 104, FS), Ba(4, 102, 0), Ma(5, 96, FS), Ba(5, 90, FS),
    Ba(6, 108, 0), Ma(7, 118, FS), Ba(7, 116, FS),
    Og(0, 94, 0), Og(3, 84, FS), Oa(4, 90, 0), Oa(5, 84, FS), Og(6, 100, 0), Og(7, 106, FS),
};
static const toque_t FORRO_FINAL[] = {
    TRI_FORRO(0), Ta(8, 122, 0),
    ZAB_FORRO(0),
    Ma(8, 127, 0), Ba(8, 116, 0),
    AGO_FORRO(0), Og(8, 112, 0),
};

/* ------------------------------------------------- maracatu de baque virado, 4/4
 * Uma secao e um compasso de 16 semicolcheias. Andamento, gongue e marcacao: Per Musi, fig. 1, 2 e 4. Caixa, agbe e
 * baque imale: ANPPOM, fig. 13, 14 e 16. Viracao: SIMPOM, ex. 4. Intro, final e forcas sao nossos, e os microtempos
 * estao retos: A CONFERIR DE OUVIDO.
 * passo:         0 1 2 3 4 5 6 7 8 9 a b c d e f
 * gongue:        G . A . G . A . G A . A G . A .     G grave, A agudo
 * caixa:         > . . > > . r . > > . > > . r .     > acento, r rufo, . fraco
 * agbe:          x . x x x . x x x . x x x . x x
 * marcacao (A):  > . . . . . . . x > . . x > . .     > mao forte, x a outra
 * imale (B):     > . . . > . > . x > . . x > . .
 * viracao:       > . . x x > . x x > . x x > . x */
#define GONGUE Gg(0, 104, 0), Ga(2, 92, 0), Gg(4, 98, 0), Ga(6, 92, 0), Gg(8, 100, 0), Ga(9, 98, 0), Ga(11, 94, 0), \
               Gg(12, 98, 0), Ga(14, 92, 0)
#define RUFO(p, f) Ca(p, f, 0), Cx(p, (f) - 34, 50)
#define CAIXA_1 Ca(0, 100, 0), Cx(1, 44, 0), Cx(2, 48, 0), Ca(3, 96, 0), Ca(4, 102, 0), Cx(5, 44, 0), RUFO(6, 98), Cx(7, 46, 0)
#define CAIXA_2 Ca(8, 94, 0), Ca(9, 104, 0), Cx(10, 46, 0), Ca(11, 96, 0)
#define CAIXA_3 Ca(12, 102, 0), Cx(13, 44, 0), RUFO(14, 98), Cx(15, 46, 0)
#define AGBE_T(p) Aa(p, 104, 0), Ax((p) + 2, 72, 0), Ax((p) + 3, 82, 0)
#define AGBE AGBE_T(0), AGBE_T(4), AGBE_T(8), AGBE_T(12)

static const toque_t MARACATU_INTRO[] = {
    GONGUE, AGBE,
    Cx(8, 56, 0), Cx(9, 62, 0), Cx(10, 68, 0), Cx(11, 76, 0), Ca(12, 92, 0), Ca(13, 96, 0), RUFO(14, 102), Ca(15, 106, 0),
    Lx(12, 84, 0), La(13, 112, 0),
};
static const toque_t MARACATU_A[] = {
    GONGUE, AGBE, CAIXA_1, CAIXA_2, CAIXA_3,
    La(0, 124, 0), Lx(8, 84, 0), La(9, 118, 0), Lx(12, 84, 0), La(13, 120, 0),
};
static const toque_t MARACATU_B[] = {
    GONGUE, AGBE, CAIXA_1, CAIXA_2, CAIXA_3,
    La(0, 124, 0), La(4, 110, 0), La(6, 116, 0), Lx(8, 84, 0), La(9, 120, 0), Lx(12, 84, 0), La(13, 122, 0),
};
static const toque_t MARACATU_VIRADA[] = {
    GONGUE, AGBE, CAIXA_1, CAIXA_2, CAIXA_3,
    La(0, 124, 0), Lx(3, 88, 0), Lx(4, 84, 0), La(5, 120, 0), Lx(7, 88, 0), Lx(8, 84, 0), La(9, 122, 0), Lx(11, 90, 0),
    Lx(12, 86, 0), La(13, 124, 0), Lx(15, 94, 0),
};
static const toque_t MARACATU_FINAL[] = {
    Gg(0, 104, 0), Ga(2, 92, 0), Gg(4, 98, 0), Ga(6, 92, 0), Gg(8, 100, 0), Ga(9, 98, 0), Ga(11, 94, 0), Gg(12, 116, 0),
    AGBE_T(0), AGBE_T(4), AGBE_T(8), Aa(12, 116, 0), CAIXA_1, CAIXA_2, Ca(12, 118, 0),
    La(0, 122, 0), La(4, 110, 0), La(6, 116, 0), Lx(8, 90, 0), La(9, 120, 0), Lx(11, 98, 0), La(12, 127, 0),
};

/* -------------------------------------------------------- frevo de rua, 2/4
 * A: o padrao tradicional, Melo fig. 24 (de Benck Filho, p. 52). B: a caixa de dois compassos de Osmianski, "Traditional
 * orchestration"; o surdo nos dois tempos tambem e dele, como variante. Andamento: Melo, p. 98, 140 a 160 BPM.
 * Virada: as colcheias juntas de caixa e surdo, crescendo, de "Chapeu de Couro" (Melo, fig. 8). Intro: a anacruse de
 * tres colcheias do tarol em "Curisco" (Melo, fig. 9). O final, as forcas e onde o pandeiro bate no couro sao nossos:
 * A CONFERIR DE OUVIDO.
 * passo:      0 1 2 3 4 5 6 7 8 9 a b c d e f
 * pandeiro:   P . x x P . x x P . x x P . x x     o galope; P couro, x platinelas
 * caixa A:    . . . . R r r r . . . . R r r r     R acento e rufo ate o fim do tempo, . fraco
 * caixa B:    > . . > . . > . . > . . R r r r     de tres em tres, e o rufo fecha a frase
 * surdo:      - . . . S . . . - . . . S . . .     so o segundo tempo; em B, o primeiro abafado (-) */
#define PAN_TEMPO(p) Pa((p), 92, 0), Px((p) + 2, 66, 0), Px((p) + 3, 78, 0)
#define PAN_COMPASSO(p) PAN_TEMPO(p), PAN_TEMPO((p) + 4)
/* o rufo fechado: quatro toques por semicolcheia, a 150 BPM um a cada 25 ms, e a esteira nao chega a calar */
#define RUFO_R(p, f) Cx(p, f, -25), Cx(p, f, 0), Cx(p, f, 25), Cx(p, f, 50)
#define RUFO_TEMPO(p, f) Ca(p, f, 0), Cx(p, 78, 25), Cx(p, 76, 50), RUFO_R((p) + 1, 76), RUFO_R((p) + 2, 72), RUFO_R((p) + 3, 66)
#define CAIXA_FREVO(p) Cx((p), 74, 0), Cx((p) + 1, 62, 0), Cx((p) + 2, 68, 0), Cx((p) + 3, 72, 0), RUFO_TEMPO((p) + 4, 120)

static const toque_t FREVO_INTRO[] = {
    PAN_COMPASSO(0), PAN_TEMPO(8), PAN_TEMPO(12),
    CAIXA_FREVO(0), Sa(4, 108, 0),
    Ca(8, 100, 0), Ca(10, 112, 0), Ca(12, 116, 0), Ca(14, 122, 0),
    Sa(10, 100, 0), Sa(12, 106, 0), Sa(14, 114, 0),
};
static const toque_t FREVO_A[] = {
    PAN_COMPASSO(0), PAN_COMPASSO(8),
    CAIXA_FREVO(0), CAIXA_FREVO(8),
    Sa(4, 118, 0), Sa(12, 120, 0),
};
static const toque_t FREVO_B[] = {
    PAN_COMPASSO(0), PAN_COMPASSO(8),
    Ca(0, 114, 0), Cx(1, 62, 0), Cx(2, 66, 0), Ca(3, 112, 0), Cx(4, 66, 0), Cx(5, 62, 0), Ca(6, 114, 0), Cx(7, 62, 0),
    Cx(8, 66, 0), Ca(9, 114, 0), Cx(10, 62, 0), Cx(11, 68, 0), RUFO_TEMPO(12, 122),
    Sx(0, 80, 0), Sa(4, 120, 0), Sx(8, 80, 0), Sa(12, 122, 0),
};
static const toque_t FREVO_VIRADA[] = {
    PAN_COMPASSO(0),
    Ca(0, 98, 0), Cx(1, 60, 0), Ca(2, 106, 0), Cx(3, 66, 0), Ca(4, 114, 0), Cx(5, 72, 0), Ca(6, 122, 0), RUFO_R(7, 78),
    Sa(0, 96, 0), Sa(2, 104, 0), Sa(4, 112, 0), Sa(6, 120, 0),
};
static const toque_t FREVO_FINAL[] = {
    PAN_COMPASSO(0), Pa(8, 112, 0),
    Ca(0, 112, 0), Cx(1, 62, 0), Cx(2, 66, 0), Ca(3, 112, 0), Cx(4, 66, 0), Cx(5, 64, 0), Ca(6, 118, 0), RUFO_R(7, 76),
    Ca(8, 127, 0),
    Sa(4, 116, 0), Sa(6, 112, 0), Sa(8, 127, 0),
};

/* -------------------------------------------------------------- piseiro, 4/4
 * Transcrito de um loop de pisadinha: Juliano Brum, "Loop pisadinha com viradas - piseiro - 82 BPM",
 * youtube.com/watch?v=FdNrrinpxGs. O andamento (82,0 BPM), a grade e cada toque sairam da medida do audio: o loop e
 * feito de amostras que se repetem iguais, entao a media de dezenas de compassos separa bumbo (abaixo de 150 Hz), caixa
 * (corpo em 658 Hz), chimbal (acima de 8 kHz) e os tons (pela altura). Tudo reto, sem microtempo: e maquina. As forcas
 * seguem os niveis medidos; os timbres estao em eletro.c.
 * passo:      0 1 2 3 4 5 6 7 8 9 a b c d e f
 * bumbo:      K . . . K . K . K . . . K . K .     os quatro tempos e o "e" do 2 e do 4, todos iguais
 * caixa:      C C . C . . C . C . . C . . C .
 * chimbal:    . x o . . x o . . x o . . x o .     x fechado, o aberto: soa ate o proximo fechado
 * As viradas do loop sao tons que descem de semicolcheia em semicolcheia (T0 522 Hz ... T4 148 Hz), e um breque:
 * bumbo, caixa, caixa e dois tons graves. O loop nao tem uma segunda levada: a variacao B e a mesma com o chimbal
 * sempre fechado, proposta nossa. */
#define Ka(p, f) {p, VOZ_BUMBO, ART_ABERTO, f, 0}
#define Ea(p, f) {p, VOZ_CAIXA_ELET, ART_ABERTO, f, 0}
#define Ha(p, f) {p, VOZ_CHIMBAL, ART_ABERTO, f, 0}
#define Hx(p, f) {p, VOZ_CHIMBAL, ART_ABAFADO, f, 0}
#define T(p, a, f) {p, VOZ_TOM, a, f, 0}             /* a: a altura, 0 o mais agudo */
#define BUMBO_PIS(p) Ka((p), 127), Ka((p) + 4, 127), Ka((p) + 6, 127)
#define CAIXA_PIS Ea(0, 127), Ea(1, 127), Ea(3, 127), Ea(6, 127), Ea(8, 127), Ea(11, 127), Ea(14, 127)
#define CHI_PIS(p) Hx((p) + 1, 127), Ha((p) + 2, 127)
#define CHI_FECHADO(p) Hx((p) + 1, 127), Hx((p) + 2, 120)
/* a virada: oito semicolcheias de tons, do agudo ao grave; o bumbo no primeiro e no quinto */
#define TONS(p, k) T((p), 0, 74), T((p) + 1, 0, 74), T((p) + 2, 1, 95), T((p) + 3, 1, 95), T((p) + 4, 2, 127), \
                   T((p) + 5, 2, 127), T((p) + 6, 3, 115), T((p) + 7, 4, 90), Ka((p), 127), Ka((p) + 4, k)
/* o breque: bumbo, caixa no quarto e no quinto passo, e dois tons graves */
#define BREQUE(p) Ka((p), 127), Ea((p) + 3, 127), Ea((p) + 4, 127), T((p) + 6, 4, 93), T((p) + 7, 5, 38)

static const toque_t PISEIRO_INTRO[] = {             /* o primeiro compasso do loop */
    TONS(0, 90), BREQUE(8),
};
static const toque_t PISEIRO_A[] = {
    BUMBO_PIS(0), BUMBO_PIS(8), CAIXA_PIS, CHI_PIS(0), CHI_PIS(4), CHI_PIS(8), CHI_PIS(12),
};
static const toque_t PISEIRO_B[] = {
    BUMBO_PIS(0), BUMBO_PIS(8), CAIXA_PIS, CHI_FECHADO(0), CHI_FECHADO(4), CHI_FECHADO(8), CHI_FECHADO(12),
};
static const toque_t PISEIRO_VIRADA[] = {           /* a virada mais comum do loop: sem a caixa no 1, e os tons */
    BUMBO_PIS(0), Ea(1, 127), Ea(3, 127), Ea(6, 127), CHI_PIS(0), CHI_PIS(4),
    TONS(8, 127),
};
static const toque_t PISEIRO_FINAL[] = {            /* o ultimo compasso do loop: o breque e um bumbo */
    BREQUE(0), Ka(8, 127), Ea(8, 45),
};

/* -------------------------------------------------------------- arrocha, 4/4
 * A CONFERIR DE OUVIDO: sem partitura nem gravacao medida, tudo e proposta nossa, no jeito das levadas de teclado do
 * arrocha baiano: lento e romantico, com a bateria eletronica do piseiro (eletro.c). O bumbo faz o 3 + 3 + 2 em cada
 * metade, a caixa marca o 2 e o 4 com dois toques fantasmas, e o chimbal anda em semicolcheias, as do tempo mais
 * fortes. Um toque so de tom, a pedido, no acento do arrocha: a ultima semicolcheia do terceiro tempo (passo 11), junto com o bumbo. Na B
 * o chimbal abre no fim do compasso e o bumbo puxa o seguinte.
 * passo:      0 1 2 3 4 5 6 7 8 9 a b c d e f
 * bumbo:      K . . K . . . . K . . K . . . .
 * tom:        . . . . . . . . . . . T . . . .
 * caixa:      . . . . C . . c . . . . C . . c     c fantasma
 * chimbal:    x x x x x x x x x x x x x x x x     B: o aberto no passo e (14) */
#define KR(p, f) {p, VOZ_BUMBO, ART_ABERTO, f, 0}
#define ER(p, f) {p, VOZ_CAIXA_ELET, ART_ABERTO, f, 0}
#define ERf(p, f) {p, VOZ_CAIXA_ELET, ART_ABAFADO, f, 0}    /* a caixa fraca */
#define HRa(p, f) {p, VOZ_CHIMBAL, ART_ABERTO, f, 0}
#define HRx(p, f) {p, VOZ_CHIMBAL, ART_ABAFADO, f, 0}
#define TR(p, a, f) {p, VOZ_TOM, a, f, 0}
#define BUMBO_ARR KR(0, 127), KR(3, 104), KR(8, 120), KR(11, 100)
#define CAIXA_ARR ER(4, 127), ERf(7, 52), ER(12, 127), ERf(15, 58)
#define CHI_TEMPO(p) HRx((p), 118), HRx((p) + 1, 58), HRx((p) + 2, 92), HRx((p) + 3, 60)
#define CHI_ARR CHI_TEMPO(0), CHI_TEMPO(4), CHI_TEMPO(8), CHI_TEMPO(12)

static const toque_t ARROCHA_INTRO[] = {             /* o chimbal conta, e os tons descem em colcheias */
    CHI_TEMPO(0), CHI_TEMPO(4), ER(4, 90),
    KR(8, 120), TR(8, 1, 100), TR(10, 2, 104), TR(12, 3, 110), TR(14, 4, 118), ER(15, 96),
};
#define TOM_ARR TR(11, 3, 116)

static const toque_t ARROCHA_A[] = {
    BUMBO_ARR, TOM_ARR, CAIXA_ARR, CHI_ARR,
};
static const toque_t ARROCHA_B[] = {
    BUMBO_ARR, TOM_ARR, KR(14, 92), ER(4, 127), ERf(7, 52), ER(12, 127), ERf(10, 46),
    CHI_TEMPO(0), CHI_TEMPO(4), CHI_TEMPO(8), HRx(12, 118), HRx(13, 58), HRa(14, 104), HRx(15, 70),
};
static const toque_t ARROCHA_VIRADA[] = {           /* meio compasso da levada, e os tons em semicolcheias */
    KR(0, 127), KR(3, 104), ER(4, 127), ERf(7, 52), CHI_TEMPO(0), CHI_TEMPO(4),
    KR(8, 120), TR(8, 0, 88), TR(9, 0, 80), TR(10, 1, 98), TR(11, 1, 90), KR(12, 110), TR(12, 2, 112),
    TR(13, 3, 104), TR(14, 4, 120), TR(15, 5, 112), ER(15, 110),
};
static const toque_t ARROCHA_FINAL[] = {            /* tudo no 1, e o chimbal aberto soando */
    KR(0, 127), ER(0, 120), HRa(0, 116), TR(0, 5, 110),
};

/* ------------------------------------------------------------------ funk, 4/4
 * Transcrito de uma base de funk: Gaso DJ, "Base de funk pra rimar na hora", canal Profissao DJ,
 * youtube.com/watch?v=c53Ifm3Ob3M. A base e um so ciclo de dois compassos que se repete igual do comeco ao fim (34
 * vezes, com diferenca de 0,3 a 0,6 % entre eles). O andamento (130,00 BPM), a grade, cada toque, as forcas e o
 * microtempo sairam da media dos ciclos alinhados: o 808 abaixo de 100 Hz, o tambor grave pelo modo de 254 Hz, o agudo
 * pelo de 645 Hz, a palma pelo ruido de 3 a 5 kHz. Os timbres estao em funk.c.
 * passo:      0 1 2 3 4 5 6 7 8 9 a b c d e f | 0 1 2 3 4 5 6 7 8 9 a b c d e f
 * 808:        . L . . . . . . . . . . . . . . | . C . . . . . . . . . . . . . .    L longo (49,7 Hz), C curto (60,2 Hz)
 * grave:      G . . . . . . . g G . . . . . . | G . . . . . . . g G . . . . . .    g fraco
 * agudo:      . . . . A . . A . . . A . A . . | . . . . A . . A . . . A . A . .
 * palma:      . . . . . . . . . . . . . . . . | . P . . . . . . . . . . . . . .
 * O microtempo (em % de um passo) e o que da o balanco. Medido contra o grave do passo 0: o grave do passo 9 atrasa 15,
 * o agudo do 11 atrasa 21 e os outros agudos 12 a 16, o 808 entra 16 e 25 atrasado, a palma 20, e o grave fraco adianta
 * 6. Medido o audio da base e o do BatuqueBR com o mesmo detector, o grave sintetizado chegava 5 antes: todos os graves
 * levam mais 5, o que deixa os outros toques no mesmo lugar em relacao a eles.
 * A base nao tem introducao, virada, final nem segunda levada: tudo isso e proposta nossa, feita so com os toques dela. */
#define G8(p, a, d) {p, VOZ_808, a, 127, d}
#define TU(p, f, d) {p, VOZ_TUM, ART_ABERTO, f, d}
#define TA(p, f, d) {p, VOZ_TA, ART_ABERTO, f, d}
#define PL(p, a, d) {p, VOZ_PALMA, a, 127, d}
/* um compasso dos tambores, igual nos dois */
#define TAMBORES(p) TU((p), 127, 5), TU((p) + 8, 38, -1), TU((p) + 9, 127, 20), \
                    TA((p) + 4, 110, 12), TA((p) + 7, 103, 12), TA((p) + 11, 127, 21), TA((p) + 13, 118, 16)
#define TAMBORES2(p) TU((p), 127, 5), TU((p) + 8, 49, -1), TU((p) + 9, 127, 20), \
                     TA((p) + 4, 118, 12), TA((p) + 7, 110, 12), TA((p) + 11, 127, 21), TA((p) + 13, 118, 16)

static const toque_t FUNK_INTRO[] = {               /* so os tambores, um compasso, para o 808 entrar com a levada */
    TAMBORES(0),
};
static const toque_t FUNK_A[] = {                   /* a base */
    TAMBORES(0), TAMBORES2(16), G8(1, ART_ABERTO, 16), G8(17, ART_ABAFADO, 25), PL(17, ART_ABERTO, 20),
};
static const toque_t FUNK_B[] = {                   /* a base com a palma tambem no primeiro compasso */
    TAMBORES(0), TAMBORES2(16), G8(1, ART_ABERTO, 16), G8(17, ART_ABAFADO, 25), PL(1, ART_ABERTO, 20),
    PL(17, ART_ABERTO, 20),
};
static const toque_t FUNK_VIRADA[] = {              /* a primeira metade da base e o agudo em semicolcheias */
    TU(0, 127, 5), TA(4, 110, 12), TA(7, 103, 12), G8(1, ART_ABERTO, 16),
    TU(8, 127, 5), TA(9, 70, 12), TA(10, 82, 12), TA(11, 94, 21), TU(12, 127, 5), TA(13, 106, 16), TA(14, 118, 12),
    TA(15, 127, 12),
};
static const toque_t FUNK_FINAL[] = {               /* tudo junto no 1, e o 808 longo soa ate acabar */
    TU(0, 127, 5), G8(0, ART_ABERTO, 5), PL(0, ART_ABERTO, 5), TA(0, 110, 5),
};

#define FORRO 4, {VOZ_MACETA, VOZ_BACALHAU, VOZ_AGOGO, VOZ_TRIANGULO}
#define SECOES4(R) {[SEC_INTRO] = PADRAO(R##_INTRO, 1), [SEC_A] = PADRAO(R##_A, 1), [SEC_B] = PADRAO(R##_B, 1), \
                    [SEC_VIRADA] = PADRAO(R##_VIRADA, 1), [SEC_FINAL] = PADRAO(R##_FINAL, 1)}
#define SECOES_FUNK(R) {[SEC_INTRO] = PADRAO(R##_INTRO, 1), [SEC_A] = PADRAO(R##_A, 2), [SEC_B] = PADRAO(R##_B, 2), \
                        [SEC_VIRADA] = PADRAO(R##_VIRADA, 1), [SEC_FINAL] = PADRAO(R##_FINAL, 1)}
#define SECOES(R) {[SEC_INTRO] = PADRAO(R##_INTRO, 2), [SEC_A] = PADRAO(R##_A, 2), [SEC_B] = PADRAO(R##_B, 2), \
                   [SEC_VIRADA] = PADRAO(R##_VIRADA, 1), [SEC_FINAL] = PADRAO(R##_FINAL, 2)}

/* o numero de cada ritmo e salvo nos ajustes: um ritmo novo entra no fim, ou, fora do fim, com uma nova AJ_MAGIA
 * em app.c e a conversao dos ajustes antigos (o forro entrou assim, depois do baiao, e o arrocha, depois do piseiro) */
const ritmo_t RITMOS[] = {
    {"BAIÃO", 100, 8, FORRO, SECOES(BAIAO)},
    {"FORRÓ", 106, 8, FORRO, SECOES(FORRO)},
    {"XOTE", 76, 8, FORRO, SECOES(XOTE)},
    {"ARRASTA-PÉ", 140, 8, FORRO, SECOES(ARRASTA)},
    {"XAXADO", 104, 8, FORRO, SECOES(XAXADO)},
    {"COCO", 110, 8, FORRO, SECOES(COCO)},
    {"MARACATU", 98, 16, 4, {VOZ_ALFAIA, VOZ_CAIXA, VOZ_GONGUE, VOZ_AGBE}, SECOES4(MARACATU)},
    {"FREVO", 150, 8, 3, {VOZ_SURDO, VOZ_CAIXA, VOZ_PANDEIRO}, SECOES(FREVO)},
    {"PISEIRO", 82, 16, 4, {VOZ_BUMBO, VOZ_TOM, VOZ_CAIXA_ELET, VOZ_CHIMBAL}, SECOES4(PISEIRO)},
    {"ARROCHA", 72, 16, 4, {VOZ_BUMBO, VOZ_TOM, VOZ_CAIXA_ELET, VOZ_CHIMBAL}, SECOES4(ARROCHA)},
    {"FUNK", 130, 16, 4, {VOZ_808, VOZ_TUM, VOZ_TA, VOZ_PALMA}, SECOES_FUNK(FUNK)},
};
const uint32_t NRITMOS = sizeof(RITMOS) / sizeof(RITMOS[0]);
