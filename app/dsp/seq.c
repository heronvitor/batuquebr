/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o sequenciador.
 *
 * O tempo corre em passos (semicolcheias), em float. Cada passo e "aberto" meio passo antes de soar (ADIANTE): os seus
 * toques entram na espera com quanto falta para cada um, ja com a ginga e a humanizacao. Assim um toque adiantado
 * pode soar antes do seu passo, e mudar o andamento ou a ginga vale na hora. O render anda de evento em evento. */
#include "fastmath.h"
#include "perc.h"
#include "acorde.h"
#include "tom.h"
#include "seq.h"

#define ADIANTE 0.5f
#define NESPERA 32u
#define RELOGIO_PERDIDO 22050.0f         /* meio segundo sem clock: para */
#define PASSO_POR_CLOCK (1.0f / 6.0f)    /* 24 clocks por seminima */

seq_ajuste_t seq_aj = {0, 100, 100, 30, 1, 1};
seq_estado_t seq_es;

typedef struct { float falta, forca; const toque_t *t; const toque_ac_t *a; } espera_t;   /* um dos dois */
static espera_t esp[NESPERA];
static uint32_t nesp;

static uint32_t sec, prox;               /* a secao e o passo abertos por ultimo */
static float falta_abrir;                /* passos ate abrir o proximo */
static float falta_marca;                /* passos ate o passo aberto comecar (a tela) */
static uint32_t marca, acabou;
static volatile uint32_t pede_toca, pede_secao = SEC_NENHUMA;
enum { P_NADA, P_TOCA, P_PARA };

/* a sanfona */
static float solta_baixo = -1.0f, solta_acorde = -1.0f;      /* passos ate soltar; < 0: nada a soltar */
static uint32_t mao[4], ao_vivo;         /* as notas presas na esquerda, um bit cada; o acorde soa pela mao */

/* o relogio de fora */
static float ext_inc, ext_int, ext_silencio;
static float ext_erro;                   /* onde os clocks dizem que estamos menos onde estamos, em passos */
static float ext_visto;                  /* o mesmo na chegada do ultimo clock: entre clocks ext_erro e um serrote */
static uint32_t ext_n, ext_armado;

static uint32_t sorte = 0x9E3779B9u;
static float acaso(void)                 /* -1..1, mais provavel perto de 0 */
{
    float a, b;
    sorte = sorte * 1664525u + 1013904223u;
    a = (float)(int32_t)sorte * (1.0f / 2147483648.0f);
    sorte = sorte * 1664525u + 1013904223u;
    b = (float)(int32_t)sorte * (1.0f / 2147483648.0f);
    return 0.5f * (a + b);
}

#ifdef SEQ_TESTE
void (*seq_teste)(const toque_t *t, float forca, uint32_t amostra);
void (*seq_teste_ac)(const toque_ac_t *t, uint32_t amostra);
static uint32_t amostras;
#endif

static uint32_t rit;                     /* o ritmo que toca: segue seq_aj.ritmo na virada do compasso */
static uint32_t rit_pedido(void) { return seq_aj.ritmo < NRITMOS ? seq_aj.ritmo : 0u; }
static const ritmo_t *ritmo(void) { return &RITMOS[rit]; }

static void abre(float daqui)            /* os toques do passo prox para a espera; ele comeca daqui a `daqui` passos */
{
    const padrao_t *p = &ritmo()->secao[sec];
    const acomp_t *ac = &ritmo()->acomp[sec];
    float g = (float)seq_aj.ginga * 0.0001f, h = (float)seq_aj.humaniza * 0.01f;
    uint32_t i;
    for (i = 0; i < p->n && nesp < NESPERA; i++) {
        const toque_t *t = &p->toques[i];
        float f;
        if (t->passo != prox)
            continue;
        f = daqui + (float)t->desvio * g + h * acaso() * 0.05f;
        esp[nesp].falta = f > 0.0f ? f : 0.0f;
        f = (float)t->forca * (1.0f / 127.0f) * (1.0f + h * acaso() * 0.3f);
        esp[nesp].forca = f < 1.0f ? f : 1.0f;
        esp[nesp].a = 0;
        esp[nesp++].t = t;
    }
    for (i = 0; i < ac->n && nesp < NESPERA; i++) {          /* a sanfona balanca junto, sem humanizar o tempo */
        const toque_ac_t *t = &ac->toques[i];
        float f = daqui + (float)t->desvio * g;
        if (t->passo != prox)
            continue;
        esp[nesp].falta = f > 0.0f ? f : 0.0f;
        esp[nesp].forca = (float)t->forca * (1.0f / 127.0f);
        esp[nesp].t = 0;
        esp[nesp++].a = t;
    }
    marca = prox;
    falta_marca = daqui;
}

static void solta_tudo(void)
{
    tom_baixo_solta();
    tom_acorde_solta();
    solta_baixo = solta_acorde = -1.0f;
    ao_vivo = 0;
}

static void acompanha(const toque_ac_t *t, float forca)
{
    uint8_t nota[4];
    uint32_t a = seq_es.acorde;
    if (a == SEM_ACORDE || !seq_aj.com_acomp)
        return;
    if (t->papel == PAPEL_ACORDE) {
        tom_acorde(nota, acorde_notas(a, nota), forca);
        solta_acorde = (float)t->dura * 0.25f;
    } else {
        tom_baixo(acorde_baixo(a, t->papel == PAPEL_QUINTA), forca);
        solta_baixo = (float)t->dura * 0.25f;
    }
}

void seq_mao(uint32_t nota, int apertou)
{
    uint8_t n[4];
    uint32_t i, classes = 0, grave = 128, a;
    if (nota > 127u)
        return;
    if (!apertou) {                      /* soltar nao muda o acorde: so a nota que chega */
        mao[nota >> 5] &= ~(1u << (nota & 31u));
        if (ao_vivo && !(mao[0] | mao[1] | mao[2] | mao[3]))
            solta_tudo();
        return;
    }
    mao[nota >> 5] |= 1u << (nota & 31u);
    for (i = 128u; i-- > 0u;)
        if (mao[i >> 5] >> (i & 31u) & 1u) {
            classes |= 1u << i % 12u;
            grave = i;
        }
    a = acorde_le(classes, grave % 12u);
    if (a == SEM_ACORDE)
        return;
    seq_es.acorde = a;
    if (seq_es.tocando && seq_aj.com_acomp) {
        if (solta_acorde >= 0.0f)        /* o acorde chegou um pouco depois do toque: corrige o que soa */
            tom_acorde_muda(n, acorde_notas(a, n));
    } else if (ao_vivo) {
        tom_acorde_muda(n, acorde_notas(a, n));
        tom_baixo(acorde_baixo(a, 0), 0.7f);
    } else {
        ao_vivo = 1;
        tom_acorde(n, acorde_notas(a, n), 0.8f);
        tom_baixo(acorde_baixo(a, 0), 0.7f);
    }
}

void seq_mao_solta(void)
{
    mao[0] = mao[1] = mao[2] = mao[3] = 0;
    if (ao_vivo)
        solta_tudo();
}

static void comeca(void)
{
    solta_tudo();
    nesp = 0;
    acabou = 0;
    seq_es.fila = SEC_NENHUMA;
    rit = rit_pedido();
    sec = seq_aj.com_intro ? (uint32_t)SEC_INTRO : seq_es.variacao;
    prox = 0;
    abre(0.0f);
    falta_abrir = 1.0f - ADIANTE;
    seq_es.tocando = 1;
}

static void para(void)                   /* o que soa termina sozinho */
{
    if (seq_es.tocando)
        solta_tudo();
    nesp = 0;
    seq_es.tocando = seq_es.externo = 0;
    seq_es.fila = SEC_NENHUMA;
    seq_es.passo = 0;
    seq_es.secao = seq_es.variacao;
    ext_armado = 0;
    seq_es.vez++;
}

static void avanca(void)                 /* qual passo vem agora, e de que secao */
{
    const ritmo_t *r = ritmo();
    uint32_t fim;
    prox++;
    fim = prox >= (uint32_t)r->secao[sec].compassos * r->passos;
    if (prox % r->passos == 0u && seq_es.fila != SEC_NENHUMA) {
        sec = seq_es.fila;
        seq_es.fila = SEC_NENHUMA;
        prox = 0;
        rit = rit_pedido();
    } else if (fim) {
        if (sec == SEC_FINAL) {
            acabou = 1;
            return;
        }
        if (sec == SEC_INTRO || sec == SEC_VIRADA)
            sec = seq_es.variacao;
        prox = 0;
        rit = rit_pedido();
    } else if (prox % r->passos == 0u && rit != rit_pedido() && sec != SEC_FINAL) {
        rit = rit_pedido();              /* outro ritmo no meio da secao: a variacao dele, do comeco */
        sec = seq_es.variacao;
        prox = 0;
    }
    abre(ADIANTE);
}

void seq_inicia(void)
{
    perc_inicia();
    tom_inicia();
    seq_es.acorde = SEM_ACORDE;
    seq_es.variacao = SEC_A;
    para();
}

void seq_corta(void)
{
    para();
    pede_toca = P_NADA;
    pede_secao = SEC_NENHUMA;
    seq_mao_solta();
    perc_silencia();
    tom_silencia();
}

void seq_pede_toca(int toca) { pede_toca = toca ? P_TOCA : P_PARA; }
void seq_pede_secao(uint32_t s) { if (s < NSECOES) pede_secao = s; }

static void pedidos(void)
{
    uint32_t p = pede_toca, s = pede_secao;
    pede_toca = P_NADA;
    pede_secao = SEC_NENHUMA;
    if (s < NSECOES) {
        if (s == SEC_A || s == SEC_B)
            seq_es.variacao = s;
        if (seq_es.tocando)
            seq_es.fila = s == sec && (s == SEC_A || s == SEC_B) ? (uint32_t)SEC_NENHUMA : s;
        else if (s == SEC_A || s == SEC_B)
            seq_es.secao = s;
        seq_es.vez++;
    }
    if (p == P_PARA)
        para();
    else if (p == P_TOCA && !seq_es.tocando)
        comeca();
}

/* ----------------------------------------------------------- relogio MIDI --- */
void seq_externo(int toca)
{
    if (toca) {
        para();
        ext_armado = 1;                  /* o primeiro clock depois do Start e o passo 0 */
    } else {
        para();
    }
}

void seq_clock(float idade, float desde)
{
    ext_silencio = 0.0f;
    if (desde > 300.0f && desde < 3000.0f) {                 /* entre 36 e 367 BPM */
        ext_n++;                         /* a media e do intervalo, nao do andamento: com tremor, a de 1/x sobe */
        ext_int += (desde - ext_int) / (float)(ext_n < 24u ? ext_n : 24u);
        ext_inc = PASSO_POR_CLOCK / ext_int;
    } else {
        ext_n = 0;
    }
    if (ext_armado) {
        ext_armado = 0;
        comeca();
        seq_es.externo = 1;
        ext_erro = 0.0f;
    } else if (seq_es.externo) {
        ext_erro += PASSO_POR_CLOCK;
    }
    ext_visto = ext_erro + idade * ext_inc;
}

static float por_amostra(void)            /* quanto o tempo anda por amostra, em passos */
{
    if (seq_es.externo && ext_n)         /* o atraso visto no ultimo clock se desfaz em ~140 ms */
        return ext_inc + fm_clampf(ext_visto * (1.0f / 6000.0f), -0.25f * ext_inc, 0.25f * ext_inc);
    return (float)seq_aj.bpm * (4.0f / 60.0f / TAXA);
}

void seq_render(float *l, float *r, float *tl, float *tr, uint32_t n)
{
    uint32_t i = 0, k;
    float inc;
    pedidos();
    if (!seq_aj.com_acomp && seq_es.tocando && !ao_vivo && (solta_acorde >= 0.0f || solta_baixo >= 0.0f))
        solta_tudo();                    /* desligada no meio de um toque */
    inc = por_amostra();
    seq_es.bpm10 = (uint32_t)((seq_es.externo && ext_n ? ext_inc : inc) * (TAXA * 150.0f) + 0.5f);
    if (seq_es.externo || ext_armado) {
        ext_silencio += (float)n;
        if (seq_es.externo && ext_silencio > RELOGIO_PERDIDO)
            para();
    }
    while (i < n) {
        uint32_t m = n - i, q;
        if (seq_es.tocando) {
            float meia = 0.5f * inc, perto = (float)m * inc, anda;
            if (falta_marca >= 0.0f && falta_marca < meia) {
                falta_marca = -1.0f;
                seq_es.secao = sec;
                seq_es.ritmo = rit;
                seq_es.passo = marca;
                seq_es.vez++;
            }
            if (solta_baixo >= 0.0f && solta_baixo < meia) {
                solta_baixo = -1.0f;
                tom_baixo_solta();
            }
            if (solta_acorde >= 0.0f && solta_acorde < meia) {
                solta_acorde = -1.0f;
                tom_acorde_solta();
            }
            for (k = 0; k < nesp;) {
                if (esp[k].falta < meia && esp[k].a) {
                    acompanha(esp[k].a, esp[k].forca);
#ifdef SEQ_TESTE
                    if (seq_teste_ac)
                        seq_teste_ac(esp[k].a, amostras);
#endif
                    esp[k] = esp[--nesp];
                } else if (esp[k].falta < meia) {
                    perc_toca(esp[k].t->voz, esp[k].t->art, esp[k].forca);
#ifdef SEQ_TESTE
                    if (seq_teste)
                        seq_teste(esp[k].t, esp[k].forca, amostras);
#endif
                    esp[k] = esp[--nesp];
                } else {
                    perto = fm_minf(perto, esp[k++].falta);
                }
            }
            if (falta_abrir < meia) {
                if (acabou) {
                    para();
                    continue;
                }
                avanca();
                falta_abrir += 1.0f;
                continue;                /* os toques novos podem ser para ja */
            }
            perto = fm_minf(perto, falta_abrir);
            if (falta_marca >= 0.0f)
                perto = fm_minf(perto, falta_marca);
            if (solta_baixo >= 0.0f)
                perto = fm_minf(perto, solta_baixo);
            if (solta_acorde >= 0.0f)
                perto = fm_minf(perto, solta_acorde);
            q = (uint32_t)(perto / inc + 0.5f);
            m = q < 1u ? 1u : q < m ? q : m;
            anda = (float)m * inc;
            for (k = 0; k < nesp; k++)
                esp[k].falta -= anda;
            falta_abrir -= anda;
            if (falta_marca >= 0.0f)
                falta_marca = fm_maxf(falta_marca - anda, 0.0f);
            if (solta_baixo >= 0.0f)
                solta_baixo = fm_maxf(solta_baixo - anda, 0.0f);
            if (solta_acorde >= 0.0f)
                solta_acorde = fm_maxf(solta_acorde - anda, 0.0f);
            ext_erro -= anda;
        }
        perc_render(l + i, r + i, m);
        tom_render(tl + i, tr + i, m);
        i += m;
#ifdef SEQ_TESTE
        amostras += m;
#endif
    }
}
