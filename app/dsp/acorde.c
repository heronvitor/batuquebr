/* SPDX-License-Identifier: GPL-3.0-only */
#include "acorde.h"

#define B(n) (1u << (n))
typedef struct {
    const char *nome;
    uint16_t cheio, sem5;                /* as classes a partir da fundamental; sem5: a forma sem a quinta, 0 nenhuma */
    uint8_t n, grau[4], quinta;          /* o que o acompanhamento toca */
} tipo_t;
static const tipo_t TIPO[NTIPOS] = {
    [AC_MAIOR] = {"", B(0) | B(4) | B(7), 0, 3, {0, 4, 7}, 7},
    [AC_MENOR] = {"m", B(0) | B(3) | B(7), 0, 3, {0, 3, 7}, 7},
    [AC_7] = {"7", B(0) | B(4) | B(7) | B(10), B(0) | B(4) | B(10), 4, {0, 4, 7, 10}, 7},
    [AC_M7] = {"m7", B(0) | B(3) | B(7) | B(10), B(0) | B(3) | B(10), 4, {0, 3, 7, 10}, 7},
    [AC_7M] = {"7M", B(0) | B(4) | B(7) | B(11), B(0) | B(4) | B(11), 4, {0, 4, 7, 11}, 7},
    [AC_DIM] = {"dim", B(0) | B(3) | B(6), 0, 3, {0, 3, 6}, 6},
    [AC_DIM7] = {"dim7", B(0) | B(3) | B(6) | B(9), 0, 4, {0, 3, 6, 9}, 6},
    [AC_MEIODIM] = {"m7(b5)", B(0) | B(3) | B(6) | B(10), 0, 4, {0, 3, 6, 10}, 6},
    [AC_SUS4] = {"sus4", B(0) | B(5) | B(7), 0, 3, {0, 5, 7}, 7},
    [AC_7SUS4] = {"7sus4", B(0) | B(5) | B(7) | B(10), 0, 4, {0, 5, 7, 10}, 7},
    [AC_AUM] = {"(#5)", B(0) | B(4) | B(8), 0, 3, {0, 4, 8}, 8},
    [AC_7_9] = {"7(9)", B(0) | B(2) | B(4) | B(7) | B(10), B(0) | B(2) | B(4) | B(10), 4, {0, 2, 4, 10}, 7},
};

uint32_t acorde_le(uint32_t classes, uint32_t grave)
{
    uint32_t i, t;
    classes &= 0xFFFu;
    for (i = 0; i < 12u; i++) {          /* a nota grave primeiro: decide os simetricos (aumentado, diminuto com 7) */
        uint32_t r = (grave + i) % 12u, m = (classes >> r | classes << (12u - r)) & 0xFFFu;
        for (t = 0; t < NTIPOS; t++)
            if (m == TIPO[t].cheio || (TIPO[t].sem5 && m == TIPO[t].sem5))
                return ACORDE(r, t);
    }
    return SEM_ACORDE;
}

uint32_t acorde_notas(uint32_t a, uint8_t nota[4])       /* na regiao de sol 2 a fa# 3 (55..66): abaixo da melodia */
{
    const tipo_t *t = &TIPO[AC_TIPO(a) % NTIPOS];
    uint32_t i;
    for (i = 0; i < t->n; i++)
        nota[i] = (uint8_t)(55u + (AC_RAIZ(a) + t->grau[i] + 5u) % 12u);
    return t->n;
}

uint32_t acorde_baixo(uint32_t a, int quinta)
{
    return 36u + (AC_RAIZ(a) + (quinta ? TIPO[AC_TIPO(a) % NTIPOS].quinta : 0u)) % 12u;
}

void acorde_nome(uint32_t a, char nome[10])
{
    static const char RAIZ[12][3] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    const char *s;
    uint32_t n = 0;
    for (s = RAIZ[AC_RAIZ(a) % 12u]; *s; s++)
        nome[n++] = *s;
    for (s = TIPO[AC_TIPO(a) % NTIPOS].nome; *s && n < 9u; s++)
        nome[n++] = *s;
    nome[n] = 0;
}
