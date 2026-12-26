// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// giro.h: cuentas de giros de la app (x,y,z,w), sin llamadas al sistema para poder probarlas en el PC.
#pragma once
static void q_mul(const float *a, const float *b, float *o)
{ float r[4] = { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] }; for (int i = 0; i < 4; i++) o[i] = r[i]; }
// Solo la parte de la vuelta a los lados: el horizonte no se toca al recentrar.
static void q_side(const float *q, float *o)
{ float n = q[1] * q[1] + q[3] * q[3]; o[0] = o[2] = 0; if (n < 1e-6f) { o[1] = 0; o[3] = 1; return; } n = 1.f / __builtin_sqrtf(n); o[1] = q[1] * n; o[3] = q[3] * n; }
// Recentrar: el frente del juego pasa a ser ref. Cada giro enviado apunta con que frente salio, asi una imagen pedida antes de recentrar se coloca donde le toca.
struct Center {
    float ref[4] = { 0, 0, 0, 1 }, was[256][4] = {}; 
    void here(const float *q) { q_side(q, ref); }
    void zero() { ref[0] = ref[1] = ref[2] = 0; ref[3] = 1; }
    void send(unsigned seq, const float *world, float *game) { float i[4] = { -ref[0], -ref[1], -ref[2], ref[3] }; q_mul(i, world, game); for (int k = 0; k < 4; k++) was[seq & 255][k] = ref[k]; }
    void got(unsigned seq, bool known, const float *game, float *world) const { q_mul(known ? was[seq & 255] : ref, game, world); }
};
