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
// La mano vista desde la cabeza, en el frente del juego. world: giro y sitio de la mano; head: sitio de la cabeza; ref: el frente (Center).
static void q_hand(const float *ref, const float *head, const float *q, const float *p, float *oq, float *rel)
{
    const float i[4] = { -ref[0], -ref[1], -ref[2], ref[3] }, d[4] = { p[0] - head[0], p[1] - head[1], p[2] - head[2], 0 }; float a[4], b[4];
    q_mul(i, q, oq); q_mul(i, d, a); q_mul(a, ref, b); for (int k = 0; k < 3; k++) rel[k] = b[k];
}
// v1.50: un solo frente para todo, el de donde se miraba al abrir la app. Los paneles y los juegos salen ahi, se mire a donde se mire.
// Un juego puede tomar como frente propio el lado al que mira la cabeza cuando arranca o carga: mientras no hay imagen de VR (1 s) y hasta medio segundo despues, se le ensena la cabeza mirando a nuestro frente.
struct Front {
    static constexpr uint64_t QUIET = 1000000, AFTER = 500000; bool set = false, held = true; uint64_t off = 0, from = 0;
    bool first(Center &c, const float *hq) { if (set) return false; c.here(hq); return set = true; }
    bool hold(bool vr, uint64_t t)      // vr: se esta viendo una imagen de VR, no la pantalla de carga ni la TV
    {
        if (!vr) { from = 0; if (!off) off = t; if (t - off >= QUIET) held = true; return held; }
        off = 0; if (!from) from = t; if (t - from >= AFTER) held = false; return held;
    }
};
// Desplazamiento de la cabeza (v1.38): metros desde donde se centro, girados al frente del juego y adelantados al momento en que se vera la imagen.
// La Quest no puede corregir despues el desplazamiento como hace con el giro (no conoce las distancias), asi que aqui solo ayuda adelantarlo un poco.
struct Body {
    float at[3] = {}, h[5][3] = {}, out[3] = {}, k = 0; int n = 0; bool set = false;      // k: 0 apagado, 1 encendido; pasa de uno a otro en medio segundo
    void again() { set = false; n = 0; }                       // el centro sera el proximo sitio valido
    bool step(const float *ref, const float *w, bool ok, bool on, float dt, float lead)      // dt: ms desde el refresco anterior; lead: ms que tardara en verse. false: no hay nada que enviar
    {
        if (dt < 0 || dt > 100) dt = 0;
        float d = dt / 500; if (on) k = k + d > 1 ? 1 : k + d; else k = k - d < 0 ? 0 : k - d;
        if (!ok) n = 0;                                         // sin seguimiento: se queda donde estaba
        else {
            if (!set) { for (int i = 0; i < 3; i++) at[i] = w[i]; set = true; n = 0; }
            if (dt < 5 || dt > 20) n = 0;
            for (int j = 4; j > 0; j--) for (int i = 0; i < 3; i++) h[j][i] = h[j - 1][i];
            float v[3] = {}, s = 0; for (int i = 0; i < 3; i++) h[0][i] = w[i];
            if (++n >= 5 && lead > 0) for (int i = 0; i < 3; i++) { v[i] = (h[0][i] - h[4][i]) / (4 * dt) * (lead > 130 ? 130 : lead) * .8f; s += v[i] * v[i]; }
            s = (s > .0064f ? .08f / __builtin_sqrtf(s) : 1.f) * s / (s + 9e-6f);    // 8 cm de adelanto como mucho; por debajo de unos 3 mm casi nada, para no aumentar el temblor
            float g[4] = { w[0] - at[0] + v[0] * s, w[1] - at[1] + v[1] * s, w[2] - at[2] + v[2] * s, 0 }, i4[4] = { -ref[0], -ref[1], -ref[2], ref[3] }, a[4];
            q_mul(i4, g, a); q_mul(a, ref, g); for (int i = 0; i < 3; i++) out[i] = g[i];
        }
        return set && k > 0;
    }
    void get(float *o) const { float u = k * k * (3 - 2 * k); for (int i = 0; i < 3; i++) o[i] = out[i] * u; }
};
// Centrar sin quedarse a oscuras (v1.40). Farpoint, 28-12: al centrar dentro de la capsula la cabeza salto 44 cm y el juego se quedo en negro.
// 1) Si el juego se queda sin imagen justo despues de centrar, se vuelve al centro de antes. 2) En cada pantalla de carga, si la cabeza esta lejos del centro, se centra el sitio
// (no la direccion): a oscuras no se nota el salto y la escena empieza con la cabeza en su sitio.
struct Safe {
    static constexpr uint64_t AFTER = 5000000, HIDE = 1000000; static constexpr float FAR_ = .15f;
    float ref[4] = {}, at[3] = {}; uint64_t when = 0, since = 0; bool was = false, done = false;
    void mark(const Center &c, const Body &b, uint64_t t, bool dark)      // justo antes de centrar desde el menu
    { when = 0; if (dark || !b.set) return; for (int i = 0; i < 4; i++) ref[i] = c.ref[i]; for (int i = 0; i < 3; i++) at[i] = b.at[i]; when = t; }
    // El boton Meta mueve el frente de la Quest: el centro de antes se guarda visto desde el nuevo. q, p: el origen nuevo visto desde el de antes.
    void move(const float *q, const float *p)
    {
        if (!when) return;
        const float i[4] = { -q[0], -q[1], -q[2], q[3] }, d[4] = { at[0] - p[0], at[1] - p[1], at[2] - p[2], 0 }; float a[4], b[4];
        q_mul(i, d, a); q_mul(a, q, b); for (int k = 0; k < 3; k++) at[k] = b[k];
        q_mul(i, ref, a); q_side(a, ref);
    }
    void drop() { when = 0; }                                             // la Quest movio su propio frente: el centro de antes ya no sirve
    // dark: lo que se ve es la pantalla de carga. w: sitio de la cabeza en la sala. 0 nada, 1 se ha vuelto al centro de antes, 2 se ha centrado el sitio
    int step(Center &c, Body &b, const float *w, bool ok, bool dark, uint64_t t)
    {
        if (!dark) { was = false; if (when && t - when > AFTER) when = 0; return 0; }
        if (!was) {
            was = true; done = false; since = t; const bool back = when && t - when <= AFTER; when = 0;
            if (back) { for (int i = 0; i < 4; i++) c.ref[i] = ref[i]; for (int i = 0; i < 3; i++) b.at[i] = at[i]; b.set = true; b.n = 0; done = true; return 1; }
        }
        if (done || !ok || !b.set || t - since < HIDE) return 0;
        done = true; const float x = w[0] - b.at[0], z = w[2] - b.at[2]; if (!(x * x + z * z > FAR_ * FAR_)) return 0;
        b.again(); return 2;
    }
};
