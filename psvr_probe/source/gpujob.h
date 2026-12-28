// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// gpujob.h: el compresor ETC2 en la GPU de la PS4 (v1.32, T2o). Lo incluye hookslots.h.
//
// - Cola de computo PROPIA y memoria PROPIA. Ninguna orden lee ni escribe memoria del juego, y nada se mete en sus colas.
// - Una sola orden en vuelo. Si no termina en 20 ms, si sale mal o si algo no cuadra, no se envia ninguna mas en el intento.
// - Tamanos: 0 solo marcas; 1 una franja; 2 un cuarto de ojo; 3 el nivel K (720x720 puntos, algo mas por ir en filas enteras); 4 un ojo entero de 1152x1296.
// - Subida, en la entrada: 10 ordenes de cada tamano, cada una con su apunte en disco y su resultado comparado ENTERO con el de la CPU.
//   Si una sola orden pasa de 8 ms, se para del todo. No se sube si se preve que el tamano siguiente pasara de 8 ms.
// - Medida, en los tramos: una orden por fotograma (los dos ojos a 30 por segundo) y un apunte en disco por cada GJ_GROUP ordenes.
// - El nucleo (etc2_gcn.h) no tiene bucles, llamadas ni memoria auxiliar. Sin esperas dentro de la GPU, sin interrupciones.
// Formatos (una sola forma por orden):
//   RELEASE_MEM 0x49, 7 palabras: Mesa ac_cmdbuf_cp.c (ac_emit_cp_release_mem, gfx7 is_mec), Linux gfx_v7_0.c y cikd.h
//   NOP         0x10: shadPS4 pm4_cmds.h; AnyPS5 #31894 (medido con el anillo lleno de NOP)
//   sceGnmMapComputeQueue / DingDong: shadPS4 gnmdriver.cpp; valores y errores medidos en AnyPS5 #31894; uso real en Ghost VR system.c
#pragma once
#include "mosaico.h"
#include "etc2gpu.h"
#include "etc2_gcn.h"
#define GJ_RING_DW 8192u             // como inFAMOUS Second Son (AnyPS5 #18546)
#define GJ_SLOT_DW 128u              // cada envio ocupa un hueco entero: nunca se parte una orden al dar la vuelta
#define GJ_COPY    (1u << 20)
#define GJ_TW      1152u               // imagen propia: tamano, paso y mosaico de la de un ojo
#define GJ_TH      1296u
#define GJ_ETC     (GJ_TW / 4 * (GJ_TH / 4) * 8)
#define GJ_GUARD   0x10000u
#define GJ_RPTR    0x8000u
#define GJ_RECS    0x9000u
#define GJ_SRC     0x10000u
#define GJ_DST     (GJ_SRC + GJ_COPY + GJ_GUARD)
#define GJ_CODE    (GJ_DST + GJ_COPY + GJ_GUARD)     // el nucleo; 64 KB
#define GJ_TEX     (GJ_CODE + 0x10000u)
#define GJ_REF     (GJ_TEX + 0x5F0000u)               // lo que debe salir, calculado por la CPU
#define GJ_MEM     (GJ_REF + 0xC0000u)
#define GJ_LATE_US 20000ull
#define GJ_SLOW_US 8000ull
#define GJ_TOP     4u
#define GJ_RAMP    10u               // ordenes de cada tamano en la subida
#ifndef GJ_GROUP
#define GJ_GROUP   30u               // ordenes por apunte al medir; 1 = una a una
#endif
#define GJ_COST_US 8000              // si un tamano le cuesta mas al juego por fotograma, no se mide el siguiente
#define GJ_BUSY_ID 0x80d170ffu       // esa cola ya esta en uso (AnyPS5 #31894)
enum { GJ_OFF, GJ_READY, GJ_WAIT, GJ_DEAD = 4 };
enum { GJ_FINE, GJ_NOMEM, GJ_NOMAP, GJ_LATE, GJ_BAD, GJ_CLOCK, GJ_SLOW, GJ_GUARDS, GJ_NODISK };
static const uint8_t gj_rows[GJ_TOP + 1] = { 0, 3, 10, 15, 41 };           // filas de grupos: 32 puntos de alto cada una
static uint32_t gj_h(uint32_t lvl) { uint32_t h = gj_rows[lvl] * 32u; return h < GJ_TH ? h : GJ_TH; }
static uint32_t gj_size(uint32_t lvl) { return GJ_TW / 4 * (gj_h(lvl) / 4) * 8; }
typedef struct { volatile uint64_t t0, t1, label, pad[5]; } gj_rec;    // lo escribe la GPU
static uint64_t gj_mem;              // memoria propia, CPU y GPU, alineada a 16 KB
static volatile uint32_t gj_state, gj_lock_v, gj_why, gj_seq, gj_done_n[GJ_TOP + 1], gj_skip, gj_grp, gj_ramp, gj_ramp_end, gj_lim, gj_gated = 2, gj_wiped = 1;
static volatile uint64_t gj_sent;
static uint32_t gj_lvl, gj_top, gj_vqid, gj_pipe = 99, gj_queue, gj_avoid = 99, gj_final, gj_seen_max[GJ_TOP + 1], gj_maperr;
static uint64_t gj_ticks[GJ_TOP + 1], gj_tmax[GJ_TOP + 1], gj_late_at;
static bool gj_try(void) { return !__atomic_exchange_n(&gj_lock_v, 1, __ATOMIC_ACQUIRE); }
static void gj_free(void) { __atomic_store_n(&gj_lock_v, 0, __ATOMIC_RELEASE); }
static const char *gj_name(uint32_t w) { static const char *n[] = { "NINGUNO", "SIN_MEMORIA", "SIN_COLA", "ORDEN_TARDE", "RESULTADO_MAL", "RELOJ_MAL", "ORDEN_LENTA", "FUERA_DE_SITIO", "SIN_REGISTRO" }; return n[w < 9 ? w : 0]; }
static void gj_kill(uint32_t why)
{
    gj_why = why; __atomic_store_n(&gj_state, GJ_DEAD, __ATOMIC_SEQ_CST);
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "CARGA DETENIDA: "); tx_s(&x, gj_name(why)); tx_s(&x, " tamano="); tx_u(&x, gj_lvl); tx_s(&x, " orden="); tx_u(&x, gj_seq);
    tx_s(&x, ". No se envia ninguna mas\n"); hs.emit_now(x.b, x.n);
}
// --- diario (v1.31): ninguna orden sale hasta que su apunte esta en el disco, sincronizado. Si la consola se congela, la ultima linea dice cual era.
// Lo escribe un hilo propio: el del juego nunca espera al disco; si el apunte no ha llegado, ese fotograma se queda sin orden.
// Al subir, un apunte por orden. Al medir, uno por grupo, pedido con tiempo; en los tramos de comparacion se escribe el mismo numero de apuntes.
static int32_t (*gj_disk)(const char *b, uint32_t n);          // escribe y sincroniza; < 0 = error
static volatile uint32_t gj_full, gj_up;                        // ultima orden comparada ENTERA con la CPU; pide compararla para subir
static volatile uint32_t gj_need, gj_ok, gj_beat, gj_fin, gj_nodisk_n; static uint32_t gj_last_us, gj_dw_n, gj_dw_max; static uint64_t gj_dw_us;
// Apunte: primera orden, tamano y si vale para un grupo. gj_ok: el ultimo que ya esta en el disco.
static uint32_t gj_key(uint32_t seq, uint32_t lvl, uint32_t grp) { return seq << 4 | lvl << 1 | grp; }
static bool gj_allowed(uint32_t seq, uint32_t lvl, uint32_t grp)
{
    uint32_t k = __atomic_load_n(&gj_ok, __ATOMIC_ACQUIRE), lo = k >> 4;
    return k && (k & 15) == (lvl << 1 | grp) && (grp ? seq + GJ_GROUP >= lo && seq < lo + GJ_GROUP : seq == lo);
}
static void gj_ask(uint32_t seq, uint32_t lvl, uint32_t grp) { __atomic_store_n(&gj_need, gj_key(seq, lvl, grp), __ATOMIC_RELEASE); }
static bool gj_note(hs_txt *x)
{
    tx_c(x, '\n'); uint64_t t = hs.now_us(); if (!gj_disk || gj_disk(x->b, (uint32_t)x->n) < 0) return false;
    uint32_t us = (uint32_t)hs_since(hs.now_us(), t); gj_dw_n++; gj_dw_us += us; if (us > gj_dw_max) gj_dw_max = us;
    return true;
}
static uint32_t gj_log(void)                                   // una vuelta del hilo del diario; devuelve cuanto dormir
{
    static uint32_t beat, dead, said; hs_txt x; x.n = 0; uint32_t need = __atomic_load_n(&gj_need, __ATOMIC_ACQUIRE), b = gj_beat / GJ_GROUP, fin = __atomic_load_n(&gj_fin, __ATOMIC_ACQUIRE);
    if (dead || !gj_vqid) return 2000;
    bool stop = gj_state == GJ_DEAD, ask = need && need != gj_ok;
    if (!stop && !ask && b == beat && (gj_grp || fin == said)) return 300;
    tx_t(&x, hs.now_us());
    if (fin != said) { said = fin; tx_s(&x, "DESPUES orden="); tx_u(&x, fin); tx_s(&x, " BIEN us="); tx_u(&x, gj_last_us); tx_s(&x, " | "); }
    if (stop) { dead = 1; tx_s(&x, "PARADA: "); tx_s(&x, gj_name(gj_why)); tx_s(&x, " orden="); tx_u(&x, gj_seq); tx_s(&x, " tamano="); tx_u(&x, gj_lvl); tx_s(&x, ". No sale ninguna mas"); gj_note(&x); return 2000; }
    if (ask) {
        tx_s(&x, "ANTES orden="); tx_u(&x, need >> 4); if (need & 1) { tx_s(&x, " a "); tx_u(&x, (need >> 4) + GJ_GROUP - 1); } tx_s(&x, " tamano="); tx_u(&x, need >> 1 & 7);
        if (gj_note(&x)) __atomic_store_n(&gj_ok, need, __ATOMIC_RELEASE);
        else { while (!gj_try()) hs.sleep_us(50); if (gj_state != GJ_DEAD) gj_kill(GJ_NODISK); gj_free(); }
    } else { if (b != beat) tx_s(&x, "SIN ORDENES: tramo de comparacion"); if (!gj_note(&x)) { while (!gj_try()) hs.sleep_us(50); if (gj_state != GJ_DEAD) gj_kill(GJ_NODISK); gj_free(); } }
    beat = b; return 300;
}
// Franjas lisas, degradados y ruido: pasan por los tres modos del compresor.
static uint32_t gj_dot(uint32_t x, uint32_t y)
{
    uint32_t k = y >> 6 & 3, r = x * 255 / (GJ_TW - 1), g = y * 255 / (GJ_TH - 1), b = 255 - r, n = (x * 0x9E3779B1u ^ y * 0x85EBCA77u) * 0xC2B2AE3Du;
    if (k == 1) { r = (x >> 3) * 37 & 255; g = (y >> 2) * 11 & 255; b = (x ^ y) & 255; }
    if (k == 2) { r = n >> 24; g = n >> 16 & 255; b = n >> 8 & 255; }
    if (k == 3) { r = 40; g = x >> 5 & 1 ? 200 : 20; b = 90; }
    return r | g << 8 | b << 16 | 0xff000000u;
}
static __attribute__((unused)) void gj_prepare(void)         // antes de fingir: imagen, resultado esperado, vigilancia y destino
{
    uint64_t *d = (uint64_t *)(gj_mem + GJ_DST);
    for (uint32_t i = 0; i < GJ_COPY / 8; i++) d[i] = 0;
    for (uint32_t i = 0; i < GJ_GUARD / 8; i++) { d[-1 - (int)i] = 0xC0DEC0DEC0DEC0DEull; d[GJ_COPY / 8 + i] = 0xC0DEC0DEC0DEC0DEull; }
    for (uint32_t i = 0; i < sizeof etc2_gcn / 4; i++) ((uint32_t *)(gj_mem + GJ_CODE))[i] = etc2_gcn[i];
    uint8_t *t = (uint8_t *)(gj_mem + GJ_TEX); uint32_t *o = (uint32_t *)(gj_mem + GJ_REF);
    for (uint32_t y = 0; y < GJ_TH; y++) for (uint32_t x = 0; x < GJ_TW; x++) *(uint32_t *)(t + cad_at(x, y, GJ_TW)) = gj_dot(x, y);
    for (uint32_t y = 0; y < GJ_TH; y += 4) for (uint32_t x = 0; x < GJ_TW; x += 4, o += 2) {
        e2_v c[16]; for (uint32_t i = 0; i < 16; i++) { uint32_t p = gj_dot(x + (i >> 2), y + (i & 3)); c[i] = e2_mk((float)(p & 255), (float)(p >> 8 & 255), (float)(p >> 16 & 255)); }
        e2_block(c, o, o + 1);
    }
}
static uint64_t gj_want(uint32_t i) { return ((const uint64_t *)(gj_mem + GJ_REF))[i]; }
static bool gj_same(uint32_t lvl)
{
    const volatile uint64_t *d = (const volatile uint64_t *)(gj_mem + GJ_DST);
    for (uint32_t i = 0; i < gj_size(lvl) / 8; i++) if (d[i] != gj_want(i)) return false;
    return true;
}
static void gj_wipe(void) { volatile uint64_t *d = (volatile uint64_t *)(gj_mem + GJ_DST); for (uint32_t i = 0; i < GJ_ETC / 8; i++) d[i] = 0x5A5A5A5A5A5A5A5Aull; gj_wiped = 1; }    // asi la comparacion siguiente no puede aprobar restos de la anterior
static bool gj_guards(void)
{
    const volatile uint64_t *d = (const volatile uint64_t *)(gj_mem + GJ_DST);
    for (uint32_t i = 0; i < GJ_GUARD / 8; i++) if (d[-1 - (int)i] != 0xC0DEC0DEC0DEC0DEull || d[GJ_COPY / 8 + i] != 0xC0DEC0DEC0DEC0DEull) return false;
    return true;
}
static uint32_t gj_spot(uint32_t bytes, uint32_t j) { return (uint32_t)((uint64_t)(bytes / 8 - 1) * j / 15); }   // 16 puntos, primero y ultimo incluidos
static uint32_t *gj_eop(uint32_t *w, uint64_t at, uint32_t sel, uint64_t v, uint32_t what)
{
    *w++ = 0xC0054900u; *w++ = what;
    *w++ = sel << 29; *w++ = (uint32_t)at; *w++ = (uint32_t)(at >> 32); *w++ = (uint32_t)v; *w++ = (uint32_t)(v >> 32);
    return w;
}
#define GJ_EOP   0x00528u            // fin de tuberia, sin vaciar caches
#define GJ_EOPCS 0x30514u            // cuando acaban los hilos y lo escrito esta en memoria (Linux gfx_v7_0_ring_emit_fence_compute)
#define GJ_RSRC1 ((ETC2_GCN_VGPRS - 1) / 4 | (ETC2_GCN_SGPRS - 1) / 8 << 6 | 0xF0u << 12 | 1u << 21)
#define GJ_RSRC2 (16u << 1 | 1u << 7 | 1u << 8 | 1u << 11)       // 16 registros de usuario, grupo x e y, hilo x e y
static uint32_t *gj_reg(uint32_t *w, uint32_t reg, uint32_t n, const uint32_t *v) { *w++ = 0xC0007600u | n << 16; *w++ = reg; while (n--) *w++ = *v++; return w; }
static uint32_t *gj_etc(uint32_t *w, uint32_t lvl, bool first)                  // el compresor: registros, descriptor de la imagen y arranque
{
    uint64_t code = gj_mem + GJ_CODE, tex = gj_mem + GJ_TEX, out = gj_mem + GJ_DST;
    *w++ = 0xC0055800u; *w++ = first ? 0x28C00000u : 0x00400000u; *w++ = 0xffffffffu; *w++ = 0xffu; *w++ = 0; *w++ = 0; *w++ = 0xAu;      // la primera vez: codigo e imagen recien escritos por la CPU
    w = gj_reg(w, 0x215, 3, (const uint32_t[]){ 0x170u, 0xffffffffu, 0xffffffffu });       // valores de arranque de sceGnmDispatchInitDefaultHardwareState (shadPS4)
    w = gj_reg(w, 0x207, 3, (const uint32_t[]){ 8, 8, 1 }); w = gj_reg(w, 0x20c, 2, (const uint32_t[]){ (uint32_t)(code >> 8), (uint32_t)(code >> 40) }); w = gj_reg(w, 0x212, 2, (const uint32_t[]){ GJ_RSRC1, GJ_RSRC2 });
    w = gj_reg(w, 0x240, 16, (const uint32_t[]){ (uint32_t)(tex >> 8), (uint32_t)(tex >> 40) | 10u << 20, (GJ_TW - 1) | (GJ_TH - 1) << 14, 0x90A00FACu, (GJ_TW - 1) << 13, 0, 0, 0,      // como el de un ojo en T2l, con R en el primer byte
        0x92u, 0, 0, 0, (uint32_t)out, (uint32_t)(out >> 32), GJ_TW | GJ_TH << 16, 0 });        // lectura del punto mas cercano, sin salirse; salida; tamano
    *w++ = 0xC0031500u; *w++ = (GJ_TW / 4 + 7) / 8; *w++ = gj_rows[lvl]; *w++ = 1; *w++ = 0x45u; return w;
}
static uint32_t gj_build(uint32_t *b, uint32_t lvl, uint64_t rec, uint64_t seq)   // devuelve las palabras utiles
{
    uint32_t *w = gj_eop(b, rec, 3, 0, GJ_EOP), end = lvl ? GJ_EOPCS : GJ_EOP;
    if (lvl) w = gj_etc(w, lvl, !gj_done_n[1]);
    w = gj_eop(gj_eop(w, rec + 8, 3, 0, end), rec + 16, 2, seq, end);
    uint32_t used = (uint32_t)(w - b), left = GJ_SLOT_DW - used;
    *w++ = 0xC0001000u | (left - 2) << 16;
    for (uint32_t i = 1; i < left; i++) *w++ = 0;
    return used;
}
static void gj_send(uint64_t t, uint32_t lvl, uint32_t grp)
{
    uint32_t seq = gj_seq + 1, slot = gj_seq % (GJ_RING_DW / GJ_SLOT_DW), bytes = gj_size(lvl);
    gj_rec *r = (gj_rec *)(gj_mem + GJ_RECS) + seq % 64;
    r->t0 = r->t1 = r->label = 0;
    volatile uint64_t *d = (volatile uint64_t *)(gj_mem + GJ_DST);
    if (bytes) for (uint32_t j = 0; j < 16; j++) d[gj_spot(bytes, j)] = ~(uint64_t)seq;
    gj_build((uint32_t *)gj_mem + slot * GJ_SLOT_DW, lvl, (uint64_t)r, seq);
    gj_lvl = lvl; gj_seq = seq; gj_sent = t; gj_grp = grp; gj_wiped = 0; if (lvl > gj_top) gj_top = lvl;
    __atomic_store_n(&gj_state, GJ_WAIT, __ATOMIC_SEQ_CST);
    md_put(EV_JOB, lvl, seq);
    __asm__ volatile("mfence");
    hs_f[GN_FIRST + GN_DING].real(gj_vqid, (slot + 1) * GJ_SLOT_DW % GJ_RING_DW, 0, 0, 0, 0);
}
static void gj_poll(void)            // cualquier hilo; una vuelta corta
{
    uint32_t st = __atomic_load_n(&gj_state, __ATOMIC_ACQUIRE);
    if ((st != GJ_WAIT && !(st == GJ_DEAD && gj_why == GJ_LATE && !gj_late_at)) || !gj_try()) return;
    const gj_rec *r = (const gj_rec *)(gj_mem + GJ_RECS) + gj_seq % 64;
    bool end = r->label == gj_seq; uint64_t us = hs_since(hs.now_us(), gj_sent);   // primero la marca, despues la hora
    if (gj_state == GJ_DEAD) { if (end && !gj_late_at) gj_late_at = us ? us : 1; }
    else if (gj_state == GJ_WAIT && !end) { if (us > GJ_LATE_US) gj_kill(GJ_LATE); }
    else if (gj_state == GJ_WAIT) {
        uint64_t t0 = r->t0, t1 = r->t1; uint32_t bytes = gj_size(gj_lvl), bad = 0;
        if (bytes) for (uint32_t j = 0; j < 16; j++) bad += *(volatile uint64_t *)(gj_mem + GJ_DST + 8ull * gj_spot(bytes, j)) != gj_want(gj_spot(bytes, j));
        if (bad) gj_kill(GJ_BAD);
        else if (!t0 || t1 < t0 || t1 - t0 > 0xffffffffull) gj_kill(GJ_CLOCK);
        else {
            uint64_t k = t1 - t0;
            gj_done_n[gj_lvl]++; gj_ticks[gj_lvl] += k; if (k > gj_tmax[gj_lvl]) gj_tmax[gj_lvl] = k;
            if (us > gj_seen_max[gj_lvl]) gj_seen_max[gj_lvl] = (uint32_t)us;
            md_put(EV_JOBC, (uint32_t)(t0 >> 32), (uint32_t)t0); md_put(EV_JOBT, gj_lvl, (uint32_t)k);
            gj_last_us = (uint32_t)us; __atomic_store_n(&gj_fin, gj_seq, __ATOMIC_RELEASE);
            if (us > GJ_SLOW_US) gj_kill(GJ_SLOW);               // una sola basta: se para ahi, tambien midiendo
            else __atomic_store_n(&gj_state, GJ_READY, __ATOMIC_SEQ_CST);
        }
    }
    gj_free();
}
static void gj_say(const char *a, uint32_t lvl, const char *b, int64_t v)
{
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, a); tx_u(&x, lvl); tx_s(&x, b); if (v < 0) tx_c(&x, '-'); tx_u(&x, (uint64_t)(v < 0 ? -v : v)); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
// Subida: el tamano gj_ramp ha terminado sus ordenes y todas coinciden con la CPU. El reloj de la GPU va a 100 MHz (T2n).
static void gj_rise(void)
{
    uint32_t l = gj_ramp;
    gj_lim = l; if (l == GJ_TOP) { gj_ramp_end = 1; gj_say("SUBIDA: completa hasta el tamano ", l, " peor_us=", gj_seen_max[l]); return; }
    uint64_t next = l ? gj_tmax[l] / 100 * gj_rows[l + 1] / gj_rows[l] : 0;
    if (next > GJ_SLOW_US) { gj_ramp_end = 1; gj_say("SUBIDA: fin; NO se prueba el tamano ", l + 1, " previsto_us=", (int64_t)next); return; }
    gj_say("SUBIDA: pasa al tamano ", l + 1, " previsto_us=", (int64_t)next); gj_ramp = l + 1;
}
// Medida: antes del primer tramo con carga de cada tamano se mira lo que costo el anterior.
static bool gj_gate(uint32_t lvl)
{
    if (lvl > gj_lim) return false;
    if (lvl <= gj_gated) return true;
    if (gj_full != gj_seq) { gj_up = 1; return false; }
    uint64_t us[2] = { 0, 0 }, n[2] = { 0, 0 };
    for (int i = 0; i < MD_N; i++) if (md_plan[i].level == lvl - 1) { int on = md_plan[i].load != 0; us[on] += md_st[i].us; n[on] += md_st[i].n; }
    int64_t diff = n[0] && n[1] ? (int64_t)(us[1] / n[1]) - (int64_t)(us[0] / n[0]) : 0;
    if (diff > GJ_COST_US) { gj_lim = lvl - 1; gj_say("MEDIDA: NO se mide el tamano ", lvl, " coste_us_del_anterior=", diff); return false; }
    gj_gated = lvl; gj_say("MEDIDA: empieza el tamano ", lvl, " coste_us_del_anterior=", diff); return true;
}
// Hilo del juego, al entregar cada fotograma: su dibujo ya ha terminado.
static void gj_frame(uint64_t t)
{
    if (!gj_vqid || gj_state == GJ_DEAD || !hs_faking() || !vr_real_first) return;
    gj_poll();
    int k = md_where(hs_since(t, vr_real_first)); uint32_t lvl, grp = k < MD_N;
    if (k == MD_IN_LEAD) {
        if (gj_ramp_end || gj_state != GJ_READY) return;
        if (gj_full != gj_seq) { gj_up = 1; return; }                          // cada orden se compara entera antes de la siguiente
        if (gj_done_n[gj_ramp] >= GJ_RAMP) { gj_rise(); if (gj_ramp_end) return; }
        lvl = gj_ramp;
    } else if (!grp) return;
    else {
        lvl = md_plan[k].load;
        if (!lvl || !gj_gate(lvl)) { gj_beat++; return; }
    }
    if (gj_state != GJ_READY || !gj_try()) { gj_skip++; return; }
    if (gj_state == GJ_READY) {
        uint32_t s = gj_seq + 1;
        if (gj_allowed(s, lvl, grp)) { gj_send(hs.now_us(), lvl, grp); if (grp && !gj_allowed(s + (GJ_GROUP + 2) / 3, lvl, grp)) gj_ask((gj_ok >> 4) + GJ_GROUP, lvl, grp); }
        else { gj_ask(s, lvl, grp); gj_nodisk_n++; }
    }
    gj_free();
}
// Hilo de observacion: abre la cola con la VR ya en marcha, compara copias enteras y cierra la cuenta.
static void gj_tick(uint64_t t)
{
    static uint32_t tried;
    if (gj_mem && !tried && hs_faking() && vr_real_first && hs_since(t, vr_real_first) > 1000000) {
        tried = 1;
        hs_fn map = hs_f[GN_FIRST + GN_MAP].real; uint32_t busy = 1u << 1; int left = 3;     // tuberia 1: la del juego en T2m
        for (uint32_t i = 0; i < 64; i++) if (gn_queues >> i & 1 && i) busy |= 1u << ((i - 1) / 8);
        if (gj_avoid < 7) busy |= 1u << gj_avoid;
        if (map && hs_f[GN_FIRST + GN_DING].real) for (int p = 6; p >= 0 && left; p--) {
            if (busy >> p & 1) continue;
            left--;
            { hs_txt y; y.n = 0; tx_t(&y, hs.now_us()); tx_s(&y, "ANTES de abrir la cola propia, tuberia="); tx_u(&y, (uint64_t)p); if (!gj_note(&y)) { gj_kill(GJ_NODISK); break; } }
            uint64_t r = map((uint64_t)p, 7, gj_mem, GJ_RING_DW, gj_mem + GJ_RPTR, 0); gj_maperr = (uint32_t)r;
            if ((uint32_t)r == (uint32_t)p * 8 + 8) { gj_pipe = (uint32_t)p; gj_queue = 7; gj_vqid = (uint32_t)r; break; }
            if ((uint32_t)r != GJ_BUSY_ID) break;
        }
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "COLA PROPIA: tuberia="); tx_u(&x, gj_pipe); tx_s(&x, " cola="); tx_u(&x, gj_queue); tx_s(&x, " respuesta="); tx_x(&x, gj_maperr);
        tx_s(&x, " evitada_de_la_reproyeccion="); tx_u(&x, gj_avoid); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        if (gj_state == GJ_DEAD) { } else if (gj_vqid) __atomic_store_n(&gj_state, GJ_READY, __ATOMIC_SEQ_CST); else gj_kill(GJ_NOMAP);
    }
    if (gj_state == GJ_READY && gj_seq && gj_full != gj_seq && hs_faking()) {
        int k = md_where(hs_since(t, vr_real_first));
        if ((gj_up || (k >= 0 && k < MD_N && !md_plan[k].load)) && gj_try()) {
            if (gj_state == GJ_READY) { if (gj_same(gj_lvl)) { if (!gj_grp) gj_wipe(); gj_full = gj_seq; gj_up = 0; } else gj_kill(GJ_BAD); }
            gj_free();
        }
    }
    if (!hs_faking() && hs_fake_ever && gj_vqid && !gj_final && gj_state != GJ_WAIT) {
        gj_final = 1;
        if (!gj_guards()) { gj_final = 2; if (gj_state != GJ_DEAD) gj_kill(GJ_GUARDS); }
        else if (gj_state != GJ_DEAD && !gj_wiped && !gj_same(gj_lvl)) { gj_final = 2; gj_kill(GJ_BAD); }
    }
}
static void gj_summary(void)
{
    mw_s("    carga: motivo_de_parada="); mw_s(gj_name(gj_why)); mw_s(" tamano_maximo="); mw_u(gj_top); mw_s(" aprobado_hasta="); mw_u(gj_lim); mw_s(" ordenes_por_apunte="); mw_u(GJ_GROUP); mw_s(" enviadas="); mw_u(gj_seq); mw_s(" saltadas="); mw_u(gj_skip);
    mw_s(" tuberia="); mw_u(gj_pipe); mw_s(" cola="); mw_u(gj_queue); mw_s(" lectura="); mw_u(gj_vqid ? *(volatile uint32_t *)(gj_mem + GJ_RPTR) : 0); mw_s(" comprobacion_final="); mw_s(gj_final == 1 ? "BIEN" : gj_final ? "MAL" : "NO");
    if (gj_why == GJ_LATE) { mw_s(" llego_a_us="); mw_u(gj_late_at); } mw_c('\n');
    mw_s("    diario: apuntes="); mw_u(gj_dw_n); mw_s(" media_us="); mw_u(gj_dw_n ? gj_dw_us / gj_dw_n : 0); mw_s(" peor_us="); mw_u(gj_dw_max); mw_s(" fotogramas_sin_orden_por_el_disco="); mw_u(gj_nodisk_n); mw_c('\n');
    for (uint32_t i = 0; i <= GJ_TOP; i++) if (gj_done_n[i]) {
        mw_s("    carga_tamano_"); mw_u(i); mw_s(": alto="); mw_u(gj_h(i)); mw_s(" terminadas="); mw_u(gj_done_n[i]); mw_s(" ciclos_gpu_media="); mw_u(gj_ticks[i] / gj_done_n[i]); mw_s(" ciclos_gpu_peor="); mw_u(gj_tmax[i]); mw_s(" visto_peor_us="); mw_u(gj_seen_max[i]); mw_c('\n');
    }
}
