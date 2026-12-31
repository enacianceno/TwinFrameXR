// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// lanza.h: elegir y abrir un juego desde la Quest (v1.42). Sin OpenXR, OpenGL ni Android, para poder probarlo en el PC.
// Dos piezas: Launch habla con el lanzador de la PS4 y Gallery coloca las portadas y decide a cual se apunta.
#pragma once
#include <math.h>
#include <string.h>
#include <string>
#include <stdio.h>
#include "cadcomun.h"
#include "textos.h"
#include "lanzcomun.h"
#include "giro.h"
enum { GS_SEARCH, GS_CHOOSE, GS_OPENING, GS_OPENED, GS_BUSY, GS_REFUSED, GS_SILENT, GS_NEED };      // sin lanzador; elige; abriendo; abierto, falta que el juego conteste; hay otro abierto; la PS4 no quiso; no contesto; se eligio sin lanzador
// v1.47: cuanto hace de algo. El dibujo y la red son dos hilos y la hora de uno puede ir milesimas por detras: sin esto, la resta daba un numero enorme y el plazo parecia vencido.
static uint64_t ago(uint64_t t, uint64_t then) { return t > then ? t - then : 0; }
struct Launch {
    static constexpr uint64_t UP = 7000000, TRY = 15000000, SHOW = 7000000, WAIT = 240000000;
    uint32_t ip = 0, seq = 0, id = 0; int game = -1; uint64_t heard = 0, since = 0, sent = 0, asked = 0; int st = GS_SEARCH; int32_t code = 0;
    bool up(uint64_t t) const { return heard && ago(t, heard) < UP; }
    bool can(uint64_t t) const { return st != GS_OPENING && st != GS_OPENED && up(t); }
    void choose(int g, uint64_t t)
    {
        if (g < 0 || g >= LZ_N || st == GS_OPENING || st == GS_OPENED) return;
        game = g; since = t; code = 0; if (!up(t)) { st = GS_NEED; return; }
        uint32_t n = (uint32_t)(t / 1000); id = n == id || !n ? id + 1 : n; if (!id) id = 1; st = GS_OPENING; sent = 0;
    }
    void done() { st = GS_SEARCH; game = -1; }                      // el juego ya contesta, o se vuelve a empezar
    static bool mine(const uint8_t *b, int32_t n, uint32_t from) { lz_rep_pkt r; if (n != (int32_t)sizeof r) return false; memcpy(&r, b, sizeof r); return r.magic == LZ_MAGIC_R && r.key == LZ_KEY && lz_private(from); }
    void put(const uint8_t *b, uint32_t from, uint64_t t)
    {
        lz_rep_pkt r; memcpy(&r, b, sizeof r); if (ip && from != ip && up(t)) return;      // otra PS4 no le quita el sitio
        ip = from; heard = t; if (st != GS_OPENING || r.id != id) return;
        code = r.code; const int k = r.state == LZ_OPENED ? GS_OPENED : r.state == LZ_BUSY ? GS_BUSY : r.state == LZ_REFUSED || r.state == LZ_UNKNOWN ? GS_REFUSED : GS_OPENING;
        if (k != GS_OPENING) { st = k; since = t; }
    }
    // Un paso. Devuelve true si hay que enviar p: a ip si la hay, y si no a donde se este buscando la PS4.
    bool step(uint64_t t, lz_ask_pkt *p)
    {
        if (st == GS_OPENING && ago(t, since) > TRY) { st = GS_SILENT; since = t; }
        if ((st == GS_BUSY || st == GS_REFUSED || st == GS_SILENT || st == GS_NEED) && ago(t, since) > SHOW) done();
        if (st == GS_OPENED && ago(t, since) > WAIT) done();
        if (st == GS_SEARCH && up(t)) st = GS_CHOOSE; else if (st == GS_CHOOSE && !up(t)) st = GS_SEARCH;
        const bool go = st == GS_OPENING; uint64_t &w = go ? sent : asked; if (w && ago(t, w) < (go ? 300000u : 500000u)) return false;
        w = t; memset(p, 0, sizeof *p); p->magic = LZ_MAGIC_Q; p->seq = ++seq; p->key = LZ_KEY; p->cmd = go ? LZ_LAUNCH : LZ_ASK; if (go) { p->id = id; memcpy(p->title, lz_games[game].title, 9); }
        return true;
    }
};
// Cerrar el juego desde la Quest (v1.45). Primero se pregunta. Despues: al lanzador se le pide cerrar, y si no contesta (la PS4 lo tiene en pausa) se le pide al plugin que lo despierte.
// La orden de cerrar solo se envia si el lanzador ha contestado hace menos de 1 s: asi no se queda ninguna esperando en la PS4 para mas tarde.
enum { CL_NO, CL_ASK, CL_GO, CL_FAIL };
struct Closer {
    static constexpr uint64_t FIRST = 1500000, FRESH = 1000000, TRY = 30000000, ASKING = 20000000, SHOW = 8000000;
    int st = CL_NO; uint32_t id = 0, seq = 0; uint64_t since = 0, heard = 0, sent = 0, woke = 0; int32_t code = 0;
    void ask(uint64_t t) { if (st == CL_NO || st == CL_FAIL) { st = CL_ASK; since = t; } }
    void no() { if (st == CL_ASK) st = CL_NO; }
    void yes(uint64_t t) { if (st != CL_ASK) return; uint32_t n = (uint32_t)(t / 1000) ^ 0x80000000u; id = n == id || !n ? id + 1 : n; if (!id) id = 1; st = CL_GO; since = t; heard = sent = woke = 0; code = 0; }
    void put(const uint8_t *b, uint64_t t)              // respuesta del lanzador, ya comprobada con Launch::mine
    {
        lz_rep_pkt r; memcpy(&r, b, sizeof r); if (st != CL_GO) return;
        heard = t; if (r.id != id) return;
        if (r.state == LZ_CLOSED && r.ver >= 3) st = CL_NO;      // un lanzador anterior podia decir "cerrado" sin haberlo hecho
        else if (r.state != LZ_CLOSING) { st = CL_FAIL; since = t; code = r.code; }
    }
    // Un paso. 1: enviar p al lanzador; 2: enviar p al plugin del juego; 0: nada.
    int step(uint64_t t, lz_ask_pkt *p)
    {
        if (st == CL_ASK && ago(t, since) > ASKING) st = CL_NO;
        if (st == CL_FAIL && ago(t, since) > SHOW) st = CL_NO;
        if (st == CL_GO && ago(t, since) > TRY) { st = CL_FAIL; since = t; code = 0; }
        if (st != CL_GO) return 0;
        const bool up = heard && ago(t, heard) < FRESH; int k = 0; memset(p, 0, sizeof *p); p->magic = LZ_MAGIC_Q; p->key = LZ_KEY;
        if (!heard && ago(t, since) > FIRST && (!woke || ago(t, woke) > 500000)) { woke = t; p->cmd = LZ_WAKE; p->id = id; k = 2; }      // con el mismo numero: el plugin lo hace una sola vez
        else if (!sent || ago(t, sent) > 300000) { sent = t; p->cmd = up ? LZ_CLOSE : LZ_ASK; p->id = up ? id : 0; k = 1; }
        if (k) p->seq = ++seq; return k;
    }
};
// Que juegos se ensenan: los que tienen un plugin nuestro activo en la lista de GoldHEN. Los de solo observar no cuentan.
static uint32_t lz_active(const std::string &s)
{
    uint32_t m = 0; int cur = -1; size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); std::string l = s.substr(i, e - i); i = e + 1;
        size_t a = l.find_first_not_of(" \t\r"); if (a == std::string::npos) continue; l = l.substr(a, l.find_last_not_of(" \t\r") - a + 1); if (l[0] == ';' || l[0] == '#') continue;
        if (l[0] == '[') { char t[12] = {}; size_t c = l.find(']'); cur = -1; if (c == 10) { memcpy(t, l.data() + 1, 9); cur = lz_find(t); } continue; }
        if (cur >= 0 && l.find("/psvr_") != std::string::npos && l.find("_obs.") == std::string::npos) m |= 1u << cur;
    }
    return m;
}
struct Ray { bool on = false; float o[3] = {}, d[3] = { 0, 0, -1 }, len = 1.2f; int hit = -1; float at[2] = {}; bool trig = false, was = false; };      // ya en el sistema de las portadas
// v1.44: estados del plugin en los que ya no va a haber VR aunque el juego siga abierto. El seguro y su reactivacion no entran: tienen su propio panel.
static bool gal_over(uint32_t c) { return c == CS_DONE || c == CS_LATE || c == CS_ERROR || c == CS_OTHER; }
// v1.46: que juego sigue abierto, para dejar solo su portada entera. rsv: lo que dice el plugin; picked: el ultimo que se abrio desde la Quest. -1: no se sabe.
static int gal_running(uint32_t rsv, int picked) { const int k = (int)(rsv >> 8 & 255); return k >= 1 && k <= LZ_N ? k - 1 : picked; }
static bool gal_over_text(uint32_t c, bool can, int run, char *o, size_t n) { if (c == CS_DONE && can && run >= 0 && run < LZ_N) { snprintf(o, n, TX_G_STILL, lz_games[run].name); return false; } snprintf(o, n, "%s", c == CS_DONE ? can ? TX_G_DONE2 : TX_G_DONE : c == CS_LATE ? TX_LATE : c == CS_ERROR ? TX_ERROR : TX_OTHER); return c != CS_DONE; }
#define GAL_EXIT 100      // step: se ha pulsado el boton de abajo ("Cerrar la app")
#define GAL_TWO  101      // ... el segundo boton, encima del otro (v1.45)
struct Gallery {
    static constexpr float EY = -.57f, EX = .32f, EH = .043f, E2 = -.70f;      // E2: donde baja el boton de cerrar la app cuando hay dos; boton de cerrar (v1.43): altura, medio ancho y medio alto. Va detras de las portadas: su numero es n
    static constexpr float R = 1.75f, HALF = .25f, STEP = .37f, LOW = -.04f;      // metros a las portadas, media portada, separacion en radianes y altura respecto a los ojos
    int idx[LZ_N] = {}, n = 0, focus = -1, hand = 1; int nb = 1; uint32_t mask = 0; float pop[LZ_N + 2] = {}, q[4] = { 0, 0, 0, 1 }, pos[3] = {}; bool placed = false, armed = false; uint64_t shown = 0; Ray ray[2]; uint32_t dir = 0; uint64_t rep = 0;
    void games(uint32_t m) { if (m == mask) return; mask = m; n = 0; focus = -1; for (int i = 0; i < LZ_N; i++) if (m >> i & 1) idx[n++] = i; for (float &p : pop) p = 0; }
    void place(const float *hq, const float *hp) { q_side(hq, q); for (int i = 0; i < 3; i++) pos[i] = hp[i]; placed = true; }
    float by(int k) const { return nb == 2 && k == n ? E2 : EY; }      // altura de un boton
    void buttons(int b) { if (b == nb) return; nb = b; if (focus > n) focus = -1; shown = 0; armed = false; }      // al cambiar, hay que soltar el gatillo antes de elegir
    float ang(int k) const { return k >= n ? 0.f : ((float)k - (float)(n - 1) * .5f) * STEP; }
    void in(const float *w, bool point, float *o) const       // de la sala a las portadas
    { const float i[4] = { -q[0], -q[1], -q[2], q[3] }, v[4] = { w[0] - (point ? pos[0] : 0), w[1] - (point ? pos[1] : 0), w[2] - (point ? pos[2] : 0), 0 }; float a[4], b[4]; q_mul(i, v, a); q_mul(a, q, b); for (int k = 0; k < 3; k++) o[k] = b[k]; }
    // Por donde corta un rayo a la portada k: x, y en metros desde su centro. Devuelve la distancia, o -1.
    float cut(int k, const Ray &r, float *xy) const
    {
        const float a = ang(k), c = cosf(a), s = sinf(a), px = r.o[0] - R * s, py = r.o[1] - (k >= n ? by(k) : LOW), pz = r.o[2] + R * c;      // la portada mira hacia el centro: ejes (c,0,s), (0,1,0) y normal (-s,0,c)
        const float dz = -s * r.d[0] + c * r.d[2], oz = -s * px + c * pz; if (dz > -1e-4f || oz <= 0) return -1; const float t = -oz / dz;
        xy[0] = c * (px + r.d[0] * t) + s * (pz + r.d[2] * t); xy[1] = py + r.d[1] * t; return t;
    }
    // Donde toca el rayo lo que se ve: lo apuntado se adelanta (0,10 m las portadas, 0,06 los botones, segun pop) y el punto tiene que ir por el rayo hasta ahi, no recto hacia el centro. up: cuanto se ha adelantado. Devuelve la distancia, o -1.
    float tip(const Ray &r, float *xy, float *up) const { *up = (r.hit >= n ? .06f : .10f) * pop[r.hit]; Ray s = r; const float a = ang(r.hit); s.o[0] += *up * sinf(a); s.o[2] -= *up * cosf(a); return cut(r.hit, s, xy); }
    void set_hand(int h, bool on, const float *hq, const float *hp, bool trig)
    {
        Ray &r = ray[h]; r.on = on; r.trig = trig; r.hit = -1; r.len = 1.2f; if (!on) return;
        const float f[4] = { 0, 0, -1, 0 }, i[4] = { -hq[0], -hq[1], -hq[2], hq[3] }; float a[4], w[4]; q_mul(hq, f, a); q_mul(a, i, w); in(hp, true, r.o); in(w, false, r.d);
        float best = 9; for (int k = 0; k < n + nb; k++) { float xy[2], t = cut(k, r, xy); const float m = k == focus ? .03f : .01f; if (t > 0 && t < best && fabsf(xy[0]) < (k >= n ? EX : HALF) + m && fabsf(xy[1]) < (k >= n ? EH : HALF) + m) { best = t; r.hit = k; r.at[0] = xy[0]; r.at[1] = xy[1]; r.len = t; } }
    }
    // Un refresco, despues de set_hand. ok: A o X recien pulsado. sx, sy: joystick; abajo va al boton de cerrar. tick: el mando debe dar un toque (1 izquierdo, 2 derecho). Devuelve el juego elegido, o -1.
    int step(uint64_t t, float dt, bool ok, float sx, float sy, int *tick)
    {
        *tick = 0; if (!shown) { shown = t; armed = false; } int pick = -1; const int old = focus;
        for (int h = 0; h < 2; h++) if (ray[h].on && ray[h].trig && !ray[h].was) hand = h;
        if (!ray[hand].on || (ray[hand].hit < 0 && ray[hand ^ 1].on && ray[hand ^ 1].hit >= 0)) hand ^= ray[hand ^ 1].on ? 1 : 0;
        if (ray[hand].on && ray[hand].hit >= 0) focus = ray[hand].hit;
        else if (ray[hand].on && !dir && !rep) focus = -1;                 // sin apuntar a nada y sin usar el joystick, nada elegido
        const uint32_t d = sy < -.7f && fabsf(sx) < .5f ? 3 : sy > .7f && fabsf(sx) < .5f ? 4 : sx > .6f ? 2 : sx < -.6f ? 1 : fabsf(sx) < .3f && fabsf(sy) < .3f ? 0 : dir;
        if (d != dir) { dir = d; if (d && n && !(ray[hand].on && ray[hand].hit >= 0)) { focus = d == 3 ? (nb == 2 && focus <= n && focus != n ? n + 1 : n) : d == 4 ? (nb == 2 && focus == n ? n + 1 : focus >= n || focus < 0 ? n / 2 : focus) : focus < 0 || focus >= n ? (d == 2 ? 0 : n - 1) : (focus + (d == 2 ? 1 : n - 1)) % n; rep = t; } }
        if (rep && t - rep > 6000000) rep = 0;
        bool any = ok; for (Ray &r : ray) any |= r.on && r.trig; if (!any && t - shown > 300000) armed = true;      // lo que ya venia pulsado no elige nada
        else if (armed) {
            for (Ray &r : ray) if (r.on && r.trig && !r.was && r.hit >= 0) pick = r.hit >= n ? GAL_EXIT + r.hit - n : idx[r.hit];
            if (ok && focus >= 0) pick = focus >= n ? GAL_EXIT + focus - n : idx[focus];
        }
        for (Ray &r : ray) r.was = r.on && r.trig;
        if (focus >= 0 && focus != old) *tick = hand + 1;
        for (int k = 0; k < LZ_N + 2; k++) { const float w = k == focus ? 1.f : 0.f; float a = dt * 12; if (a > 1) a = 1; pop[k] += (w - pop[k]) * a; }
        return pick;
    }
    void hide() { shown = 0; armed = false; focus = -1; rep = 0; }
};
