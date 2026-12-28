// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// mosaico.h: posicion en memoria de cada punto de las imagenes del juego.
#pragma once
// Orden en memoria del mosaico 10 (PS4 normal, 32 bits, celda 128x64). Comprobado con las imagenes reales de T2l (ojos_a_png.py).
#define CAD_THIN 0x80000000u
static uint32_t cad_at(uint32_t x, uint32_t y, uint32_t pitch)
{
    #define B(v, i) ((v) >> (i) & 1)
    // Paso con CAD_THIN: mosaico 14 (Ace Combat 7). Mismos canales y bancos; dentro de cada cuadro de 8x8 los puntos van en zigzag.
    uint32_t p = pitch & CAD_THIN ? B(x, 0) | B(y, 0) << 1 | B(x, 1) << 2 | B(y, 1) << 3 | B(x, 2) << 4 | B(y, 2) << 5
                                  : B(x, 0) | B(x, 1) << 1 | B(y, 0) << 2 | B(x, 2) << 3 | B(y, 1) << 4 | B(y, 2) << 5, tx = x >> 6, ty = y >> 3;
    pitch &= ~CAD_THIN;
    uint32_t c = (B(x, 3) ^ B(y, 3) ^ B(x, 4)) | (B(x, 4) ^ B(y, 4)) << 1 | (B(x, 5) ^ B(y, 5)) << 2;
    uint32_t k = (B(tx, 0) ^ B(ty, 3)) | (B(tx, 1) ^ B(ty, 2) ^ B(ty, 3)) << 1 | (B(tx, 2) ^ B(ty, 1)) << 2 | (B(tx, 3) ^ B(ty, 0)) << 3;
    #undef B
    return p * 4 | c << 8 | k << 11 | ((y >> 6) * (pitch >> 7) + (x >> 7)) << 15;
}
