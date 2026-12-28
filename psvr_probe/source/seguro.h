// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// seguro.h: seguro de arranque (v1.37). Una marca de una letra en /data/psvrquest/arranque.txt, siempre sincronizada antes de seguir:
//   A  el juego esta arrancando con el plugin, aun sin menu estable        D  lo mismo, y la vez anterior tampoco llego al menu
//   C  VR en marcha       M  se abrio el menu de la PS4 (boton PS): desde ahi se cierra un juego       B  todo bien       F  seguro puesto
// Al arrancar: B o M (o sin marca) = la vez anterior acabo bien. C = el juego se corto en plena VR: seguro. A = un aviso, se da otra oportunidad; D = segundo: seguro.
// Con el seguro puesto no se pone ningun gancho ni se finge nada: el juego va normal. Se quita desde la Quest, con confirmacion, y vale para el siguiente arranque.
// Un corte de luz en plena VR tambien cuenta como fallo: no se puede distinguir, y solo cuesta reactivarlo.
#pragma once
#include <stdbool.h>
static struct { int (*load)(void); bool (*save)(char c); } sg;      // load: la letra; 0 si no hay archivo; -1 si no se entiende
static char sg_phase, sg_now;
static bool sg_set(char c) { if (c == sg_now) return true; if (!sg.save || !sg.save(c)) return false; sg_now = c; return true; }
static bool sg_go(char c) { if (!sg.save) return true; sg_phase = c; return sg_set(c); }      // cambio de fase. false: no se pudo escribir
static __attribute__((unused)) bool sg_start(void)           // false: seguro puesto, o no se puede escribir la marca
{
    int c = sg.load(); bool ok = c == 0 || c == 'B' || c == 'M' || c == 'A';
    if (!ok) { sg_phase = 'F'; if (c == 'F') sg_now = 'F'; else sg_set('F'); return false; }
    return sg_go(c == 'A' ? 'D' : 'A');
}
static __attribute__((unused)) bool sg_free(void) { sg_phase = 'B'; return sg_set('B'); }
static void sg_tick(bool ps_menu) { if (sg.save && sg_phase && sg_phase != 'F') sg_set(sg_phase != 'B' && ps_menu ? 'M' : sg_phase); }
