/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: zabumba (maceta e bacalhau), triangulo, agogo, alfaia, caixa, gongue, agbe, surdo e pandeiro por sintese; a bateria
 * eletronica do piseiro fica em eletro.c, e os instrumentos do funk em funk.c. Sem libm (fastmath.h), so float.
 *
 * Nenhum toque zera um oscilador que esta soando: a energia nova soma a que havia e o ataque e alisado, entao um
 * toque sobre outro nao estala. */
#include "fastmath.h"
#include "ritmo.h"
#include "perc.h"
#include "eletro.h"
#include "funk.h"

/* o volume de cada um na mistura do maracatu: a alfaia manda */
#define CXA_NIVEL 0.27f
#define GON_NIVEL 0.062f
#define AGB_NIVEL 0.20f
/* e no do frevo, em volta da mesma caixa */
#define SUR_NIVEL 0.80f
#define PAN_NIVEL 0.20f

static float cai(float seg) { return fm_expf(-1.0f / (seg * TAXA)); }   /* fator por amostra: 1/e em seg */

static float vol[NVOZES], vol_alvo[NVOZES];
void perc_volume(uint32_t voz, float g) { if (voz < NVOZES) vol_alvo[voz] = g; }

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
#define TRI_NIVEL 0.0105f                 /* o volume do triangulo na mistura: abaixo da zabumba, de 16 a 20 dB (A) */
static modo_t tri[NTRI];
static const float TRI_HZ[NTRI] = {2130.0f, 3590.0f, 5240.0f, 6870.0f, 9130.0f, 11650.0f};
static const float TRI_G[NTRI] = {0.34f, 0.42f, 1.0f, 0.72f, 0.5f, 0.28f};
static const float TRI_S[NTRI] = {0.52f, 0.46f, 0.40f, 0.30f, 0.20f, 0.13f};   /* aberto: 1/e, segundos */
static float tri_r[NARTS][NTRI];

/* ----------------------------------------------------------------- agogo ---
 * o agogo de plastico, com o clique de um metronomo: dois tons, grave e agudo, de quatro modos que calam em poucos
 * milissegundos, e o estalo seco da vareta, ruido agudo de meio milissegundo. Baixo na mistura, abaixo do triangulo.
 * A CONFERIR DE OUVIDO: os numeros sao de partida */
#define NAGO 4
#define AGO_NIVEL 0.0667f                /* pedido bem baixo, depois subido 4 dB e mais 10 dB (2026-12-18) */
static modo_t ago[NARTS][NAGO];
static const float AGO_HZ[NARTS][NAGO] = {{935.0f, 2065.0f, 3390.0f, 4775.0f}, {1320.0f, 2915.0f, 4775.0f, 6730.0f}};
static const float AGO_G[NAGO] = {1.0f, 0.50f, 0.25f, 0.12f};
static const float AGO_S[NAGO] = {0.020f, 0.011f, 0.006f, 0.004f};
static struct {
    uint32_t vivo;                       /* amostras ate calar */
    float clique, cai_c, lp;
} agg;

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

/* ---------------------------------------------------------------- alfaia ---
 * o tambor grande de corda: mais fundo e mais longo que a maceta, tres modos de pele, e a baqueta grossa de madeira */
static struct {
    float fase[3], env, amp, env2, queda, queda2, estica, cai_e, baque, cai_b, lp, inc;
} alf;

/* ----------------------------------------------------------------- caixa ---
 * a pele curta e a esteira, ruido sem graves que dura mais no acento */
static struct {
    float fase, pele, cai_p, esteira, cai_e, lp, lp2, ant;
} cxa;

/* ---------------------------------------------------------------- gongue ---
 * uma campana de ferro tocada em dois lugares, grave e agudo: cinco modos para cada um */
#define NGON 5
static modo_t gon[NARTS][NGON];
static const float GON_HZ[NARTS][NGON] = {{452.0f, 1068.0f, 1795.0f, 2710.0f, 3890.0f}, {668.0f, 1530.0f, 2490.0f, 3620.0f, 4870.0f}};
static const float GON_G[NGON] = {1.0f, 0.55f, 0.38f, 0.22f, 0.12f};
static const float GON_S[NGON] = {0.17f, 0.12f, 0.075f, 0.045f, 0.030f};
static uint32_t gon_vivo;                /* amostras ate calar: parado, nao gasta nada */

/* ------------------------------------------------------------------ agbe ---
 * a cabaca com a rede de contas: um chiado agudo que sobe e desce macio, e no toque forte um pouco da cabaca */
static struct {
    float alvo, env, cai, lp, lp2, fase, oco, cai_o;
} agb;

/* ----------------------------------------------------------------- surdo ---
 * o tambor de marcha, com a maceta de feltro: dois modos de pele que quase nao caem de afinacao, e nada de madeira.
 * Abafado, a mao segura a pele */
static struct {
    float fase, fase2, env, amp, env2, queda, queda2, estica, cai_e, inc;
} sur;

/* -------------------------------------------------------------- pandeiro ---
 * as platinelas, ruido agudo por tres modos metalicos, e no toque aberto o couro, curto */
#define NPAN 3
static modo_t pan[NPAN];
static const float PAN_HZ[NPAN] = {4650.0f, 6900.0f, 9400.0f};
static struct {
    float alvo, env, cai, couro, cai_c, fase, lp;
} pnd;

void perc_silencia(void)
{
    uint32_t i, k;
    alf.env = alf.amp = alf.env2 = alf.estica = alf.baque = alf.lp = 0.0f;
    cxa.pele = cxa.esteira = cxa.lp = cxa.lp2 = cxa.ant = 0.0f;
    agb.alvo = agb.env = agb.lp = agb.lp2 = agb.oco = 0.0f;
    gon_vivo = 0;
    agg.vivo = 0;
    agg.clique = agg.lp = 0.0f;
    for (i = 0; i < NARTS; i++)
        for (k = 0; k < NAGO; k++)
            ago[i][k].x = ago[i][k].y = 0.0f;
    sur.env = sur.amp = sur.env2 = sur.estica = 0.0f;
    pnd.alvo = pnd.env = pnd.couro = pnd.lp = 0.0f;
    for (i = 0; i < NPAN; i++)
        pan[i].x = pan[i].y = 0.0f;
    for (i = 0; i < NARTS; i++)
        for (k = 0; k < NGON; k++)
            gon[i][k].x = gon[i][k].y = 0.0f;
    eletro_silencia();
    funk_silencia();
    mac.env = mac.amp = mac.baque = mac.lp = mac.env_q = 0.0f;
    bac.estalo = bac.env = bac.soco = bac.lo = bac.bp = bac.ant = bac.fase = bac.desce = 0.0f;
    for (i = 0; i < NTRI; i++)
        tri[i].x = tri[i].y = 0.0f;
}

void perc_inicia(void)
{
    uint32_t i, k;
    alf.cai_e = cai(0.030f);
    alf.cai_b = cai(0.005f);
    alf.queda = alf.queda2 = cai(0.1f);
    cxa.cai_p = cai(0.035f);
    cxa.cai_e = cai(0.05f);
    agb.cai = cai(0.03f);
    agb.cai_o = cai(0.030f);
    sur.queda = sur.queda2 = cai(0.1f);
    sur.cai_e = cai(0.025f);
    pnd.cai = cai(0.04f);
    pnd.cai_c = cai(0.045f);
    eletro_inicia();
    funk_inicia();
    for (i = 0; i < NPAN; i++) {
        modo_hz(&pan[i], PAN_HZ[i]);
        pan[i].r = cai(0.0012f);         /* largo: um chocalho de metal, nao um sino */
    }
    for (i = 0; i < NARTS; i++)
        for (k = 0; k < NGON; k++) {
            modo_hz(&gon[i][k], GON_HZ[i][k]);
            gon[i][k].r = cai(GON_S[k] * (i == ART_ABERTO ? 1.0f : 0.75f));
        }
    for (i = 0; i < NARTS; i++)
        for (k = 0; k < NAGO; k++) {
            modo_hz(&ago[i][k], AGO_HZ[i][k]);
            ago[i][k].r = cai(AGO_S[k] * (i == ART_ABERTO ? 1.0f : 0.8f));   /* o agudo, menor, soa menos */
        }
    agg.cai_c = cai(0.0005f);
    for (i = 0; i < NVOZES; i++)
        vol[i] = vol_alvo[i] = 1.0f;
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
    f *= 0.35f + 0.65f * f;              /* a dinamica do couro: os toques fracos somem mais depressa */
    if (eletro_toca(voz, art, f))        /* o tom usa a articulacao como altura: vai antes de limita-la */
        return;
    if (funk_toca(voz, art, f))
        return;
    if (art >= NARTS)
        art = ART_ABERTO;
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
    case VOZ_ALFAIA:
        if (alf.amp < 0.001f)
            alf.fase[0] = alf.fase[1] = alf.fase[2] = 0.0f;
        alf.env = fm_maxf(f, 0.5f * alf.env);
        alf.env2 = f;
        alf.queda = art == ART_ABERTO ? cai(0.34f) : cai(0.15f);
        alf.queda2 = art == ART_ABERTO ? cai(0.085f) : cai(0.050f);
        alf.inc = (art == ART_ABERTO ? 70.0f : 77.0f) / TAXA;
        alf.estica = 0.25f + 0.40f * f;
        alf.baque = f;
        break;
    case VOZ_CAIXA:
        if (cxa.pele < 0.001f)
            cxa.fase = 0.0f;
        cxa.pele = f;
        cxa.esteira = fm_maxf(f, cxa.esteira);
        cxa.cai_e = art == ART_ABERTO ? cai(0.060f) : cai(0.032f);
        break;
    case VOZ_GONGUE:
        for (i = 0; i < NGON; i++)
            gon[art][i].x += f * GON_G[i];
        gon_vivo = (uint32_t)(2.0f * TAXA);
        break;
    case VOZ_AGOGO:
        for (i = 0; i < NAGO; i++)
            ago[art][i].x += f * AGO_G[i];
        agg.clique = fm_maxf(f, agg.clique);
        agg.vivo = (uint32_t)(0.2f * TAXA);
        break;
    case VOZ_AGBE:
        agb.alvo = f;
        agb.cai = art == ART_ABERTO ? cai(0.034f) : cai(0.020f);
        agb.oco = art == ART_ABERTO ? f : 0.0f;
        agb.fase = 0.0f;
        break;
    case VOZ_SURDO:
        if (sur.amp < 0.001f)
            sur.fase = sur.fase2 = 0.0f;
        sur.env = sur.env2 = f;
        sur.queda = art == ART_ABERTO ? cai(0.24f) : cai(0.060f);
        sur.queda2 = art == ART_ABERTO ? cai(0.090f) : cai(0.035f);
        sur.inc = (art == ART_ABERTO ? 78.0f : 84.0f) / TAXA;
        sur.estica = 0.10f + 0.15f * f;
        break;
    case VOZ_PANDEIRO:
        pnd.alvo = fm_maxf(f, pnd.alvo);
        pnd.cai = art == ART_ABERTO ? cai(0.045f) : cai(0.030f);
        if (art == ART_ABERTO) {
            if (pnd.couro < 0.001f)
                pnd.fase = 0.0f;
            pnd.couro = f;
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
        for (k = 0; k < NVOZES; k++)
            vol[k] += (vol_alvo[k] - vol[k]) * 0.004f;               /* ~5 ms: girar o volume nao estala */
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
            s *= vol[VOZ_MACETA];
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
            s += vol[VOZ_BACALHAU] * 0.80f * (b - b * b * b * (4.0f / 27.0f));
            bac.env *= bac.queda;
            bac.estalo *= bac.cai_e;
            bac.soco *= bac.cai_s;
            bac.desce *= bac.cai_f;
        }
        for (k = 0; k < NTRI; k++)
            t += modo(&tri[k]);
        t *= TRI_NIVEL * vol[VOZ_TRIANGULO];
        if (alf.env > 1e-5f || alf.amp > 1e-5f) {
            float p = alf.inc * (1.0f + alf.estica);
            alf.env *= alf.queda;
            alf.env2 *= alf.queda2;
            alf.estica *= alf.cai_e;
            alf.baque *= alf.cai_b;
            alf.amp += (alf.env - alf.amp) * 0.05f;
            alf.lp += (w * alf.baque - alf.lp) * 0.30f;              /* a madeira: mais clara que a maceta */
            for (k = 0; k < 3u; k++) {
                static const float M[3] = {1.0f, 1.59f, 2.30f};
                alf.fase[k] += p * M[k];
                if (alf.fase[k] >= 1.0f)
                    alf.fase[k] -= 1.0f;
            }
            s += vol[VOZ_ALFAIA] * (0.68f * alf.amp * fm_sin_turns(alf.fase[0])
                 + alf.env2 * (0.29f * fm_sin_turns(alf.fase[1]) + 0.21f * fm_sin_turns(alf.fase[2])) + 0.75f * alf.lp);
        }
        if (cxa.esteira > 1e-5f || cxa.pele > 1e-5f) {
            float h;
            cxa.pele *= cxa.cai_p;
            cxa.esteira *= cxa.cai_e;
            cxa.fase += (205.0f + 120.0f * cxa.pele) / TAXA;
            if (cxa.fase >= 1.0f)
                cxa.fase -= 1.0f;
            cxa.lp += (w - cxa.lp) * 0.62f;                          /* de ~1,5 a ~7 kHz */
            cxa.lp2 += (cxa.lp - cxa.lp2) * 0.20f;
            h = cxa.lp - cxa.lp2;
            s += vol[VOZ_CAIXA] * CXA_NIVEL * (cxa.pele * (0.55f * fm_sin_turns(cxa.fase) + 0.25f * fm_sin_turns(2.0f * cxa.fase))
                 + cxa.esteira * h);
        }
        if (gon_vivo) {
            float g = 0.0f;
            gon_vivo--;
            for (k = 0; k < NGON; k++)
                g += modo(&gon[0][k]) + modo(&gon[1][k]);
            s += vol[VOZ_GONGUE] * GON_NIVEL * g;
        }
        if (agb.alvo > 1e-5f || agb.env > 1e-5f) {
            agb.alvo *= agb.cai;
            agb.env += (agb.alvo - agb.env) * 0.006f;                /* ~4 ms: as contas nao batem todas juntas */
            agb.oco *= agb.cai_o;
            agb.fase += 310.0f / TAXA;
            if (agb.fase >= 1.0f)
                agb.fase -= 1.0f;
            agb.lp += (w - agb.lp) * 0.45f;
            s += vol[VOZ_AGBE] * AGB_NIVEL * (agb.env * (w - agb.lp) + 0.16f * agb.oco * fm_sin_turns(agb.fase));
        }
        if (sur.env > 1e-5f || sur.amp > 1e-5f) {
            float p = sur.inc * (1.0f + sur.estica);
            sur.env *= sur.queda;
            sur.env2 *= sur.queda2;
            sur.estica *= sur.cai_e;
            sur.amp += (sur.env - sur.amp) * 0.018f;                 /* ~1,3 ms: o feltro */
            sur.fase += p;
            sur.fase2 += p * 1.59f;
            if (sur.fase >= 1.0f)
                sur.fase -= 1.0f;
            if (sur.fase2 >= 1.0f)
                sur.fase2 -= 1.0f;
            s += vol[VOZ_SURDO] * SUR_NIVEL * (sur.amp * fm_sin_turns(sur.fase)
                 + 0.45f * fm_minf(sur.amp, sur.env2) * fm_sin_turns(sur.fase2));
        }
        if (pnd.alvo > 1e-5f || pnd.env > 1e-5f) {
            float g = 0.0f, h;
            pnd.alvo *= pnd.cai;
            pnd.env += (pnd.alvo - pnd.env) * 0.020f;                /* ~1 ms */
            pnd.couro *= pnd.cai_c;
            pnd.fase += (215.0f + 70.0f * pnd.couro) / TAXA;
            if (pnd.fase >= 1.0f)
                pnd.fase -= 1.0f;
            pnd.lp += (w - pnd.lp) * 0.45f;
            h = (w - pnd.lp) * pnd.env;
            for (k = 0; k < NPAN; k++) {
                pan[k].x += 0.10f * h;
                g += modo(&pan[k]);
            }
            s += vol[VOZ_PANDEIRO] * PAN_NIVEL * (g + 0.25f * h + 0.80f * pnd.couro * fm_sin_turns(pnd.fase));
        }
        if (agg.vivo) {
            float g = 0.0f;
            agg.vivo--;
            for (k = 0; k < NAGO; k++)
                g += modo(&ago[0][k]) + modo(&ago[1][k]);
            agg.lp += (w - agg.lp) * 0.35f;
            agg.clique *= agg.cai_c;
            g = vol[VOZ_AGOGO] * AGO_NIVEL * (g + 0.8f * agg.clique * (w - agg.lp));   /* o estalo: so os agudos */
            l[i] += g * 0.95f;                                       /* o agogo um pouco a esquerda */
            r[i] += g * 0.65f;
        }
        l[i] += s * 0.72f + t * 0.80f;                               /* o triangulo um pouco a direita */
        r[i] += s * 0.72f + t * 1.10f;
    }
    eletro_render(l, r, n, vol_alvo);
    funk_render(l, r, n, vol_alvo);
    /* os restos inaudiveis viram zero: nada de denormais */
    bac.estalo = fm_flush(bac.estalo);
    bac.desce = fm_flush(bac.desce);
    bac.lo = fm_flush(bac.lo);
    bac.bp = fm_flush(bac.bp);
    mac.lp = fm_flush(mac.lp);
    alf.lp = fm_flush(alf.lp);
    alf.baque = fm_flush(alf.baque);
    alf.estica = fm_flush(alf.estica);
    alf.env2 = fm_flush(alf.env2);
    agb.oco = fm_flush(agb.oco);
    sur.env2 = fm_flush(sur.env2);
    sur.estica = fm_flush(sur.estica);
    pnd.couro = fm_flush(pnd.couro);
    for (k = 0; k < NPAN; k++) {
        pan[k].x = fm_flush(pan[k].x);
        pan[k].y = fm_flush(pan[k].y);
    }
    for (k = 0; k < NGON; k++) {
        gon[0][k].x = fm_flush(gon[0][k].x);
        gon[0][k].y = fm_flush(gon[0][k].y);
        gon[1][k].x = fm_flush(gon[1][k].x);
        gon[1][k].y = fm_flush(gon[1][k].y);
    }
    agg.clique = fm_flush(agg.clique);
    agg.lp = fm_flush(agg.lp);
    for (k = 0; k < NAGO; k++) {
        ago[0][k].x = fm_flush(ago[0][k].x);
        ago[0][k].y = fm_flush(ago[0][k].y);
        ago[1][k].x = fm_flush(ago[1][k].x);
        ago[1][k].y = fm_flush(ago[1][k].y);
    }
    for (k = 0; k < NTRI; k++) {
        tri[k].x = fm_flush(tri[k].x);
        tri[k].y = fm_flush(tri[k].y);
    }
}
