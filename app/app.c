/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: a tela, os controles, os ajustes salvos e a saida de audio. Parte da unidade unica da plataforma
 * (base/device/unity.c, base/host/plat_host.c); a percussao e o sequenciador sao unidades proprias (dsp/). */
#include "fastmath.h"
#include "dsp/ritmo.h"
#include "dsp/perc.h"
#include "dsp/tom.h"
#include "dsp/seq.h"

/* --------------------------------------------------------------- ajustes --- */
#define AJ_MAGIA 0x42425142u             /* "BQBB": outro valor carrega os padroes */
#define AJ_MAGIA_A 0x41425142u           /* "BQBA", ate a 0.1: sem o forro e o arrocha, que entraram no meio, e sem o
                                          * os solos do steel drum em diante: vol[] acabava no pifano */
#define NINST (NVOZES + NSOLOS)          /* os instrumentos do SELECT: as vozes da percussao e os solos */
#define VOL_MAX 200
typedef struct {
    uint32_t magia;
    uint8_t ritmo, bpm;
    uint8_t vol_perc, com_intro, variacao;
    uint8_t modo, solo;
    int8_t oitava;                       /* do solo, -1..2 */
    uint8_t inst, vol[NINST];            /* o escolhido no SELECT; o volume de cada um, 0..200 %, 100 = o afinado */
} ajustes_t;
#define AJ_TAM_A 36u                     /* o tamanho dos ajustes "BQBA" da 0.1: ate vol[19] (o pifano) */
_Static_assert(sizeof(ajustes_t) >= AJ_TAM_A, "os ajustes encolheram: mude a conversao dos da 0.1");
enum { M_SOLO, M_BATERIA, NMODOS };
static ajustes_t aj;
static uint8_t aj_mudou;                 /* SAVE aceso */
static uint8_t solo_usado;               /* o ultimo solo tocado ou ajustado: o SELECT volta a ele se so passou por outro */

static void aj_aplica(void)
{
    seq_aj.ritmo = aj.ritmo;
    seq_aj.bpm = aj.bpm;
    seq_aj.com_intro = aj.com_intro;
}

/* o SELECT anda so pelos instrumentos do ritmo, e pelos solos */
static uint32_t inst_lugar(void)         /* onde esta o escolhido nessa lista; nvozes + NSOLOS: nao esta */
{
    const ritmo_t *r = &RITMOS[aj.ritmo];
    uint32_t i;
    if (aj.inst >= NVOZES)
        return r->nvozes + (uint32_t)aj.inst - NVOZES;
    for (i = 0; i < r->nvozes; i++)
        if (r->vozes[i] == aj.inst)
            return i;
    return r->nvozes + (uint32_t)NSOLOS;
}

static int vol_ruim(void)
{
    uint32_t i;
    for (i = 0; i < NINST; i++)
        if (aj.vol[i] > VOL_MAX)
            return 1;
    return aj.inst >= NINST || (aj.ritmo < NRITMOS && inst_lugar() >= RITMOS[aj.ritmo].nvozes + (uint32_t)NSOLOS);
}

static void aj_carrega(void)
{
    uint32_t i;
    int n = plat_store_load(OBJ_AJUSTES, &aj, sizeof aj), lido = n == (int)sizeof aj;
    if (n == (int)AJ_TAM_A && aj.magia == AJ_MAGIA_A) {
        /* ajustes da 0.1, com 36 bytes: o comeco e o mesmo. Os ritmos depois do baiao andam um (o forro), o funk anda dois (o arrocha,
         * depois do piseiro), e os volumes dos solos que nao havia (do steel drum em diante) comecam em
         * 100 % */
        static const uint8_t DA_01[] = {0, 2, 3, 4, 5, 6, 7, 8, 10};   /* o numero na 0.1 -> o de agora */
        aj.magia = AJ_MAGIA;
        if (aj.ritmo < sizeof DA_01)
            aj.ritmo = DA_01[aj.ritmo];
        for (i = NVOZES + SOLO_STEEL; i < NINST; i++)
            aj.vol[i] = 100;
        lido = 1;
    }
    if (!lido || aj.magia != AJ_MAGIA || aj.ritmo >= NRITMOS
        || aj.bpm < BPM_MIN || aj.bpm > BPM_MAX || aj.vol_perc > 100u
        || aj.com_intro > 1u || (aj.variacao != SEC_A && aj.variacao != SEC_B)
        || aj.modo >= NMODOS || aj.solo >= NSOLOS || aj.oitava < -1 || aj.oitava > 2
        || vol_ruim()) {
        aj.magia = AJ_MAGIA;
        aj.ritmo = 0;
        aj.bpm = RITMOS[0].bpm;
        aj.vol_perc = 80;
        aj.com_intro = 1;
        aj.variacao = SEC_A;
        aj.modo = M_SOLO;
        aj.solo = SOLO_SANFONA;
        aj.oitava = 0;
        aj.inst = VOZ_MACETA;
        for (i = 0; i < NINST; i++)
            aj.vol[i] = 100;
    }
    solo_usado = aj.solo;
    aj_aplica();
    seq_pede_secao(aj.variacao);
}

/* ----------------------------------------------------------------- audio --- */
/* o que as teclas mandam: o laco principal poe, o audio tira. Byte alto: o que e; depois, ate tres numeros */
enum { E_PERC, E_SOLO, E_SOLO_SOLTA, E_SOLTA_TUDO };
#define NFILA 64u                        /* cabem as 27 teclas apertadas e soltas de uma vez */
static volatile uint32_t fila_toque[NFILA], fila_w, fila_r;
static void manda(uint32_t tipo, uint32_t x, uint32_t y, uint32_t vel)
{
    uint32_t w = fila_w;
    if (w - fila_r >= NFILA)
        return;
    fila_toque[w % NFILA] = x | y << 8 | vel << 16 | tipo << 24;
    fila_w = w + 1u;
}
static void atende(void)                 /* no render */
{
    while (fila_r != fila_w) {
        uint32_t t = fila_toque[fila_r % NFILA], x = t & 255u;
        float f = (float)(t >> 16 & 127u) * (1.0f / 127.0f);
        switch (t >> 24) {
        case E_PERC: perc_toca(x, t >> 8 & 255u, f); break;
        case E_SOLO: tom_solo_liga(x, f, t >> 8 & 255u); break;
        case E_SOLO_SOLTA: tom_solo_desliga(x); break;
        default: tom_solo_solta(); break;
        }
        fila_r++;
    }
}

static void midi_nota(uint32_t nota, uint32_t vel)           /* percussao General MIDI, no canal 10 */
{
    /* 67 e 68 sao os agogos do General MIDI: no maracatu tocam o gongue, nos outros ritmos o agogo */
    static const uint8_t MAPA[][3] = {
        {35, VOZ_MACETA, ART_ABAFADO}, {36, VOZ_MACETA, ART_ABERTO}, {37, VOZ_BACALHAU, ART_ABAFADO},
        {38, VOZ_BACALHAU, ART_ABERTO}, {80, VOZ_TRIANGULO, ART_ABAFADO}, {81, VOZ_TRIANGULO, ART_ABERTO},
        {41, VOZ_ALFAIA, ART_ABERTO}, {43, VOZ_ALFAIA, ART_ABAFADO}, {40, VOZ_CAIXA, ART_ABERTO}, {39, VOZ_CAIXA, ART_ABAFADO},
        {68, VOZ_GONGUE, ART_ABERTO}, {67, VOZ_GONGUE, ART_ABAFADO}, {70, VOZ_AGBE, ART_ABERTO}, {82, VOZ_AGBE, ART_ABAFADO},
        {87, VOZ_SURDO, ART_ABERTO}, {86, VOZ_SURDO, ART_ABAFADO}, {54, VOZ_PANDEIRO, ART_ABERTO}, {42, VOZ_PANDEIRO, ART_ABAFADO},
        {33, VOZ_BUMBO, ART_ABERTO}, {34, VOZ_BUMBO, ART_ABAFADO}, {31, VOZ_CAIXA_ELET, ART_ABERTO}, {32, VOZ_CAIXA_ELET, ART_ABAFADO},
        {46, VOZ_CHIMBAL, ART_ABERTO}, {44, VOZ_CHIMBAL, ART_ABAFADO},
        {50, VOZ_TOM, 0}, {48, VOZ_TOM, 1}, {47, VOZ_TOM, 2}, {45, VOZ_TOM, 3}, {29, VOZ_TOM, 4}, {30, VOZ_TOM, 5},
        {25, VOZ_808, ART_ABERTO}, {26, VOZ_808, ART_ABAFADO}, {64, VOZ_TUM, ART_ABERTO}, {66, VOZ_TUM, ART_ABAFADO},
        {63, VOZ_TA, ART_ABERTO}, {62, VOZ_TA, ART_ABAFADO}, {28, VOZ_PALMA, ART_ABERTO}, {27, VOZ_PALMA, ART_ABAFADO},
    };
    const ritmo_t *r = &RITMOS[aj.ritmo];
    uint32_t i, gongue = 0;
    for (i = 0; i < r->nvozes; i++)
        gongue |= r->vozes[i] == VOZ_GONGUE;
    for (i = 0; i < sizeof MAPA / sizeof MAPA[0]; i++)
        if (MAPA[i][0] == nota)
            perc_toca(MAPA[i][1] == VOZ_GONGUE && !gongue ? VOZ_AGOGO : MAPA[i][1], MAPA[i][2], (float)vel * (1.0f / 127.0f));
}

#ifdef PLAT_HOST                         /* no simulador plat_ticks24 e o relogio do computador, nao o simulado */
static uint32_t quadros;
#define T_CHEGOU (quadros)
#define T_AGORA (quadros)
#define T_AMOSTRAS 1.0f
#else
#define T_CHEGOU plat_midi_in_t24()
#define T_AGORA plat_ticks24()
#define T_AMOSTRAS (TAXA / 24000000.0f)  /* de 24 MHz para amostras */
#endif

static void midi_entra(void)
{
    static uint32_t ultimo;
    uint32_t pkt;
    int porta;
    while (plat_midi_in(&pkt, &porta)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (st == 0xF8u) {
            uint32_t t = T_CHEGOU;
            seq_clock((float)(int32_t)(T_AGORA - t) * T_AMOSTRAS, (float)(t - ultimo) * T_AMOSTRAS);
            ultimo = t;
        } else if (st == 0xFAu || st == 0xFBu) {
            seq_externo(1);
        } else if (st == 0xFCu) {
            seq_externo(0);
        } else if (st == 0x99u) {
            if (d2)
                midi_nota(d1, d2);
        } else if ((st & 0xF0u) == 0x90u && d2) {            /* os outros canais: a melodia */
            solo_usado = aj.solo;
            tom_solo_liga(d1, (float)d2 * (1.0f / 127.0f), aj.solo);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            if (st != 0x89u)
                tom_solo_desliga(d1);
        } else if ((st & 0xF0u) == 0xB0u && (d1 == 123u || d1 == 120u)) {
            tom_solo_solta();
        }
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float l[APP_BLOCK], r[APP_BLOCK], tl[APP_BLOCK], tr[APP_BLOCK], ganho;
    float alvo = (float)aj.vol_perc * 0.01f, fora = (float)master_q12 * (8300000.0f / 4096.0f);
    static float fora_ja;
    uint32_t i;
    alvo *= alvo * 1.6f;
    midi_entra();
#ifdef PLAT_HOST
    quadros += n;
#endif
    atende();
    for (i = 0; i < n; i++)
        l[i] = r[i] = tl[i] = tr[i] = 0.0f;
    for (i = 0; i < NVOZES; i++)
        perc_volume(i, (float)aj.vol[i] * 0.01f);
    for (i = 0; i < NSOLOS; i++)
        tom_volume(i, (float)aj.vol[NVOZES + i] * 0.01f);
    seq_render(l, r, tl, tr, n);
    for (i = 0; i < n; i++) {
        float a, b;
        ganho += (alvo - ganho) * 0.004f;                    /* ~5 ms: girar o volume nao estala */
        fora_ja += (fora - fora_ja) * 0.004f;
        a = fm_clampf(l[i] * ganho + tl[i], -1.5f, 1.5f);
        b = fm_clampf(r[i] * ganho + tr[i], -1.5f, 1.5f);
        lr[2 * i] = (int32_t)((a - a * a * a * (4.0f / 27.0f)) * fora_ja);        /* saturacao suave, ate 1 */
        lr[2 * i + 1] = (int32_t)((b - b * b * b * (4.0f / 27.0f)) * fora_ja);
    }
}

void app_panic(void) { seq_corta(); }

void app_init(void)
{
    seq_inicia();
    aj_carrega();
}

/* ----------------------------------------------------------------- texto --- */
/* As fontes da plataforma so tem ASCII: os acentos do portugues sao desenhados por cima da letra. UTF-8, maiusculas. */
enum { AC_NADA, AC_AGUDO, AC_GRAVE, AC_CIRC, AC_TIL, AC_CEDILHA };
static uint32_t letra(const char **s, uint32_t *acento)
{
    static const char BASE[] = "AAAA??" "?CEEE??I???" "??OOO??" "??U?" "???";    /* de U+00C0 a U+00DE */
    static const uint8_t AC[] = {AC_GRAVE, AC_AGUDO, AC_CIRC, AC_TIL, 0, 0, 0, AC_CEDILHA, AC_GRAVE, AC_AGUDO, AC_CIRC, 0, 0,
                                 AC_AGUDO, 0, 0, 0, 0, 0, AC_AGUDO, AC_CIRC, AC_TIL, 0, 0, 0, 0, AC_AGUDO, 0, 0, 0, 0};
    uint32_t c = (uint8_t)*(*s)++;
    *acento = AC_NADA;
    if (c == 0xC3u && **s) {
        uint32_t k = ((uint8_t)*(*s)++ & 0x1Fu);             /* minusculas (U+00E0..) caem nas maiusculas */
        if (k < sizeof AC) {
            *acento = AC[k];
            return (uint8_t)BASE[k];
        }
        return '?';
    }
    return c;
}

static int32_t larg(const felucca_font_t *f, const char *s)
{
    char t[2] = {0, 0};
    uint32_t a;
    int32_t w = 0;
    while (*s) {
        t[0] = (char)letra(&s, &a);
        w += text_w(f, t);
    }
    return w;
}

static int32_t texto(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    char t[2] = {0, 0};
    uint32_t a;
    while (*s) {
        int32_t nx, m, e = f->h > 24 ? 2 : 1, i, topo = y + (f->h * 5) / 24;    /* topo: acima das maiusculas */
        t[0] = (char)letra(&s, &a);
        nx = cv_text(x, y, f, t, c);
        m = (x + nx) / 2;
        for (i = 0; a && i < 3; i++)
            switch (a) {
            case AC_AGUDO: cv_rect(m + (1 - i) * e, topo - (3 - i) * e, e + 1, e, c); break;
            case AC_GRAVE: cv_rect(m - (1 - i) * e, topo - (3 - i) * e, e + 1, e, c); break;
            case AC_CIRC: cv_rect(m - i * e, topo - (3 - i) * e, e, e, c);
                          cv_rect(m + i * e, topo - (3 - i) * e, e, e, c); break;
            case AC_TIL: cv_rect(m + (2 * i - 3) * e, topo - (i == 1 ? 2 : i ? 2 : 2) * e - (i == 0 ? e : 0), 2 * e, e, c);
                         break;
            default: cv_rect(m - (i == 2 ? e : 0), y + f->h - (f->h * 5) / 24 + i * e, e + 1, e, c); break;
            }
        x = nx;
    }
    return x;
}

static void junta(char *d, const char *s, uint32_t cabe)     /* d += s, d com cabe bytes */
{
    uint32_t n = 0;
    while (d[n])
        n++;
    while (*s && n + 1u < cabe)
        d[n++] = *s++;
    d[n] = 0;
}
static void numero(char *d, uint32_t v, uint32_t cabe)       /* d += v */
{
    char t[11];
    uint32_t n = sizeof t - 1u;
    t[n] = 0;
    do
        t[--n] = (char)('0' + v % 10u);
    while ((v /= 10u) && n);
    junta(d, t + n, cabe);
}

/* -------------------------------------------------------------- controles --- */
static struct {
    char msg[40];                        /* um aviso no rodape, por um momento */
    uint32_t msg_ate;
    uint32_t teclas, botoes;
    uint8_t soltar[NKEYS][2];            /* o que cada tecla presa manda ao soltar: evento e nota */
    uint32_t vez;                        /* o ultimo passo desenhado */
    uint8_t tudo;
    int8_t mexeu;                        /* o knob girado por ultimo (a coluna no rodape, 0..2), aceso ate mexeu_ate; -1 */
    uint32_t mexeu_ate;
} ui;

void app_say(const char *a, const char *b)
{
    char t[40];
    const char *s = ui.msg;
    uint32_t n = 0, ac;
    ui.msg[0] = 0;
    junta(ui.msg, a ? a : "", sizeof ui.msg);
    if (b && *b) {
        junta(ui.msg, " ", sizeof ui.msg);
        junta(ui.msg, b, sizeof ui.msg);
    }
    ui.msg_ate = plat_ms() + 1500u;
    ui.tudo = 1;
    if (ann_on()) {                      /* o leitor de tela: sem acentos */
        while (*s && n + 1u < sizeof t)
            t[n++] = (char)letra(&s, &ac);
        t[n] = 0;
        ann_say(t, 0, ANN_NOW);
    }
}

static void diz(const char *nome, uint32_t v, const char *un)
{
    char t[16];
    t[0] = 0;
    numero(t, v, sizeof t);
    junta(t, un, sizeof t);
    app_say(nome, t);
}

static const char *const MODO_NOME[NMODOS] = {"SOLO", "BATERIA"};
static const char *const SOLO_NOME[NSOLOS] = {"SANFONA", "PÍFANO", "STEEL DRUM", "BUZINA", "ÓRGÃO", "GUITARRA"};
static const char *const INST_NOME[NINST] = {"MACETA", "BACALHAU", "TRIÂNGULO", "ALFAIA", "CAIXA", "GONGUÊ", "AGBÊ",
                                               "SURDO", "PANDEIRO", "BUMBO", "CAIXA", "CHIMBAL", "TOM", "AGOGÔ",
                                               "808", "GRAVE", "AGUDO", "PALMA", "SANFONA", "PÍFANO",
                                               "STEEL DRUM", "BUZINA", "ÓRGÃO", "GUITARRA"};
static const char *const SEC_NOME[NSECOES] = {"INTRO", "A", "B", "VIRADA", "FINAL"};
static const uint8_t SEC_BOTAO[NSECOES] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT};   /* os cinco da fileira de cima */

/* o modo bateria: as 27 teclas em zonas, do grave ao agudo, com os instrumentos do ritmo escolhido */
static void zona(uint32_t k, uint32_t *voz, uint32_t *art)
{
    const ritmo_t *r = &RITMOS[aj.ritmo];
    if (r->vozes[0] != VOZ_MACETA) {     /* 9 teclas para o primeiro, as outras 18 repartidas; metade forte, metade fraca */
        uint32_t cada = k < 9u ? 9u : 18u / (r->nvozes - 1u), q = k < 9u ? k : (k - 9u) % cada;
        *voz = r->vozes[k < 9u ? 0u : 1u + (k - 9u) / cada];
        *art = q < (cada + 1u) / 2u ? ART_ABERTO : ART_ABAFADO;
        if (*voz == VOZ_TOM)             /* uma tecla por altura, do grave ao agudo */
            *art = NTONS - 1u - q % NTONS;
        return;
    }
    /* no forro: maceta 9, bacalhau 6, agogo 6 (grave e aguda) e triangulo 6 (abafado e aberto) */
    *voz = k < 9u ? VOZ_MACETA : k < 15u ? VOZ_BACALHAU : k < 21u ? VOZ_AGOGO : VOZ_TRIANGULO;
    *art = k < 5u || (k >= 9u && k < 18u) || k >= 24u ? ART_ABERTO : ART_ABAFADO;
}

static void tecla(uint32_t k, int apertou, uint32_t vel)
{
    uint32_t nota = 53u + k, voz, art;   /* a tecla 0 e o fa 2, MIDI 53 */
    if (!apertou) {                      /* solta o que apertou, mesmo que o modo ou a oitava tenham mudado */
        if (ui.soltar[k][0])
            manda(ui.soltar[k][0], ui.soltar[k][1], 0, 0);
        ui.soltar[k][0] = 0;
        return;
    }
    if (aj.modo == M_BATERIA) {
        zona(k, &voz, &art);
        manda(E_PERC, voz, art, vel);
        ui.soltar[k][0] = 0;
    } else {
        nota = (uint32_t)((int32_t)nota + 12 * aj.oitava);
        solo_usado = aj.solo;
        manda(E_SOLO, nota, aj.solo, vel);
        ui.soltar[k][0] = E_SOLO_SOLTA;
        ui.soltar[k][1] = (uint8_t)nota;
    }
}

static void botao(uint32_t k)
{
    uint32_t s;
    for (s = 0; s < NSECOES; s++)
        if (k == SEC_BOTAO[s])
            break;
    if (s < NSECOES) {
        if (s == SEC_A || s == SEC_B) {
            if (aj.variacao != s)
                aj_mudou = 1;
            aj.variacao = (uint8_t)s;
        } else if (!seq_es.tocando) {
            if (s == SEC_INTRO) {        /* parado: com ou sem introducao no proximo PLAY */
                aj.com_intro ^= 1u;
                aj_mudou = 1;
                aj_aplica();
                app_say("INTRO", aj.com_intro ? "LIGADA" : "DESLIGADA");
            } else {
                app_say("APERTE PLAY", "");
            }
            return;
        }
        seq_pede_secao(s);
        ui.tudo = 1;
        return;
    }
    if (k == B_PLAY) {
        seq_pede_toca(!seq_es.tocando);
    } else if (k == B_SAVE) {
        if (plat_store_save(OBJ_AJUSTES, &aj, sizeof aj) == 0) {
            aj_mudou = 0;
            app_say("SALVO", "");
        } else {
            app_say("ERRO AO SALVAR", "");
        }
    } else if (k == B_HOME) {
        aj.modo = (uint8_t)((aj.modo + 1u) % NMODOS);
        manda(E_SOLTA_TUDO, 0, 0, 0);
        aj_mudou = 1;
        app_say("MODO", MODO_NOME[aj.modo]);
    } else if (k == B_OCTDN || k == B_OCTUP) {
        int32_t o = clamp(aj.oitava + (k == B_OCTUP ? 1 : -1), -1, 2);
        if (o != aj.oitava)
            aj_mudou = 1;
        aj.oitava = (int8_t)o;
        app_say("OITAVA", o < 0 ? "-1" : o == 0 ? "0" : o == 1 ? "+1" : "+2");
    } else {
        app_say("SEM FUNÇÃO AINDA", "");
    }
}

static void gira(uint32_t k, int32_t e)
{
    static const uint8_t PASSO5 = 5;
    uint32_t i;
    int knob = -1;
    switch (k) {
    case EN_K1:
        if (seq_es.externo) {
            app_say("RELÓGIO EXTERNO", "");
            return;
        }
        aj.bpm = (uint8_t)clamp(aj.bpm + e, BPM_MIN, BPM_MAX);
        diz("ANDAMENTO", aj.bpm, "");
        knob = 0;
        break;
    case EN_K2:
        app_say("SEM FUNÇÃO AINDA", "");
        return;
    case EN_K3:
        aj.vol_perc = (uint8_t)clamp(aj.vol_perc + e * PASSO5, 0, 100);
        diz("PERCUSSÃO", aj.vol_perc, "%");
        knob = 1;
        break;
    case EN_K4:                          /* o volume do instrumento escolhido no SELECT */
        aj.vol[aj.inst] = (uint8_t)clamp(aj.vol[aj.inst] + e * PASSO5, 0, VOL_MAX);
        if (aj.inst >= NVOZES)
            solo_usado = aj.solo;
        diz(INST_NOME[aj.inst], aj.vol[aj.inst], "%");
        knob = 2;
        break;
    case EN_SELECT:
        {
            const ritmo_t *r = &RITMOS[aj.ritmo];
            int32_t n = r->nvozes + (int32_t)NSOLOS;
            i = (inst_lugar() + (uint32_t)(e % n + n)) % (uint32_t)n;
            aj.inst = (uint8_t)(i < r->nvozes ? r->vozes[i] : NVOZES + i - r->nvozes);
        }
        /* um solo: as teclas passam a toca-lo, para ouvir o que se ajusta */
        aj.solo = aj.inst >= NVOZES ? (uint8_t)(aj.inst - NVOZES) : solo_usado;
        app_say("INSTRUMENTO:", INST_NOME[aj.inst]);
        break;
    case EN_PRESET:
        i = (aj.ritmo + (uint32_t)(e % (int32_t)NRITMOS + (int32_t)NRITMOS)) % NRITMOS;   /* da a volta */
        aj.ritmo = (uint8_t)i;
        if (inst_lugar() >= RITMOS[i].nvozes + (uint32_t)NSOLOS)
            aj.inst = RITMOS[i].vozes[0];                    /* o escolhido nao toca neste ritmo */
        if (!seq_es.tocando)             /* tocando, o andamento fica: quem toca e que manda */
            aj.bpm = RITMOS[i].bpm;
        app_say(RITMOS[i].nome, "");
        break;
    default:                             /* ALGORITHM: o instrumento solo */
        aj.solo = (uint8_t)((aj.solo + (uint32_t)(e % (int32_t)NSOLOS + (int32_t)NSOLOS)) % NSOLOS);
        solo_usado = aj.solo;
        if (aj.inst >= NVOZES)
            aj.inst = (uint8_t)(NVOZES + aj.solo);
        app_say("SOLO:", SOLO_NOME[aj.solo]);
        break;
    }
    aj_aplica();
    aj_mudou = 1;
    ui.mexeu = (int8_t)knob;
    ui.mexeu_ate = plat_ms() + 900u;
}

static void entrada(void)
{
    uint32_t teclas, botoes = plat_buttons(), k, luz = 0;
    touch_poll();
    teclas = touch_keys();
    for (k = 0; k < NKEYS; k++)
        if ((teclas ^ ui.teclas) >> k & 1u)
            tecla(k, (int)(teclas >> k & 1u), touch_vel(k));
    for (k = 0; k < NB; k++)
        if ((botoes & ~ui.botoes) >> k & 1u)
            botao(k);
    for (k = 0; k < NE; k++) {
        int32_t e = plat_enc((int)k);
        if (e)
            gira(k, e);
    }
    ui.teclas = teclas;
    ui.botoes = botoes;
    /* luzes: a secao que toca; a que espera pisca */
    if (seq_es.tocando) {
        luz |= 1u << B_PLAY | 1u << SEC_BOTAO[seq_es.secao % NSECOES];
        if (seq_es.fila < NSECOES && (plat_ms() >> 7 & 1u))
            luz |= 1u << SEC_BOTAO[seq_es.fila];
    } else {
        luz |= 1u << SEC_BOTAO[aj.variacao] | (aj.com_intro ? 1u << SEC_BOTAO[SEC_INTRO] : 0u);
    }
    plat_glow(1);
    plat_leds(luz | botoes | (aj_mudou ? 1u << B_SAVE : 0u), teclas);
}

void app_input_only(void) { entrada(); }

/* ------------------------------------------------------------------ tela --- */
static void desenha_topo(void)
{
    char t[16];
    int32_t x;
    cv_begin(240, 52, C_BLACK);
    x = texto(8, 2, &FONT_XS, MODO_NOME[aj.modo], C_GRAY);
    texto(x + 10, 2, &FONT_XS, seq_es.tocando ? "TOCANDO" : "PARADO", seq_es.tocando ? C_HI : C_DIM);
    if (seq_es.externo)
        texto(232 - larg(&FONT_XS, "MIDI"), 2, &FONT_XS, "MIDI", C_HI);
    {                                    /* um nome comprido vai numa letra menor; o que ainda vai entrar, em ambar */
        const char *nome = RITMOS[aj.ritmo].nome;
        int cabe = larg(&FONT_L, nome) <= 140;
        texto(8, cabe ? 19 : 25, cabe ? &FONT_L : &FONT_M, nome,
              seq_es.tocando && seq_es.ritmo != aj.ritmo ? C_AMB : C_WHITE);
    }
    t[0] = 0;
    numero(t, seq_es.externo ? (seq_es.bpm10 + 5u) / 10u : aj.bpm, sizeof t);
    x = 232 - larg(&FONT_XS, "BPM");
    texto(x, 34, &FONT_XS, "BPM", C_GRAY);
    texto(x - 6 - larg(&FONT_L, t), 19, &FONT_L, t, C_HI);
    cv_blit(0, 0);
}

static void desenha_secoes(void)
{
    static const uint8_t W[NSECOES] = {50, 34, 34, 60, 46};
    uint32_t s;
    int32_t x = 2;
    cv_begin(240, 22, C_BLACK);
    for (s = 0; s < NSECOES; s++) {
        int agora = seq_es.tocando ? seq_es.secao == s : aj.variacao == s;
        int espera = seq_es.tocando ? seq_es.fila == s : s == SEC_INTRO && aj.com_intro;
        cv_rect(x, 0, W[s], 20, agora ? C_HI : espera ? C_AMB : C_LINE);
        if (espera && !agora)            /* vem a seguir: so o contorno */
            cv_rect(x + 2, 2, W[s] - 4, 16, C_BLACK);
        texto(x + (W[s] - larg(&FONT_XS, SEC_NOME[s])) / 2, 3, &FONT_XS, SEC_NOME[s],
              agora ? C_BLACK : espera ? C_AMB : C_GRAY);
        x += W[s] + 3;
    }
    cv_blit(0, 52);
}

static void desenha_solo(void)           /* o instrumento que as teclas tocam, e a oitava */
{
    cv_begin(240, 26, C_BLACK);
    if (aj.modo == M_SOLO) {
        int32_t x = texto(8, 8, &FONT_XS, "SOLO", aj.inst >= NVOZES ? C_WHITE : C_GRAY);
        x = texto(x + 8, 5, &FONT_B, SOLO_NOME[aj.solo], C_HI);
        if (aj.oitava)
            texto(x + 8, 8, &FONT_XS, aj.oitava < 0 ? "OITAVA -1" : aj.oitava == 1 ? "OITAVA +1" : "OITAVA +2", C_HI);
    }
    cv_blit(0, 76);
}

static void desenha_grade(void)          /* os toques da secao, uma linha por voz, e onde estamos */
{
    static const char *const NOME[NVOZES] = {"MAC", "BAC", "TRI", "ALF", "CAI", "GON", "AGB", "SUR", "PAN", "BUM", "CAI", "CHI", "TOM", "AGO",
                                                   "808", "GRA", "AGU", "PAL"};
    uint32_t sec = seq_es.tocando ? seq_es.secao % NSECOES : aj.variacao, i, j;
    const ritmo_t *r = &RITMOS[seq_es.tocando ? seq_es.ritmo : aj.ritmo];
    const padrao_t *p = &r->secao[sec];
    uint32_t np = (uint32_t)p->compassos * r->passos;
    int32_t dx = np > 16u ? 6 : np > 8u ? 12 : 24, x0 = 40, alto = r->nvozes > 3u ? 21 : 27, cheia = alto - 9;
    cv_begin(240, 84, C_BLACK);
    if (seq_es.tocando)
        cv_rect(x0 + (int32_t)seq_es.passo * dx, 0, dx - 1, 84, C_LINE);
    for (j = 0; j < r->nvozes; j++) {
        uint32_t v = r->vozes[j];
        int32_t y = (int32_t)(r->nvozes - 1u - j) * alto + (alto > 21 ? 4 : 0), b = y + alto - 5;    /* o grave embaixo */
        texto(6, b - (alto > 21 ? 17 : 15), &FONT_XS, NOME[v], aj.inst == v ? C_WHITE : C_GRAY);   /* branco: o do SELECT */
        for (i = 0; i < np; i++)
            cv_rect(x0 + (int32_t)i * dx + dx / 2 - 1, b - 2, 2, 2, i % 4u ? C_DIM : C_GRAY);
        for (i = 0; i < p->n; i++) {     /* a altura e a forca; cheio = aberto, so o contorno = abafado */
            const toque_t *t = &p->toques[i];
            int32_t h = 4 + t->forca * (cheia - 4 + (alto > 21 ? 4 : 2)) / 127, x = x0 + t->passo * dx + 1, w = dx - 3;
            int soa = seq_es.tocando && t->passo == seq_es.passo;
            if (t->voz != v)
                continue;
            cv_rect(x, b - h, w, h, soa ? C_WHITE : t->art == ART_ABERTO ? C_HI : C_AMB);
            if (t->art == ART_ABAFADO && t->voz != VOZ_TOM && h > 4 && w > 4)   /* no tom a articulacao e a altura */
                cv_rect(x + 2, b + 2 - h, w - 4, h - 4, C_BLACK);
        }
    }
    cv_rect(x0 + (int32_t)(np / 2u) * dx - 1, 0, np > 8u ? 1 : 0, 84, C_DIM);   /* o meio da secao */
    cv_blit(0, 104);
}

static void desenha_rodape(void)
{
    const char *nome[3] = {"K1 TEMPO", "K3 PERC", INST_NOME[aj.inst]};
    uint32_t v[3], i;
    v[0] = aj.bpm;
    v[1] = aj.vol_perc;
    v[2] = aj.vol[aj.inst];
    cv_begin(240, 48, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    for (i = 0; i < 3u; i++) {
        char t[8];
        int lit = ui.mexeu == (int)i;
        t[0] = 0;
        numero(t, v[i], sizeof t);
        if (i)
            junta(t, "%", sizeof t);
        int32_t x = 6 + (int32_t)i * 75;
        if (i == 2u)
            x = texto(x, 3, &FONT_XS, "K4 ", lit ? C_HI : C_GRAY);
        texto(x, 3, &FONT_XS, nome[i], lit ? C_HI : C_GRAY);
        texto(6 + (int32_t)i * 75, 15, &FONT_B, t, lit ? C_WHITE : C_HI);
    }
    if (ui.msg_ate)
        texto(6, 33, &FONT_XS, ui.msg, C_WHITE);
    else {
        const ritmo_t *r = &RITMOS[aj.ritmo];
        char t[48] = "TECLAS: ";
        if (aj.modo == M_SOLO)
            junta(t, "MELODIA", sizeof t);
        for (i = 0; aj.modo == M_BATERIA && i < r->nvozes; i++) {
            if (i)
                junta(t, r->nvozes > 3u ? " " : "  ", sizeof t);
            junta(t, INST_NOME[r->vozes[i]], sizeof t);
        }
        texto(6, 33, &FONT_XS, t, C_DIM);
    }
    cv_blit(0, 192);
}

void app_ui_init(void)
{
    touch_on(1);
    palette_set(1);                      /* ambar */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.mexeu = -1;
    ui.tudo = 1;
}

static void fala_tudo(void)              /* um leitor de tela que acabou de chegar ouve a tela inteira */
{
    if (ann_on() && ann_where()) {
        char t[64] = APP_NAME ". ";
        const char *s = RITMOS[aj.ritmo].nome;
        uint32_t n = 11, a;
        while (*s && n < 30u)
            t[n++] = (char)letra(&s, &a);
        t[n] = 0;
        junta(t, ". ", sizeof t);
        numero(t, aj.bpm, sizeof t);
        junta(t, " BPM. ", sizeof t);
        junta(t, seq_es.tocando ? "TOCANDO" : "PARADO", sizeof t);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

void app_frame(void)
{
    static uint32_t estado;              /* tudo o que o topo e as secoes mostram: redesenha quando muda */
    uint32_t agora = plat_ms(), e, vez;
    entrada();
    fala_tudo();
    if (ui.msg_ate && agora >= ui.msg_ate) {
        ui.msg_ate = 0;
        ui.tudo = 1;
    }
    if (ui.mexeu >= 0 && agora >= ui.mexeu_ate) {
        ui.mexeu = -1;
        ui.tudo = 1;
    }
    e = seq_es.tocando | seq_es.externo << 1 | seq_es.secao << 2 | (seq_es.fila & 15u) << 6
        | (seq_es.externo ? (seq_es.bpm10 + 5u) / 10u : 0u) << 10 | seq_es.ritmo << 24;
    vez = seq_es.vez;
    if (ui.tudo || e != estado) {
        desenha_topo();
        desenha_secoes();
    }
    if (ui.tudo || e != estado || vez != ui.vez)
        desenha_grade();
    if (ui.tudo) {
        desenha_solo();
        desenha_rodape();
    }
    ui.tudo = 0;
    ui.vez = vez;
    estado = e;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "tocando")) *got = (int)seq_es.tocando;
    else if (!strcmp(what, "externo")) *got = (int)seq_es.externo;
    else if (!strcmp(what, "secao")) *got = (int)seq_es.secao;
    else if (!strcmp(what, "ritmo")) *got = (int)seq_es.ritmo;
    else if (!strcmp(what, "pedido")) *got = aj.ritmo;
    else if (!strcmp(what, "fila")) *got = (int)seq_es.fila;
    else if (!strcmp(what, "passo")) *got = (int)seq_es.passo;
    else if (!strcmp(what, "bpm")) *got = (int)(seq_es.bpm10 + 5) / 10;
    else if (!strcmp(what, "perc")) *got = aj.vol_perc;
    else if (!strcmp(what, "inst")) *got = aj.inst;
    else if (!strcmp(what, "vol")) *got = aj.vol[aj.inst];
    else if (!strcmp(what, "modo")) *got = aj.modo;
    else if (!strcmp(what, "solo")) *got = aj.solo;
    else if (!strcmp(what, "oitava")) *got = aj.oitava;
    else if (!strcmp(what, "vozes")) *got = (int)tom_soando();
    else if (!strcmp(what, "intro")) *got = aj.com_intro;
    else if (!strcmp(what, "variacao")) *got = aj.variacao;
    else if (!strcmp(what, "mudou")) *got = aj_mudou;
    else return 0;
    return 1;
}
#endif
