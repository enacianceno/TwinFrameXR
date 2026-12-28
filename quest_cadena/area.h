// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// area.h (v1.41): malla propia al acercarse al borde del area. Solo cuentas, sin llamadas al sistema, para probarlas en el PC.
// Es una ayuda mas: el limite de la Quest sigue mandando y lo dibuja ella. Todo va en metros, en el espacio del suelo de la Quest (STAGE: suelo en y = 0).
// Habitacion: las cuatro paredes del rectangulo libre que da la Quest. Sentado o sin rectangulo: un circulo de 1 m alrededor de donde se centro la vista.
#pragma once
#include <stdint.h>
struct AreaQuad { float q[4], p[3], w, h; int lvl; bool ring; };      // lvl: 1 a 4, de casi nada a entera
struct Area {
    static constexpr float R = 1.f, HEAD = .45f, HAND = .25f, SIDE = 2.5f, CELL = .25f, MIN = 1.5f; static constexpr int LV = 4;
    float v[4] = {}, at[4] = {}, ring = 0, c[2] = {}; bool room = false; float hw = 0, hd = 0;
    static float ab(float x) { return x < 0 ? -x : x; }
    static bool good(const float *p) { for (int i = 0; i < 3; i++) if (!(p[i] > -50.f && p[i] < 50.f)) return false; return true; }
    static float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
    static float snap(float x) { float k = x / CELL; return (float)(int)(k + (k < 0 ? -.5f : .5f)) * CELL; }
    void size(float w, float d) { const bool r = w >= MIN && d >= MIN && w < 100.f && d < 100.f; if (r != room) { for (float &x : v) x = 0; ring = 0; } room = r; hw = w / 2; hd = d / 2; }
    void center(float x, float z) { if (ab(x) < 50.f && ab(z) < 50.f) { c[0] = x; c[1] = z; } }
    static float push(float d, float near_) { return cl((near_ - d) / (near_ - .1f), 0, 1); }      // d: lo que falta para el borde. A 10 cm, entera
    static int level(float x) { return x < .04f ? 0 : (int)cl(x * LV + .999f, 1, LV); }
    static void yaw(AreaQuad &o, float nx, float nz)       // la cara (+z) mira hacia (nx, nz)
    { float s2 = (1 - nz) / 2, c2 = (1 + nz) / 2; s2 = __builtin_sqrtf(s2 < 0 ? 0 : s2); c2 = __builtin_sqrtf(c2 < 0 ? 0 : c2); o.q[0] = o.q[2] = 0; o.q[1] = nx < 0 ? -s2 : s2; o.q[3] = c2; }
    // p: cabeza, mano derecha e izquierda; has: cuales valen. dt en segundos. Devuelve cuantas capas hay que ensenar (0 casi siempre).
    int step(const float p[3][3], const bool *has, float dt, bool on, AreaQuad *out)
    {
        dt = dt > 0 && dt < .1f ? dt : .014f; const float k = dt / .15f > 1 ? 1 : dt / .15f; float w[4] = {}, a[4] = {}, wr = 0; const bool head = has[0] && good(p[0]);
        if (on && head) for (int i = 0; i < 3; i++) {
            if (!has[i] || !good(p[i])) continue;
            if (i) { float d[3] = { p[i][0] - p[0][0], p[i][1] - p[0][1], p[i][2] - p[0][2] }; if (d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > .95f * .95f) continue; }      // un mando dejado en la mesa no cuenta
            const float n = i ? HAND : HEAD;
            if (room) for (int j = 0; j < 4; j++) { float s = j & 1 ? -1.f : 1.f, d = j < 2 ? hw - s * p[i][0] : hd - s * p[i][2], x = push(d, n); if (x > w[j]) { w[j] = x; a[j] = j < 2 ? p[i][2] : p[i][0]; } }
            else { float x = p[i][0] - c[0], z = p[i][2] - c[1], r = __builtin_sqrtf(x * x + z * z), s = push(R - r, n); if (s > w[0]) { w[0] = s; a[0] = x / r; a[1] = z / r; } }
        }
        int m = 0;
        for (int j = 0; j < (room ? 4 : 1); j++) {
            if (w[j] > 0) { if (room) { const float lim = (j < 2 ? hd : hw); at[j] = snap(cl(a[j], -lim, lim)); } else { at[0] = a[0]; at[1] = a[1]; } }
            v[j] += (w[j] - v[j]) * k; if (v[j] < .01f && w[j] <= 0) v[j] = 0;
            if (!level(v[j])) continue;
            AreaQuad &o = out[m]; o = AreaQuad(); o.lvl = level(v[j]); o.w = o.h = SIDE; o.p[1] = SIDE / 2; float nx, nz;
            if (room) { const float s = j & 1 ? -1.f : 1.f; if (j < 2) { nx = -s; nz = 0; o.p[0] = s * hw; o.p[2] = at[j]; } else { nx = 0; nz = -s; o.p[2] = s * hd; o.p[0] = at[j]; } }
            else { nx = -at[0]; nz = -at[1]; o.p[0] = c[0] + at[0] * R; o.p[2] = c[1] + at[1] * R; }
            if (head && (p[0][0] - o.p[0]) * nx + (p[0][2] - o.p[2]) * nz < 0) { nx = -nx; nz = -nz; }      // desde fuera tambien se ve
            yaw(o, nx, nz); m++;
        }
        if (!room) wr = v[0]; ring = wr;
        if (level(ring)) { AreaQuad &o = out[m++]; o = AreaQuad(); o.ring = true; o.lvl = level(ring); o.w = o.h = R * 2.1f; o.p[0] = c[0]; o.p[1] = .01f; o.p[2] = c[1]; o.q[0] = -.70710678f; o.q[3] = .70710678f; }      // tumbado, mirando arriba
        return m;
    }
};
// Dibujo: lado x lado puntos, RGBA. Malla con las orillas difuminadas, o circulo.
static void area_paint(uint8_t *px, int stride, int n, int lvl, bool ring, const uint8_t *rgb)
{
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        const float u = ((float)x + .5f) / (float)n - .5f, w = ((float)y + .5f) / (float)n - .5f; float a;
        const float r = __builtin_sqrtf(u * u + w * w);
        if (ring) { float d = r * Area::R * 2.1f - Area::R; if (d < 0) d = -d; a = 1.f - (d - .015f) / .012f; }
        else {
            const float s = Area::SIDE; float gx = u * s / Area::CELL, gy = w * s / Area::CELL; gx -= (float)(int)(gx + (gx < 0 ? -.5f : .5f)); gy -= (float)(int)(gy + (gy < 0 ? -.5f : .5f)); gx = Area::ab(gx) * Area::CELL; gy = Area::ab(gy) * Area::CELL;
            const float d = gx < gy ? gx : gy; a = Area::cl(1.f - (d - .006f) / .006f, 0, 1); a *= Area::cl((.5f - r) / .2f, 0, 1);
        }
        a = Area::cl(a, 0, 1) * (float)lvl / (float)Area::LV * .85f; uint8_t *o = px + (y * stride + x) * 4; o[0] = rgb[0]; o[1] = rgb[1]; o[2] = rgb[2]; o[3] = (uint8_t)(a * 255.f + .5f);
    }
}
