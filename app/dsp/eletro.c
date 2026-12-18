/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: a bateria eletronica do piseiro, por sintese, a partir de medidas de um loop de pisadinha (Juliano Brum,
 * "Loop pisadinha com viradas - piseiro - 82 BPM", youtube.com/watch?v=FdNrrinpxGs): altura, envoltoria e espectro de
 * cada instrumento, tirados da media de dezenas de toques alinhados. Nenhum audio do loop esta no firmware.
 *
 * Na mistura do loop o chimbal fechado fica 17 dB abaixo do bumbo, o aberto 19 dB e a caixa 10 dB; os niveis daqui
 * seguem essas distancias. */
#include "fastmath.h"
#include "ritmo.h"
#include "perc.h"
#include "eletro.h"

#define BMB_NIVEL 0.78f
#define CXE_NIVEL 0.50f
#define CHI_NIVEL 0.070f
#define NCHI_PA 6u
#define CHI_FECHADO 65.0f
#define CHI_ABERTO 73.0f
#define TOM_NIVEL 0.44f
#define TOM_ATAQUE 1.6f

static float cai(float seg) { return fm_expf(-1.0f / (seg * TAXA)); }   /* fator por amostra: 1/e em seg */
static float sobe(float seg) { return 1.0f - cai(seg); }                 /* o passo de um alisamento: 1/e em seg */

static uint32_t semente = 0x5A17C3E9u;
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

/* duas faixas de dois polos em cascata, em ~3,6 kHz: a esteira da caixa e os ataques do bumbo e dos tons, que no loop
 * ficam todos entre 2 e 8 kHz */
typedef struct { float lo, bp, lo2, bp2; } faixa_t;
static inline float faixa(faixa_t *f, float x)
{
    f->lo += 0.42f * f->bp;
    f->bp += 0.42f * (x - f->lo - 0.8f * f->bp);
    f->lo2 += 0.42f * f->bp2;
    f->bp2 += 0.42f * (f->bp - f->lo2 - 0.8f * f->bp2);
    return f->bp2;
}
static void faixa_flush(faixa_t *f)
{
    f->lo = fm_flush(f->lo);
    f->bp = fm_flush(f->bp);
    f->lo2 = fm_flush(f->lo2);
    f->bp2 = fm_flush(f->bp2);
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

/* ----------------------------------------------------------------- bumbo ---
 * medido: um seno que cai de ~150 para ~42 Hz (1/e em 12 ms), chega ao cheio em ~15 ms, fica cheio ate ~60 ms e e
 * cortado (1/e em 12 ms). O clique e ruido de 2 a 8 kHz que cai em ~3 ms. Uma saturacao leve da os harmonicos que o alto-falante
 * pequeno do FM-1 consegue tocar; o loop e quase so subgrave. Abafado: cortado em 30 ms */
#define BMB_HZ 42.0f
#define BMB_QUEDA_HZ 110.0f
#define BMB_CLIQUE 0.28f
static struct {
    float fase, desce, amp, alvo, cai_d, solta, ataque, clique, cai_c;
    faixa_t fx;
    uint32_t segura;
} bmb;

/* ------------------------------------------------------------------ caixa ---
 * medida: tres modos de pele, 658 Hz e, abaixo, 284 Hz (-11 dB) e 452 Hz (-7 dB), que caem 1/e em ~17 ms (o de 284
 * em ~28), e a esteira, ruido de 2 a 8 kHz com o pico em 4 kHz, uns 6 dB abaixo, que cresce em ~4 ms e cai em ~30 ms. O som e cortado em
 * ~90 ms. Fraca (abafada): metade, cortada em 45 ms */
#define NCXE 3
static const float CXE_HZ[NCXE] = {658.0f, 284.0f, 452.0f};
static const float CXE_G[NCXE] = {1.0f, 0.28f, 0.45f};
static const float CXE_S[NCXE] = {0.017f, 0.028f, 0.024f};
static rotor_t cxe_m[NCXE];
static struct {
    float alvo, esteira, cai_e, ataque, corte, cai_corte, rampa, sobe_r;
    faixa_t fx;
    uint32_t vivo;
} cxe;

/* --------------------------------------------------------------- chimbal ---
 * medido: so ruido, acima de ~8 kHz. O fechado fica cheio por ~25 ms e cai 1/e em 28 ms. O aberto
 * cai 8 dB nos primeiros 30 ms e depois 1/e em 150 ms, ate o proximo fechado, que o corta como o pe */
static struct {
    float fech, fech_alvo, rap, lento, cai_f, cai_rap, cai_lento, cai_pe, ataque, lp[NCHI_PA];
    uint32_t segura;
    uint8_t pe;                          /* o fechado abafou o aberto */
} chi;

/* ------------------------------------------------------------------- tom ---
 * medidos nas viradas: senos de 522, 375, 245, 212, 148 e 128 Hz que caem ~6% de afinacao; os dois agudos morrem em
 * ~50 ms, os graves soam ~250 ms. O ataque e ruido de 2 a 8 kHz, forte nos agudos (5 dB abaixo da esteira da
 * caixa) e fraco nos graves (25 dB), que cai metade em ~10 ms e o resto em ~60. Dois
 * soam juntos: um toque da virada nao corta o anterior */
static const float TOM_HZ[NTONS] = {522.0f, 375.0f, 245.0f, 212.0f, 148.0f, 128.0f};
static const float TOM_S[NTONS] = {0.040f, 0.042f, 0.25f, 0.25f, 0.28f, 0.25f};
static const float TOM_RUIDO[NTONS] = {0.56f, 0.40f, 0.08f, 0.08f, 0.05f, 0.04f};
#define NTOM 2
static struct {
    float fase, inc, desce, amp, alvo, queda;
} tom[NTOM];
static uint32_t tom_vez;
static float tom_cai_d, tom_ataque, tom_rap, tom_lento, tom_cai_rap, tom_cai_lento;
static faixa_t tom_fx;

static float vol[4];                     /* bumbo, caixa, chimbal, tom: alisados */

void eletro_silencia(void)
{
    uint32_t i;
    bmb.amp = bmb.alvo = bmb.desce = bmb.clique = 0.0f;
    bmb.fx = (faixa_t){0};
    bmb.segura = 0;
    for (i = 0; i < NCXE; i++)
        cxe_m[i].x = cxe_m[i].y = 0.0f;
    cxe.alvo = cxe.esteira = 0.0f;
    cxe.rampa = 1.0f;
    cxe.fx = (faixa_t){0};
    cxe.corte = 1.0f;
    cxe.vivo = 0;
    chi.fech = chi.fech_alvo = chi.rap = chi.lento = 0.0f;
    for (i = 0; i < NCHI_PA; i++)
        chi.lp[i] = 0.0f;
    chi.segura = 0;
    for (i = 0; i < NTOM; i++)
        tom[i].amp = tom[i].alvo = 0.0f;
    tom_rap = tom_lento = 0.0f;
    tom_fx = (faixa_t){0};
}

void eletro_inicia(void)
{
    uint32_t i;
    bmb.cai_d = cai(0.012f);
    bmb.solta = cai(0.011f);
    bmb.ataque = sobe(0.007f);
    bmb.cai_c = cai(0.003f);
    for (i = 0; i < NCXE; i++)
        rotor_hz(&cxe_m[i], CXE_HZ[i], CXE_S[i]);
    cxe.cai_e = cai(0.036f);
    cxe.ataque = sobe(0.003f);
    cxe.cai_corte = cai(0.005f);
    cxe.sobe_r = sobe(0.0006f);
    chi.cai_f = cai(0.028f);
    chi.cai_rap = cai(0.025f);
    chi.cai_lento = cai(0.15f);
    chi.cai_pe = cai(0.004f);
    chi.ataque = sobe(0.0004f);
    tom_cai_d = cai(0.030f);
    tom_cai_rap = cai(0.010f);
    tom_cai_lento = cai(0.060f);
    tom_ataque = sobe(0.0012f);
    for (i = 0; i < 4u; i++)
        vol[i] = 1.0f;
    eletro_silencia();
}

int eletro_toca(uint32_t voz, uint32_t art, float f)
{
    uint32_t i;
    switch (voz) {
    case VOZ_BUMBO:
        if (bmb.amp < 0.001f)
            bmb.fase = 0.0f;
        bmb.alvo = f;
        bmb.desce = 1.0f;
        bmb.clique = f;
        bmb.segura = (uint32_t)((art == ART_ABAFADO ? 0.028f : 0.052f) * TAXA);
        return 1;
    case VOZ_CAIXA_ELET:
        if (art == ART_ABAFADO)
            f *= 0.5f;
        for (i = 0; i < NCXE; i++)
            cxe_m[i].x += f * CXE_G[i];
        cxe.alvo = fm_maxf(0.5f * f, cxe.alvo);
        cxe.corte = 1.0f;
        cxe.rampa = 0.0f;                /* o corpo sobe em ~1 ms, como no loop: sem degrau, sem estalo grave */
        cxe.vivo = (uint32_t)((art == ART_ABAFADO ? 0.045f : 0.090f) * TAXA);
        return 1;
    case VOZ_CHIMBAL:
        if (art == ART_ABERTO) {
            chi.rap = fm_maxf(0.62f * f, chi.rap);
            chi.lento = fm_maxf(0.38f * f, chi.lento);
            chi.pe = 0;
        } else {
            chi.fech_alvo = f;
            chi.segura = (uint32_t)(0.025f * TAXA);
            chi.pe = 1;
        }
        return 1;
    case VOZ_TOM:
        {
            uint32_t a = art < NTONS ? art : 0u;
            i = tom_vez++ % NTOM;
            if (tom[i].amp < 0.001f)
                tom[i].fase = 0.0f;
            tom[i].alvo = f;
            tom[i].queda = cai(TOM_S[a]);
            tom[i].inc = TOM_HZ[a] / TAXA;
            tom[i].desce = 1.0f;
            tom_rap = fm_maxf(0.6f * f * TOM_RUIDO[a], tom_rap);
            tom_lento = fm_maxf(0.4f * f * TOM_RUIDO[a], tom_lento);
        }
        return 1;
    default:
        return 0;
    }
}

void eletro_render(float *l, float *r, uint32_t n, const float *vol_alvo)
{
    static const uint8_t VOZ[4] = {VOZ_BUMBO, VOZ_CAIXA_ELET, VOZ_CHIMBAL, VOZ_TOM};
    uint32_t i, k;
    int bumbo = bmb.alvo > 1e-5f || bmb.amp > 1e-5f, caixa = cxe.alvo > 1e-5f || cxe.esteira > 1e-5f || cxe.vivo
        || fm_fabsf(cxe_m[0].y) + fm_fabsf(cxe_m[1].y) > 1e-5f, chimbal = chi.fech > 1e-5f || chi.fech_alvo > 1e-5f
        || chi.rap + chi.lento > 1e-5f, tons = tom[0].amp + tom[0].alvo + tom[1].amp + tom[1].alvo + tom_rap + tom_lento > 1e-5f;
    if (!(bumbo | caixa | chimbal | tons)) {                 /* parado: nao gasta nada */
        for (k = 0; k < 4u; k++)
            vol[k] = vol_alvo[VOZ[k]];
        return;
    }
    for (i = 0; i < n; i++) {
        float s = 0.0f, t = 0.0f, w = ruido();
        for (k = 0; k < 4u; k++)
            vol[k] += (vol_alvo[VOZ[k]] - vol[k]) * 0.004f;
        if (bumbo) {
            if (bmb.segura)
                bmb.segura--;
            else
                bmb.alvo *= bmb.solta;
            bmb.amp += (bmb.alvo - bmb.amp) * bmb.ataque;
            bmb.desce *= bmb.cai_d;
            bmb.fase += (BMB_HZ + BMB_QUEDA_HZ * bmb.desce) * (1.0f / TAXA);
            if (bmb.fase >= 1.0f)
                bmb.fase -= 1.0f;
            bmb.clique *= bmb.cai_c;
            s += vol[0] * BMB_NIVEL * (satura(0.85f * bmb.amp * fm_sin_turns(bmb.fase)) + BMB_CLIQUE * bmb.clique * faixa(&bmb.fx, w));
        }
        if (caixa) {
            float c = 0.0f, h;
            if (cxe.vivo)
                cxe.vivo--;
            else
                cxe.corte *= cxe.cai_corte;
            for (k = 0; k < NCXE; k++)
                c += rotor(&cxe_m[k]);
            cxe.rampa += (1.0f - cxe.rampa) * cxe.sobe_r;
            c *= cxe.rampa;
            cxe.esteira += (cxe.alvo - cxe.esteira) * cxe.ataque;
            cxe.alvo *= cxe.cai_e;
            h = faixa(&cxe.fx, w);
            s += vol[1] * CXE_NIVEL * cxe.corte * satura(0.6f * (c + 3.0f * cxe.esteira * h));
        }
        if (chimbal) {
            float h;
            if (chi.segura)
                chi.segura--;
            else
                chi.fech_alvo *= chi.cai_f;
            chi.fech += (chi.fech_alvo - chi.fech) * chi.ataque;
            chi.rap *= chi.pe ? chi.cai_pe : chi.cai_rap;
            chi.lento *= chi.pe ? chi.cai_pe : chi.cai_lento;
            /* seis passa-altas de um polo: dois em ~4 kHz e quatro em ~8. No loop o chimbal nao tem nada abaixo de
             * ~7 kHz (50 dB abaixo do que tem acima de 8) */
            h = w;
            for (k = 0; k < NCHI_PA; k++) {
                static const float A[NCHI_PA] = {0.43f, 0.43f, 0.68f, 0.68f, 0.68f, 0.68f};
                chi.lp[k] += (h - chi.lp[k]) * A[k];
                h -= chi.lp[k];
            }
            t += vol[2] * CHI_NIVEL * h * (CHI_FECHADO * chi.fech + CHI_ABERTO * (chi.rap + chi.lento));
        }
        if (tons) {
            float g = 0.0f;
            for (k = 0; k < NTOM; k++) {
                tom[k].alvo *= tom[k].queda;
                tom[k].amp += (tom[k].alvo - tom[k].amp) * tom_ataque;
                tom[k].desce *= tom_cai_d;
                tom[k].fase += tom[k].inc * (0.96f + 0.06f * tom[k].desce);
                if (tom[k].fase >= 1.0f)
                    tom[k].fase -= 1.0f;
                g += tom[k].amp * fm_sin_turns(tom[k].fase);
            }
            tom_rap *= tom_cai_rap;
            tom_lento *= tom_cai_lento;
            s += vol[3] * TOM_NIVEL * (satura(0.75f * g) + TOM_ATAQUE * (tom_rap + tom_lento) * faixa(&tom_fx, w));
        }
        l[i] += s * 0.91f + t * 1.01f;   /* o chimbal um pouco a direita, como o triangulo; 2 dB acima dos outros ritmos, */
        r[i] += s * 0.91f + t * 1.39f;   /* que o loop e todo bumbo e pede volume */
    }
    faixa_flush(&cxe.fx);
    cxe.esteira = fm_flush(cxe.esteira);
    cxe.alvo = fm_flush(cxe.alvo);
    for (k = 0; k < NCXE; k++) {
        cxe_m[k].x = fm_flush(cxe_m[k].x);
        cxe_m[k].y = fm_flush(cxe_m[k].y);
    }
    for (k = 0; k < NCHI_PA; k++)
        chi.lp[k] = fm_flush(chi.lp[k]);
    chi.rap = fm_flush(chi.rap);
    chi.lento = fm_flush(chi.lento);
    chi.fech = fm_flush(chi.fech);
    chi.fech_alvo = fm_flush(chi.fech_alvo);
    bmb.desce = fm_flush(bmb.desce);
    faixa_flush(&bmb.fx);
    bmb.clique = fm_flush(bmb.clique);
    bmb.alvo = fm_flush(bmb.alvo);
    bmb.amp = fm_flush(bmb.amp);
    for (k = 0; k < NTOM; k++) {
        tom[k].alvo = fm_flush(tom[k].alvo);
        tom[k].amp = fm_flush(tom[k].amp);
        tom[k].desce = fm_flush(tom[k].desce);
    }
    tom_rap = fm_flush(tom_rap);
    tom_lento = fm_flush(tom_lento);
    faixa_flush(&tom_fx);
}
