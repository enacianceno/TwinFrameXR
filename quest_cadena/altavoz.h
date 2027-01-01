// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// altavoz.h: sonido en la Quest, sin llamadas al sistema para poder probarlo en el PC. Un hilo mete paquetes (put, image) y otro saca muestras (get).
// Reloj: el de sonido de la PS4, que son sus propias muestras. Una muestra numero p suena cuando se ensena la imagen que el juego entrego a la vez que ella,
// salvo que la red pida mas margen. Las diferencias se corrigen cambiando la velocidad como mucho un 0,5 %: no se nota y no hay saltos.
#pragma once
#include "cadcomun.h"
#define SP_PK 128                              // 0,68 s
#define SP_FADE 128                            // 2,7 ms
#define SP_MIN 25000                           // margen minimo tras el paquete mas rapido: cabe la segunda copia, que sale 16 ms despues
#define SP_MAX 140000
struct Speaker {
    int16_t ring[SP_PK * CAD_SND_N][2] = {}; int64_t id[SP_PK]; int64_t top = -1, base = 0; uint32_t last = 0; bool any = false;
    int64_t net[4] = {}, slot = 0; int nw = 0;           // minimo de (llegada - posicion) en tramos de 1 s
    double stamp = 0, vid = 0; bool hs = false, hv = false; int64_t vat = 0;       // hora de la PS4 menos posicion; hora de verse menos hora de la PS4
    volatile int64_t want = 0; volatile int gen = 0;      // retraso total pedido: hora de la Quest menos posicion, en us
    uint32_t n_pk = 0, n_dup = 0, n_bad = 0, n_reset = 0;
    // lado que suena
    double rp = 0, err = 0, rate = 1; float g = 0; int mygen = 0; bool run = false; int64_t margin = SP_MIN, calm = 0; uint32_t n_gap = 0, n_jump = 0; volatile int64_t floor_ = 0; float vol = 1;
    int slip = 0; bool dry = false, wait = false;      // dry: en la ultima peticion faltaron muestras; wait: callado hasta que toque seguir
    Speaker() { for (int64_t &i : id) i = -1; }
    void aim() {
        int64_t f = net[0]; for (int i = 1; i < nw; i++) if (net[i] < f) f = net[i];
        int64_t m = __atomic_load_n(&margin, __ATOMIC_RELAXED), w = f + m; if (hv && hs) { int64_t v = (int64_t)(vid + stamp); if (v > w) w = v; } if (w > f + SP_MAX) w = f + SP_MAX;
        __atomic_store_n(&floor_, f, __ATOMIC_RELAXED); __atomic_store_n(&want, w, __ATOMIC_RELEASE);
    }
    void reset(uint32_t pos) { for (int64_t &i : id) __atomic_store_n(&i, (int64_t)-1, __ATOMIC_RELAXED); base = 0; last = pos; top = -1; nw = 0; hs = hv = false; n_reset++; }
    bool put(const uint8_t *b, int32_t n, int64_t now) {
        cad_snd_pkt h; if (n < (int32_t)sizeof h) return false;
        __builtin_memcpy(&h, b, sizeof h); if (h.magic != CAD_MAGIC_A) return false;
        if (h.key != CAD_KEY || h.n != CAD_SND_N || h.pos % CAD_SND_N || n != (int32_t)(sizeof h + CAD_SND_N * 4)) { n_bad++; return true; }
        int32_t d = (int32_t)(h.pos - last); double q = (double)(int64_t)h.t_us - (double)((base + d) * 1000000 / 48000) - stamp;
        bool fresh = !any || d > 48000 * 60 || d < -96000 || (hs && (q > 300000 || q < -300000));      // la PS4 empezo de nuevo: ni sus muestras ni su hora continuan
        if (fresh) { reset(h.pos); any = true; d = 0; }
        int64_t p = base + d, k = p / CAD_SND_N; if (p < 0) { n_bad++; return true; }
        if (d > 0) { base = p; last = h.pos; }
        n_pk++; if (id[k % SP_PK] >= k) { n_dup++; return true; }
        __atomic_store_n(&id[k % SP_PK], (int64_t)-1, __ATOMIC_RELEASE); __builtin_memcpy(ring[k % SP_PK * CAD_SND_N], b + sizeof h, CAD_SND_N * 4); __atomic_store_n(&id[k % SP_PK], k, __ATOMIC_RELEASE);
        if (k > top) top = k;
        int64_t at = p * 1000000 / 48000, a = now - at; double s = (double)(int64_t)h.t_us - (double)at;
        if (!nw || now - slot > 1000000) { if (nw) for (int i = 3; i > 0; i--) net[i] = net[i - 1]; net[0] = a; slot = now; if (nw < 4) nw++; } else if (a < net[0]) net[0] = a;
        slip = hs && s - stamp > 25000 ? slip + 1 : 0; if (slip >= 4) { stamp = s; slip = 0; net[0] = a; nw = 1; }      // el juego se paro y su sonido sigue atrasado: la hora nueva vale ya, no poco a poco
        stamp = hs ? stamp + (s - stamp) * .02 : s; hs = true; aim(); if (fresh) __atomic_add_fetch(&gen, 1, __ATOMIC_RELEASE);
        return true;
    }
    // Una imagen que el juego entrego a la hora t0 de la PS4 se ve a la hora show de la Quest.
    void image(uint64_t t0, int64_t show) { if (!t0) return; double v = (double)show - (double)(int64_t)t0; bool far = hv && (v - vid > 150000 || vid - v > 150000); vid = hv && !far ? vid + (v - vid) * .03 : v; bool nu = !hv || far; hv = true; vat = show; if (any) { aim(); if (nu) __atomic_add_fetch(&gen, 1, __ATOMIC_RELEASE); } }
    bool have(int64_t p) const { if (p < 0) return false; int64_t k = p / CAD_SND_N; return __atomic_load_n(&id[k % SP_PK], __ATOMIC_ACQUIRE) == k; }
    // n muestras; la primera sonara a la hora 'at' de la Quest.
    void get(float *o, int n, int64_t at) {
        int gg = __atomic_load_n(&gen, __ATOMIC_ACQUIRE); if (!gg) { for (int i = 0; i < n * 2; i++) o[i] = 0; return; }
        double goal = (double)(at - __atomic_load_n(&want, __ATOMIC_ACQUIRE)) * .048, e = goal - rp;
        bool lost = gg != mygen || e > 3840 || e < -3840;               // recolocarse, o 80 ms fuera: primero se apaga suave y luego se salta
        if (!run || (lost && g <= 0)) { rp = goal; if (run) n_jump++; run = true; mygen = gg; err = 0; g = 0; e = 0; lost = false; }
        // Faltan muestras y ademas vamos mas de 10 ms por delante: un solo silencio, sin moverse del sitio, hasta que toque seguir. Ajustando solo la velocidad se pasaban segundos entrando y saliendo.
        if (dry && e < -480 && !lost) wait = true; if (wait && (e >= 0 || lost)) { wait = false; err = 0; }
        if (wait && g <= 0) { for (int i = 0; i < n * 2; i++) o[i] = 0; rate = 1; err = 0; dry = false; return; }
        err += (e - err) * .05; double r = err / 48000; r = r > .005 ? .005 : r < -.005 ? -.005 : r; rate = 1 + r; bool gap = false;
        for (int i = 0; i < n; i++, rp += rate) {
            int64_t p = (int64_t)rp; if (rp < 1) { o[2 * i] = o[2 * i + 1] = 0; g = 0; continue; }
            bool ok = !lost && !wait && have(p + SP_FADE + 8); if (g <= 0 && ok) ok = have(p - 1) && have(p + 2);
            g += (ok ? 1.f : -1.f) / SP_FADE; if (g > 1) g = 1; if (g < 0) g = 0;
            if (!ok && !lost) gap = true;
            if (g <= 0 || !have(p - 1) || !have(p + 2)) { o[2 * i] = o[2 * i + 1] = 0; g = 0; continue; }
            float t = (float)(rp - (double)p), c0 = -.5f * t + t * t - .5f * t * t * t, c1 = 1 - 2.5f * t * t + 1.5f * t * t * t, c2 = .5f * t + 2 * t * t - 1.5f * t * t * t, c3 = -.5f * t * t + .5f * t * t * t, k = g * g * (3 - 2 * g) * vol / 32768.f;
            for (int c = 0; c < 2; c++) { float v = 0; const float w[4] = { c0, c1, c2, c3 }; for (int j = 0; j < 4; j++) v += w[j] * (float)ring[(p - 1 + j) % (SP_PK * CAD_SND_N)][c]; o[2 * i + c] = v * k; }
        }
        dry = gap;
        int64_t m = margin; if (gap) { n_gap++; if (calm > 48000 && m < 80000) { m += 5000; calm = 0; } } calm += n; if (calm > 48000 * 20 && m > SP_MIN) { m -= 1000; calm = 48000 * 19; }      // la red va a peor: mas margen; tras 20 s buenos, menos poco a poco
        __atomic_store_n(&margin, m, __ATOMIC_RELAXED);
    }
};
