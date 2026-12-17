/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: a tela, os controles, os ajustes salvos e a saida de audio. Parte da unidade unica da plataforma
 * (base/device/unity.c, base/host/plat_host.c); a percussao e o sequenciador sao unidades proprias (dsp/). */
#include "fastmath.h"
#include "dsp/ritmo.h"
#include "dsp/perc.h"
#include "dsp/acorde.h"
#include "dsp/tom.h"
#include "dsp/seq.h"

/* --------------------------------------------------------------- ajustes --- */
#define AJ_MAGIA 0x32425142u             /* "BQB2": outro valor carrega os padroes */
typedef struct {
    uint32_t magia;
    uint8_t ritmo, bpm, ginga, humaniza; /* ginga 0..200 %, humaniza 0..100 % */
    uint8_t vol_perc, com_intro, variacao, vol_ac;
    uint8_t modo, solo, com_acomp;
    int8_t oitava;                       /* do solo, -1..2 */
} ajustes_t;
enum { M_ARRANJO, M_SOLO, M_BATERIA, NMODOS };
static ajustes_t aj;
static uint8_t aj_mudou;                 /* SAVE aceso */

static void aj_aplica(void)
{
    seq_aj.ritmo = aj.ritmo;
    seq_aj.bpm = aj.bpm;
    seq_aj.ginga = aj.ginga;
    seq_aj.humaniza = aj.humaniza;
    seq_aj.com_intro = aj.com_intro;
    seq_aj.com_acomp = aj.com_acomp;
}

static void aj_carrega(void)
{
    if (plat_store_load(OBJ_AJUSTES, &aj, sizeof aj) != (int)sizeof aj || aj.magia != AJ_MAGIA || aj.ritmo >= NRITMOS
        || aj.bpm < BPM_MIN || aj.bpm > BPM_MAX || aj.ginga > GINGA_MAX || aj.humaniza > 100u || aj.vol_perc > 100u
        || aj.com_intro > 1u || (aj.variacao != SEC_A && aj.variacao != SEC_B)
        || aj.vol_ac > 100u || aj.modo >= NMODOS || aj.solo >= NSOLOS || aj.com_acomp > 1u || aj.oitava < -1 || aj.oitava > 2) {
        aj.magia = AJ_MAGIA;
        aj.ritmo = 0;
        aj.bpm = RITMOS[0].bpm;
        aj.ginga = 100;
        aj.humaniza = 30;
        aj.vol_perc = 80;
        aj.com_intro = 1;
        aj.variacao = SEC_A;
        aj.vol_ac = 70;
        aj.modo = M_ARRANJO;
        aj.solo = SOLO_SANFONA;
        aj.com_acomp = 1;
        aj.oitava = 0;
    }
    aj_aplica();
    seq_pede_secao(aj.variacao);
}

/* ----------------------------------------------------------------- audio --- */
/* o que as teclas mandam: o laco principal poe, o audio tira. Byte alto: o que e; depois, ate tres numeros */
enum { E_PERC, E_SOLO, E_SOLO_SOLTA, E_MAO, E_MAO_SOLTA, E_SOLTA_TUDO };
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
        case E_MAO: seq_mao(x, 1); break;
        case E_MAO_SOLTA: seq_mao(x, 0); break;
        default: tom_solo_solta(); seq_mao_solta(); break;
        }
        fila_r++;
    }
}

#define DIVISA 65                        /* o arranjador: abaixo do fa 3 (12 teclas) a mao do acorde, dali a melodia */

static void midi_nota(uint32_t nota, uint32_t vel)           /* percussao General MIDI, no canal 10 */
{
    static const uint8_t MAPA[][3] = {
        {35, VOZ_MACETA, ART_ABAFADO}, {36, VOZ_MACETA, ART_ABERTO}, {37, VOZ_BACALHAU, ART_ABAFADO},
        {38, VOZ_BACALHAU, ART_ABERTO}, {80, VOZ_TRIANGULO, ART_ABAFADO}, {81, VOZ_TRIANGULO, ART_ABERTO},
    };
    uint32_t i;
    for (i = 0; i < sizeof MAPA / sizeof MAPA[0]; i++)
        if (MAPA[i][0] == nota)
            perc_toca(MAPA[i][1], MAPA[i][2], (float)vel * (1.0f / 127.0f));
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
        } else if ((st & 0xF0u) == 0x90u && d2) {            /* os outros canais: como as teclas do arranjador */
            if (d1 < DIVISA && aj.modo == M_ARRANJO)
                seq_mao(d1, 1);
            else
                tom_solo_liga(d1, (float)d2 * (1.0f / 127.0f), aj.solo);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            if (st != 0x89u) {           /* (o modo pode ter mudado com a nota presa: solta dos dois lados) */
                seq_mao(d1, 0);
                tom_solo_desliga(d1);
            }
        } else if ((st & 0xF0u) == 0xB0u && (d1 == 123u || d1 == 120u)) {
            tom_solo_solta();
            seq_mao_solta();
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
    tom_volume((float)(aj.vol_ac * aj.vol_ac) * 0.0002f);    /* 70 %: 0,98 */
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
    int8_t mexeu;                        /* o knob girado por ultimo (0..3), aceso ate mexeu_ate; -1 */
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

static const char *const MODO_NOME[NMODOS] = {"ARRANJADOR", "SOLO", "BATERIA"};
static const char *const SOLO_NOME[NSOLOS] = {"SANFONA", "PÍFANO"};
static const char *const SEC_NOME[NSECOES] = {"INTRO", "A", "B", "VIRADA", "FINAL"};
static const uint8_t SEC_BOTAO[NSECOES] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT};   /* os cinco da fileira de cima */

/* o modo bateria: as 27 teclas em cinco zonas, do grave ao agudo */
static void zona(uint32_t k, uint32_t *voz, uint32_t *art)
{
    *voz = k < 9u ? VOZ_MACETA : k < 15u ? VOZ_BACALHAU : VOZ_TRIANGULO;
    *art = k < 5u || (k >= 9u && k < 15u) || k >= 21u ? ART_ABERTO : ART_ABAFADO;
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
    } else if (aj.modo == M_ARRANJO && nota < DIVISA) {
        manda(E_MAO, nota, 0, vel);
        ui.soltar[k][0] = E_MAO_SOLTA;
        ui.soltar[k][1] = (uint8_t)nota;
    } else {
        nota = (uint32_t)((int32_t)nota + 12 * aj.oitava);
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
    } else if (k == B_ARP) {
        aj.com_acomp ^= 1u;
        aj_mudou = 1;
        aj_aplica();
        app_say("ACOMPANHAMENTO", aj.com_acomp ? "LIGADO" : "DESLIGADO");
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
        aj.ginga = (uint8_t)clamp(aj.ginga + e * PASSO5, 0, GINGA_MAX);
        diz("GINGA", aj.ginga, "%");
        knob = 1;
        break;
    case EN_K3:
        aj.vol_perc = (uint8_t)clamp(aj.vol_perc + e * PASSO5, 0, 100);
        diz("PERCUSSÃO", aj.vol_perc, "%");
        knob = 2;
        break;
    case EN_K4:
        aj.vol_ac = (uint8_t)clamp(aj.vol_ac + e * PASSO5, 0, 100);
        diz("ACOMPANHAMENTO", aj.vol_ac, "%");
        knob = 3;
        break;
    case EN_PRESET:
        aj.humaniza = (uint8_t)clamp(aj.humaniza + e * PASSO5, 0, 100);
        diz("HUMANIZA", aj.humaniza, "%");
        break;
    case EN_SELECT:
        i = (aj.ritmo + (uint32_t)(e % (int32_t)NRITMOS + (int32_t)NRITMOS)) % NRITMOS;   /* da a volta */
        aj.ritmo = (uint8_t)i;
        if (!seq_es.tocando)             /* tocando, o andamento fica: quem toca e que manda */
            aj.bpm = RITMOS[i].bpm;
        app_say(RITMOS[i].nome, "");
        break;
    default:                             /* ALGORITHM: o instrumento solo */
        aj.solo = (uint8_t)((aj.solo + (uint32_t)(e % (int32_t)NSOLOS + (int32_t)NSOLOS)) % NSOLOS);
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

static void desenha_acorde(void)         /* a harmonia, e o que a mao direita toca */
{
    char t[12];
    uint32_t a = seq_es.acorde;
    uint16_t cor = aj.com_acomp ? C_HI : C_DIM;
    int32_t x;
    cv_begin(240, 26, C_BLACK);
    texto(8, 8, &FONT_XS, "ACORDE", C_GRAY);
    if (a == SEM_ACORDE) {
        texto(58, 6, &FONT_B, "-", C_DIM);
    } else {
        acorde_nome(a, t);
        if (text_w(&FONT_M, t) <= 66)
            cv_text(58, 0, &FONT_M, t, cor);
        else                             /* F#m7(b5) */
            cv_text(58, 5, &FONT_B, t, cor);
    }
    if (aj.modo != M_BATERIA) {
        t[0] = 0;
        if (aj.oitava)
            junta(t, aj.oitava < 0 ? " -1" : aj.oitava == 1 ? " +1" : " +2", sizeof t);
        x = 232 - larg(&FONT_B, SOLO_NOME[aj.solo]) - larg(&FONT_XS, t);
        texto(x - 6 - larg(&FONT_XS, "SOLO"), 8, &FONT_XS, "SOLO", C_GRAY);
        x = texto(x, 5, &FONT_B, SOLO_NOME[aj.solo], C_HI);
        texto(x, 8, &FONT_XS, t, C_HI);
    }
    cv_blit(0, 76);
}

static void desenha_grade(void)          /* os toques da secao, uma linha por voz, e onde estamos */
{
    static const char *const NOME[NVOZES] = {"MAC", "BAC", "TRI"};
    uint32_t sec = seq_es.tocando ? seq_es.secao % NSECOES : aj.variacao, i, v;
    const ritmo_t *r = &RITMOS[seq_es.tocando ? seq_es.ritmo : aj.ritmo];
    const padrao_t *p = &r->secao[sec];
    uint32_t np = (uint32_t)p->compassos * r->passos;
    int32_t dx = np > 8u ? 12 : 24, x0 = 40;
    cv_begin(240, 84, C_BLACK);
    if (seq_es.tocando)
        cv_rect(x0 + (int32_t)seq_es.passo * dx, 0, dx - 1, 84, C_LINE);
    for (v = 0; v < NVOZES; v++) {
        int32_t y = (int32_t)(NVOZES - 1u - v) * 27 + 4;     /* o triangulo em cima, a maceta embaixo */
        texto(6, y + 5, &FONT_XS, NOME[v], C_GRAY);
        for (i = 0; i < np; i++)
            cv_rect(x0 + (int32_t)i * dx + dx / 2 - 1, y + 20, 2, 2, i % 4u ? C_DIM : C_GRAY);
        for (i = 0; i < p->n; i++) {     /* a altura e a forca; cheio = aberto, so o contorno = abafado */
            const toque_t *t = &p->toques[i];
            int32_t h = 4 + t->forca * 18 / 127, x = x0 + t->passo * dx + 1, w = dx - 3;
            int soa = seq_es.tocando && t->passo == seq_es.passo;
            if (t->voz != v)
                continue;
            cv_rect(x, y + 22 - h, w, h, soa ? C_WHITE : t->art == ART_ABERTO ? C_HI : C_AMB);
            if (t->art == ART_ABAFADO && h > 4)
                cv_rect(x + 2, y + 24 - h, w - 4, h - 4, C_BLACK);
        }
    }
    cv_rect(x0 + 8 * dx - 1, 0, np > 8u ? 1 : 0, 84, C_DIM);
    cv_blit(0, 104);
}

static void desenha_rodape(void)
{
    static const char *const NOME[4] = {"K1 TEMPO", "K2 GINGA", "K3 PERC", "K4 ACOMP"};
    uint32_t v[4], i;
    v[0] = aj.bpm;
    v[1] = aj.ginga;
    v[2] = aj.vol_perc;
    v[3] = aj.vol_ac;
    cv_begin(240, 48, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    for (i = 0; i < 4u; i++) {
        char t[8];
        int lit = ui.mexeu == (int)i;
        t[0] = 0;
        numero(t, v[i], sizeof t);
        if (i)
            junta(t, "%", sizeof t);
        texto(6 + (int32_t)i * 59, 3, &FONT_XS, NOME[i], lit ? C_HI : C_GRAY);
        texto(6 + (int32_t)i * 59, 15, &FONT_B, t, lit ? C_WHITE : C_HI);
    }
    if (ui.msg_ate)
        texto(6, 33, &FONT_XS, ui.msg, C_WHITE);
    else
        texto(6, 33, &FONT_XS, aj.modo == M_ARRANJO ? "TECLAS: 12 DE ACORDE, 15 DE MELODIA" :
              aj.modo == M_SOLO ? "TECLAS: MELODIA" : "TECLAS: MACETA  BACALHAU  TRIÂNGULO", C_DIM);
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
    static uint32_t acorde = ~0u;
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
    if (ui.tudo || acorde != seq_es.acorde) {
        acorde = seq_es.acorde;
        desenha_acorde();
        if (ann_on() && acorde != SEM_ACORDE && !ui.tudo) {
            char t[10];
            acorde_nome(acorde, t);
            ann_say(t, 0, ANN_NOW);
        }
    }
    if (ui.tudo)
        desenha_rodape();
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
    else if (!strcmp(what, "ginga")) *got = aj.ginga;
    else if (!strcmp(what, "humaniza")) *got = aj.humaniza;
    else if (!strcmp(what, "perc")) *got = aj.vol_perc;
    else if (!strcmp(what, "acorde")) *got = (int)seq_es.acorde;
    else if (!strcmp(what, "modo")) *got = aj.modo;
    else if (!strcmp(what, "solo")) *got = aj.solo;
    else if (!strcmp(what, "oitava")) *got = aj.oitava;
    else if (!strcmp(what, "acomp")) *got = aj.vol_ac;
    else if (!strcmp(what, "com_acomp")) *got = aj.com_acomp;
    else if (!strcmp(what, "vozes")) *got = (int)tom_soando();
    else if (!strcmp(what, "intro")) *got = aj.com_intro;
    else if (!strcmp(what, "variacao")) *got = aj.variacao;
    else if (!strcmp(what, "mudou")) *got = aj_mudou;
    else return 0;
    return 1;
}
#endif
