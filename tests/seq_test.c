/* SPDX-License-Identifier: GPL-3.0-only
 * Testes do sequenciador no computador: em que amostra cada toque soa. sh tests/roda.sh */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "perc.h"
#include "seq.h"
#include "acorde.h"
#include "tom.h"

#define BLOCO 256
static struct { const toque_t *t; float f; uint32_t a; } log_[200000];
static uint32_t nlog, agora;
static float L[BLOCO], R[BLOCO], TL[BLOCO], TR[BLOCO], pico, pico_tom;
static struct { const toque_ac_t *t; uint32_t a; } logac[20000];
static uint32_t nac;
static int falhas;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHA linha %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void anota(const toque_t *t, float f, uint32_t a) { log_[nlog].t = t; log_[nlog].f = f; log_[nlog++].a = a; }
static void anota_ac(const toque_ac_t *t, uint32_t a) { if (nac < 20000) { logac[nac].t = t; logac[nac++].a = a; } }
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
static void ajusta(uint32_t bpm, uint32_t ginga, uint32_t hum, uint32_t intro)
{ seq_aj.bpm = bpm; seq_aj.ginga = ginga; seq_aj.humaniza = hum; seq_aj.com_intro = intro; }

/* o toque i esta onde a partitura manda? sec A em laco, a partir da amostra t0 */
static void confere_laco(uint32_t t0, double passo, double ginga, double folga)
{
    const padrao_t *p = &RITMOS[seq_aj.ritmo].secao[SEC_A];
    static uint32_t usado[64];
    double pior = 0;
    memset(usado, 0, sizeof usado);
    for (uint32_t i = 0; i < nlog; i++) {
        uint32_t j = (uint32_t)(log_[i].t - p->toques);
        double v;
        if (j >= p->n) { CONFERE(0, "toque de outra secao"); return; }
        v = (usado[j]++ * 16.0 + log_[i].t->passo + log_[i].t->desvio * ginga / 100.0) * passo;
        pior = fmax(pior, fabs((double)(log_[i].a - t0) - v));
    }
    CONFERE(pior <= folga, "erro de tempo de %.1f amostras (ate %.1f)", pior, folga);
    printf("  %u toques, pior erro %.2f amostras\n", nlog, pior);
}

int main(void)
{
    uint32_t r, s, i, t0;
    seq_teste = anota;
    seq_teste_ac = anota_ac;
    seq_inicia();

    puts("acordes: os 12 tipos nas 12 fundamentais, em toda inversao");
    {
        static const char *const T[NTIPOS] = {"", "m", "7", "m7", "7M", "dim", "dim7", "m7(b5)", "sus4", "7sus4", "(#5)", "7(9)"};
        uint32_t a, k;
        for (a = 0; a < NTIPOS * 16u; a++) {
            uint8_t n[4];
            char nome[10];
            uint32_t cl = 0, q;
            if (AC_RAIZ(a) > 11u) continue;
            q = acorde_notas(a, n);
            for (k = 0; k < q; k++) { cl |= 1u << n[k] % 12u; CONFERE(n[k] >= 55 && n[k] <= 66, "regiao"); }
            for (k = 0; k < q; k++) {
                uint32_t li = acorde_le(cl, n[k] % 12u);
                int sim = AC_TIPO(a) == AC_AUM || AC_TIPO(a) == AC_DIM7;          /* simetricos: manda a nota grave */
                CONFERE(li == (sim ? ACORDE(n[k] % 12u, AC_TIPO(a)) : a), "tipo %u raiz %u inversao %u", AC_TIPO(a), AC_RAIZ(a), k);
            }
            acorde_nome(a, nome);
            CONFERE(strstr(nome, T[AC_TIPO(a)]), "nome %s", nome);
            CONFERE(acorde_baixo(a, 0) % 12u == AC_RAIZ(a) && (cl >> acorde_baixo(a, 1) % 12u & 1u || AC_TIPO(a) == AC_7_9), "baixo");
        }
        CONFERE(acorde_le(1u << 0 | 1u << 4, 0) == SEM_ACORDE && acorde_le(1, 0) == SEM_ACORDE && acorde_le(0, 0) == SEM_ACORDE
                && acorde_le(7, 0) == SEM_ACORDE, "duas notas, ou um cacho, nao sao acorde");
    }

    puts("dados dos ritmos");
    for (r = 0; r < NRITMOS; r++)
        for (s = 0; s < NSECOES; s++) {
            const padrao_t *p = &RITMOS[r].secao[s];
            CONFERE(p->n && p->compassos >= 1 && p->compassos * RITMOS[r].passos <= MAX_PASSOS, "%s/%u tamanho", RITMOS[r].nome, s);
            for (i = 0; i < p->n; i++) {
                const toque_t *t = &p->toques[i];
                CONFERE(t->passo < p->compassos * RITMOS[r].passos && t->voz < NVOZES && t->art < NARTS && t->forca >= 1
                        && t->forca <= 127 && t->desvio >= -DESVIO_ADIANTA && t->desvio <= DESVIO_ATRASA, "%s/%u toque %u", RITMOS[r].nome, s, i);
                CONFERE(!(s == SEC_INTRO && t->passo == 0 && t->desvio < 0), "o primeiro toque nao pode adiantar");
            }
        }

    puts("tempo exato: 60, 100, 133 e 200 BPM, sem ginga e com ginga maxima, 5 min");
    for (i = 0; i < 4; i++) {
        static const uint32_t B[4] = {60, 100, 133, 200};
        double passo = 60.0 / B[i] / 4 * TAXA;
        limpa(); ajusta(B[i], 0, 0, 0); t0 = agora; seq_pede_toca(1); anda(300);
        confere_laco(t0, passo, 0, 45);                     /* 1 ms de deriva em 5 minutos */
        limpa(); ajusta(B[i], 200, 0, 0); t0 = agora; seq_pede_toca(1); anda(60);
        confere_laco(t0, passo, 2.0, 10);
    }

    puts("cada ritmo no seu andamento, ginga normal e maxima");
    for (r = 0; r < NRITMOS; r++)
        for (i = 100; i <= 200; i += 100) {
            seq_aj.ritmo = r;
            limpa(); ajusta(RITMOS[r].bpm, i, 0, 0); t0 = agora; seq_pede_toca(1); anda(30);
            confere_laco(t0, 60.0 / RITMOS[r].bpm / 4 * TAXA, i / 100.0, 10);
        }
    seq_aj.ritmo = 0;

    puts("a sanfona espera o acorde, acompanha, muda de harmonia e cala");
    limpa(); ajusta(100, 0, 0, 0); seq_pede_toca(1); anda(2);
    CONFERE(tom_soando() == 0, "sem acorde, silencio");
    seq_mao(57, 1); seq_mao(60, 1); CONFERE(seq_es.acorde == SEM_ACORDE, "duas notas");
    seq_mao(64, 1); CONFERE(seq_es.acorde == ACORDE(9, AC_MENOR), "la menor");
    seq_mao(57, 0); seq_mao(60, 0); seq_mao(64, 0);
    CONFERE(seq_es.acorde == ACORDE(9, AC_MENOR), "soltar nao muda");
    anda(1); CONFERE(tom_soando() > 0, "acompanha");
    seq_mao(55, 1); seq_mao(59, 1); seq_mao(62, 1); seq_mao(65, 1); CONFERE(seq_es.acorde == ACORDE(7, AC_7), "sol com setima");
    seq_mao_solta();
    seq_pede_toca(0); anda(0.6); CONFERE(tom_soando() == 0, "cala ao parar (%u vozes)", tom_soando());
    seq_mao(60, 1); seq_mao(64, 1); seq_mao(67, 1); anda(0.3); CONFERE(tom_soando() == 4, "parado, o acorde soa na mao (%u)", tom_soando());
    seq_mao(60, 0); seq_mao(64, 0); anda(0.3); CONFERE(tom_soando() == 4, "enquanto houver tecla");
    seq_mao(67, 0); anda(0.6); CONFERE(tom_soando() == 0, "e cala ao soltar");
    for (r = 0; r < NRITMOS; r++)         /* os toques da sanfona, na amostra certa */
        for (s = SEC_A; s <= SEC_B; s++) {
            const acomp_t *ac = &RITMOS[r].acomp[s];
            double passo = 60.0 / RITMOS[r].bpm / 4 * TAXA, pior = 0;
            uint32_t vez[40] = {0};
            seq_aj.ritmo = r; limpa(); seq_pede_secao(s); bloco(); ajusta(RITMOS[r].bpm, 100, 0, 0);
            nac = 0; t0 = agora; seq_pede_toca(1); anda(20);
            for (i = 0; i < nac; i++) {
                uint32_t j = (uint32_t)(logac[i].t - ac->toques);
                CONFERE(j < ac->n, "toque de outra secao"); if (j >= ac->n) break;
                pior = fmax(pior, fabs(logac[i].a - t0 - (vez[j]++ * 16.0 + logac[i].t->passo + logac[i].t->desvio / 100.0) * passo));
            }
            CONFERE(nac > 40 && pior < 10, "%s/%u: %u toques, pior %.1f", RITMOS[r].nome, s, nac, pior);
        }
    limpa(); seq_pede_secao(SEC_A); bloco(); seq_aj.ritmo = 0;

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
    limpa(); ajusta(120, 0, 0, 0); t0 = agora; seq_pede_toca(1); anda(0.3);
    seq_aj.ritmo = 3; anda(0.3); CONFERE(seq_es.ritmo == 0, "espera o compasso");
    anda(0.6); CONFERE(seq_es.ritmo == 3 && seq_es.secao == SEC_A, "entrou");
    anda(4);
    for (i = 0; i < nlog; i++) {          /* o triangulo bate em todo passo, antes e depois da troca */
        static int32_t esperado;
        double k = (log_[i].a - t0) / 5512.5;
        if (log_[i].t->voz != VOZ_TRIANGULO) continue;
        CONFERE(fabs(k - esperado) < 0.01, "passo %d em %.2f", (int)esperado, k);
        esperado++;
    }
    seq_aj.ritmo = 0;

    puts("PLAY responde no mesmo bloco");
    limpa(); ajusta(100, 100, 30, 0); t0 = agora; seq_pede_toca(1); bloco();
    CONFERE(nlog >= 1 && log_[0].a < t0 + BLOCO, "o primeiro toque atrasou");

    puts("introducao, variacoes, virada e final");
    limpa(); ajusta(120, 100, 0, 1); seq_pede_toca(1); bloco();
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
        limpa(); ajusta(100, 0, 0, 0); seq_externo(1);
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
                    double k = (prox - log_[i].a) / (60.0 / bpm / 4 * TAXA);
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
    for (i = 0; i < 20000; i++) {
        if (nlog > 190000) nlog = 0;
        switch (rand() % 40) {
        case 4: case 5: case 6: seq_mao(53 + rand() % 12, rand() % 2); break;
        case 7: case 8: case 9: tom_solo_liga(53 + rand() % 51, 0.9f, rand() % NSOLOS); break;
        case 10: case 11: case 12: tom_solo_desliga(53 + rand() % 51); break;
        case 13: tom_solo_solta(); break;
        case 14: seq_aj.com_acomp = rand() % 4 != 0; break;
        case 15: tom_volume((rand() % 100) * 0.01f); break;
        case 0: seq_pede_secao(rand() % NSECOES); break;
        case 1: seq_pede_toca(rand() % 4 != 0); break;
        case 3: seq_aj.ritmo = rand() % NRITMOS; break;
        case 2: ajusta(60 + rand() % 141, rand() % 201, rand() % 101, rand() % 2); break;
        default: break;
        }
        bloco();
    }
    seq_aj.com_acomp = 1; seq_mao_solta(); tom_solo_solta(); seq_pede_toca(0); anda(1);
    CONFERE(tom_soando() == 0, "nenhuma nota presa no fim (%u)", tom_soando());
    printf("pico %.2f, tons %.2f\n", pico, pico_tom);
    puts(falhas ? "FALHOU" : "tudo certo");
    return falhas != 0;
}
