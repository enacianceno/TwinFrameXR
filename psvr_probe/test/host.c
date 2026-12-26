// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// Envoltorio para probar modwatch.h en Windows (sin libc). Compilar con -I a source.
#include "modwatch.h"
int _fltused;
#define X __declspec(dllexport)
X void t_init(mw_api *a, int with_internal) { mw = *a; if (!with_internal) { mw.list_int = 0; mw.info_int = 0; } }
X void t_poll(void) { mw_poll(); }
X void t_summary(void) { mw_summary("RESUMEN"); }
