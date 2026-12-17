/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: o sequenciador.
 *
 * O tempo corre em passos (semicolcheias), em float. Cada passo e "aberto" meio passo antes de soar (ADIANTE): os seus
 * toques entram na espera com quanto falta para cada um, ja com o microtempo e um pouco de acaso. Assim um toque adiantado
 * pode soar antes do seu passo, e mudar o andamento vale na hora. O render anda de evento em evento. */
#include "fastmath.h"
#include "perc.h"
#include "tom.h"
#include "seq.h"

#define ADIANTE 0.5f
#define NESPERA 32u
#define ACASO_TEMPO 0.015f              /* o quanto cada toque da percussao varia: ate tantos passos, */
#define ACASO_FORCA 0.09f               /* e ate tanto da forca */
#define RELOGIO_PERDIDO 22050.0f         /* meio segundo sem clock: para */
#define PASSO_POR_CLOCK (1.0f / 6.0f)    /* 24 clocks por seminima */

seq_ajuste_t seq_aj = {0, 100, 1};
seq_estado_t seq_es;

typedef struct { float falta, forca; const toque_t *t; } espera_t;
static espera_t esp[NESPERA];
static uint32_t nesp;

static uint32_t sec, prox;               /* a secao e o passo abertos por ultimo */
static float falta_abrir;                /* passos ate abrir o proximo */
static float falta_marca;                /* passos ate o passo aberto comecar (a tela) */
static uint32_t marca, acabou;
static volatile uint32_t pede_toca, pede_secao = SEC_NENHUMA;
enum { P_NADA, P_TOCA, P_PARA };

/* o relogio de fora */
static float ext_inc, ext_int, ext_silencio;
static float ext_erro;                   /* onde os clocks dizem que estamos menos onde estamos, em passos */
static float ext_visto;                  /* o mesmo na chegada do ultimo clock: entre clocks ext_erro e um serrote */
static uint32_t ext_n, ext_armado;

static uint32_t sorte = 0x9E3779B9u;
static float acaso(void)                 /* -1..1, mais provavel perto de 0 */
{
    float a, b;
#ifdef SEQ_TESTE
    if (seq_teste_exato)
        return 0.0f;
#endif
    sorte = sorte * 1664525u + 1013904223u;
    a = (float)(int32_t)sorte * (1.0f / 2147483648.0f);
    sorte = sorte * 1664525u + 1013904223u;
    b = (float)(int32_t)sorte * (1.0f / 2147483648.0f);
    return 0.5f * (a + b);
}

#ifdef SEQ_TESTE
int seq_teste_exato;
void (*seq_teste)(const toque_t *t, float forca, uint32_t amostra);
static uint32_t amostras;
#endif

static uint32_t rit;                     /* o ritmo que toca: segue seq_aj.ritmo na virada do compasso */
static uint32_t rit_pedido(void) { return seq_aj.ritmo < NRITMOS ? seq_aj.ritmo : 0u; }
static const ritmo_t *ritmo(void) { return &RITMOS[rit]; }

static void abre(float daqui)            /* os toques do passo prox para a espera; ele comeca daqui a `daqui` passos */
{
    const padrao_t *p = &ritmo()->secao[sec];
    uint32_t i;
    for (i = 0; i < p->n && nesp < NESPERA; i++) {
        const toque_t *t = &p->toques[i];
        float f;
        if (t->passo != prox)
            continue;
        f = daqui + (float)t->desvio * 0.01f + ACASO_TEMPO * acaso();
        esp[nesp].falta = f > 0.0f ? f : 0.0f;
        f = (float)t->forca * (1.0f / 127.0f) * (1.0f + ACASO_FORCA * acaso());
        esp[nesp].forca = f < 1.0f ? f : 1.0f;
        esp[nesp++].t = t;
    }
    marca = prox;
    falta_marca = daqui;
}

static void comeca(void)
{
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
    seq_es.variacao = SEC_A;
    para();
}

void seq_corta(void)
{
    para();
    pede_toca = P_NADA;
    pede_secao = SEC_NENHUMA;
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
    if (desde > 300.0f && desde < 4500.0f) {                 /* entre 25 e 367 BPM */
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
            for (k = 0; k < nesp;) {
                if (esp[k].falta < meia) {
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
            q = (uint32_t)(perto / inc + 0.5f);
            m = q < 1u ? 1u : q < m ? q : m;
            anda = (float)m * inc;
            for (k = 0; k < nesp; k++)
                esp[k].falta -= anda;
            falta_abrir -= anda;
            if (falta_marca >= 0.0f)
                falta_marca = fm_maxf(falta_marca - anda, 0.0f);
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
