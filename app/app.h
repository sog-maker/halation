/* SPDX-License-Identifier: MPL-2.0
 * Derived from fm1-base's template/app.h (Copyright (C) 2026 Charles Vestal). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "HALATION"
#define APP_SPLASH_RGB RGB(150, 30, 60)
#define APP_BLOCK 256u

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
