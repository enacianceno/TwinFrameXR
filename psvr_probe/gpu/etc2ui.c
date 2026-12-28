// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// etc2ui.c: como etc2.c, para Ace Combat 7 (v0.6): la escena puede ser una parte de su textura, de cualquier tamano, y lleva encima una segunda capa (menus y textos).
// Un hilo = un bloque de 4x4; grupos de 8x8 hilos. Los 16 registros no dan para dos descriptores enteros: van juntas las partes cortas, y lo que siempre vale lo mismo se pone aqui.
#include "../source/etc2gpu.h"
typedef float v4f __attribute__((ext_vector_type(4))); typedef int v8i __attribute__((ext_vector_type(8))); typedef int v4i __attribute__((ext_vector_type(4)));
typedef unsigned v2u __attribute__((ext_vector_type(2)));
v4f tomar(int dmask, float s, float t, v8i tex, v4i samp, _Bool un, int fail, int cache) __asm("llvm.amdgcn.image.sample.lz.2d.v4f32.f32.v8i32.v4i32");
E2_IN float sano(float v) { return (float)(uint32_t)((v < 1.f ? v : 1.f) * 255.f + .5f); }
// t0, t2, t3: direccion, tamano y formato de la escena; u0, u2: los de la segunda capa (mismo formato). paso: los dos pasos menos 1, 14 bits cada uno, y el modo.
// altos: 8 bits altos de cada direccion, y que parte de la segunda capa es de este ojo (0 toda, 1 mitad izquierda, 2 derecha). Fuera de esa parte no hay nada.
// sitio: ancho y alto de la salida en bloques, 10 bits cada uno, y el primer grupo, 6 y 6. Punto s, t del ojo -> escena sa + sb * s, t; capa ua + ub * s, va + vb * t.
// modo: 0 = color ya multiplicado por su opacidad; 1 = sin multiplicar; 2 = se suma, sin tapar; 3 = no hay segunda capa
void nucleo(int t0, int t2, int t3, uint32_t paso, __attribute__((address_space(1))) v2u *out, uint32_t altos, uint32_t sitio, int u0, int u2, float ua, float ub, float va, float vb, float sa, float sb, int gx, int gy, int tx, int ty)
{
    uint32_t bx = (uint32_t)(gx * 8 + tx), by = (uint32_t)(gy * 8 + ty), w = sitio & 1023, h = sitio >> 10 & 1023;
    if (bx >= w || by >= h) return;
    v8i T = { t0, (int)((altos & 255) | 10u << 20), t2, t3, (int)((paso & 0x3fff) << 13), 0, 0, 0 }, U = { u0, (int)((altos >> 8 & 255) | 10u << 20), u2, t3, (int)((paso >> 14 & 0x3fff) << 13), 0, 0, 0 }; v4i S = { 0x92, 0, 0x500000, 0 };
    uint32_t modo = paso >> 28, parte = altos >> 16; float iw = 1.f / (float)(w * 4), ih = 1.f / (float)(h * 4), ka = modo == 1 ? 1.f : 0.f, kq = modo == 2 ? 0.f : 1.f, hay = modo == 3 ? 0.f : 1.f, lo = parte == 2 ? .5f : 0.f, hi = parte == 1 ? .5f : 1.f; e2_v c[16];
    for (int i = 0; i < 16; i++) {
        float s = ((float)(bx * 4 + (uint32_t)(i >> 2)) + .5f) * iw, t = ((float)(by * 4 + (uint32_t)(i & 3)) + .5f) * ih, p = ua + ub * s, q = va + vb * t;
        v4f v = tomar(7, sa + sb * s, t, T, S, 0, 0, 0), u = tomar(15, p, q, U, S, 0, 0, 0); float en = p >= lo && p <= hi && q >= 0.f && q <= 1.f ? hay : 0.f, k = (1.f - ka + ka * u.w) * en, z = 1.f - kq * u.w * en;
        c[i] = e2_mk(sano(u.x * k + v.x * z), sano(u.y * k + v.y * z), sano(u.z * k + v.z * z));
    }
    uint32_t a, b; e2_block(c, &a, &b); v2u r; r.x = a; r.y = b; out[(by - (sitio >> 26) * 8) * w + bx - (sitio >> 20 & 63) * 8] = r;
}
