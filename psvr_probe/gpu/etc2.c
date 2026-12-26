// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// etc2.c: nucleo de la GPU de la PS4 (gfx7). Un hilo = un bloque de 4x4; grupos de 8x8 hilos. Lee la imagen de un ojo con su descriptor
// (la GPU deshace el mosaico) y escribe 8 bytes por bloque. Todo lo que necesita viene en 16 registros: ninguna constante en memoria.
#include "../source/etc2gpu.h"
typedef float v4f __attribute__((ext_vector_type(4))); typedef int v8i __attribute__((ext_vector_type(8))); typedef int v4i __attribute__((ext_vector_type(4)));
typedef unsigned v2u __attribute__((ext_vector_type(2)));
v4f tomar(int dmask, float s, float t, v8i tex, v4i samp, _Bool un, int fail, int cache) __asm("llvm.amdgcn.image.sample.lz.2d.v4f32.f32.v8i32.v4i32");
E2_IN float sano(float v) { return (float)(uint32_t)(v * 255.f + .5f); }          // 0..1 -> entero exacto: asi coincide bit a bit con la CPU
// size: ancho | alto << 16, en puntos de salida (multiplos de 4). inv: 1/ancho; el alto va con la misma relacion que la imagen: rel = ancho/alto * inv
void nucleo(v8i tex, v4i samp, __attribute__((address_space(1))) v2u *out, uint32_t size, uint32_t rows, int gx, int gy, int tx, int ty)
{
    uint32_t bx = (uint32_t)(gx * 8 + tx), by = (uint32_t)(gy * 8 + ty), w = size & 0xffff, h = size >> 16;
    if (bx * 4 >= w || by * 4 >= h) return;
    float iw = 1.f / (float)w, ih = 1.f / (float)h; e2_v c[16];
    for (int i = 0; i < 16; i++) { v4f v = tomar(7, ((float)(bx * 4 + (uint32_t)(i >> 2)) + .5f) * iw, ((float)(by * 4 + (uint32_t)(i & 3)) + .5f) * ih, tex, samp, 0, 0, 0); c[i] = e2_mk(sano(v.x), sano(v.y), sano(v.z)); }
    uint32_t a, b; e2_block(c, &a, &b); v2u r; r.x = a; r.y = b; out[by * (w >> 2) + bx + rows] = r;
}
