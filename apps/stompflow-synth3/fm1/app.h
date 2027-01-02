/* SPDX-License-Identifier: Apache-2.0 */
/* StompFlow MWAVE for the M-VAVE FM-1. Author: Jonze Ink LLC / StompFlow Studios */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "MWAVE"
#define APP_TAGLINE "STOMPFLOW"
#define APP_SPLASH_RGB RGB(255, 138, 10)
#define APP_BLOCK 256u
#define APP_TOUCH
#define APP_BTDEV
#define APP_USB_ROUTE                    /* the computer's audio through MWAVE's pedals and looper */
#define APP_OVERLOAD                     /* late: a voice is let go instead of a crackle */
#define APP_TICK                         /* MIDI clock out, 1 kHz */
#define APP_SYSEX                        /* for plat_usb_alive; MWAVE takes no SysEx of its own */
#define APP_CANVAS_PX (240u * 62u)
#define APP_BLE_AT_BOOT 1

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_USER, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xDA000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_tick(void);
void app_overload(void);
int app_sysex(const uint8_t *p, uint32_t n);
void app_say(const char *a, const char *b);
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
