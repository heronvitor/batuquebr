/* SPDX-License-Identifier: GPL-3.0-only
 * BatuqueBR: ritmos brasileiros no M-VAVE FM-1. O lado do aplicativo no contrato com a plataforma (fm1-base). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "BATUQUEBR"
#define APP_SPLASH_RGB RGB(255, 184, 70)
#define APP_BLOCK 256u                   /* quadros por bloco de audio: 5,8 ms */
#define APP_TOUCH                        /* as teclas com intensidade (lib/touch.h) */

/* a memoria permanente: os ajustes e a calibracao do painel (da plataforma). Padroes do usuario virao depois */
enum { OBJ_AJUSTES, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
