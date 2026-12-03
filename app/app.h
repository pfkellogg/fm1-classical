/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0). */
/* BIG SCREEN CLASSICAL: the best classical sounds on the M-VAVE FM-1. This header is the app's half of the contract
 * with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "BIG SCREEN CLASSICAL"
#define APP_SPLASH_RGB RGB(232, 196, 120)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity from the keys (lib/touch.h): pianissimo to fortissimo */
#define APP_REDRAW                       /* the mirror lost a part: the whole screen again */
void app_redraw(void);

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

/* the resource region: the harpsichord, harp, organ, bells, pizzicato and choir (app/res.bin, tools/build_samples.py),
 * 0x97000 .. 0xDBFFF; the package carries it, the update loader (or tools/fm1_resources.py) writes it */
#define APP_RES_BASE 0x97000u
#define APP_RES_SECTORS 69u
/* backup and restore (needed by the resource region's transfer): the settings */
#define APP_BACKUP_OBJS {OBJ_SETTINGS}
#define APP_BACKUP_MAGIC 0x434C5342u     /* "CLSB" */
#define APP_BACKUP_VERSION 1u
#define APP_BACKUP_WHAT "replaces your saved settings"
int app_backup_playing(void);
void app_backup_flush(void);
void app_backup_hold(int on);
void app_backup_restored(void);
#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "settings"}}
int app_file_busy(void);
void app_file_changed(uint32_t obj);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
