/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: sanfona e pifano, por FM de dois operadores (modulacao de fase). Sem libm, so float.
 *
 * Uma palheta e um par modulador (com realimentacao) e portadora na mesma altura: da a serie harmonica cheia e
 * aspera da palheta livre. Cada nota da sanfona tem duas, um pouco desafinadas entre si (a batida da musette). O
 * pifano e uma senoide com pouco segundo harmonico, sopro de ruido na altura da nota, e vibrato que entra depois. */
#include "fastmath.h"
#include "perc.h"                        /* TAXA */
#include "tom.h"

#define NACORDE 4u
#define NSOLO 6u
enum { V_BAIXO, V_ACORDE, V_SOLO = V_ACORDE + NACORDE, NV = V_SOLO + NSOLO };

typedef struct {
    float fase[2], inc[2], mod[2];       /* as duas palhetas (pifano: so a primeira) */
    float env, alvo, sobe, desce, brilho, forca;
    uint8_t nota, porta, instrumento;
    uint32_t idade;
} voz_t;
static voz_t vz[NV];
static uint32_t idade;
static float vol_ac, vol_ac_alvo;

static struct {                          /* o pifano e um so: a ultima nota manda, e soltar volta a anterior */
    uint8_t presa[8];
    uint32_t n;
    float inc, lfo, tempo, lo, bp, chiado;
} pif;

static uint32_t semente = 0x1B56C4E9u;
static inline float ruido(void)
{
    semente ^= semente << 13;
    semente ^= semente >> 17;
    semente ^= semente << 5;
    return (float)(int32_t)semente * (1.0f / 2147483648.0f);
}

static float por_amostra(uint32_t nota)  /* a fase por amostra, em voltas */
{
    return 440.0f / TAXA * fm_exp2f(((float)nota - 69.0f) * (1.0f / 12.0f));
}
static float tempo(float seg) { return 1.0f - fm_expf(-1.0f / (seg * TAXA)); }

static void afina(voz_t *v, uint32_t nota, float desafina, float segunda)
{
    float f = por_amostra(nota);
    v->nota = (uint8_t)nota;
    v->inc[0] = f * (1.0f - desafina);
    v->inc[1] = f * segunda * (1.0f + desafina);
    /* quanto mais aguda, menos harmonicos: nada passa da metade da taxa */
    v->brilho = fm_clampf(1.75f - ((float)nota - 48.0f) * 0.026f, 0.30f, 1.75f) * (0.65f + 0.35f * v->forca)
                * (1.0f / FM_TWO_PI);
}

static void ataca(voz_t *v, float forca, float nivel, float sobe, float desce)
{
    if (v->env < 1e-4f)
        v->fase[0] = v->fase[1] = v->mod[0] = v->mod[1] = 0.0f;
    v->forca = forca;
    v->alvo = nivel * (0.35f + 0.65f * forca);
    v->sobe = tempo(sobe);
    v->desce = tempo(desce);
    v->porta = 1;
    v->idade = ++idade;
}

void tom_baixo(uint32_t nota, float forca)
{
    ataca(&vz[V_BAIXO], forca, 0.30f, 0.006f, 0.030f);
    afina(&vz[V_BAIXO], nota, 0.0012f, 2.0f);                /* a segunda palheta uma oitava acima */
}
void tom_baixo_solta(void) { vz[V_BAIXO].porta = 0; }

void tom_acorde(const uint8_t *nota, uint32_t n, float forca)
{
    uint32_t i;
    for (i = 0; i < NACORDE; i++)
        if (i < n) {
            ataca(&vz[V_ACORDE + i], forca, 0.105f, 0.007f, 0.022f);
            afina(&vz[V_ACORDE + i], nota[i], 0.0018f, 1.0f);
        } else {
            vz[V_ACORDE + i].porta = 0;
        }
}
void tom_acorde_muda(const uint8_t *nota, uint32_t n)
{
    uint32_t i;
    float f = vz[V_ACORDE].forca;
    for (i = 0; i < NACORDE; i++) {
        voz_t *v = &vz[V_ACORDE + i];
        if (i >= n) {
            v->porta = 0;
        } else if (v->porta) {
            afina(v, nota[i], 0.0018f, 1.0f);
        } else {
            ataca(v, f, 0.105f, 0.007f, 0.022f);
            afina(v, nota[i], 0.0018f, 1.0f);
        }
    }
}
void tom_acorde_solta(void)
{
    uint32_t i;
    for (i = 0; i < NACORDE; i++)
        vz[V_ACORDE + i].porta = 0;
}

static voz_t *livre(void)                /* uma voz de solo: calada, senao a solta mais antiga, senao a mais antiga */
{
    voz_t *m = 0;
    uint32_t i;
    for (i = V_SOLO; i < NV; i++) {
        voz_t *v = &vz[i];
        if (!v->porta && v->env < 1e-4f)
            return v;
        if (!m || v->porta < m->porta || (v->porta == m->porta && v->idade < m->idade))
            m = v;
    }
    return m;
}

static voz_t *voz_pifano(void)
{
    uint32_t i;
    for (i = V_SOLO; i < NV; i++)
        if (vz[i].instrumento == SOLO_PIFANO && vz[i].env >= 1e-4f)
            return &vz[i];
    return 0;
}

void tom_solo_liga(uint32_t nota, float forca, uint32_t instrumento)
{
    voz_t *v;
    uint32_t i;
    if (instrumento == SOLO_PIFANO) {
        v = voz_pifano();
        if (!v || !v->porta) {           /* um sopro novo; ligada a outra nota, so a altura muda */
            if (!v)
                v = livre();
            if (v->env < 1e-4f)
                pif.inc = por_amostra(nota) * 0.97f;         /* a nota chega de baixo */
            pif.tempo = 0.0f;
            pif.chiado = 1.0f;
        }
        for (i = 0; i < pif.n; i++)
            if (pif.presa[i] == nota)
                break;
        if (i == pif.n && pif.n < sizeof pif.presa)
            pif.presa[pif.n++] = (uint8_t)nota;
        v->instrumento = SOLO_PIFANO;
        ataca(v, forca, 0.19f, 0.016f, 0.045f);
        v->nota = (uint8_t)nota;
        return;
    }
    v = 0;
    for (i = V_SOLO; i < NV && !v; i++)  /* a mesma nota de novo: a mesma voz */
        if (vz[i].nota == nota && vz[i].instrumento == SOLO_SANFONA && vz[i].env >= 1e-4f)
            v = &vz[i];
    if (!v)
        v = livre();
    v->instrumento = SOLO_SANFONA;
    ataca(v, forca, 0.25f, 0.012f, 0.045f);
    afina(v, nota, 0.0024f, 1.0f);
}

void tom_solo_desliga(uint32_t nota)
{
    uint32_t i, k;
    for (i = 0; i < pif.n; i++)
        if (pif.presa[i] == nota) {
            for (k = i + 1u; k < pif.n; k++)
                pif.presa[k - 1u] = pif.presa[k];
            pif.n--;
            break;
        }
    for (i = V_SOLO; i < NV; i++) {
        voz_t *v = &vz[i];
        if (!v->porta || v->nota != nota)
            continue;
        if (v->instrumento == SOLO_PIFANO && pif.n)
            v->nota = pif.presa[pif.n - 1u];
        else
            v->porta = 0;
    }
}

void tom_solo_solta(void)
{
    uint32_t i;
    pif.n = 0;
    for (i = V_SOLO; i < NV; i++)
        vz[i].porta = 0;
}

void tom_volume(float a) { vol_ac_alvo = a; }

void tom_silencia(void)
{
    uint32_t i;
    for (i = 0; i < NV; i++) {
        vz[i].env = 0.0f;
        vz[i].porta = 0;
        vz[i].instrumento = SOLO_SANFONA;
    }
    pif.n = 0;
    pif.lo = pif.bp = pif.chiado = 0.0f;
}
void tom_inicia(void) { tom_silencia(); }

uint32_t tom_soando(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NV; i++)
        n += vz[i].porta || vz[i].env >= 1e-4f;
    return n;
}

/* o seno das palhetas, fase em voltas (> -8): duas parabolas, erro ate 0,1 %. Num timbre de FM nao se ouve, e custa
 * menos da metade do de fastmath.h */
static inline float seno(float p)
{
    float x = p - (float)((int32_t)(p + 8.5f) - 8), y;       /* -0,5 .. 0,5 */
    y = x * (8.0f - 16.0f * fm_fabsf(x));
    return y * (0.775f + 0.225f * fm_fabsf(y));
}

static void palhetas(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const float alvo = v->porta ? v->alvo : 0.0f, k = v->porta ? v->sobe : v->desce, b = v->brilho;
    float e = v->env, p0 = v->fase[0], p1 = v->fase[1], m0 = v->mod[0], m1 = v->mod[1];
    uint32_t i;
    for (i = 0; i < n; i++) {
        float a, c;
        e += (alvo - e) * k;
        p0 += v->inc[0];
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += v->inc[1];
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        m0 = seno(p0 + 0.11f * m0);
        m1 = seno(p1 + 0.11f * m1);
        a = seno(p0 + b * m0) * e * g;
        c = seno(p1 + b * m1) * e * g;
        g += dg;
        l[i] += 0.62f * a + 0.38f * c;                       /* uma palheta de cada lado, sem exagero */
        r[i] += 0.38f * a + 0.62f * c;
    }
    v->env = e;
    v->fase[0] = p0;
    v->fase[1] = p1;
    v->mod[0] = m0;
    v->mod[1] = m1;
}

static void pifano(voz_t *v, float *l, float *r, uint32_t n)
{
    const float alvo = v->porta ? v->alvo : 0.0f, k = v->porta ? v->sobe : v->desce;
    float prof, meta, q;
    uint32_t i;
    pif.tempo += (float)n * (1.0f / TAXA);
    pif.lfo += (float)n * (5.3f / TAXA);
    pif.lfo -= fm_floorf(pif.lfo);
    prof = fm_clampf((pif.tempo - 0.25f) * 2.5f, 0.0f, 1.0f);
    meta = por_amostra(v->nota) * (1.0f + 0.0065f * prof * fm_sin_turns(pif.lfo));
    q = fm_clampf(FM_TWO_PI * meta, 0.02f, 0.6f);            /* o sopro, afinado na nota */
    for (i = 0; i < n; i++) {
        float s, w = ruido();
        v->env += (alvo - v->env) * k;
        pif.inc += (meta - pif.inc) * 0.004f;
        pif.chiado *= 0.9994f;
        v->fase[0] += pif.inc;
        if (v->fase[0] >= 1.0f)
            v->fase[0] -= 1.0f;
        pif.lo += q * pif.bp;
        pif.bp += q * (w - pif.lo - 0.25f * pif.bp);
        s = fm_sin_turns(v->fase[0] + 0.035f * fm_sin_turns(2.0f * v->fase[0]));
        s += (0.06f + 0.16f * pif.chiado) * pif.bp;
        s *= v->env;
        l[i] += s;
        r[i] += s;
    }
    pif.lo = fm_flush(pif.lo);
    pif.bp = fm_flush(pif.bp);
    pif.chiado = fm_flush(pif.chiado);
}

void tom_render(float *l, float *r, uint32_t n)
{
    float g = vol_ac, passo;
    uint32_t i;
    if (!n)
        return;
    vol_ac += (vol_ac_alvo - vol_ac) * fm_minf(1.0f, (float)n * 0.004f);
    passo = (vol_ac - g) / (float)n;     /* uma rampa: girar o volume nao estala */
    for (i = 0; i < NV; i++) {
        voz_t *v = &vz[i];
        if (!v->porta && v->env < 1e-4f) {
            v->env = 0.0f;
            continue;
        }
        if (i >= V_SOLO && v->instrumento == SOLO_PIFANO)
            pifano(v, l, r, n);
        else if (i >= V_SOLO)
            palhetas(v, l, r, n, 1.0f, 0.0f);
        else
            palhetas(v, l, r, n, g, passo);
    }
}
