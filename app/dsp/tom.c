/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: sanfona e pifano. Sem libm, so float.
 *
 * A sanfona le ondas montadas na partida, harmonico por harmonico: a forca de cada um e a da palheta (pela ordem do
 * harmonico) mais a da caixa (pela frequencia). Os numeros vem de medidas de uma sanfona de teclado arranjador; nenhum
 * audio gravado entra aqui. Cada onda ja traz a nota e a sua oitava abaixo, e cada tecla toca tres copias quase
 * iguais: os harmonicos batem tanto mais depressa quanto mais agudos, e e isso que da o tremulo. O pifano e uma
 * senoide com pouco segundo harmonico, sopro de ruido na altura da nota, e vibrato que entra depois. */
#include "plat.h"                        /* PLAT_POOL */
#include "fastmath.h"
#include "perc.h"                        /* TAXA */
#include "tom.h"

#define NV 6u                            /* a sanfona tem seis vozes */

#define NPALH 3u
typedef struct {
    float fase[NPALH], inc[NPALH];       /* as palhetas (pifano: so a primeira) */
    const float *onda;
    float env, alvo, sobe, desce, forca, acento, lp;
    uint8_t nota, porta, instrumento;
    uint32_t idade;
} voz_t;
static voz_t vz[NV];
static uint32_t idade;
static float vol[NSOLOS] = {1.0f, 1.0f}, vol_alvo[NSOLOS] = {1.0f, 1.0f};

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

/* ---------------------------------------------------------------- sanfona --- */
#define NONDA 1024u
#define ZONA_BASE 36u                    /* uma onda a cada ZONA_PASSO semitons, a partir do do 1 */
#define ZONA_PASSO 4u
#define NZONA 18u
#define NHARM 64u
static float onda[NZONA][NONDA + 1u] PLAT_POOL;

/* em dB, pela ordem do harmonico. O primeiro e a oitava abaixo: os pares sao a nota */
static const int8_t PALHETA[NHARM] = {
    -11, 0, -4, -2, 4, 4, -16, 2, -14, 9, -4, 8, -2, 1, -2, 3,
    3, 3, -7, 9, -15, 4, -12, -7, -15, 2, -16, -2, -12, -5, -20, -3,
    -14, -4, -17, -1, -25, -13, -14, 0, -14, -9, -18, -3, -8, -2, -4, -7,
    -13, -12, -8, -5, -4, -11, -12, -17, -10, -14, -3, -12, -19, -27, -6, -13};
/* em dB, por frequencia: a caixa */
static const uint16_t CAIXA_HZ[] = {
    90, 180, 300, 420, 600, 850, 1200, 1500, 1800, 2150, 2550,
    3000, 3600, 4300, 5200, 6000, 6700, 7400, 8500, 10000, 12000, 15000};
static const int8_t CAIXA[] = {
    14, 8, 1, 0, -8, -13, -17, -19, -20, -24, -22,
    -27, -29, -30, -30, -25, -19, -19, -19, -27, -29, -29};
#define NCAIXA (sizeof CAIXA / sizeof CAIXA[0])

#define DESAFINA 2.1f                    /* centesimos de semitom entre as tres copias: mais, o tremulo corre mais */
static const float P_CENT[NPALH] = {0.0f, 1.0f * DESAFINA, -0.9f * DESAFINA};
static const float P_NIVEL[NPALH] = {0.40f, 0.33f, 0.27f};

static float forca_db(uint32_t h, float hz)
{
    float p = h <= NHARM ? (float)PALHETA[h - 1u] : h & 1u ? -16.0f : -8.0f, u;
    uint32_t i = 0;
    while (i + 2u < NCAIXA && hz > (float)CAIXA_HZ[i + 1u])
        i++;
    u = fm_clampf((hz - (float)CAIXA_HZ[i]) / (float)(CAIXA_HZ[i + 1u] - CAIXA_HZ[i]), 0.0f, 1.0f);
    return p + (float)CAIXA[i] + u * (float)(CAIXA[i + 1u] - CAIXA[i]);
}

static void monta_ondas(void)
{
    uint32_t z, h, i;
    for (z = 0; z < NZONA; z++) {
        float *o = onda[z], soma = 0.0f, hz = 220.0f * fm_exp2f(((float)(ZONA_BASE + z * ZONA_PASSO) + 1.5f - 69.0f) / 12.0f);
        for (i = 0; i <= NONDA; i++)
            o[i] = 0.0f;
        for (h = 1; h <= 200u && (float)h * hz < 15000.0f; h++) {             /* ate a nota mais alta da zona, sem dobrar */
            float a = fm_db2lin(forca_db(h, (float)h * hz)), w = (float)h / (float)NONDA;
            float c = fm_cosf(FM_TWO_PI * w), d = fm_sinf(FM_TWO_PI * w), x, y, t = (float)(h * h % 64u) / 64.0f;
            x = a * fm_cosf(FM_TWO_PI * t);                  /* fases espalhadas: a onda nao tem um pico so */
            y = a * fm_sinf(FM_TWO_PI * t);
            soma += a * a;
            for (i = 0; i < NONDA; i++) {
                float q = x * c - y * d;
                o[i] += y;
                y = x * d + y * c;
                x = q;
            }
        }
        soma = fm_sqrtf(2.0f / soma);                        /* todas com a mesma energia: valor eficaz 1 */
        for (i = 0; i < NONDA; i++)
            o[i] *= soma;
        o[NONDA] = o[0];
    }
}

static void afina(voz_t *v, uint32_t nota)
{
    float f = 0.5f * por_amostra(nota);  /* a onda comeca na oitava abaixo */
    uint32_t i, z = nota > ZONA_BASE ? (nota - ZONA_BASE) / ZONA_PASSO : 0u;
    v->nota = (uint8_t)nota;
    v->onda = onda[z < NZONA ? z : NZONA - 1u];
    for (i = 0; i < NPALH; i++)
        v->inc[i] = f * (1.0f + P_CENT[i] * 0.00057779f);
}

static void ataca(voz_t *v, float forca, float nivel, float sobe, float desce)
{
    uint32_t i;
    if (v->env < 1e-4f)
        for (i = 0; i < NPALH; i++)      /* quase juntas: cada nota bate de um jeito */
            v->fase[i] = 0.5f + 0.06f * ruido();
    v->forca = forca;
    v->alvo = nivel * (0.35f + 0.65f * forca);
    v->sobe = tempo(sobe);
    v->desce = tempo(desce);
    v->acento = 0.5f;
    v->porta = 1;
    v->idade = ++idade;
}

static voz_t *livre(void)                /* uma voz de solo: calada, senao a solta mais antiga, senao a mais antiga */
{
    voz_t *m = 0;
    uint32_t i;
    for (i = 0; i < NV; i++) {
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
    for (i = 0; i < NV; i++)
        if (vz[i].instrumento == SOLO_PIFANO && (vz[i].porta || vz[i].env >= 1e-4f))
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
    for (i = 0; i < NV && !v; i++)  /* a mesma nota de novo: a mesma voz */
        if (vz[i].nota == nota && vz[i].instrumento == SOLO_SANFONA && vz[i].env >= 1e-4f)
            v = &vz[i];
    if (!v)
        v = livre();
    v->instrumento = SOLO_SANFONA;
    ataca(v, forca, 0.13f, 0.004f, 0.018f);
    afina(v, nota);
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
    for (i = 0; i < NV; i++) {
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
    for (i = 0; i < NV; i++)
        vz[i].porta = 0;
}

void tom_volume(uint32_t instrumento, float g) { if (instrumento < NSOLOS) vol_alvo[instrumento] = g; }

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
void tom_inicia(void)
{
    uint32_t i;
    monta_ondas();
    for (i = 0; i < NV; i++)
        vz[i].onda = onda[0];
    tom_silencia();
}

uint32_t tom_soando(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NV; i++)
        n += vz[i].porta || vz[i].env >= 1e-4f;
    return n;
}

static void palhetas(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const float alvo = v->porta ? v->alvo : 0.0f, *const o = v->onda;
    /* solta: cai depressa, e um resto fica mais um pouco (a caixa) */
    const float k = v->porta ? v->sobe : v->env > 0.3f * v->alvo ? v->desce : 0.27f * v->desce;
    const float i0 = v->inc[0], i1 = v->inc[1], i2 = v->inc[2], claro = fm_clampf(0.30f + 0.85f * v->forca, 0.0f, 1.0f);
    float e = v->env, p0 = v->fase[0], p1 = v->fase[1], p2 = v->fase[2], ac = v->acento, lp = v->lp;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float q, a;
        uint32_t j;
        e += (alvo - e) * k;
        ac *= 0.9991f;                   /* ~25 ms: a palheta abre com um estalo do fole */
        p0 += i0;
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += i1;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        p2 += i2;
        if (p2 >= 1.0f)
            p2 -= 1.0f;
        q = p0 * (float)NONDA;
        j = (uint32_t)q;
        a = P_NIVEL[0] * (o[j] + (q - (float)j) * (o[j + 1u] - o[j]));
        q = p1 * (float)NONDA;
        j = (uint32_t)q;
        a += P_NIVEL[1] * (o[j] + (q - (float)j) * (o[j + 1u] - o[j]));
        q = p2 * (float)NONDA;
        j = (uint32_t)q;
        a += P_NIVEL[2] * (o[j] + (q - (float)j) * (o[j + 1u] - o[j]));
        lp += (a - lp) * claro;          /* tocada mais fraca, mais abafada */
        a = lp * e * (1.0f + ac) * g;
        g += dg;
        l[i] += a;
        r[i] += a;
    }
    v->env = e;
    v->fase[0] = p0;
    v->fase[1] = p1;
    v->fase[2] = p2;
    v->acento = ac;
    v->lp = lp;
}

static void pifano(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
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
        s *= v->env * g;
        g += dg;
        l[i] += s;
        r[i] += s;
    }
    pif.lo = fm_flush(pif.lo);
    pif.bp = fm_flush(pif.bp);
    pif.chiado = fm_flush(pif.chiado);
}

void tom_render(float *l, float *r, uint32_t n)
{
    float g[NSOLOS], dg[NSOLOS];
    uint32_t i;
    if (!n)
        return;
    for (i = 0; i < NSOLOS; i++) {       /* uma rampa: girar o volume nao estala */
        g[i] = vol[i];
        vol[i] += (vol_alvo[i] - vol[i]) * fm_minf(1.0f, (float)n * 0.004f);
        dg[i] = (vol[i] - g[i]) / (float)n;
    }
    for (i = 0; i < NV; i++) {
        voz_t *v = &vz[i];
        if (!v->porta && v->env < 1e-4f) {
            v->env = 0.0f;
            continue;
        }
        if (v->instrumento == SOLO_PIFANO)
            pifano(v, l, r, n, g[SOLO_PIFANO], dg[SOLO_PIFANO]);
        else
            palhetas(v, l, r, n, g[SOLO_SANFONA], dg[SOLO_SANFONA]);
    }
}
