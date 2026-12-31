// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// iqcod.h: compresor sin perdidas para bloques ETC2. Los 8 bytes de cada bloque se recuperan identicos.
// - No es un compresor general: separa los campos de ETC2 (modo, colores, tablas, selectores) y los predice con el bloque de la izquierda.
// - Tablas de Huffman FIJAS (iqtab.h), iguales en los dos lados: no viajan. Simbolos de 4 bits, codigos de 8 bits como mucho.
// - Cada paquete se lee solo: perder uno no estropea ningun otro.
// - Lo que no encaja en ningun modo previsto va tal cual (modo 4), asi que vale para cualquier contenido. Sin memoria dinamica ni llamadas.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "iqtab.h"
#define IQ_ZZ 9u
enum { IC_MODE = 0, IC_PO = 5, IC_PH = IC_PO + 1 + 2 * IQ_ZZ, IC_PV = IC_PH + 3 * IQ_ZZ, IC_A = IC_PV + 3 * IQ_ZZ, IC_D = IC_A + 33, IC_I = IC_D + 18, IC_J = IC_I + 33, IC_T0 = IC_J + 33, IC_T1 = IC_T0 + 8, IC_S = IC_T1 + 8, IC_M = IC_S + 34, IC_N = IC_M + 34 };
typedef char iq_sz1[IC_N == IQ_CTX ? 1 : -1];
typedef struct { uint16_t e[IQ_CTX][16]; uint8_t d[IQ_CTX][256]; } iq_tab;      // e: codigo | largo << 8. d: simbolo | (largo - 1) << 4
static iq_tab iq_t;
// len: medio byte por simbolo, 0 = no existe. Devuelve false si las tablas no son un codigo completo y valido.
static bool iq_init(const uint8_t *len)
{
    for (uint32_t c = 0; c < IQ_CTX; c++) {
        uint32_t code = 0, sum = 0;
        for (uint32_t i = 0; i < 16; i++) iq_t.e[c][i] = 0;
        for (uint32_t l = 1; l <= 8; l++, code <<= 1) for (uint32_t s = 0; s < 16; s++) {
            if ((uint32_t)(len[c * 8 + s / 2] >> (s & 1) * 4 & 15) != l) continue;
            uint32_t r = 0; for (uint32_t i = 0; i < l; i++) r |= (code >> i & 1) << (l - 1 - i);
            sum += 256u >> l; if (sum > 256) return false;
            iq_t.e[c][s] = (uint16_t)(r | l << 8); for (uint32_t i = r; i < 256; i += 1u << l) iq_t.d[c][i] = (uint8_t)(s | (l - 1) << 4);
            code++;
        }
        if (sum != 256) return false;
    }
    return true;
}
static inline uint32_t iq_sw(uint32_t v) { return __builtin_bswap32(v); }
// Un bloque leido por campos. m: 1 plano, 2 diferencial, 3 individual, 4 otro. r: color a su derecha, en 7 bits, para predecir el siguiente.
typedef struct { int32_t r[3]; uint32_t m, t; } iq_ctx;
typedef struct { uint64_t a; uint32_t n; uint8_t *p; } iq_bw;
static inline void iq_put(iq_bw *w, uint32_t c, uint32_t s) {
#ifdef IQ_COUNT
    IQ_COUNT(c, s);
#endif
    uint32_t e = iq_t.e[c][s]; w->a |= (uint64_t)(e & 255) << w->n; w->n += e >> 8; }
static inline void iq_raw(iq_bw *w, uint32_t v, uint32_t n) { w->a |= (uint64_t)v << w->n; w->n += n; }
static inline void iq_out(iq_bw *w) { __builtin_memcpy(w->p, &w->a, 8); w->p += w->n >> 3; w->a >>= w->n & 56; w->n &= 7; }      // hasta 56 bits entre llamadas
static inline uint32_t iq_zz(int32_t d) { uint32_t z = d > 0 ? (uint32_t)d * 2 - 1 : (uint32_t)-d * 2; return z < 15 ? z : 15; }
static inline int32_t iq_uz(uint32_t z) { return z & 1 ? (int32_t)(z + 1) / 2 : -(int32_t)(z / 2); }
static inline uint32_t iq_val(iq_bw *w, uint32_t c, int32_t v, int32_t p, uint32_t bits) { uint32_t z = iq_zz(v - p); iq_put(w, c, z); if (z == 15) iq_raw(w, (uint32_t)v, bits); return z; }
#define IQ_HALF(z) (((z) + 1) >> 1)
// Reune de nuevo un bloque plano: los bits que ETC2 deja libres son los que pone e2_block.
static inline uint32_t iq_p0(const int32_t *o, int32_t hr)
{
    uint32_t r = (uint32_t)o[0], g = (uint32_t)o[1], b = (uint32_t)o[2], x = (uint32_t)hr, l = b >> 3 & 3, k = b >> 1 & 3;
    return (r >> 1 & 1) << 31 | r << 25 | (g >> 6) << 24 | (g >> 1 & 1) << 23 | (g & 63) << 17 | (b >> 5) << 16 | (l + k >= 4 ? 0xE000u : 0x400u) | l << 11 | (b & 7) << 7 | (x >> 1) << 2 | 2u | (x & 1);
}
static inline void iq_side(iq_ctx *c, uint32_t fl, const int32_t *a, const int32_t *b) { for (int k = 0; k < 3; k++) c->r[k] = fl ? (a[k] + b[k]) >> 1 : b[k]; }
static inline void iq_first(iq_ctx *c) { c->r[0] = c->r[1] = c->r[2] = 64; c->m = 2; c->t = 0; }
static inline void iq_sel(iq_bw *w, uint32_t fl, uint32_t lo)
{
    uint32_t s = lo >> 16, m = lo & 65535, k = fl * 16 + 2; iq_put(w, IC_S + fl, s & 15); for (int i = 4; i < 16; i += 4) iq_put(w, IC_S + k + (s >> (i - 4) & 15), s >> i & 15);
    iq_out(w);
    iq_put(w, IC_M + fl, m & 15); for (int i = 4; i < 16; i += 4) iq_put(w, IC_M + k + (m >> (i - 4) & 15), m >> i & 15);
    iq_out(w);
}
static inline void iq_enc1(iq_bw *w, iq_ctx *c, uint64_t v)
{
    const uint32_t hi = iq_sw((uint32_t)v), lo = iq_sw((uint32_t)(v >> 32)); const int32_t *p = c->r;
    if (hi & 2) {
        int32_t a[3], e[3]; uint32_t d[3];
        for (int k = 0; k < 3; k++) { a[k] = (int32_t)(hi >> (27 - 8 * k) & 31); d[k] = hi >> (24 - 8 * k) & 7; e[k] = a[k] + ((int32_t)(d[k] ^ 4) - 4); }
        if (!((uint32_t)(e[0] | e[1] | e[2]) & ~31u)) {
            const uint32_t fl = hi & 1, t0 = hi >> 5 & 7, t1 = hi >> 2 & 7; iq_put(w, IC_MODE + c->m, 2); iq_put(w, IC_T0 + c->t, t0 * 2 + fl); iq_put(w, IC_T1 + t0, t1);
            uint32_t g = iq_val(w, IC_A, a[1], p[1] >> 2, 5); iq_out(w); iq_val(w, IC_A + 1 + g, a[0], p[0] >> 2, 5); iq_val(w, IC_A + 17 + g, a[2], p[2] >> 2, 5);
            iq_put(w, IC_D + fl, d[1]); iq_out(w); iq_put(w, IC_D + 2 + d[1], d[0]); iq_put(w, IC_D + 10 + d[1], d[2]); iq_out(w); iq_sel(w, fl, lo);
            for (int k = 0; k < 3; k++) { a[k] = a[k] * 4 + 1; e[k] = e[k] * 4 + 1; } iq_side(c, fl, a, e); c->m = 2; c->t = t1; return;
        }
        if (!((uint32_t)(e[0] | e[1]) & ~31u)) {
            const int32_t o[3] = { (int32_t)(hi >> 25 & 63), (int32_t)((hi >> 24 & 1) << 6 | (hi >> 17 & 63)), (int32_t)((hi >> 16 & 1) << 5 | (hi >> 11 & 3) << 3 | (hi >> 7 & 7)) }, h[3] = { (int32_t)((hi >> 2 & 31) << 1 | (hi & 1)), (int32_t)(lo >> 25), (int32_t)(lo >> 19 & 63) }, y[3] = { (int32_t)(lo >> 13 & 63), (int32_t)(lo >> 6 & 127), (int32_t)(lo & 63) };
            if (iq_p0(o, h[0]) == hi) {
                iq_put(w, IC_MODE + c->m, 1); uint32_t g = iq_val(w, IC_PO, o[1], p[1], 7), q = IQ_HALF(g); iq_val(w, IC_PO + 1 + q, o[0], p[0] >> 1, 6); iq_out(w); iq_val(w, IC_PO + 1 + IQ_ZZ + q, o[2], p[2] >> 1, 6);
                g = iq_val(w, IC_PH + q, h[1], o[1], 7); q = IQ_HALF(g); iq_val(w, IC_PH + IQ_ZZ + q, h[0], o[0], 6); iq_out(w); iq_val(w, IC_PH + 2 * IQ_ZZ + q, h[2], o[2], 6);
                g = iq_val(w, IC_PV + q, y[1], o[1], 7); q = IQ_HALF(g); iq_val(w, IC_PV + IQ_ZZ + q, y[0], o[0], 6); iq_out(w); iq_val(w, IC_PV + 2 * IQ_ZZ + q, y[2], o[2], 6); iq_out(w);
                c->r[0] = h[0] * 2; c->r[1] = h[1]; c->r[2] = h[2] * 2; c->m = 1; c->t = 0; return;
            }
        }
        iq_put(w, IC_MODE + c->m, 4); iq_out(w); iq_raw(w, (uint32_t)v, 32); iq_out(w); iq_raw(w, (uint32_t)(v >> 32), 32); iq_out(w); iq_first(c); c->m = 4; return;
    }
    int32_t a[3], b[3]; const uint32_t fl = hi & 1, t0 = hi >> 5 & 7, t1 = hi >> 2 & 7;
    for (int k = 0; k < 3; k++) { a[k] = (int32_t)(hi >> (28 - 8 * k) & 15); b[k] = (int32_t)(hi >> (24 - 8 * k) & 15); }
    iq_put(w, IC_MODE + c->m, 3); iq_put(w, IC_T0 + c->t, t0 * 2 + fl); iq_put(w, IC_T1 + t0, t1); uint32_t g = iq_val(w, IC_I, a[1], p[1] >> 3, 4); iq_out(w); iq_val(w, IC_I + 1 + g, a[0], p[0] >> 3, 4); iq_val(w, IC_I + 17 + g, a[2], p[2] >> 3, 4); iq_out(w);
    g = iq_val(w, IC_J, b[1], a[1], 4); iq_val(w, IC_J + 1 + g, b[0], a[0], 4); iq_val(w, IC_J + 17 + g, b[2], a[2], 4); iq_out(w); iq_sel(w, fl, lo);
    for (int k = 0; k < 3; k++) { a[k] = a[k] * 8 + 4; b[k] = b[k] * 8 + 4; } iq_side(c, fl, a, b); c->m = 3; c->t = t1;
}
#define IQ_SLACK 48u                     // lo que se puede escribir de mas al final de la salida
// Comprime bloques seguidos hasta llenar cap bytes o llegar a n. Devuelve cuantos entraron y deja en *bytes lo que ocupan. o: cap + IQ_SLACK.
static uint32_t iq_pack(const uint64_t *b, uint32_t n, uint8_t *o, uint32_t cap, uint32_t *bytes)
{
    iq_bw w; w.a = 0; w.n = 0; w.p = o; iq_ctx c; iq_first(&c); uint64_t was = 0; uint32_t i = 0, end = 0;
    for (; i < n; i++) {
        uint64_t v = b[i]; if (v == was) { iq_put(&w, IC_MODE + c.m, 0); iq_out(&w); } else iq_enc1(&w, &c, v);
        uint32_t used = (uint32_t)(w.p - o) + (w.n != 0); if (used > cap) break;
        end = used; was = v;
    }
    *bytes = end; return i;
}
typedef struct { uint64_t a; uint32_t n, at, len; const uint8_t *p; } iq_br;
static inline void iq_in(iq_br *r)      // deja 56 bits o mas; pasado el final, ceros
{
    if (r->at + 8 <= r->len) { uint64_t v; __builtin_memcpy(&v, r->p + r->at, 8); r->a |= v << r->n; r->at += (63 - r->n) >> 3; r->n |= 56; }
    else while (r->n <= 56) { r->a |= (uint64_t)(r->at < r->len ? r->p[r->at] : 0) << r->n; r->at++; r->n += 8; }
}
static inline uint32_t iq_get(iq_br *r, uint32_t c) { uint32_t e = iq_t.d[c][r->a & 255], l = (e >> 4) + 1; r->a >>= l; r->n -= l; return e & 15; }
static inline uint32_t iq_bits(iq_br *r, uint32_t n) { uint32_t v = (uint32_t)(r->a & ((1ull << n) - 1)); r->a >>= n; r->n -= n; return v; }
static inline int32_t iq_rval(iq_br *r, uint32_t c, int32_t p, uint32_t bits, uint32_t *z, uint32_t *bad) { *z = iq_get(r, c); int32_t v = *z == 15 ? (int32_t)iq_bits(r, bits) : p + iq_uz(*z); *bad |= (uint32_t)v >> bits; return v; }
// Lee n bloques. false: el paquete esta mal (nunca lee ni escribe fuera de sitio).
static bool iq_unpack(const uint8_t *in, uint32_t len, uint64_t *b, uint32_t n)
{
    iq_br r; r.a = 0; r.n = r.at = 0; r.len = len; r.p = in; iq_ctx c; iq_first(&c); uint64_t was = 0; uint32_t bad = 0, z, q;
    for (uint32_t i = 0; i < n; i++) {
        iq_in(&r); uint32_t m = iq_get(&r, IC_MODE + c.m), hi, lo; const int32_t *p = c.r;
        if (m == 0) { b[i] = was; continue; }
        if (m == 1) {
            int32_t o[3], h[3], y[3]; o[1] = iq_rval(&r, IC_PO, p[1], 7, &z, &bad); q = IQ_HALF(z); o[0] = iq_rval(&r, IC_PO + 1 + q, p[0] >> 1, 6, &z, &bad); iq_in(&r); o[2] = iq_rval(&r, IC_PO + 1 + IQ_ZZ + q, p[2] >> 1, 6, &z, &bad);
            h[1] = iq_rval(&r, IC_PH + q, o[1], 7, &z, &bad); q = IQ_HALF(z); h[0] = iq_rval(&r, IC_PH + IQ_ZZ + q, o[0], 6, &z, &bad); iq_in(&r); h[2] = iq_rval(&r, IC_PH + 2 * IQ_ZZ + q, o[2], 6, &z, &bad);
            y[1] = iq_rval(&r, IC_PV + q, o[1], 7, &z, &bad); q = IQ_HALF(z); y[0] = iq_rval(&r, IC_PV + IQ_ZZ + q, o[0], 6, &z, &bad); iq_in(&r); y[2] = iq_rval(&r, IC_PV + 2 * IQ_ZZ + q, o[2], 6, &z, &bad);
            if (bad) return false;
            hi = iq_p0(o, h[0]); lo = (uint32_t)h[1] << 25 | (uint32_t)h[2] << 19 | (uint32_t)y[0] << 13 | (uint32_t)y[1] << 6 | (uint32_t)y[2]; c.r[0] = h[0] * 2; c.r[1] = h[1]; c.r[2] = h[2] * 2; c.t = 0;
        } else if (m == 2 || m == 3) {
            int32_t a[3], e[3]; uint32_t g = iq_get(&r, IC_T0 + c.t), fl = g & 1, t0 = g >> 1, t1 = iq_get(&r, IC_T1 + t0);
            if (m == 2) {
                uint32_t d[3]; a[1] = iq_rval(&r, IC_A, p[1] >> 2, 5, &g, &bad); iq_in(&r); a[0] = iq_rval(&r, IC_A + 1 + g, p[0] >> 2, 5, &z, &bad); a[2] = iq_rval(&r, IC_A + 17 + g, p[2] >> 2, 5, &z, &bad);
                d[1] = iq_get(&r, IC_D + fl); iq_in(&r); d[0] = iq_get(&r, IC_D + 2 + d[1]); d[2] = iq_get(&r, IC_D + 10 + d[1]); hi = 2u;
                for (int k = 0; k < 3; k++) { hi |= (uint32_t)a[k] << (27 - 8 * k) | d[k] << (24 - 8 * k); e[k] = (a[k] + ((int32_t)(d[k] ^ 4) - 4)) * 4 + 1; a[k] = a[k] * 4 + 1; }
            } else {
                a[1] = iq_rval(&r, IC_I, p[1] >> 3, 4, &g, &bad); iq_in(&r); a[0] = iq_rval(&r, IC_I + 1 + g, p[0] >> 3, 4, &z, &bad); a[2] = iq_rval(&r, IC_I + 17 + g, p[2] >> 3, 4, &z, &bad); iq_in(&r);
                e[1] = iq_rval(&r, IC_J, a[1], 4, &g, &bad); e[0] = iq_rval(&r, IC_J + 1 + g, a[0], 4, &z, &bad); e[2] = iq_rval(&r, IC_J + 17 + g, a[2], 4, &z, &bad); hi = 0;
                for (int k = 0; k < 3; k++) { hi |= (uint32_t)a[k] << (28 - 8 * k) | (uint32_t)e[k] << (24 - 8 * k); a[k] = a[k] * 8 + 4; e[k] = e[k] * 8 + 4; }
            }
            if (bad) return false;
            uint32_t s, x, k = fl * 16 + 2; iq_in(&r); s = x = iq_get(&r, IC_S + fl); for (int j = 4; j < 16; j += 4) { x = iq_get(&r, IC_S + k + x); s |= x << j; }
            lo = s << 16; iq_in(&r); s = x = iq_get(&r, IC_M + fl); for (int j = 4; j < 16; j += 4) { x = iq_get(&r, IC_M + k + x); s |= x << j; }
            lo |= s; hi |= t0 << 5 | t1 << 2 | fl; iq_side(&c, fl, a, e); c.t = t1;
        } else if (m == 4) { iq_in(&r); hi = iq_sw(iq_bits(&r, 32)); iq_in(&r); lo = iq_sw(iq_bits(&r, 32)); iq_first(&c); }
        else return false;
        c.m = m; b[i] = was = iq_sw(hi) | (uint64_t)iq_sw(lo) << 32;
        if (r.at * 8 > len * 8 + 64 + r.n) return false;      // leyo mas de lo que habia
    }
    return r.at * 8 <= len * 8 + r.n;
}
