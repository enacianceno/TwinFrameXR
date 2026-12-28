// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// mando_ps4.h: los mandos de la Quest como mando normal de la PS4 (v1.33). Lo incluye hookslots.h con CADENA.
//
// - El juego pregunta por el DualShock con scePadRead o ReadState. La real contesta siempre primero; despues se SUMA lo que mande la Quest:
//   botones de los dos, y en cada joystick y gatillo gana el que este mas movido. El DualShock sigue funcionando igual.
// - Solo con la VR en marcha, y solo si la Quest ha mandado algo en los ultimos 150 ms: si se corta la red, no queda nada apretado.
// - No se inventa un mando: hace falta el DualShock encendido y conectado. Sin el no se toca nada.
// - La vibracion que pide el juego llega al DualShock como siempre y una copia va a la Quest.
// Datos: OpenOrbis _types/pad.h. El juego no ve archivos ni ajustes cambiados.
#pragma once
#define PM_FIRST 114
#define PM_N     4
enum { PM_OPEN, PM_READ, PM_STATE, PM_VIB };
#define PM_STALE 150000u
typedef struct { uint32_t buttons; uint8_t st[4], l2, r2; uint16_t p0; float motion[10]; uint8_t fingers, p1[7]; struct { uint16_t x, y; uint8_t id, p[3]; } touch[2]; uint8_t connected, p2[3]; uint64_t t; uint8_t ext[16], count, rest[15]; } pm_data;
_Static_assert(sizeof(pm_data) == 120 && __builtin_offsetof(pm_data, touch) == 60 && __builtin_offsetof(pm_data, connected) == 76 && __builtin_offsetof(pm_data, t) == 80, "OrbisPadData");
static cad_pad_pkt pm_s; static volatile uint32_t pm_lk, pm_seq, pm_rx, pm_old, pm_merged, pm_vibs, pm_vsent; static volatile uint64_t pm_at; static volatile int32_t pm_h; static int32_t pm_not[4]; static volatile uint32_t pm_vib;      // pm_vib: grande | pequeno << 8 | cambios << 16
static bool pm_take(const cad_pad_pkt *p, uint32_t ip, uint64_t t)       // hilo de red
{
    if (p->magic != CAD_MAGIC_M || p->key != CAD_KEY || ip != cad_ip || !cad_alive(t)) { cad_rx_bad++; return false; }
    if (pm_at && hs_since(t, pm_at) < 1000000 && (int32_t)(p->seq - pm_seq) <= 0) { pm_old++; return false; }
    __atomic_add_fetch(&pm_lk, 1, __ATOMIC_SEQ_CST); pm_s = *p; __atomic_add_fetch(&pm_lk, 1, __ATOMIC_SEQ_CST);
#ifdef FARPOINT
    hd_l2 = p->flags & CAD_M_ON ? p->l2 : 0; __atomic_store_n(&hd_l2t, t, __ATOMIC_RELEASE);
    { static bool on; const bool n = (p->flags & CAD_M_ON) && p->r2 > (on ? 60 : 120); if (n && !on) hd_r2q++; on = n; }
    if ((p->flags & CAD_M_ON) && hd_used(p->buttons, p->st, p->l2, p->r2)) hd_touch(&hd_quest, t);
#endif
    pm_seq = p->seq; pm_rx++; __atomic_store_n(&pm_at, t, __ATOMIC_RELEASE); return true;
}
static bool pm_get(cad_pad_pkt *o)
{
    uint64_t t = hs.now_us(), at = __atomic_load_n(&pm_at, __ATOMIC_ACQUIRE);
    if (!hs_faking() || !at || hs_since(t, at) > PM_STALE || !cad_alive(t)) return false;
    for (int i = 0; i < 100; i++) {
        uint32_t a = __atomic_load_n(&pm_lk, __ATOMIC_SEQ_CST); if (a & 1) continue;
        *o = pm_s; __atomic_thread_fence(__ATOMIC_SEQ_CST);
        if (a == __atomic_load_n(&pm_lk, __ATOMIC_SEQ_CST)) return o->flags & CAD_M_ON;
    }
    return false;
}
static bool pm_mine(int32_t h)       // un solo mando: el normal que abra el juego o, si ya estaba abierto, el primero conectado que lea
{
    if (pm_h) return h == pm_h;
    for (int i = 0; i < 4; i++) if (pm_not[i] == h) return false;
    pm_h = h; hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "MANDO: se suma la Quest al mando ya abierto "); tx_x(&x, (uint32_t)h); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); return true;
}
static uint32_t pm_far(const uint8_t *s) { int a = s[0] - 128, b = s[1] - 128; return (uint32_t)(a * a + b * b); }
static void pm_sum(pm_data *d, const cad_pad_pkt *p)
{
    if (d->buttons >> 31) return;                 // manda el menu de la PS4: no se le suma nada
    d->buttons |= p->buttons & CAD_M_BITS;
    for (int i = 0; i < 4; i += 2) if (pm_far(p->st + i) > pm_far(d->st + i)) { d->st[i] = p->st[i]; d->st[i + 1] = p->st[i + 1]; }
    if (p->l2 > d->l2) d->l2 = p->l2;
    if (p->r2 > d->r2) d->r2 = p->r2;
    if ((p->flags & CAD_M_TOUCH) && !d->fingers) { d->fingers = 1; d->touch[0].x = p->tx < 1920 ? p->tx : 1919; d->touch[0].y = p->ty < 942 ? p->ty : 941; d->touch[0].id = 100; }
}
// v1.37: con el menu de la PS4 abierto (boton PS), el sistema marca el bit 31 de los botones. Sirve para saber que un cierre fue normal (seguro.h). Solo se lee.
static volatile uint32_t pm_ps, pm_psn;
static void pm_watch(int32_t h, uint64_t data, uint32_t n)
{
    const pm_data *d = (const pm_data *)data; if (!d || !n || n > 64 || (pm_h && h != pm_h)) return;
#ifdef FARPOINT
    { static bool on; const bool w = d[n - 1].connected && d[n - 1].r2 > (on ? 60 : 120); if (w && !on) hd_r2d++; on = w; }
    if (d[n - 1].connected && hd_used(d[n - 1].buttons, d[n - 1].st, d[n - 1].l2, d[n - 1].r2)) hd_touch(&hd_ds, hs.now_us());      // datos reales, antes de sumar la Quest
#endif
    uint32_t v = d[n - 1].buttons >> 31; if (v != pm_ps) { __atomic_store_n(&pm_ps, v, __ATOMIC_RELEASE); pm_psn += v; }
}
static void pm_mix(int32_t h, uint64_t data, uint32_t n)
{
    cad_pad_pkt p; pm_data *d = (pm_data *)data; if (!d || !n || n > 64 || !pm_get(&p)) return;
    bool any = false; for (uint32_t i = 0; i < n; i++) any |= d[i].connected != 0;
    if (!any || !pm_mine(h)) return;
    for (uint32_t i = 0; i < n; i++) if (d[i].connected) pm_sum(&d[i], &p);
    pm_merged++;
}
static void pm_send(void)            // hilo de red: la vibracion, al cambiar (3 copias) y cada 100 ms mientras dure
{
    static uint32_t last, left, seq; static uint64_t at; uint32_t v = __atomic_load_n(&pm_vib, __ATOMIC_ACQUIRE); uint64_t t = hs.now_us();
    if (!cad.send || !hs_faking() || !cad_alive(t)) { last = v; left = 0; return; }
    if (v != last) { last = v; left = 3; } else if (!left && !((v & 0xffff) && hs_since(t, at) > 100000)) return; else if (left && hs_since(t, at) < 5000) return;
    cad_vib_pkt o = { CAD_MAGIC_V, ++seq, CAD_KEY, (uint8_t)v, (uint8_t)(v >> 8), { 0 } }; at = t; if (left) left--;
    if (cad.send(&o, sizeof o, cad_ip, cad_portn) >= 0) pm_vsent++;
}
#define PM_IN(k) __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); __atomic_add_fetch(&hs_f[PM_FIRST + (k)].calls, 1, __ATOMIC_RELAXED); hs_fn real = hs_f[PM_FIRST + (k)].real; uint64_t r = real(a1, a2, a3, a4, a5, a6)
#define PM_END __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r
static __attribute__((noinline)) uint64_t pm_hook_open(HS_ARGS)       // (usuario, tipo, indice, parametros)
{
    PM_IN(PM_OPEN); int32_t h = (int32_t)r;
    if (h > 0) { if ((uint32_t)a2 == 0) pm_h = h; else { static uint32_t k; pm_not[__atomic_fetch_add(&k, 1, __ATOMIC_RELAXED) & 3] = h; if (pm_h == h) pm_h = 0; } }
#ifdef FARPOINT
    if (__atomic_load_n(&hs_f[PM_FIRST + PM_OPEN].calls, __ATOMIC_RELAXED) > 12) { PM_END; }      // busca el mando Aim en cada imagen: sin esto, 30 lineas por segundo al disco
#endif
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "MANDO abierto: tipo="); tx_u(&x, (uint32_t)a2); tx_s(&x, " -> "); tx_x(&x, (uint32_t)r); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    PM_END;
}
static __attribute__((noinline)) uint64_t pm_hook_read(HS_ARGS) { PM_IN(PM_READ); if ((int32_t)r > 0) pm_watch((int32_t)a1, a2, (uint32_t)r); if ((int32_t)r > 0) pm_mix((int32_t)a1, a2, (uint32_t)r); PM_END; }        // (mando, datos, cuantos) -> leidos
static __attribute__((noinline)) uint64_t pm_hook_state(HS_ARGS) { PM_IN(PM_STATE); if ((int32_t)r == 0) pm_watch((int32_t)a1, a2, 1); if ((int32_t)r == 0) pm_mix((int32_t)a1, a2, 1); PM_END; }               // (mando, datos) -> 0
static __attribute__((noinline)) uint64_t pm_hook_vib(HS_ARGS)        // (mando, { grande, pequeno })
{
    uint32_t v = a2 && vr_can(a2, 2, VR_RD, NULL) ? *(const uint8_t *)a2 | (uint32_t)((const uint8_t *)a2)[1] << 8 : ~0u;
#ifdef FARPOINT      // T6a: vibraban los dos a la vez. Vibra solo el que se usa; el juego manda la vibracion en cada imagen, asi que el cambio se nota enseguida
    static const uint8_t none[8]; cad_pad_pkt pk; bool mine = v != ~0u && pm_h && (int32_t)a1 == pm_h && hd_mine() && pm_get(&pk); if (mine) a2 = (uint64_t)none; else if (v != ~0u && hd_ds) v = 0;
#endif
    PM_IN(PM_VIB); if (v != ~0u && (!pm_h || (int32_t)a1 == pm_h) && v != (pm_vib & 0xffff)) { pm_vibs++; __atomic_store_n(&pm_vib, v | (pm_vibs & 0xffff) << 16, __ATOMIC_RELEASE); }
    PM_END;
}
#define PM_HOOKS , pm_hook_open, pm_hook_read, pm_hook_state, pm_hook_vib
static void pm_summary(void)
{
    mw_s("    menu_de_la_PS4_abierto="); mw_u(pm_psn); mw_c('\n'); mw_s("    mando: id="); mw_x((uint32_t)pm_h); mw_s(" recibidos="); mw_u(pm_rx); mw_s(" viejos="); mw_u(pm_old); mw_s(" sumados="); mw_u(pm_merged); mw_s(" lecturas="); mw_u(hs_f[PM_FIRST + PM_READ].calls); mw_c('/'); mw_u(hs_f[PM_FIRST + PM_STATE].calls); mw_s(" vibraciones="); mw_u(pm_vibs); mw_s(" enviadas="); mw_u(pm_vsent); mw_c('\n');
}
