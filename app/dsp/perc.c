/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: zabumba (maceta e bacalhau) e triangulo por sintese. Sem libm (fastmath.h), so float.
 *
 * Nenhum toque zera um oscilador que esta soando: a energia nova soma a que havia e o ataque e alisado, entao um
 * toque sobre outro nao estala. */
#include "fastmath.h"
#include "ritmo.h"
#include "perc.h"

static float cai(float seg) { return fm_expf(-1.0f / (seg * TAXA)); }   /* fator por amostra: 1/e em seg */

static uint32_t semente = 0x2F6E2B1u;
static inline float ruido(void)          /* branco, -1..1 */
{
    semente ^= semente << 13;
    semente ^= semente >> 17;
    semente ^= semente << 5;
    return (float)(int32_t)semente * (1.0f / 2147483648.0f);
}

/* ---------------------------------------------------------------- maceta ---
 * a pele grave: um seno que cai de afinacao, um segundo modo (o que o alto-falante pequeno do FM-1 consegue
 * reproduzir) e o baque da baqueta, ruido filtrado */
static struct {
    float fase, fase2, env, amp, queda, env_q, baque, lp, inc, cai_q, cai_b;
} mac;

static void maceta_toca(uint32_t art, float f)
{
    if (mac.amp < 0.001f)
        mac.fase = mac.fase2 = 0.0f;
    mac.env = f;
    mac.queda = art == ART_ABERTO ? cai(0.26f) : cai(0.075f);
    mac.inc = (art == ART_ABERTO ? 62.0f : 70.0f) / TAXA;
    mac.env_q = 0.6f + 0.5f * f;         /* mais forte, a pele estica mais */
    mac.baque = f * (art == ART_ABERTO ? 0.7f : 1.0f);
}

/* -------------------------------------------------------------- bacalhau ---
 * a vareta na pele de baixo, seca e aberta, como um tiro: o estalo (ruido de banda larga, ~2 ms), o estouro (ruido
 * numa faixa larga, ~10 ms) e um soco que despenca de afinacao. Nada fica soando: nao ha modo de pele */
typedef struct { float x, y, c, s, r; } modo_t;      /* um rotor amortecido: y e a saida */
static struct {
    float estalo, env, soco, queda, cai_e, cai_s, cai_f;   /* os tres envelopes e as suas quedas */
    float lo, bp, ant, fase, desce;
} bac;

/* ------------------------------------------------------------- triangulo ---
 * seis modos desafinados entre si; abafar e encurtar o decaimento, e corta o que soava */
#define NTRI 6
static modo_t tri[NTRI];
static const float TRI_HZ[NTRI] = {2130.0f, 3590.0f, 5240.0f, 6870.0f, 9130.0f, 11650.0f};
static const float TRI_G[NTRI] = {0.34f, 0.42f, 1.0f, 0.72f, 0.5f, 0.28f};
static const float TRI_S[NTRI] = {0.52f, 0.46f, 0.40f, 0.30f, 0.20f, 0.13f};   /* aberto: 1/e, segundos */
static float tri_r[NARTS][NTRI];

static void modo_hz(modo_t *m, float hz)
{
    m->c = fm_cosf(FM_TWO_PI * hz / TAXA);
    m->s = fm_sinf(FM_TWO_PI * hz / TAXA);
}

static inline float modo(modo_t *m)
{
    float x = (m->x * m->c - m->y * m->s) * m->r;
    m->y = (m->x * m->s + m->y * m->c) * m->r;
    m->x = x;
    return m->y;
}

void perc_silencia(void)
{
    uint32_t i;
    mac.env = mac.amp = mac.baque = mac.lp = mac.env_q = 0.0f;
    bac.estalo = bac.env = bac.soco = bac.lo = bac.bp = bac.ant = bac.fase = bac.desce = 0.0f;
    for (i = 0; i < NTRI; i++)
        tri[i].x = tri[i].y = 0.0f;
}

void perc_inicia(void)
{
    uint32_t i;
    mac.cai_q = cai(0.022f);
    mac.cai_b = cai(0.006f);
    mac.queda = cai(0.1f);
    bac.queda = cai(0.010f);
    bac.cai_e = cai(0.0022f);
    bac.cai_s = cai(0.008f);
    bac.cai_f = cai(0.004f);
    for (i = 0; i < NTRI; i++) {
        modo_hz(&tri[i], TRI_HZ[i]);
        tri_r[ART_ABERTO][i] = cai(TRI_S[i]);
        tri_r[ART_ABAFADO][i] = cai(0.022f);
    }
    perc_silencia();
}

void perc_toca(uint32_t voz, uint32_t art, float f)
{
    uint32_t i;
    if (art >= NARTS)
        art = ART_ABERTO;
    f *= 0.35f + 0.65f * f;              /* a dinamica do couro: os toques fracos somem mais depressa */
    switch (voz) {
    case VOZ_MACETA:
        maceta_toca(art, f);
        break;
    case VOZ_BACALHAU:
        bac.env = f;
        bac.estalo = art == ART_ABERTO ? f : 0.5f * f;
        bac.soco = art == ART_ABERTO ? f : 0.4f * f;
        bac.queda = art == ART_ABERTO ? cai(0.010f) : cai(0.004f);
        if (bac.desce < 0.05f)
            bac.fase = 0.0f;
        bac.desce = 1.0f;
        break;
    case VOZ_TRIANGULO:
        for (i = 0; i < NTRI; i++) {
            tri[i].r = tri_r[art][i];
            tri[i].x += f * TRI_G[i];
        }
        break;
    default:
        break;
    }
}

void perc_render(float *l, float *r, uint32_t n)
{
    uint32_t i, k;
    for (i = 0; i < n; i++) {
        float s, t = 0.0f, w = ruido();
        if (mac.env > 1e-5f || mac.amp > 1e-5f) {
            mac.env *= mac.queda;
            mac.env_q *= mac.cai_q;
            mac.baque *= mac.cai_b;
            mac.amp += (mac.env - mac.amp) * 0.04f;                  /* ~0,6 ms de ataque */
            mac.lp += (w * mac.baque - mac.lp) * 0.16f;
            mac.fase += mac.inc * (1.0f + mac.env_q);
            mac.fase2 += mac.inc * (1.0f + mac.env_q) * 2.14f;
            if (mac.fase >= 1.0f)
                mac.fase -= 1.0f;
            if (mac.fase2 >= 1.0f)
                mac.fase2 -= 1.0f;
            s = mac.amp * (0.80f * fm_sin_turns(mac.fase) + 0.30f * mac.amp * fm_sin_turns(mac.fase2)) + 0.9f * mac.lp;
        } else {
            s = 0.0f;
        }
        if (bac.env > 1e-5f || bac.soco > 1e-5f) {
            float b;
            bac.lo += 0.30f * bac.bp;                                /* a faixa do estouro: larga, em ~2,1 kHz */
            bac.bp += 0.30f * (w * bac.env - bac.lo - 1.5f * bac.bp);
            b = 2.1f * bac.bp + 0.9f * bac.estalo * (w - 0.6f * bac.ant);   /* o estalo, sem os graves */
            bac.ant = w;
            bac.fase += (230.0f + 900.0f * bac.desce) / TAXA;
            if (bac.fase >= 1.0f)
                bac.fase -= 1.0f;
            b += 0.75f * bac.soco * fm_sin_turns(bac.fase);
            b = fm_clampf(b * 1.5f, -1.5f, 1.5f);                    /* saturado: denso, sem pico solto */
            s += 0.80f * (b - b * b * b * (4.0f / 27.0f));
            bac.env *= bac.queda;
            bac.estalo *= bac.cai_e;
            bac.soco *= bac.cai_s;
            bac.desce *= bac.cai_f;
        }
        for (k = 0; k < NTRI; k++)
            t += modo(&tri[k]);
        t *= 0.105f;
        l[i] += s * 0.72f + t * 0.80f;                               /* o triangulo um pouco a direita */
        r[i] += s * 0.72f + t * 1.10f;
    }
    /* os restos inaudiveis viram zero: nada de denormais */
    bac.estalo = fm_flush(bac.estalo);
    bac.desce = fm_flush(bac.desce);
    bac.lo = fm_flush(bac.lo);
    bac.bp = fm_flush(bac.bp);
    mac.lp = fm_flush(mac.lp);
    for (k = 0; k < NTRI; k++) {
        tri[k].x = fm_flush(tri[k].x);
        tri[k].y = fm_flush(tri[k].y);
    }
}
