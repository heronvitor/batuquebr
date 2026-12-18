/* SPDX-License-Identifier: GPL-3.0-only
 * Testes do sequenciador no computador: em que amostra cada toque soa. sh tests/roda.sh */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "perc.h"
#include "seq.h"
#include "tom.h"

#define BLOCO 256
static struct { const toque_t *t; float f; uint32_t a; } log_[200000];
static uint32_t nlog, agora;
static float L[BLOCO], R[BLOCO], TL[BLOCO], TR[BLOCO], pico, pico_tom;
static int falhas;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHA linha %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void anota(const toque_t *t, float f, uint32_t a) { log_[nlog].t = t; log_[nlog].f = f; log_[nlog++].a = a; }
static void bloco(void)
{
    memset(TL, 0, sizeof TL); memset(TR, 0, sizeof TR);
    memset(L, 0, sizeof L); memset(R, 0, sizeof R);
    seq_render(L, R, TL, TR, BLOCO);
    for (int i = 0; i < BLOCO; i++) {
        CONFERE(isfinite(L[i]) && isfinite(R[i]), "amostra nao finita");
        CONFERE(isfinite(TL[i]) && isfinite(TR[i]), "tom nao finito");
        pico_tom = fmaxf(pico_tom, fmaxf(fabsf(TL[i]), fabsf(TR[i])));
        pico = fmaxf(pico, fmaxf(fabsf(L[i]), fabsf(R[i])));
    }
    agora += BLOCO;
}
static void anda(double s) { for (uint32_t f = agora + (uint32_t)(s * TAXA); agora < f;) bloco(); }
static void limpa(void) { seq_pede_toca(0); bloco(); nlog = 0; }
static void ajusta(uint32_t bpm, uint32_t intro)
{ seq_aj.bpm = bpm; seq_aj.com_intro = intro; }

/* o toque i esta onde a partitura manda? sec A em laco, a partir da amostra t0 */
static void confere_laco(uint32_t t0, double passo, double folga)
{
    const padrao_t *p = &RITMOS[seq_aj.ritmo].secao[SEC_A];
    static uint32_t usado[64];
    double pior = 0;
    memset(usado, 0, sizeof usado);
    for (uint32_t i = 0; i < nlog; i++) {
        uint32_t j = (uint32_t)(log_[i].t - p->toques);
        double v;
        if (j >= p->n) { CONFERE(0, "toque de outra secao"); return; }
        v = (usado[j]++ * (double)(p->compassos * RITMOS[seq_aj.ritmo].passos) + log_[i].t->passo + log_[i].t->desvio / 100.0) * passo;
        pior = fmax(pior, fabs((double)(log_[i].a - t0) - v));
    }
    CONFERE(pior <= folga, "erro de tempo de %.1f amostras (ate %.1f)", pior, folga);
    printf("  %u toques, pior erro %.2f amostras\n", nlog, pior);
}

int main(void)
{
    uint32_t r, s, i, t0;
    seq_teste = anota;
    seq_teste_exato = 1;
    seq_inicia();

    puts("dados dos ritmos");
    for (r = 0; r < NRITMOS; r++)
        for (s = 0; s < NSECOES; s++) {
            const padrao_t *p = &RITMOS[r].secao[s];
            CONFERE(p->n && p->compassos >= 1 && p->compassos * RITMOS[r].passos <= MAX_PASSOS, "%s/%u tamanho", RITMOS[r].nome, s);
            for (i = 0; i < p->n; i++) {
                const toque_t *t = &p->toques[i];
                CONFERE(t->passo < p->compassos * RITMOS[r].passos && t->voz < NVOZES && t->art < (t->voz == VOZ_TOM ? NTONS : NARTS) && t->forca >= 1
                        && t->forca <= 127 && t->desvio >= -DESVIO_ADIANTA && t->desvio <= DESVIO_ATRASA, "%s/%u toque %u", RITMOS[r].nome, s, i);
                CONFERE(!(s == SEC_INTRO && t->passo == 0 && t->desvio < 0), "o primeiro toque nao pode adiantar");
            }
        }

    puts("tempo exato: 30, 60, 100, 133 e 200 BPM, 5 min");
    for (i = 0; i < 5; i++) {
        static const uint32_t B[5] = {30, 60, 100, 133, 200};
        double passo = 60.0 / B[i] / 4 * TAXA;
        limpa(); ajusta(B[i], 0); t0 = agora; seq_pede_toca(1); anda(300);
        confere_laco(t0, passo, 45);                     /* 1 ms de deriva em 5 minutos */
    }

    puts("cada ritmo no seu andamento");
    for (r = 0; r < NRITMOS; r++) {
        seq_aj.ritmo = r;
        limpa(); ajusta(RITMOS[r].bpm, 0); t0 = agora; seq_pede_toca(1); anda(30);
        confere_laco(t0, 60.0 / RITMOS[r].bpm / 4 * TAXA, 10);
    }
    seq_aj.ritmo = 0;

    puts("solos: polifonia, roubo de vozes, o legato do pifano");
    tom_silencia();
    for (i = 0; i < 10; i++) tom_solo_liga(65 + i, 0.8f, SOLO_SANFONA);
    anda(0.2); CONFERE(tom_soando() == 6, "seis vozes (%u)", tom_soando());
    for (i = 0; i < 10; i++) tom_solo_desliga(65 + i);
    anda(0.8); CONFERE(tom_soando() == 0, "todas soltas");
    tom_solo_liga(84, 0.8f, SOLO_PIFANO); anda(0.1); tom_solo_liga(86, 0.8f, SOLO_PIFANO); anda(0.1);
    CONFERE(tom_soando() == 1, "o pifano e um so (%u)", tom_soando());
    tom_solo_desliga(86); anda(0.1); CONFERE(tom_soando() == 1, "volta a nota presa");
    tom_solo_desliga(84); anda(0.8); CONFERE(tom_soando() == 0, "calou");

    puts("afinacao: o fundamental de cada instrumento, em centesimos de semitom");
    {
        static const uint32_t N[3] = {65, 81, 91};
        for (i = 0; i < 6; i++) {
            static float x[44100 * 2];
            double hz = 440 * pow(2, (N[i % 3] - 69) / 12.0), melhor = -1, onde = 0, c;
            tom_silencia(); tom_solo_liga(N[i % 3], 0.8f, i / 3);
            for (uint32_t q = 0; q + BLOCO <= 44100 * 2; q += BLOCO) { bloco(); for (int j = 0; j < BLOCO; j++) x[q + j] = TL[j] + TR[j]; }
            for (c = -60; c <= 60; c += 2) {
                double w = 2 * M_PI * hz * pow(2, c / 1200) / TAXA, re = 0, im = 0;
                for (int j = 22050; j < 88000; j++) { double h = 0.5 - 0.5 * cos(2 * M_PI * (j - 22050) / 65950.0); re += h * x[j] * cos(w * j); im += h * x[j] * sin(w * j); }
                if (re * re + im * im > melhor) melhor = re * re + im * im, onde = c;
            }
            CONFERE(fabs(onde) <= 8, "%s nota %u: %+.0f centesimos", i / 3 ? "pifano" : "sanfona", N[i % 3], onde);
        }
        tom_silencia();
    }

    puts("outro ritmo entra no compasso seguinte, sem buraco nem toque dobrado");
    limpa(); ajusta(120, 0); t0 = agora; seq_pede_toca(1); anda(0.3);
    seq_aj.ritmo = 3; anda(0.3); CONFERE(seq_es.ritmo == 0, "espera o compasso");
    anda(0.6); CONFERE(seq_es.ritmo == 3 && seq_es.secao == SEC_A, "entrou");
    anda(4);
    for (i = 0; i < nlog; i++) {          /* o triangulo bate em todo passo, antes e depois da troca */
        static int32_t esperado;
        double k = (log_[i].a - t0) / 5512.5 - log_[i].t->desvio / 100.0;
        if (log_[i].t->voz != VOZ_TRIANGULO) continue;
        CONFERE(fabs(k - esperado) < 0.01, "passo %d em %.2f", (int)esperado, k);
        esperado++;
    }
    seq_aj.ritmo = 0;

    puts("PLAY responde no mesmo bloco");
    limpa(); seq_teste_exato = 0; ajusta(100, 0); t0 = agora; seq_pede_toca(1); bloco(); seq_teste_exato = 1;
    CONFERE(nlog >= 1 && log_[0].a < t0 + BLOCO, "o primeiro toque atrasou");

    puts("introducao, variacoes, virada e final");
    limpa(); ajusta(120, 1); seq_pede_toca(1); bloco();
    CONFERE(seq_es.secao == SEC_INTRO, "comeca na intro");
    anda(2.0); CONFERE(seq_es.secao == SEC_A, "intro -> A (%u)", seq_es.secao);
    seq_pede_secao(SEC_B); bloco(); CONFERE(seq_es.fila == SEC_B && seq_es.secao == SEC_A, "B espera o compasso");
    anda(1.0); CONFERE(seq_es.secao == SEC_B && seq_es.fila == SEC_NENHUMA, "A -> B");
    seq_pede_secao(SEC_VIRADA); anda(1.0); CONFERE(seq_es.secao == SEC_VIRADA, "virada");
    anda(1.0); CONFERE(seq_es.secao == SEC_B, "virada -> volta para B (%u)", seq_es.secao);
    seq_pede_secao(SEC_FINAL); anda(1.0); CONFERE(seq_es.secao == SEC_FINAL, "final");
    anda(3.0); CONFERE(!seq_es.tocando, "o final para");
    nlog = 0; anda(1.0); CONFERE(nlog == 0, "silencio depois do final");

    puts("relogio MIDI: 97,3 BPM com 2 ms de tremor, depois 140 BPM, depois some");
    {
        double bpm = 97.3, prox, ultimo = 0, passo;
        uint32_t n = 0;
        limpa(); ajusta(100, 0); seq_externo(1);
        prox = agora + 1000.0;
        t0 = 0;
        for (int fase = 0; fase < 2; fase++) {
            uint32_t ate = agora + 30 * 44100, medir = agora + 10 * 44100;
            double pior = 0;
            for (; agora < ate;) {
                while (prox < agora + BLOCO) {
                    double chega = prox + (rand() % 2001 - 1000) * 0.0882;
                    if (chega >= agora + BLOCO) break;
                    seq_clock((float)(agora + BLOCO - chega), (float)(chega - ultimo));   /* lido no bloco seguinte */
                    ultimo = chega;
                    if (!t0) t0 = agora;
                    n++;
                    prox += 60.0 / bpm / 24 * TAXA;
                }
                i = nlog; bloco();
                for (; i < nlog && agora > medir; i++) {   /* a fase contra os clocks: o passo k soa no clock 6k */
                    double k = (prox - log_[i].a) / (60.0 / bpm / 4 * TAXA) + log_[i].t->desvio / 100.0;
                    double c = n / 6.0 - k, d = c - floor(c + 0.5);
                    pior = fmax(pior, fabs(d));
                }
            }
            passo = 60.0 / bpm / 4 * 1000;
            printf("  %.1f BPM: lido %.1f, pior fase %.1f ms\n", bpm, seq_es.bpm10 / 10.0, pior * passo);
            CONFERE(fabs(seq_es.bpm10 / 10.0 - bpm) < 0.6, "andamento");
            CONFERE(pior * passo < 8.0, "fase");
            bpm = 140;
        }
        CONFERE(seq_es.tocando && seq_es.externo, "segue o relogio");
        anda(1.0); CONFERE(!seq_es.tocando, "relogio perdido para");
    }

    puts("mudancas a esmo: nada quebra, nada passa de 24 toques em espera");
    seq_teste_exato = 0;
    for (i = 0; i < 20000; i++) {
        if (nlog > 190000) nlog = 0;
        switch (rand() % 40) {
        case 7: case 8: case 9: tom_solo_liga(53 + rand() % 51, 0.9f, rand() % NSOLOS); break;
        case 10: case 11: case 12: tom_solo_desliga(53 + rand() % 51); break;
        case 13: tom_solo_solta(); break;
        case 0: seq_pede_secao(rand() % NSECOES); break;
        case 1: seq_pede_toca(rand() % 4 != 0); break;
        case 3: seq_aj.ritmo = rand() % NRITMOS; break;
        case 2: ajusta(30 + rand() % 171, rand() % 2); break;
        default: break;
        }
        bloco();
    }
    tom_solo_solta(); seq_pede_toca(0); anda(1);
    CONFERE(tom_soando() == 0, "nenhuma nota presa no fim (%u)", tom_soando());
    printf("pico %.2f, tons %.2f\n", pico, pico_tom);
    puts(falhas ? "FALHOU" : "tudo certo");
    return falhas != 0;
}
