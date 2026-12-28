// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// etc2gpu.h: codificador ETC2 RGB rapido (modos individual, diferencial y planar) en C puro, para el PC y para la GPU de la PS4.
// Es el mismo algoritmo que la demo 4 (niveles K y L). Sin tablas en memoria, sin llamadas y sin bucles que dependan de los datos.
#pragma once
#ifdef __AMDGCN__
typedef unsigned uint32_t; typedef unsigned char uint8_t; typedef unsigned long uint64_t;
#else
#include <stdint.h>
#include <stdbool.h>
#endif
#define E2_IN static inline __attribute__((always_inline))
typedef struct { float r, g, b; } e2_v;
E2_IN e2_v e2_mk(float r, float g, float b) { e2_v v = { r, g, b }; return v; }
E2_IN e2_v e2_add(e2_v a, e2_v b) { return e2_mk(a.r + b.r, a.g + b.g, a.b + b.b); }
E2_IN e2_v e2_mad(e2_v a, e2_v b, float k) { return e2_mk(a.r + b.r * k, a.g + b.g * k, a.b + b.b * k); }
E2_IN float e2_dot(e2_v a) { return a.r * a.r + a.g * a.g + a.b * a.b; }
E2_IN float e2_abs(float x) { return x < 0.f ? -x : x; }
E2_IN float e2_min(float a, float b) { return a < b ? a : b; }
E2_IN float e2_cl(float x) { return x < 0.f ? 0.f : x > 255.f ? 255.f : x; }
E2_IN uint32_t e2_q(float v, float top) { return (uint32_t)(v * (top / 255.f) + .5f); }
E2_IN uint32_t e2_swap(uint32_t v) { return v >> 24 | (v >> 8 & 0xff00u) | (v << 8 & 0xff0000u) | v << 24; }
E2_IN float e2_lo(uint32_t t) { return (float)((t < 4 ? 0x0d090502u : 0x2f211812u) >> (t & 3) * 8 & 255u); }      // 2 5 9 13 | 18 24 33 47
E2_IN float e2_hi(uint32_t t) { return (float)((t < 4 ? 0x2a1d1108u : 0xb76a503cu) >> (t & 3) * 8 & 255u); }      // 8 17 29 42 | 60 80 106 183
// c: 16 puntos por columnas (c[x * 4 + y]), 0 a 255. Salida: los 8 bytes del bloque en dos palabras.
E2_IN void e2_block(const e2_v *c, uint32_t *w0, uint32_t *w1)
{
    e2_v m[4] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, sx = { 0, 0, 0 }, sy = { 0, 0, 0 };
    for (int i = 0; i < 16; i++) { int x = i >> 2, y = i & 3; m[x >> 1] = e2_add(m[x >> 1], c[i]); m[2 + (y >> 1)] = e2_add(m[2 + (y >> 1)], c[i]); sx = e2_mad(sx, c[i], (float)x - 1.5f); sy = e2_mad(sy, c[i], (float)y - 1.5f); }
    for (int k = 0; k < 4; k++) m[k] = e2_mk(m[k].r * .125f, m[k].g * .125f, m[k].b * .125f);
    float sv = 0, sh = 0;
    for (int i = 0; i < 16; i++) { sv += e2_dot(e2_mad(c[i], m[i >> 3], -1.f)); sh += e2_dot(e2_mad(c[i], m[2 + ((i & 3) >> 1)], -1.f)); }
    int fl = sh < sv; e2_v A = fl ? m[2] : m[0], B = fl ? m[3] : m[1], P[2]; uint32_t hi;
    int a5[3] = { (int)e2_q(A.r, 31), (int)e2_q(A.g, 31), (int)e2_q(A.b, 31) }, b5[3] = { (int)e2_q(B.r, 31), (int)e2_q(B.g, 31), (int)e2_q(B.b, 31) }, d[3], df = 1;
    for (int k = 0; k < 3; k++) { d[k] = b5[k] - a5[k]; df &= d[k] >= -4 && d[k] <= 3; }
    if (df) {
        P[0] = e2_mk((float)(a5[0] << 3 | a5[0] >> 2), (float)(a5[1] << 3 | a5[1] >> 2), (float)(a5[2] << 3 | a5[2] >> 2)); P[1] = e2_mk((float)(b5[0] << 3 | b5[0] >> 2), (float)(b5[1] << 3 | b5[1] >> 2), (float)(b5[2] << 3 | b5[2] >> 2));
        hi = (uint32_t)a5[0] << 27 | ((uint32_t)d[0] & 7) << 24 | (uint32_t)a5[1] << 19 | ((uint32_t)d[1] & 7) << 16 | (uint32_t)a5[2] << 11 | ((uint32_t)d[2] & 7) << 8 | 2u;
    } else {
        uint32_t u[3] = { e2_q(A.r, 15), e2_q(A.g, 15), e2_q(A.b, 15) }, w[3] = { e2_q(B.r, 15), e2_q(B.g, 15), e2_q(B.b, 15) };
        P[0] = e2_mk((float)(u[0] * 17), (float)(u[1] * 17), (float)(u[2] * 17)); P[1] = e2_mk((float)(w[0] * 17), (float)(w[1] * 17), (float)(w[2] * 17));
        hi = u[0] << 28 | w[0] << 24 | u[1] << 20 | w[1] << 16 | u[2] << 12 | w[2] << 8;
    }
    if (fl) hi |= 1u;
    float s[16], er = 0; float E[2][8];
    for (int h = 0; h < 2; h++) for (int k = 0; k < 8; k++) E[h][k] = 0;
    for (int i = 0; i < 16; i++) {
        int h = fl ? (i & 3) >> 1 : i >> 3; e2_v e = e2_mad(c[i], P[h], -1.f); float z = (e.r + e.g + e.b) * (1.f / 3.f); s[i] = z; er += e2_dot(e) - 3.f * z * z; z = e2_abs(z);
        for (uint32_t k = 0; k < 8; k++) { float g = e2_min(e2_abs(z - e2_lo(k)), e2_abs(z - e2_hi(k))); E[h][k] += g * g; }
    }
    uint32_t tb[2] = { 0, 0 };
    for (int h = 0; h < 2; h++) { float be = 1e9f; for (uint32_t k = 0; k < 8; k++) if (E[h][k] < be) { be = E[h][k]; tb[h] = k; } er += 3.f * be; }
    // planar: un degradado liso en todo el bloque
    e2_v O = e2_mad(e2_mk((m[0].r + m[1].r) * .5f, (m[0].g + m[1].g) * .5f, (m[0].b + m[1].b) * .5f), e2_add(sx, sy), -1.5f / 20.f), H = e2_mad(O, sx, .2f), V = e2_mad(O, sy, .2f);
    uint32_t o[3] = { e2_q(e2_cl(O.r), 63), e2_q(e2_cl(O.g), 127), e2_q(e2_cl(O.b), 63) }, x[3] = { e2_q(e2_cl(H.r), 63), e2_q(e2_cl(H.g), 127), e2_q(e2_cl(H.b), 63) }, y[3] = { e2_q(e2_cl(V.r), 63), e2_q(e2_cl(V.g), 127), e2_q(e2_cl(V.b), 63) };
    float ep = 0;
    for (int k = 0; k < 3; k++) {
        int up = k == 1 ? 1 : 2, dn = k == 1 ? 6 : 4, po = (int)(o[k] << up | o[k] >> dn), ph = (int)(x[k] << up | x[k] >> dn), pv = (int)(y[k] << up | y[k] >> dn);
        for (int i = 0; i < 16; i++) { int v = ((i >> 2) * (ph - po) + (i & 3) * (pv - po) + 4 * po + 2) >> 2; float q = e2_cl((float)v) - (k == 0 ? c[i].r : k == 1 ? c[i].g : c[i].b); ep += q * q; }
    }
    uint32_t l = o[2] >> 3 & 3, k = o[2] >> 1 & 3;
    uint32_t p0 = (o[0] >> 1 & 1) << 31 | o[0] << 25 | (o[1] >> 6) << 24 | (o[1] >> 1 & 1) << 23 | (o[1] & 63) << 17 | (o[2] >> 5) << 16 | (l + k >= 4 ? 0xE000u : 0x400u) | l << 11 | (o[2] & 7) << 7 | (x[0] >> 1) << 2 | 2u | (x[0] & 1);
    uint32_t p1 = x[1] << 25 | x[2] << 19 | y[0] << 13 | y[1] << 6 | y[2], lo = 0;
    hi |= tb[0] << 5 | tb[1] << 2;
    for (int i = 0; i < 16; i++) { uint32_t t = tb[fl ? (i & 3) >> 1 : i >> 3]; float z = e2_abs(s[i]); lo |= (uint32_t)(s[i] < 0.f) << (16 + i) | (uint32_t)(e2_abs(z - e2_hi(t)) < e2_abs(z - e2_lo(t))) << i; }
    int pl = ep < er; *w0 = e2_swap(pl ? p0 : hi); *w1 = e2_swap(pl ? p1 : lo);
}
#ifndef __AMDGCN__
// Los tres modos que escribe e2_block. o: 16 puntos RGB por filas.
static __attribute__((unused)) void e2_dec(uint32_t w0, uint32_t w1, uint8_t *o)
{
    uint32_t hi = e2_swap(w0), lo = e2_swap(w1); int b[2][3]; int pl[3][3]; bool planar = false;
    if (!(hi & 2)) for (int k = 0; k < 3; k++) { b[0][k] = (int)(hi >> (28 - 8 * k) & 15) * 17; b[1][k] = (int)(hi >> (24 - 8 * k) & 15) * 17; }
    else for (int k = 0; k < 3; k++) { int a = (int)(hi >> (27 - 8 * k) & 31), d = (int)(hi >> (24 - 8 * k) & 7), e = a + (d > 3 ? d - 8 : d); if (e < 0 || e > 31) planar = true; b[0][k] = a << 3 | a >> 2; b[1][k] = (e & 31) << 3 | (e & 31) >> 2; }
    if (planar) {
        #define S6(v) (int)(((v) << 2 | (v) >> 4) & 255)
        #define S7(v) (int)(((v) << 1 | (v) >> 6) & 255)
        uint32_t ro = hi >> 25 & 63, go = (hi >> 24 & 1) << 6 | (hi >> 17 & 63), bo = (hi >> 16 & 1) << 5 | (hi >> 11 & 3) << 3 | (hi >> 7 & 7), rh = (hi >> 2 & 31) << 1 | (hi & 1), gh = lo >> 25, bh = lo >> 19 & 63, rv = lo >> 13 & 63, gv = lo >> 6 & 127, bv = lo & 63;
        pl[0][0] = S6(ro); pl[0][1] = S7(go); pl[0][2] = S6(bo); pl[1][0] = S6(rh); pl[1][1] = S7(gh); pl[1][2] = S6(bh); pl[2][0] = S6(rv); pl[2][1] = S7(gv); pl[2][2] = S6(bv);
        #undef S6
        #undef S7
    }
    uint32_t tb[2] = { hi >> 5 & 7, hi >> 2 & 7 }, fl = hi & 1;
    for (int x = 0; x < 4; x++) for (int y = 0; y < 4; y++) {
        uint32_t i = (uint32_t)(x * 4 + y), h = fl ? (uint32_t)y >> 1 : (uint32_t)x >> 1; int m = (int)(lo >> i & 1 ? e2_hi(tb[h]) : e2_lo(tb[h])); if (lo >> (16 + i) & 1) m = -m;
        for (int k = 0; k < 3; k++) { int v = planar ? (x * (pl[1][k] - pl[0][k]) + y * (pl[2][k] - pl[0][k]) + 4 * pl[0][k] + 2) >> 2 : b[h][k] + m; o[(y * 4 + x) * 3 + k] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
    }
}
#endif
