// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// mandos.h: de los mandos de la Quest a un mando de PS4. Sin OpenXR ni Android, para poder probarlo en el PC.
//
//   Directo: A cruz, B circulo, X cuadrado, Y triangulo, gatillos L2 y R2, laterales L1 y R1, joysticks y sus clics L3 y R3.
//   Boton menu (izquierdo): toque = Options. Mantenido 1,2 s sin tocar nada mas = nuestro menu.
//   Menu apretado y ademas: joystick derecho = cruceta; A = clic en el panel tactil; X / B = clic en su lado izquierdo / derecho.
// Con nuestro menu abierto, al juego le llega un mando en reposo. Lo que siga apretado al cerrarlo no cuenta hasta soltarlo.
#pragma once
#include "cadcomun.h"
struct PadRaw { bool a, b, x, y, ls, rs, menu; float lt, rt, lg, rg, lx, ly, rx, ry; };      // joysticks: x derecha, y arriba, -1 a 1
enum { NAV_UP = 1, NAV_DOWN = 2, NAV_LEFT = 4, NAV_RIGHT = 8, NAV_OK = 16, NAV_BACK = 32 };
struct Pad {
    static constexpr uint64_t TAP = 1200000, HOLD = 1200000, PULSE = 150000;      // v1.37b: soltar antes de que salga nuestro menu es siempre Options (antes, solo si se soltaba en medio segundo)
    bool open = false;                       // nuestro menu
    uint32_t nav = 0;                        // en este refresco: que se ha pedido en el menu
    uint32_t seq = 0, block = 0, was = 0, dir = 0; bool layer = false, used = false, sup = false, grip[2] = {}, trig[2] = {}, lstop = false, rstop = false; uint64_t down = 0, opt = 0, rep = 0;
    static float len(float x, float y) { return __builtin_sqrtf(x * x + y * y); }
    static uint8_t ax(float v) { int k = 128 + (int)(v * 127.f + (v < 0 ? -.5f : .5f)); return (uint8_t)(k < 0 ? 0 : k > 255 ? 255 : k); }
    static void stick(float x, float y, uint8_t *o)                 // zona muerta del 10 % y recorrido completo al 95 %
    {
        if (!(x >= -2.f && x <= 2.f && y >= -2.f && y <= 2.f)) x = y = 0;
        float r = len(x, y), k = r < .1f ? 0 : (r > .95f ? 1.f : (r - .1f) / .85f) / r; o[0] = ax(x * k); o[1] = ax(-y * k);
    }
    static uint8_t trigger(float v, bool &on) { on = v > (on ? .06f : .1f); return on ? (uint8_t)((v > .97f ? 1.f : v) * 255.f + .5f) : 0; }
    static uint32_t eight(float x, float y) { uint32_t d = 0; if (len(x, y) < .5f) return 0; float ax_ = x < 0 ? -x : x, ay = y < 0 ? -y : y; if (ax_ > ay * .414f) d |= x > 0 ? NAV_RIGHT : NAV_LEFT; if (ay > ax_ * .414f) d |= y > 0 ? NAV_UP : NAV_DOWN; return d; }
    static uint32_t four(float x, float y) { if (len(x, y) < .5f) return 0; float a = x < 0 ? -x : x, b = y < 0 ? -y : y; return a > b ? x > 0 ? NAV_RIGHT : NAV_LEFT : y > 0 ? NAV_UP : NAV_DOWN; }
    void close() { open = false; settle(); }
    void settle() { block = ~0u; lstop = rstop = true; }            // lo apretado ahora no cuenta hasta soltarlo
    // Un refresco. live: hay imagen del juego y la app tiene el foco. Llena p; con flags = 0 la PS4 usa solo el DualShock.
    void step(const PadRaw &r, uint64_t t, bool live, bool enabled, cad_pad_pkt *p)
    {
        uint32_t raw = (r.a ? PB_CRO : 0) | (r.b ? PB_CIR : 0) | (r.x ? PB_SQU : 0) | (r.y ? PB_TRI : 0) | (r.ls ? PB_L3 : 0) | (r.rs ? PB_R3 : 0);
        grip[0] = r.lg > (grip[0] ? .35f : .6f); grip[1] = r.rg > (grip[1] ? .35f : .6f); if (grip[0]) raw |= PB_L1; if (grip[1]) raw |= PB_R1;
        uint8_t l2 = trigger(r.lt, trig[0]), r2 = trigger(r.rt, trig[1]); if (l2) raw |= PB_L2; if (r2) raw |= PB_R2;
        if (len(r.lx, r.ly) < .3f) lstop = false;
        if (len(r.rx, r.ry) < .3f) rstop = false;
        *p = cad_pad_pkt{}; p->magic = CAD_MAGIC_M; p->key = CAD_KEY; p->seq = ++seq; p->t_us = t; p->st[0] = p->st[1] = p->st[2] = p->st[3] = 128; nav = 0;
        if (!live) { open = false; layer = false; opt = 0; down = 0; sup = r.menu; settle(); was = raw; dir = 0; return; }
        block &= raw; uint32_t press = raw & ~was & ~block; was = raw;
        // boton menu
        if (!r.menu) { if (layer && !used && !sup && t - down < TAP && !open) opt = t + PULSE; if (layer && used) { rstop = true; block |= raw; } layer = false; sup = false; }
        else if (!layer && !sup) { layer = true; used = false; down = t; if (open) { close(); sup = true; layer = false; } }
        if (layer && !open && !used && t - down >= HOLD) { open = true; sup = true; layer = false; opt = 0; dir = ~0u; settle(); press = 0; }
        if (open) {
            uint32_t d = four(lstop ? 0 : r.lx, lstop ? 0 : r.ly); if (!d) d = four(rstop ? 0 : r.rx, rstop ? 0 : r.ry);
            if (d != dir) { nav |= d; dir = d; rep = t + 450000; } else if (d && t >= rep) { nav |= d; rep = t + 160000; }
            if (press & (PB_CRO | PB_SQU)) nav |= NAV_OK; if (press & (PB_CIR | PB_TRI)) nav |= NAV_BACK;
            p->flags = enabled ? CAD_M_ON : 0; return;                                  // al juego, en reposo
        }
        if (!enabled) return;
        p->flags = CAD_M_ON; uint32_t b = raw & ~block; stick(lstop ? 0 : r.lx, lstop ? 0 : r.ly, p->st);
        if (layer) {
            uint32_t d = eight(r.rx, r.ry); if (d || (press & (PB_CRO | PB_CIR | PB_SQU))) used = true;
            b &= ~(uint32_t)(PB_CRO | PB_CIR | PB_SQU | PB_TRI);
            if (d & NAV_UP) b |= PB_UP; if (d & NAV_DOWN) b |= PB_DOWN; if (d & NAV_LEFT) b |= PB_LEFT; if (d & NAV_RIGHT) b |= PB_RIGHT;
            uint32_t k = raw & ~block & (PB_CRO | PB_CIR | PB_SQU);
            if (k) { b |= PB_TOUCH; p->flags |= CAD_M_TOUCH; p->tx = k & PB_CRO ? 960 : k & PB_SQU ? 480 : 1440; p->ty = 471; }
        } else stick(rstop ? 0 : r.rx, rstop ? 0 : r.ry, p->st + 2);
        if (opt) { if (t < opt) b |= PB_OPT; else opt = 0; }
        p->buttons = b; p->l2 = block & PB_L2 ? 0 : l2; p->r2 = block & PB_R2 ? 0 : r2;
    }
};
// v1.48: el juego ya tiene el visor pero aun no ensena VR (Ace Combat 7 pide un boton y elegir VR en su menu). La sala se ve, la TV tambien, y los mandos valen.
// Cuatro segundos de margen: Squadrons entra solo antes, y ahi no se nota nada. Tambien vale si el juego vuelve a su menu de la TV.
struct Before {
    static constexpr uint64_t WAIT = 4000000; uint64_t since = 0;
    bool step(bool ready, bool live, uint64_t t) { if (!ready || live) { since = 0; return false; } if (!since) since = t; return t > since && t - since >= WAIT; }
};
// Vibracion recibida de la PS4. El motor grande, a la mano izquierda, y el pequeno a la derecha, como en el DualShock.
// Fuerza que se pide al mando de la Quest: los valores bajos del juego en el DualShock se notan, en la Quest no.
static float vib_feel(float a) { return a <= 0 ? 0 : a >= 1 ? 1 : .3f + .7f * __builtin_sqrtf(a); }
struct Vib {
    uint32_t seq = 0; uint64_t at = 0; uint8_t v[2] = {}, top[2] = {}; uint32_t got = 0;      // top y got: para el registro
    bool put(const uint8_t *b, int32_t n, uint64_t t)
    {
        cad_vib_pkt p; if (n != (int32_t)sizeof p) return false; __builtin_memcpy(&p, b, sizeof p); if (p.magic != CAD_MAGIC_V || p.key != CAD_KEY) return false;
        if (at && t - at < 1000000 && (int32_t)(p.seq - seq) <= 0) return true;
        seq = p.seq; at = t; v[0] = p.big; v[1] = p.small_; got++; for (int i = 0; i < 2; i++) if (v[i] > top[i]) top[i] = v[i]; return true;
    }
    float amp(int hand, uint64_t t) const { return at && t - at < 300000 ? (float)v[hand] / 255.f : 0; }      // sin noticias en 0,3 s, se para
};
// Nuestro menu: lo que antes estaba en los botones. Sin dibujo; lo pinta pantallas.h.
enum { MN_BACK, MN_CENTER, MN_LEVEL, MN_SHARP, MN_SOUND, MN_PADS, MN_MOVE, MN_AREA, MN_REST, MN_TEST, MN_EXIT, MN_N };
struct Menu {
    int sel = 0; bool sure = false, yes = false, rest = true; int mins = 0; uint32_t want = 0; bool sharp = true; int sound = 0; bool pads = true, move = true, area = true;      // want 0: nitidez automatica; mins: minutos jugados, solo para ensenarlo; rest: recordar un descanso cada hora; sound 0 Quest y TV, 1 solo Quest, 2 solo TV; move: el desplazamiento de la cabeza llega al juego
    void start() { sel = 0; sure = yes = false; }
    int step(uint32_t nav)                   // -1: nada; si no, la accion que hay que hacer: MN_BACK, MN_CENTER, MN_TEST o MN_EXIT
    {
        // v1.37: salir tiene su propia pantalla, empieza en "No" y hay que mover y aceptar. Y la lista no da la vuelta: desde arriba no se cae en "Salir".
        if (sure) {
            if (nav & NAV_BACK) sure = false;
            else if (nav & NAV_OK) { sure = false; if (yes) { yes = false; return MN_EXIT; } }
            else if (nav) yes = !yes;
            return -1;
        }
        if (nav & NAV_BACK) return MN_BACK;
        if (nav & (NAV_UP | NAV_DOWN)) { sel += nav & NAV_UP ? -1 : 1; if (sel < 0) sel = 0; if (sel >= MN_N) sel = MN_N - 1;
            if (sel == MN_CENTER) sel = nav & NAV_UP ? MN_BACK : MN_LEVEL;      // v1.50: esa linea es solo un aviso; se centra con el boton Meta
            return -1; }
        int d = nav & NAV_LEFT ? -1 : nav & (NAV_RIGHT | NAV_OK) ? 1 : 0; if (!d) return -1;
        if (sel == MN_LEVEL) want = (uint32_t)((int)want + d + CAD_MENU + 1) % (CAD_MENU + 1);
        else if (sel == MN_SHARP) sharp = !sharp;
        else if (sel == MN_SOUND) sound = (sound + d + 3) % 3;
        else if (sel == MN_PADS) pads = !pads;
        else if (sel == MN_MOVE) move = !move;
        else if (sel == MN_AREA) area = !area;
        else if (sel == MN_REST) rest = !rest;
        else if (!(nav & NAV_OK)) return -1;
        else if (sel == MN_EXIT) { sure = true; yes = false; return -1; }
        else return sel;
        return -1;
    }
    int key() const { return sel | sure << 4 | sharp << 5 | sound << 6 | pads << 8 | (int)want << 9 | rest << 13 | yes << 14 | (mins & 4095) << 15 | area << 27 | move << 28; }
};
// Prueba de los mandos: que boton de la PS4 sale en cada paquete, y cuales han salido ya. Lee lo que se envia, no lo que se aprieta.
struct Tester {
    bool on = false; uint32_t now = 0, seen = 0, last = 0, drawn = ~0u; uint8_t st[4] = {128, 128, 128, 128}, l2 = 0, r2 = 0, side = 0; uint64_t at = 0;      // side: 1 izquierda, 2 centro, 3 derecha del panel
    static uint32_t q(uint8_t v) { return (uint32_t)(v + 16) >> 5; }        // al dibujo le bastan 9 pasos
    void put(const cad_pad_pkt &p)
    {
        uint32_t b = p.flags & CAD_M_ON ? p.buttons : 0, neu = b & ~now; now = b; seen |= b; if (neu) last = neu & (0u - neu); if (b & PB_TOUCH) { side = p.tx < 800 ? 1 : p.tx > 1100 ? 3 : 2; seen |= 1u << (24 + side); }
        for (int i = 0; i < 4; i++) st[i] = p.st[i]; l2 = p.l2; r2 = p.r2;
        if (Pad::len(st[0] - 128.f, st[1] - 128.f) > 90) seen |= 1u << 28; if (Pad::len(st[2] - 128.f, st[3] - 128.f) > 90) seen |= 1u << 29;
    }
    uint32_t key() const { uint32_t h = now * 31 + seen; h = h * 31 + last; for (uint8_t v : st) h = h * 31 + q(v); return (h * 31 + q(l2)) * 31 + q(r2) + side * 7919u; }
    bool due(uint64_t t) { uint32_t k = key(); if (k == drawn || t - at < 120000) return false; drawn = k; at = t; return true; }      // 8 dibujos por segundo como mucho
    int count() const { return __builtin_popcount(seen & CAD_M_BITS & ~(uint32_t)PB_TOUCH) + __builtin_popcount(seen >> 25 & 7) + __builtin_popcount(seen >> 28 & 3); }      // de 20
};
// v1.39: avisa si un mando deja de estar conectado en plena partida (sin pila, casi siempre). La Quest no deja leer la carga a las apps: solo se sabe cuando se va.
// Un aviso por perdida. Nada si se juega con el DualShock y los de la Quest se duermen: solo cuenta si se usaron en el ultimo minuto.
struct PadLost {
    static constexpr uint64_t WAIT = 1500000, RECENT = 60000000, BACK = 3000000;
    uint64_t gone[2] = {}, back[2] = {}, used = 0; bool seen[2] = {}, told[2] = {};
    int step(const bool *on, const PadRaw &r, uint64_t t, bool live)      // que avisar ahora: 0 nada, 1 izquierdo, 2 derecho, 3 los dos
    {
        if (r.a || r.b || r.x || r.y || r.ls || r.rs || r.menu || r.lt > .1f || r.rt > .1f || r.lg > .1f || r.rg > .1f || Pad::len(r.lx, r.ly) > .3f || Pad::len(r.rx, r.ry) > .3f) used = t;
        int say = 0; for (int i = 0; i < 2; i++) {
            if (on[i]) { gone[i] = 0; if (!back[i]) back[i] = t; if (t - back[i] >= BACK || !told[i]) { seen[i] = true; told[i] = false; } continue; }
            back[i] = 0; if (!gone[i]) gone[i] = t;
            if (seen[i] && !told[i] && t - gone[i] >= WAIT) { told[i] = true; if (live && used && t - used < RECENT) say |= 1 << i; }
        }
        return say;
    }
};
