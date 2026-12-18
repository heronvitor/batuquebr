/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: os instrumentos do funk, por sintese, a partir de medidas de uma base de funk (Gaso DJ, "Base de funk pra
 * rimar na hora", canal Profissao DJ, youtube.com/watch?v=c53Ifm3Ob3M): altura, envoltoria e espectro de cada um, tirados
 * da media de 34 ciclos alinhados da base. Nenhum audio da base esta no firmware.
 *
 * A base nao tem chimbal nem nada acima de ~10 kHz: e o 808 embaixo, dois tambores no meio e a palma. */
#include "fastmath.h"
#include "ritmo.h"
#include "perc.h"
#include "funk.h"

#define G808_NIVEL 0.73f                 /* +3 dB a pedido (antes 0.52) */
#define TUM_NIVEL 0.43f
#define TA_NIVEL 2.24f
#define PAL_NIVEL 0.50f

static float cai(float seg) { return fm_expf(-1.0f / (seg * TAXA)); }   /* fator por amostra: 1/e em seg */
static float sobe(float seg) { return 1.0f - cai(seg); }                 /* o passo de um alisamento: 1/e em seg */

static uint32_t semente = 0x6B43A9B5u;
static inline float ruido(void)
{
    semente ^= semente << 13;
    semente ^= semente >> 17;
    semente ^= semente << 5;
    return (float)(int32_t)semente * (1.0f / 2147483648.0f);
}

static inline float satura(float x)      /* suave, ate 1 */
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return x - x * x * x * (4.0f / 27.0f);
}

typedef struct { float x, y, c, s, r; } rotor_t;                  /* um modo amortecido: y e a saida */
static void rotor_hz(rotor_t *m, float hz, float seg)
{
    m->c = fm_cosf(FM_TWO_PI * hz / TAXA);
    m->s = fm_sinf(FM_TWO_PI * hz / TAXA);
    m->r = cai(seg);
}
static inline float rotor(rotor_t *m)
{
    float x = (m->x * m->c - m->y * m->s) * m->r;
    m->y = (m->x * m->s + m->y * m->c) * m->r;
    m->x = x;
    return m->y;
}
static void rotor_flush(rotor_t *m)
{
    m->x = fm_flush(m->x);
    m->y = fm_flush(m->y);
}

/* ------------------------------------------------------------------- 808 ---
 * medido: um seno quase puro (harmonicos 30 dB abaixo), mono: a nota nova toma o lugar da que soa. Comeca em ~240 Hz e
 * desce para a nota (o excesso cai 1/e em 9 ms; ainda 120 Hz aos 10 ms), cheio aos ~20 ms. A nota longa, a do primeiro
 * compasso, fica em 49,7 Hz, perde 1 dB ate 300 ms e depois cai 1/e em 0,7 s; a curta, a do segundo, fica em 60,2 Hz
 * (desce mais devagar, 1/e em 14 ms) e e cortada aos ~260 ms */
static const float G808_HZ[NARTS] = {49.7f, 60.2f};
static const float G808_DESCE[NARTS] = {0.009f, 0.014f};
static const float G808_SEGURA[NARTS] = {0.30f, 0.25f};
static const float G808_G[NARTS] = {1.0f, 0.575f};     /* a curta, ~2 dB abaixo da longa */
#define G808_EXCESSO 190.0f
/* os harmonicos 2 a 5, que a base nao tem (la o 808 e quase um seno puro): 50 Hz quase nao sai de um alto-falante
 * pequeno, e com eles o ouvido escuta a mesma nota pelos harmonicos. Proposta nossa, para o FM-1 */
#define G808_H2 0.45f
#define G808_H3 0.32f
#define G808_H4 0.20f
#define G808_H5 0.10f
static struct {
    float fase, amp, alvo, hz, desce, cai_d, solta, ataque;
    float solta_art[NARTS], cai_art[NARTS];
    uint32_t segura;
} g808;

/* ------------------------------------------------------------- tambor grave ---
 * medido: o modo de 254 Hz manda; os de 197 e 132 Hz (14 e 20 dB abaixo) somem nos primeiros ~40 ms; 358 e 427 (~22
 * abaixo) e um resto em ~650 Hz ficam mais. O som cresce em ~4 ms, fica cheio ate ~60 ms e e cortado (-11 dB aos
 * 100 ms). O ataque tem um clique de ruido agudo que cai em ~4 ms, e um chiado de 1 a 8 kHz, ~25 dB abaixo, dura o
 * toque inteiro */
#define NTUM 6
static const float TUM_HZ[NTUM] = {254.0f, 197.0f, 132.0f, 427.0f, 358.0f, 650.0f};
static const float TUM_G[NTUM] = {1.0f, 0.45f, 0.22f, 0.14f, 0.12f, 0.05f};
static const float TUM_S[NTUM] = {0.20f, 0.016f, 0.016f, 0.050f, 0.050f, 0.10f};
static rotor_t tum_m[NTUM];
static struct {
    float rampa, sobe_r, corte, cai_corte, clique, cai_c, chiado, cai_ch, lp, hp;
    uint32_t vivo;
} tum;

/* ------------------------------------------------------------ tambor agudo ---
 * medido: sete modos, 645 Hz o mais forte, 987 (-4 dB), 860 (-7), 402 (-6), 747 (-11), 1219 (-13) e 318 (-15), e um
 * baque grave, ~20 dB abaixo, em volta de 150 Hz. Os agudos calam em 10 a 30 ms, o de 645 em ~30 ms, os graves em 45 a
 * 60. O estalo e ruido de 1,5 a 6 kHz, que cai 1/e em ~4 ms e deixa um resto ~8 dB abaixo por ~50 ms */
#define NTA 8
static const float TA_HZ[NTA] = {645.0f, 987.0f, 860.0f, 402.0f, 747.0f, 1219.0f, 318.0f, 150.0f};
static const float TA_G[NTA] = {1.0f, 0.70f, 0.50f, 0.42f, 0.36f, 0.30f, 0.16f, 0.03f};
static const float TA_S[NTA] = {0.045f, 0.028f, 0.022f, 0.060f, 0.010f, 0.035f, 0.045f, 0.030f};
static rotor_t ta_m[NTA];
static struct {
    float rampa, sobe_r, corte, cai_corte, rap, lento, cai_rap, cai_lento, b1, b2, b3, b4;
    uint32_t vivo;
} ta;

/* ------------------------------------------------------------------ palma ---
 * medida: ruido de 1,2 a 10 kHz, mais forte entre 3 e 5 kHz. Sobe em ~17 ms por rajadas, cai 9 dB em ~30 ms e fica num
 * resto que vai ate ~150 ms e some em ~50 ms (o resto e mais escuro: pico em 3 kHz) */
#define NPAL_RAJ 3
static struct {
    float raj, cai_raj, corpo, cai_corpo, resto, cai_resto, a1, a2, a3, a4, b1, b2;
    uint32_t t, segura, ativa;
} pal;
static const uint32_t PAL_RAJ_MS[NPAL_RAJ] = {0, 6, 12};
static const float PAL_RAJ_G[NPAL_RAJ] = {0.45f, 0.65f, 1.0f};
static float pal_f;

static float vol[4];                     /* 808, tambor grave, tambor agudo, palma: alisados */
static float lp_s[2], lp_t[2];           /* o passa-baixas da saida: a base nao tem quase nada acima de ~12 kHz */

void funk_silencia(void)
{
    uint32_t i;
    g808.amp = g808.alvo = g808.desce = 0.0f;
    g808.segura = 0;
    for (i = 0; i < NTUM; i++)
        tum_m[i].x = tum_m[i].y = 0.0f;
    tum.rampa = 1.0f;
    tum.corte = 0.0f;
    tum.clique = tum.chiado = tum.lp = tum.hp = 0.0f;
    tum.vivo = 0;
    for (i = 0; i < NTA; i++)
        ta_m[i].x = ta_m[i].y = 0.0f;
    ta.rampa = 1.0f;
    ta.corte = 0.0f;
    ta.rap = ta.lento = ta.b1 = ta.b2 = ta.b3 = ta.b4 = 0.0f;
    ta.vivo = 0;
    pal.raj = pal.corpo = pal.resto = 0.0f;
    pal.a1 = pal.a2 = pal.a3 = pal.a4 = pal.b1 = pal.b2 = 0.0f;
    pal.ativa = 0;
    lp_s[0] = lp_s[1] = lp_t[0] = lp_t[1] = 0.0f;
}

void funk_inicia(void)
{
    uint32_t i;
    for (i = 0; i < NARTS; i++)
        g808.cai_art[i] = cai(G808_DESCE[i]);
    g808.solta_art[ART_ABERTO] = cai(0.70f);
    g808.solta_art[ART_ABAFADO] = cai(0.025f);
    g808.ataque = sobe(0.006f);
    g808.cai_d = g808.cai_art[0];
    g808.solta = g808.solta_art[0];
    g808.hz = G808_HZ[0];
    for (i = 0; i < NTUM; i++)
        rotor_hz(&tum_m[i], TUM_HZ[i], TUM_S[i]);
    tum.sobe_r = sobe(0.004f);
    tum.cai_corte = cai(0.014f);
    tum.cai_c = cai(0.003f);
    tum.cai_ch = cai(0.060f);
    for (i = 0; i < NTA; i++)
        rotor_hz(&ta_m[i], TA_HZ[i], TA_S[i]);
    ta.sobe_r = sobe(0.0008f);
    ta.cai_corte = cai(0.012f);
    ta.cai_rap = cai(0.004f);
    ta.cai_lento = cai(0.050f);
    pal.cai_raj = cai(0.0025f);
    pal.cai_corpo = cai(0.020f);
    pal.cai_resto = cai(0.050f);
    for (i = 0; i < 4u; i++)
        vol[i] = 1.0f;
    funk_silencia();
}

int funk_toca(uint32_t voz, uint32_t art, float f)
{
    uint32_t i;
    if (art >= NARTS)
        art = ART_ABERTO;
    switch (voz) {
    case VOZ_808:
        if (g808.amp < 0.001f)
            g808.fase = 0.0f;
        g808.alvo = f * G808_G[art];
        g808.hz = G808_HZ[art];
        g808.desce = 1.0f;
        g808.cai_d = g808.cai_art[art];
        g808.solta = g808.solta_art[art];
        g808.segura = (uint32_t)(G808_SEGURA[art] * TAXA);
        return 1;
    case VOZ_TUM:
        for (i = 0; i < NTUM; i++) {
            if (tum.corte < 0.01f)       /* o anterior ja foi cortado: e uma amostra nova, nao a pele que ainda vibra */
                tum_m[i].x = tum_m[i].y = 0.0f;
            tum_m[i].x += f * TUM_G[i];
        }
        tum.rampa = 0.0f;
        tum.corte = 1.0f;
        tum.clique = fm_maxf(f, tum.clique);
        tum.chiado = fm_maxf(f, tum.chiado);
        tum.vivo = (uint32_t)((art == ART_ABAFADO ? 0.035f : 0.075f) * TAXA);
        return 1;
    case VOZ_TA:
        for (i = 0; i < NTA; i++) {
            if (ta.corte < 0.01f)
                ta_m[i].x = ta_m[i].y = 0.0f;
            ta_m[i].x += f * TA_G[i];
        }
        ta.rampa = 0.0f;
        ta.corte = 1.0f;
        ta.rap = fm_maxf(f, ta.rap);
        ta.lento = fm_maxf(0.45f * f, ta.lento);
        ta.vivo = (uint32_t)((art == ART_ABAFADO ? 0.030f : 0.090f) * TAXA);
        return 1;
    case VOZ_PALMA:
        pal_f = f;
        pal.t = 0;
        pal.ativa = 1;
        pal.segura = (uint32_t)((art == ART_ABAFADO ? 0.020f : 0.135f) * TAXA);
        return 1;
    default:
        return 0;
    }
}

void funk_render(float *l, float *r, uint32_t n, const float *vol_alvo)
{
    static const uint8_t VOZ[4] = {VOZ_808, VOZ_TUM, VOZ_TA, VOZ_PALMA};
    uint32_t i, k;
    int grave = g808.alvo > 1e-5f || g808.amp > 1e-5f, tambor = tum.corte > 1e-5f || tum.clique + tum.chiado > 1e-5f,
        agudo = ta.corte > 1e-5f || ta.rap + ta.lento > 1e-5f, palma = pal.ativa || pal.raj + pal.corpo + pal.resto > 1e-5f;
    if (!(grave | tambor | agudo | palma)) {                 /* parado: nao gasta nada */
        for (k = 0; k < 4u; k++)
            vol[k] = vol_alvo[VOZ[k]];
        return;
    }
    for (i = 0; i < n; i++) {
        float s = 0.0f, t = 0.0f, w = ruido();
        for (k = 0; k < 4u; k++)
            vol[k] += (vol_alvo[VOZ[k]] - vol[k]) * 0.004f;
        if (grave) {
            if (g808.segura)
                g808.segura--;
            else
                g808.alvo *= g808.solta;
            g808.amp += (g808.alvo - g808.amp) * g808.ataque;
            g808.desce *= g808.cai_d;
            g808.fase += (g808.hz + G808_EXCESSO * g808.desce) * (1.0f / TAXA);
            if (g808.fase >= 1.0f)
                g808.fase -= 1.0f;
            {
                float f1 = g808.fase, o = fm_sin_turns(f1) + G808_H2 * fm_sin_turns(2.0f * f1) + G808_H3 * fm_sin_turns(3.0f * f1)
                    + G808_H4 * fm_sin_turns(4.0f * f1) + G808_H5 * fm_sin_turns(5.0f * f1);
                s += vol[0] * G808_NIVEL * satura(0.62f * g808.amp * o);
            }
        }
        if (tambor) {
            float c = 0.0f, h;
            if (tum.vivo)
                tum.vivo--;
            else
                tum.corte *= tum.cai_corte;
            for (k = 0; k < NTUM; k++)
                c += rotor(&tum_m[k]);
            tum.rampa += (1.0f - tum.rampa) * tum.sobe_r;
            tum.clique *= tum.cai_c;
            tum.chiado *= tum.cai_ch;
            tum.lp += (w - tum.lp) * 0.16f;                  /* o clique e o chiado: ruido sem os graves, ~1 a 8 kHz */
            h = w - tum.lp;
            tum.hp += (h - tum.hp) * 0.55f;
            s += vol[1] * TUM_NIVEL * tum.corte * (satura(0.7f * c * tum.rampa) + (0.5f * tum.clique + 0.30f * tum.chiado) * tum.hp);
        }
        if (agudo) {
            float c = 0.0f, h;
            if (ta.vivo)
                ta.vivo--;
            else
                ta.corte *= ta.cai_corte;
            for (k = 0; k < NTA; k++)
                c += rotor(&ta_m[k]);
            ta.rampa += (1.0f - ta.rampa) * ta.sobe_r;
            ta.rap *= ta.cai_rap;
            ta.lento *= ta.cai_lento;
            /* o estalo: dois passa-bandas de dois polos em ~2,2 kHz, em cascata */
            ta.b1 += 0.31f * ta.b2;
            ta.b2 += 0.31f * (w - ta.b1 - 1.0f * ta.b2);
            ta.b3 += 0.31f * ta.b4;
            ta.b4 += 0.31f * (ta.b2 - ta.b3 - 1.0f * ta.b4);
            h = 2.0f * ta.b4;
            s += vol[2] * TA_NIVEL * ta.corte * (satura(0.30f * c * ta.rampa) + 0.26f * (ta.rap + ta.lento) * h);
        }
        if (palma) {
            float h, e;
            if (pal.ativa) {
                uint32_t ms = pal.t / 44u;   /* ~ms */
                for (k = 0; k < NPAL_RAJ; k++)
                    if (pal.t == PAL_RAJ_MS[k] * 44u)
                        pal.raj = fm_maxf(pal.raj, pal_f * PAL_RAJ_G[k]);
                if (pal.t == PAL_RAJ_MS[NPAL_RAJ - 1] * 44u) {
                    pal.corpo = pal_f * 0.85f;
                    pal.resto = pal_f * 0.30f;
                }
                if (ms > PAL_RAJ_MS[NPAL_RAJ - 1] && pal.segura)
                    pal.segura--;
                if (!pal.segura)
                    pal.ativa = 0;
                pal.t++;
            } else
                pal.resto *= pal.cai_resto;
            pal.raj *= pal.cai_raj;
            pal.corpo *= pal.cai_corpo;
            /* ruido sem os graves (dois passa-altas em ~800 Hz) e sem o mais agudo (dois passa-baixas em ~5 kHz) */
            pal.a1 += (w - pal.a1) * 0.11f;
            h = w - pal.a1;
            pal.a2 += (h - pal.a2) * 0.11f;
            h -= pal.a2;
            pal.a3 += (h - pal.a3) * 0.50f;
            pal.a4 += (pal.a3 - pal.a4) * 0.60f;
            /* o resto, mais escuro: um passa-banda em ~2,4 kHz */
            pal.b1 += 0.34f * pal.b2;
            pal.b2 += 0.34f * (pal.a4 - pal.b1 - 0.9f * pal.b2);
            e = pal.raj + pal.corpo;
            t += vol[3] * PAL_NIVEL * (1.6f * e * pal.a4 + 2.0f * pal.resto * pal.b2);
        }
        /* dois polos em ~13 kHz. O 808 passa por eles sem perda */
        lp_s[0] += (s - lp_s[0]) * 0.85f;
        lp_s[1] += (lp_s[0] - lp_s[1]) * 0.85f;
        lp_t[0] += (t - lp_t[0]) * 0.85f;
        lp_t[1] += (lp_t[0] - lp_t[1]) * 0.85f;
        l[i] += lp_s[1] * 0.91f + lp_t[1] * 1.05f;   /* a palma um pouco a direita */
        r[i] += lp_s[1] * 0.91f + lp_t[1] * 1.30f;
    }
    for (k = 0; k < NTUM; k++)
        rotor_flush(&tum_m[k]);
    for (k = 0; k < NTA; k++)
        rotor_flush(&ta_m[k]);
    g808.alvo = fm_flush(g808.alvo);
    g808.amp = fm_flush(g808.amp);
    g808.desce = fm_flush(g808.desce);
    tum.corte = fm_flush(tum.corte);
    tum.clique = fm_flush(tum.clique);
    tum.chiado = fm_flush(tum.chiado);
    tum.lp = fm_flush(tum.lp);
    tum.hp = fm_flush(tum.hp);
    ta.corte = fm_flush(ta.corte);
    ta.rap = fm_flush(ta.rap);
    ta.lento = fm_flush(ta.lento);
    ta.b1 = fm_flush(ta.b1);
    ta.b2 = fm_flush(ta.b2);
    ta.b3 = fm_flush(ta.b3);
    ta.b4 = fm_flush(ta.b4);
    pal.raj = fm_flush(pal.raj);
    pal.corpo = fm_flush(pal.corpo);
    pal.resto = fm_flush(pal.resto);
    pal.a1 = fm_flush(pal.a1);
    pal.a2 = fm_flush(pal.a2);
    pal.a3 = fm_flush(pal.a3);
    pal.a4 = fm_flush(pal.a4);
    for (k = 0; k < 2u; k++) {
        lp_s[k] = fm_flush(lp_s[k]);
        lp_t[k] = fm_flush(lp_t[k]);
    }
    pal.b1 = fm_flush(pal.b1);
    pal.b2 = fm_flush(pal.b2);
}
