/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: sanfona, pifano e steel drum. Sem libm, so float.
 *
 * A sanfona le ondas montadas na partida, harmonico por harmonico: a forca de cada um e a da palheta (pela ordem do
 * harmonico) mais a da caixa (pela frequencia). Os numeros vem de medidas de uma sanfona de teclado arranjador; nenhum
 * audio gravado entra aqui. Cada onda ja traz a nota e a sua oitava abaixo, e cada tecla toca tres copias quase
 * iguais: os harmonicos batem tanto mais depressa quanto mais agudos, e e isso que da o tremulo. O pifano e uma
 * senoide com pouco segundo harmonico, sopro de ruido na altura da nota, e vibrato que entra depois. O steel drum
 * e percutido: cinco parciais que caem cada uma no seu tempo, e o baque da baqueta (ver "steel drum" abaixo). */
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
static float vol[NSOLOS] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, vol_alvo[NSOLOS] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};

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

/* ------------------------------------------------------------- steel drum --- */
/* O tambor de aco do Caribe. Cada nota da chapa e afinada com a oitava e, por cima, a duodecima e a dupla oitava; a
 * oitava tem a forca da fundamental e cresce logo depois do golpe (a chapa passa energia de um modo para o outro), o
 * que da o "uau" do instrumento. O som e brilhante: os harmonicos ate o 6 aparecem bem, mais no golpe, e caem antes
 * da fundamental; um modo fora da serie, curto, da o metal, e a baqueta estala no aco. As notas agudas soam menos.
 * Valores da acustica do instrumento, nao medidos de uma gravacao; o brilho subiu a pedido (o primeiro ficou suave
 * demais): A CONFERIR DE OUVIDO.
 * Cada parcial e um fasor que gira e encolhe a cada amostra: a queda sai de graca, sem envoltoria. */
#define NPARC 7u
static const float AC_RAZAO[NPARC] = {1.0f, 2.0024f, 3.0f, 4.006f, 5.01f, 6.02f, 7.25f};   /* a oitava ~2 centesimos acima */
static const float AC_NIVEL[NPARC] = {1.0f, 1.0f, 0.62f, 0.55f, 0.36f, 0.26f, 0.16f};
static const float AC_QUEDA[NPARC] = {1.0f, 0.72f, 0.50f, 0.42f, 0.30f, 0.22f, 0.07f};     /* x o tempo da fundamental */
#define AC_TEMPO 1.25f                   /* s, a 1/e, da fundamental no do 4; mais curto no agudo */
#define AC_OITAVA_SOBE 0.010f            /* s: a oitava cresce depois do golpe */
#define AC_SOLTA 0.08f                   /* s: a tecla solta, a mao abafa a chapa */
#define AC_NIVEL_GERAL 0.121f           /* o rms do golpe no nivel da sanfona */
static struct {
    float x[NPARC], y[NPARC], c[NPARC], s[NPARC];
    float sobe2, baque, lp, queda1;
} ac[NV];

static void steel_toca(voz_t *v, uint32_t nota, float forca)
{
    uint32_t i, k = (uint32_t)(v - vz);
    float hz = 440.0f * fm_exp2f(((float)nota - 69.0f) * (1.0f / 12.0f));
    float t1 = AC_TEMPO * fm_powf(261.6f / hz, 0.6f), brilho = 0.70f + 0.30f * forca;
    for (i = 0; i < NPARC; i++) {
        float f = hz * AC_RAZAO[i], w = FM_TWO_PI * f / TAXA, r = fm_expf(-1.0f / (t1 * AC_QUEDA[i] * TAXA));
        float a = f < 0.42f * TAXA ? AC_NIVEL[i] : 0.0f;  /* acima de Nyquist, nada */
        if (i >= 2u)
            a *= brilho;                 /* mais forte, mais brilho */
        ac[k].c[i] = r * fm_cosf(w);
        ac[k].s[i] = r * fm_sinf(w);
        ac[k].x[i] = 0.0f;               /* de seno: comeca do zero, sem estalo */
        ac[k].y[i] = a;
        if (i == 0u)
            ac[k].queda1 = r;
    }
    ac[k].sobe2 = 0.0f;
    ac[k].baque = 1.0f;
    v->nota = (uint8_t)nota;
    v->forca = forca;
    v->env = 1.0f;
    v->alvo = AC_NIVEL_GERAL * (0.25f + 0.75f * forca);
    v->porta = 1;
    v->idade = ++idade;
}

static void steel_abafa(voz_t *v)        /* a tecla solta: todos os parciais passam a cair em AC_SOLTA */
{
    uint32_t i, k = (uint32_t)(v - vz);
    float d = fm_expf(-1.0f / (AC_SOLTA * TAXA));
    for (i = 0; i < NPARC; i++) {
        float r2 = ac[k].c[i] * ac[k].c[i] + ac[k].s[i] * ac[k].s[i];   /* o encolhimento de agora, ao quadrado */
        if (r2 > d * d) {
            float m = d * fm_rsqrtf(r2);
            ac[k].c[i] *= m;
            ac[k].s[i] *= m;
        }
    }
    ac[k].queda1 = fm_minf(ac[k].queda1, d);
}

static void steel(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const uint32_t k = (uint32_t)(v - vz);
    /* a baqueta: um estalo claro de ~3 ms, mais claro no toque forte */
    const float sobe = tempo(AC_OITAVA_SOBE), nivel = v->alvo, q = fm_clampf(0.45f + 0.40f * v->forca, 0.0f, 1.0f);
    float x[NPARC], y[NPARC], c[NPARC], s[NPARC];
    float sobe2 = ac[k].sobe2, baque = ac[k].baque, lp = ac[k].lp;
    uint32_t i, j;
    for (j = 0; j < NPARC; j++) {
        x[j] = ac[k].x[j];
        y[j] = ac[k].y[j];
        c[j] = ac[k].c[j];
        s[j] = ac[k].s[j];
    }
    for (i = 0; i < n; i++) {
        float a = 0.0f, t;
        sobe2 += (1.0f - sobe2) * sobe;
        for (j = 0; j < NPARC; j++) {
            t = c[j] * x[j] - s[j] * y[j];
            y[j] = s[j] * x[j] + c[j] * y[j];
            x[j] = t;
            a += j == 1u ? (0.45f + 0.55f * sobe2) * t : t;
        }
        baque *= 0.9925f;
        lp += (ruido() * baque - lp) * q;
        a += 0.9f * lp;
        a *= nivel * g;
        g += dg;
        l[i] += a;
        r[i] += a;
    }
    for (j = 0; j < NPARC; j++) {
        ac[k].x[j] = fm_flush(x[j]);
        ac[k].y[j] = fm_flush(y[j]);
    }
    ac[k].sobe2 = sobe2;
    ac[k].baque = fm_flush(baque);
    ac[k].lp = fm_flush(lp);
    /* quanto ainda soa: a fundamental e a oitava, que caem mais devagar */
    v->env = nivel * fm_sqrtf(x[0] * x[0] + y[0] * y[0] + x[1] * x[1] + y[1] * y[1]);
    if (v->env < 1e-4f && v->porta)
        v->porta = 0;                    /* a chapa calou com a tecla ainda apertada: a voz fica livre */
    if (!v->porta && v->env < 1e-3f)     /* abafada, a -60 dB ja nao se ouve no meio do ritmo */
        v->env = 0.0f;
}

/* ----------------------------------------------------------------- buzina --- */
/* A corneta do funk, o "fom fom" dos bailes: uma nota so de metal soprado. Onda dente de serra sem dobra (polyBLEP),
 * com o brilho que abre no sopro (um passa-baixas que vai de ~500 Hz a ~3 kHz em ~35 ms) e um pouco de saturacao; a
 * nota entra de baixo, como o labio na corneta, e assenta em ~30 ms. Para logo que se solta a tecla. A tecla da a
 * altura. Valores nossos, nao medidos de uma gravacao: A CONFERIR DE OUVIDO. A primeira versao, duas cornetas de
 * buzina de carro, nao era o que se queria. */
#define BZ_NIVEL 0.20f                   /* no nivel eficaz da sanfona */
static struct {
    float desafina, abre, hp, hp_x, lo, bp;
} bz[NV];

static inline float blep(float t, float dt)  /* o degrau sem dobra: polyBLEP */
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

static void buzina_toca(voz_t *v, uint32_t nota, float forca)
{
    uint32_t k = (uint32_t)(v - vz);
    if (v->env < 1e-4f) {
        v->fase[0] = 0.0f;
        bz[k].hp = bz[k].hp_x = bz[k].lo = bz[k].bp = 0.0f;
        bz[k].abre = 0.0f;
    }
    v->inc[0] = por_amostra(nota);
    bz[k].desafina = -0.045f;            /* de baixo */
    v->nota = (uint8_t)nota;
    v->forca = forca;
    v->alvo = BZ_NIVEL * (0.55f + 0.45f * forca);
    v->sobe = tempo(0.012f);
    v->desce = tempo(0.025f);
    v->porta = 1;
    v->idade = ++idade;
}

static void buzina(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const uint32_t k = (uint32_t)(v - vz);
    const float alvo = v->porta ? v->alvo : 0.0f, kk = v->porta ? v->sobe : v->desce;
    const float abre_k = tempo(0.035f), topo = 0.35f + 0.25f * v->forca;   /* mais forte, mais aberta */
    float e = v->env, p = v->fase[0], d = bz[k].desafina, ab = bz[k].abre;
    float hp = bz[k].hp, hx = bz[k].hp_x, lo = bz[k].lo, bp = bz[k].bp;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float dt = v->inc[0] * (1.0f + d), x, f;
        e += (alvo - e) * kk;
        ab += ((v->porta ? topo : 0.05f) - ab) * abre_k;
        d *= 0.99925f;                   /* ~30 ms */
        p += dt;
        if (p >= 1.0f)
            p -= 1.0f;
        x = 2.0f * p - 1.0f - blep(p, dt);                   /* a serra */
        f = 0.07f + ab;                  /* ~500 Hz fechada, ~3 kHz aberta (f = 2 sen(pi fc / TAXA)) */
        lo += f * bp;
        bp += f * (x - lo - 0.9f * bp);
        x = fm_tanhf(1.3f * (lo + 0.35f * bp));              /* o metal: um pouco de saturacao */
        hp = 0.985f * (hp + x - hx);     /* sem o grave de baixo */
        hx = x;
        x = hp * e * g;
        g += dg;
        l[i] += x;
        r[i] += x;
    }
    v->env = e;
    v->fase[0] = p;
    bz[k].desafina = d;
    bz[k].abre = ab;
    bz[k].hp = fm_flush(hp);
    bz[k].hp_x = hx;
    bz[k].lo = fm_flush(lo);
    bz[k].bp = fm_flush(bp);
}

/* ------------------------------------------------------------------ orgao --- */
/* O orgao eletronico de rodas tonicas. As barras de registro somam senos nas razoes 1/2 (16'), 1 (8'), 3/2 (5 1/3'),
 * 2 (4') e 4 (2'), na registracao classica: 16', 8' e 5 1/3' cheias, um pouco de 4' e de 2'. Uma onda so, montada na
 * partida a partir do 16'. Por cima, a percussao (o 2 2/3', a terceira do 8', que some em ~0,25 s, so na primeira nota
 * de um legato), o clique da tecla e um vibrato leve, igual em todas as vozes. Soa enquanto a tecla estiver apertada.
 * Valores nossos, nao medidos de uma gravacao: A CONFERIR DE OUVIDO. */
#define OR_NIVEL 0.16f                   /* no nivel eficaz da sanfona */
static float or_onda[NONDA + 1u] PLAT_POOL;
static struct {
    float perc, clique, lp;
} og[NV];
static float or_lfo;

static void orgao_monta(void)
{
    static const float RAZAO[] = {1.0f, 2.0f, 3.0f, 4.0f, 8.0f};             /* do 16': 16', 8', 5 1/3', 4', 2' */
    static const float BARRA[] = {0.80f, 1.0f, 0.80f, 0.35f, 0.22f};
    uint32_t i, h;
    float m = 0.0f;
    for (i = 0; i < NONDA; i++) {
        float x = 0.0f;
        for (h = 0; h < sizeof BARRA / sizeof BARRA[0]; h++)
            x += BARRA[h] * fm_sin_turns(RAZAO[h] * (float)i / (float)NONDA);
        or_onda[i] = x;
        m = fm_maxf(m, fm_fabsf(x));
    }
    for (i = 0; i < NONDA; i++)
        or_onda[i] /= m;
    or_onda[NONDA] = or_onda[0];
}

static void orgao_toca(voz_t *v, uint32_t nota, float forca)
{
    uint32_t i, k = (uint32_t)(v - vz), legato = 0;
    for (i = 0; i < NV; i++)             /* a percussao so soa se nenhuma outra tecla do orgao estiver presa */
        legato |= vz[i].porta && vz[i].instrumento == SOLO_ORGAO && &vz[i] != v;
    if (v->env < 1e-4f)
        v->fase[0] = 0.0f;
    v->inc[0] = 0.5f * por_amostra(nota);                     /* a onda comeca no 16' */
    og[k].perc = legato ? 0.0f : 1.0f;
    og[k].clique = 1.0f;
    v->nota = (uint8_t)nota;
    v->forca = forca;
    v->alvo = OR_NIVEL * (0.7f + 0.3f * forca);              /* o orgao quase nao muda com a forca */
    v->sobe = tempo(0.003f);
    v->desce = tempo(0.010f);
    v->porta = 1;
    v->idade = ++idade;
}

static void orgao(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const uint32_t k = (uint32_t)(v - vz);
    const float alvo = v->porta ? v->alvo : 0.0f, kk = v->porta ? v->sobe : v->desce;
    float e = v->env, p = v->fase[0], pc = og[k].perc, cl = og[k].clique, lp = og[k].lp;
    float lfo = or_lfo, inc = v->inc[0];
    uint32_t i;
    for (i = 0; i < n; i++) {
        float q, a, x;
        uint32_t j;
        e += (alvo - e) * kk;
        lfo += 6.6f / TAXA;
        if (lfo >= 1.0f)
            lfo -= 1.0f;
        p += inc * (1.0f + 0.0025f * fm_sin_turns(lfo));     /* o vibrato */
        if (p >= 1.0f)
            p -= 1.0f;
        q = p * (float)NONDA;
        j = (uint32_t)q;
        a = or_onda[j] + (q - (float)j) * (or_onda[j + 1u] - or_onda[j]);
        x = 6.0f * p;                    /* o 2 2/3': seis vezes o 16' */
        a += 0.55f * pc * fm_sin_turns(x - fm_floorf(x));
        pc *= 0.99991f;                  /* ~0,25 s */
        cl *= 0.993f;                    /* ~3 ms */
        lp += (ruido() * cl - lp) * 0.5f;
        a += 0.35f * lp;
        x = a * e * g;
        g += dg;
        l[i] += x;
        r[i] += x;
    }
    v->env = e;
    v->fase[0] = p;
    og[k].perc = fm_flush(pc);
    og[k].clique = fm_flush(cl);
    og[k].lp = fm_flush(lp);
}

/* --------------------------------------------------------------- guitarra --- */
/* A guitarra eletrica limpa do brega, do arrocha e do forro eletronico: uma corda dedilhada pelo modelo de
 * Karplus-Strong. Cada voz e uma linha de atraso do tamanho de um periodo, que realimenta passando por um filtro de
 * perda: o agudo morre antes do grave, como numa corda. O golpe e um ruido, mais claro no toque forte, com o pente da
 * palheta a um quarto da corda, que deixa a fundamental cheia. A corda vibra enquanto a tecla esta presa (~4,5 s a
 * 1/1000 no la 2) e soltar a abafa, como a mao. Valores nossos, nao medidos de uma gravacao: A CONFERIR DE OUVIDO. */
#define GT_N 2048u                       /* a linha: ate ~22 Hz */
#define GT_NIVEL 0.72f                   /* no nivel eficaz da sanfona, no golpe */
#define GT_PALHETA 0.24f                 /* onde a palheta toca, da ponte: pouco = brilhante, muito = cheio */
static float gt_linha[NV][GT_N] PLAT_POOL;
static float gt_golpe[GT_N / 2u] PLAT_POOL;   /* o golpe se monta aqui, fora da pilha do audio */
static struct {
    uint32_t w;
    float atraso, perde, perde_solta, s, ant, dc_x, dc_y, nivel;
} gt[NV];

static void guitarra_toca(voz_t *v, uint32_t nota, float forca)
{
    uint32_t i, k = (uint32_t)(v - vz), np;
    float hz = 440.0f * fm_exp2f(((float)nota - 69.0f) * (1.0f / 12.0f)), per, t60, lp = 0.0f;
    float *b = gt_linha[k], claro = 0.10f + 0.30f * forca, *const ex = gt_golpe;
    uint32_t pick;
    hz = fm_maxf(hz, 2.0f * TAXA / (float)GT_N);
    per = TAXA / hz;
    if (v->env < 1e-4f) {                /* corda parada: a linha limpa */
        for (i = 0; i < GT_N; i++)
            b[i] = 0.0f;
        gt[k].ant = gt[k].dc_x = gt[k].dc_y = 0.0f;
    }
    gt[k].s = 0.30f;                     /* o filtro de perda: (1 - s) agora + s antes; atrasa ~s amostra */
    gt[k].atraso = per - gt[k].s;
    t60 = 4.5f * fm_powf(110.0f / hz, 0.35f);
    gt[k].perde = fm_expf(-6.91f / (t60 * hz));               /* por volta */
    gt[k].perde_solta = fm_expf(-6.91f / (0.09f * hz));      /* a mao abafa em ~90 ms */
    /* o golpe: ruido filtrado, menos o mesmo ruido atrasado (a palheta), um periodo */
    np = (uint32_t)per;
    if (np > GT_N / 2u - 1u)
        np = GT_N / 2u - 1u;
    pick = (uint32_t)(GT_PALHETA * (float)np);
    for (i = 0; i < np; i++) {
        lp += (ruido() - lp) * claro;
        ex[i] = lp;
    }
    for (i = np; i-- > pick;)
        ex[i] -= ex[i - pick];
    for (i = 0; i < np; i++)             /* somado ao que a corda ja tinha: tocar de novo nao corta */
        b[(gt[k].w + GT_N - np + i) & (GT_N - 1u)] += ex[i];
    v->nota = (uint8_t)nota;
    v->forca = forca;
    v->env = 1.0f;
    gt[k].nivel = GT_NIVEL * (0.35f + 0.65f * forca);
    v->porta = 1;
    v->idade = ++idade;
}

static void guitarra(voz_t *v, float *l, float *r, uint32_t n, float g, float dg)
{
    const uint32_t k = (uint32_t)(v - vz);
    float *const b = gt_linha[k];
    const float d = gt[k].atraso, s = gt[k].s, ro = v->porta ? gt[k].perde : gt[k].perde_solta, nv = gt[k].nivel;
    float ant = gt[k].ant, dx = gt[k].dc_x, dy = gt[k].dc_y, pico = 0.0f;
    uint32_t w = gt[k].w, i;
    for (i = 0; i < n; i++) {
        float rp = (float)w - d, fr, y, novo;
        uint32_t i0, i1;
        if (rp < 0.0f)
            rp += (float)GT_N;
        i0 = (uint32_t)rp;
        fr = rp - (float)i0;
        i0 &= GT_N - 1u;
        i1 = (i0 + 1u) & (GT_N - 1u);
        y = b[i0] + fr * (b[i1] - b[i0]);
        novo = ro * ((1.0f - s) * y + s * ant);
        ant = y;
        b[w] = novo;
        w = (w + 1u) & (GT_N - 1u);
        dy = novo - dx + 0.995f * dy;    /* sem corrente continua */
        dx = novo;
        pico = fm_maxf(pico, fm_fabsf(dy));
        y = dy * nv * g;
        g += dg;
        l[i] += y;
        r[i] += y;
    }
    gt[k].w = w;
    gt[k].ant = fm_flush(ant);
    gt[k].dc_x = fm_flush(dx);
    gt[k].dc_y = fm_flush(dy);
    v->env = pico * nv;
    if (v->env < 1e-4f) {                /* a corda parou: a voz fica livre, presa ou nao */
        v->env = 0.0f;
        v->porta = 0;
    }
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
        if (vz[i].nota == nota && vz[i].instrumento == instrumento && vz[i].env >= 1e-4f)
            v = &vz[i];
    if (!v)
        v = livre();
    if (instrumento == SOLO_GUITARRA) {
        v->instrumento = SOLO_GUITARRA;
        guitarra_toca(v, nota, forca);
        return;
    }
    if (instrumento == SOLO_ORGAO) {
        v->instrumento = SOLO_ORGAO;
        orgao_toca(v, nota, forca);
        return;
    }
    if (instrumento == SOLO_BUZINA) {
        v->instrumento = SOLO_BUZINA;
        buzina_toca(v, nota, forca);
        return;
    }
    if (instrumento == SOLO_STEEL) {     /* o golpe de novo: a chapa recomeca */
        v->instrumento = SOLO_STEEL;
        steel_toca(v, nota, forca);
        return;
    }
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
        else {
            v->porta = 0;
            if (v->instrumento == SOLO_STEEL)
                steel_abafa(v);
        }
    }
}

void tom_solo_solta(void)
{
    uint32_t i;
    pif.n = 0;
    for (i = 0; i < NV; i++) {
        if (vz[i].porta && vz[i].instrumento == SOLO_STEEL)
            steel_abafa(&vz[i]);
        vz[i].porta = 0;
    }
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
    orgao_monta();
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
    or_lfo += (float)n * (6.6f / TAXA);  /* o vibrato do orgao: um so para todas as vozes */
    or_lfo -= fm_floorf(or_lfo);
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
        else if (v->instrumento == SOLO_STEEL)
            steel(v, l, r, n, g[SOLO_STEEL], dg[SOLO_STEEL]);
        else if (v->instrumento == SOLO_BUZINA)
            buzina(v, l, r, n, g[SOLO_BUZINA], dg[SOLO_BUZINA]);
        else if (v->instrumento == SOLO_ORGAO)
            orgao(v, l, r, n, g[SOLO_ORGAO], dg[SOLO_ORGAO]);
        else if (v->instrumento == SOLO_GUITARRA)
            guitarra(v, l, r, n, g[SOLO_GUITARRA], dg[SOLO_GUITARRA]);
        else
            palhetas(v, l, r, n, g[SOLO_SANFONA], dg[SOLO_SANFONA]);
    }
}
