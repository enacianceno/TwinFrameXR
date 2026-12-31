// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// perfiles.h: perfiles graficos. Iguales para todos los juegos: solo dicen como se envia lo que el juego ya dibujo.
// v1.2: la app pide siempre Performance, probado en la PS4 y la Quest con los tres juegos. Balanced y Ultra se quedan en estudio: dieron mas cortes de sonido, y la app no los pide.
// El 0 es el envio de la 1.1 y no usa nada de esto. El campo validated no se usa.
#pragma once
#include <stdint.h>
typedef struct { const char *name; uint8_t rank, pack, group, validated; } iq_prof;      // rank: nivel mas alto en automatico. pack: comprimir. group: paquetes de centro por cada uno de paridad (0: sin paridad)
#ifndef IQ_FIJO
#define IQ_FIJO const                      // el banco los cambia para comparar
#endif
static IQ_FIJO iq_prof iq_profs[4] = {     // si la red o el juego no dan, los tres vuelven a 65 grados y de ahi bajan como siempre
    { "Original",     8, 0, 0, 1 },        // 65 grados a 5/6, sin comprimir
    { "Performance",  8, 1, 8, 0 },        // lo mismo, comprimido: cerca de la mitad de red
    { "Balanced",    10, 1, 8, 0 },        // 62 grados sin reducir
    { "Ultra",       11, 1, 8, 0 },        // 67 grados sin reducir
};
