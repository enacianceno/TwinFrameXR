// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint_mando.h: donde esta el mando, que en Farpoint es el arma (fp-0.2). Lo incluye observe.h, antes de ob_pass.
// FP_obs1: el juego registra el DualShock (tipo 1) y pregunta por el en cada imagen; sin camara, la real contesta 0x81260803. Entonces se le da una postura: delante del pecho y
// apuntando hacia donde se mira. Se ajusta con la linea arma=inclinacion,abajo,delante (grados y cm) de config.txt. Si la real contesta otra cosa, no se toca.
#pragma once
static bool vr_can_rd(uint64_t p, uint64_t n) { return vr_can(p, n, VR_RD, NULL); }
#include "farpoint_izq.h"
static volatile uint32_t fo_trk_n, fo_trk_bad;
static void fo_track(uint64_t r, uint64_t p, uint64_t out)
{
    static struct { volatile uint32_t h, sig, n; } s[4]; static volatile uint32_t lines;
    if ((p & 7) || !vr_can(p, 56, HS_R, NULL)) return;
    const uint32_t *q = (const uint32_t *)p; if ((int32_t)q[1] == __atomic_load_n(&hs_handle, __ATOMIC_SEQ_CST)) return;      // el visor: ya se anota en camhead.h
    __atomic_add_fetch(&fo_trk_n, 1, __ATOMIC_RELAXED); bool ok = (int32_t)r >= 0 && !(out & 3) && vr_can(out, 1520, HS_R, NULL); if ((int32_t)r < 0) __atomic_add_fetch(&fo_trk_bad, 1, __ATOMIC_RELAXED);
    const uint32_t *w = (const uint32_t *)out; uint32_t i = 0, sig = (uint32_t)r ^ (ok ? w[1] << 1 ^ w[13] << 4 ^ w[14] << 8 ^ w[15] << 16 : 0) ^ 0x5a5a5a5a;
    while (i < 4 && s[i].h && s[i].h != q[1]) i++;
    if (i == 4) return;
    s[i].h = q[1]; uint32_t n = ++s[i].n; if (n > 3 && s[i].sig == sig) return;      // un choque entre hilos solo repite u omite una linea
    s[i].sig = sig; if (__atomic_add_fetch(&lines, 1, __ATOMIC_RELAXED) > 60) return;
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "FP SEGUIMIENTO de un mando #"); tx_u(&x, n); tx_s(&x, " pregunta="); for (int k = 0; k < 14; k++) { if (k) tx_c(&x, ','); tx_x(&x, q[k]); }
    tx_s(&x, " -> "); tx_x(&x, (uint32_t)r); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    if (ok) for (int k = 0; k < 48; k += 16) { x.n = 0; tx_s(&x, k ? "          " : "   salida:"); for (int j = 0; j < 16; j++) { tx_c(&x, ' '); tx_x(&x, w[k + j]); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
}
static volatile int32_t fo_pad = -1; static volatile uint32_t fo_gun_n, fo_hand_n; static int32_t fo_gun[3] = { 0, 18, 35 };      // grados hacia arriba; cm por debajo de los ojos; cm por delante
static __attribute__((unused)) void fo_gun_cfg(const char *s)      // tres enteros separados por comas; lo que falte o se salga queda como estaba
{
    static const int32_t lo[3] = { -60, 0, 0 }, hi[3] = { 60, 80, 80 };
    for (int i = 0; i < 3; i++) { int32_t v = 0, g = 1; bool any = false; if (*s == '-') { g = -1; s++; } while (*s >= '0' && *s <= '9' && v < 10000) { v = v * 10 + (*s++ - '0'); any = true; } v *= g; if (any && v >= lo[i] && v <= hi[i]) fo_gun[i] = v; if (*s != ',') return; s++; }
}
static void fo_reg(int o, uint64_t r, uint64_t a1, uint64_t a2)
{
    if (o == 9 && (int32_t)r >= 0 && (uint32_t)a1 == 1) fo_pad = (int32_t)a2;      // sceVrTrackerRegisterDevice(tipo, mando)
    if (o == 11 && (int32_t)a1 == fo_pad) fo_pad = -1;                             // sceVrTrackerUnregisterDevice(mando)
}
static void fo_turn(const float *q, const float *v, float *o)      // gira el vector v con q
{
    float x = q[0], y = q[1], z = q[2], w = q[3], a = 2 * (y * v[2] - z * v[1]), b = 2 * (z * v[0] - x * v[2]), c = 2 * (x * v[1] - y * v[0]);
    o[0] = v[0] + w * a + y * c - z * b; o[1] = v[1] + w * b + z * a - x * c; o[2] = v[2] + w * c + x * b - y * a;
}
static bool fo_gun_fake(uint64_t r, uint64_t p, uint64_t out)
{
    if ((uint32_t)r != TRK_E_NODEV || fo_pad < 0 || !hs_faking() || (p & 7) || !vr_can(p, 56, VR_RD, NULL)) return false;
    const uint32_t *q = (const uint32_t *)p; if ((int32_t)q[1] != fo_pad || !hs_can_write(out, 1520)) return false;
    uint64_t t = hs.now_us(), pt = *(const uint64_t *)(p + 16), at = pt ? pt : t; uint32_t *w = (uint32_t *)out; float *f = (float *)out; for (int i = 0; i < 380; i++) w[i] = 0;
    float h[8], e = 0, u[3]; cad_pose(t, h, &e, 1, 8);      // la misma cabeza que ve el juego
    float m[4]; bool hand = hd_get(t, 0, m, u); fo_hand_n += hand;
    const float *g = hand ? m : h + 4, v[3] = { 0, -.01f * (float)fo_gun[1], -.01f * (float)fo_gun[2] }; if (!hand) fo_turn(g, v, u);
    w[0] = (uint32_t)fo_pad; w[1] = 1; w[4] = (uint32_t)at; w[5] = (uint32_t)(at >> 32); w[6] = (uint32_t)t; w[7] = (uint32_t)(t >> 32); w[13] = 1; w[14] = 9; w[15] = 9; f[31] = 1.f;
    for (int i = 0; i < 3; i++) f[32 + i] = h[i] + u[i];
    float a = (float)fo_gun[0] * 0.00872664626f, s = rot_sin(a), c = rot_cos(a);      // la mitad del angulo, alrededor del eje de los lados: g * (s, 0, 0, c)
    f[36] = g[0] * c + g[3] * s; f[37] = g[1] * c + g[2] * s; f[38] = g[2] * c - g[1] * s; f[39] = g[3] * c - g[0] * s;
    iz_find(t); iz_step(t, h, f + 32, f + 36, hand);
    if (__atomic_add_fetch(&fo_gun_n, 1, __ATOMIC_RELAXED) == 1) { hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "ARMA entregada por primera vez: mando="); tx_x(&x, (uint32_t)fo_pad); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
    return true;
}
static void fo_izq_summary(void) { iz_summary(); }
