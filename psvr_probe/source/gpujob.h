// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// gpujob.h: primera carga propia en la GPU (v1.25; con el compresor ETC2 desde la v1.29, T2n). Lo incluye hookslots.h.
//
// - Cola de computo PROPIA y memoria PROPIA. Ninguna orden lee ni escribe memoria del juego, y nada se mete en sus colas.
// - Una sola orden en vuelo. Si no termina en 20 ms, si copia mal o si algo no cuadra, no se envia ninguna mas en el intento.
// - Escalones: 0 solo marcas; 1 copia 64 KB; 2 copia 1 MB; 3 comprime en ETC2 una imagen propia de 1152x1296, del mismo formato que la de un ojo. Se sube solo si el anterior acabo bien.
// - El nucleo del escalon 3 (etc2_gcn.h) no tiene bucles, llamadas ni memoria auxiliar. Su resultado se compara bit a bit con el de la CPU.
// - Sin esperas dentro de la GPU, sin interrupciones. Los escalones 0 a 2 no vacian caches; el 3 la vacia una vez por orden, como hace Linux en cada marca de computo.
// Formatos (una sola forma por orden):
//   RELEASE_MEM 0x49, 7 palabras: Mesa ac_cmdbuf_cp.c (ac_emit_cp_release_mem, gfx7 is_mec), Linux gfx_v7_0.c y cikd.h
//   DMA_DATA    0x50, 7 palabras: Linux cikd.h; Mesa radv_cp_dma.c (en computo no lleva CP_SYNC); destino MC, no L2 (aviso de Mesa para gfx7)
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
#define GJ_MARKS   30u               // envios del escalon 0
#define GJ_BUSY_ID 0x80d170ffu       // esa cola ya esta en uso (AnyPS5 #31894)
enum { GJ_OFF, GJ_READY, GJ_WAIT, GJ_CHECK, GJ_DEAD };
enum { GJ_FINE, GJ_NOMEM, GJ_NOMAP, GJ_LATE, GJ_BAD, GJ_CLOCK, GJ_SLOW, GJ_GUARDS };
static const uint32_t gj_bytes[4] = { 0, 64u << 10, 1u << 20, GJ_ETC };
typedef struct { volatile uint64_t t0, t1, label, pad[5]; } gj_rec;    // lo escribe la GPU
static uint64_t gj_mem;              // memoria propia, CPU y GPU, alineada a 16 KB
static volatile uint32_t gj_state, gj_lock_v, gj_why, gj_seq, gj_done_n[4], gj_skip, gj_hold, gj_slow_n;
static volatile uint64_t gj_sent;
static uint32_t gj_lvl, gj_top, gj_vqid, gj_pipe = 99, gj_queue, gj_avoid = 99, gj_final, gj_seen_max[4], gj_maperr;
static uint64_t gj_ticks[4], gj_tmax[4], gj_late_at;
static uint64_t gj_src(uint32_t i) { return ((uint64_t)i + 1) * 0x9E3779B97F4A7C15ull; }
static bool gj_try(void) { return !__atomic_exchange_n(&gj_lock_v, 1, __ATOMIC_ACQUIRE); }
static void gj_free(void) { __atomic_store_n(&gj_lock_v, 0, __ATOMIC_RELEASE); }
static const char *gj_name(uint32_t w) { static const char *n[] = { "NINGUNO", "SIN_MEMORIA", "SIN_COLA", "ORDEN_TARDE", "COPIA_MAL", "RELOJ_MAL", "ORDEN_LENTA", "FUERA_DE_SITIO" }; return n[w < 8 ? w : 0]; }
static void gj_kill(uint32_t why)
{
    gj_why = why; __atomic_store_n(&gj_state, GJ_DEAD, __ATOMIC_SEQ_CST);
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "CARGA DETENIDA: "); tx_s(&x, gj_name(why)); tx_s(&x, " escalon="); tx_u(&x, gj_lvl); tx_s(&x, " orden="); tx_u(&x, gj_seq);
    tx_s(&x, ". No se envia ninguna mas\n"); hs.emit_now(x.b, x.n);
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
static __attribute__((unused)) void gj_prepare(void)         // antes de fingir: origen, vigilancia y destino
{
    uint64_t *s = (uint64_t *)(gj_mem + GJ_SRC), *d = (uint64_t *)(gj_mem + GJ_DST);
    for (uint32_t i = 0; i < GJ_COPY / 8; i++) { s[i] = gj_src(i); d[i] = 0; }
    for (uint32_t i = 0; i < GJ_GUARD / 8; i++) { d[-1 - (int)i] = 0xC0DEC0DEC0DEC0DEull; d[GJ_COPY / 8 + i] = 0xC0DEC0DEC0DEC0DEull; }
    for (uint32_t i = 0; i < sizeof etc2_gcn / 4; i++) ((uint32_t *)(gj_mem + GJ_CODE))[i] = etc2_gcn[i];
    uint8_t *t = (uint8_t *)(gj_mem + GJ_TEX); uint32_t *o = (uint32_t *)(gj_mem + GJ_REF);
    for (uint32_t y = 0; y < GJ_TH; y++) for (uint32_t x = 0; x < GJ_TW; x++) *(uint32_t *)(t + cad_at(x, y, GJ_TW)) = gj_dot(x, y);
    for (uint32_t y = 0; y < GJ_TH; y += 4) for (uint32_t x = 0; x < GJ_TW; x += 4, o += 2) {
        e2_v c[16]; for (uint32_t i = 0; i < 16; i++) { uint32_t p = gj_dot(x + (i >> 2), y + (i & 3)); c[i] = e2_mk((float)(p & 255), (float)(p >> 8 & 255), (float)(p >> 16 & 255)); }
        e2_block(c, o, o + 1);
    }
}
static uint64_t gj_want(uint32_t lvl, uint32_t i) { return lvl == 3 ? ((const uint64_t *)(gj_mem + GJ_REF))[i] : gj_src(i); }
static bool gj_same(uint32_t lvl)
{
    uint32_t bytes = gj_bytes[lvl];
    const volatile uint64_t *d = (const volatile uint64_t *)(gj_mem + GJ_DST), *s = (const volatile uint64_t *)(gj_mem + GJ_SRC);
    for (uint32_t i = 0; i < bytes / 8; i++) if (d[i] != gj_want(lvl, i) || (lvl < 3 && s[i] != gj_src(i))) return false;
    return true;
}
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
static uint32_t *gj_etc(uint32_t *w, bool first)                  // el compresor: registros, descriptor de la imagen y arranque
{
    uint64_t code = gj_mem + GJ_CODE, tex = gj_mem + GJ_TEX, out = gj_mem + GJ_DST;
    *w++ = 0xC0055800u; *w++ = first ? 0x28C00000u : 0x00400000u; *w++ = 0xffffffffu; *w++ = 0xffu; *w++ = 0; *w++ = 0; *w++ = 0xAu;      // la primera vez: codigo e imagen recien escritos por la CPU
    w = gj_reg(w, 0x215, 3, (const uint32_t[]){ 0x170u, 0xffffffffu, 0xffffffffu });       // valores de arranque de sceGnmDispatchInitDefaultHardwareState (shadPS4)
    w = gj_reg(w, 0x207, 3, (const uint32_t[]){ 8, 8, 1 }); w = gj_reg(w, 0x20c, 2, (const uint32_t[]){ (uint32_t)(code >> 8), (uint32_t)(code >> 40) }); w = gj_reg(w, 0x212, 2, (const uint32_t[]){ GJ_RSRC1, GJ_RSRC2 });
    w = gj_reg(w, 0x240, 16, (const uint32_t[]){ (uint32_t)(tex >> 8), (uint32_t)(tex >> 40) | 10u << 20, (GJ_TW - 1) | (GJ_TH - 1) << 14, 0x90A00FACu, (GJ_TW - 1) << 13, 0, 0, 0,      // como el de un ojo en T2l, con R en el primer byte
        0x92u, 0, 0, 0, (uint32_t)out, (uint32_t)(out >> 32), GJ_TW | GJ_TH << 16, 0 });        // lectura del punto mas cercano, sin salirse; salida; tamano
    *w++ = 0xC0031500u; *w++ = (GJ_TW / 4 + 7) / 8; *w++ = (GJ_TH / 4 + 7) / 8; *w++ = 1; *w++ = 0x45u; return w;
}
static uint32_t gj_build(uint32_t *b, uint32_t lvl, uint64_t rec, uint64_t seq)   // devuelve las palabras utiles
{
    uint32_t *w = gj_eop(b, rec, 3, 0, GJ_EOP), bytes = lvl < 3 ? gj_bytes[lvl] : 0, end = lvl < 3 ? GJ_EOP : GJ_EOPCS;
    if (lvl == 3) w = gj_etc(w, !gj_done_n[3]);
    for (uint32_t o = 0; o < bytes; ) {
        uint32_t n = bytes - o < 1u << 20 ? bytes - o : 1u << 20;                    // tope de la orden: algo menos de 2 MB
        uint64_t s = gj_mem + GJ_SRC + o, d = gj_mem + GJ_DST + o;
        *w++ = 0xC0055000u; *w++ = 0; *w++ = (uint32_t)s; *w++ = (uint32_t)(s >> 32); *w++ = (uint32_t)d; *w++ = (uint32_t)(d >> 32); *w++ = n;
        o += n;
    }
    w = gj_eop(gj_eop(w, rec + 8, 3, 0, end), rec + 16, 2, seq, end);
    uint32_t used = (uint32_t)(w - b), left = GJ_SLOT_DW - used;
    *w++ = 0xC0001000u | (left - 2) << 16;
    for (uint32_t i = 1; i < left; i++) *w++ = 0;
    return used;
}
static void gj_send(uint64_t t, uint32_t lvl)
{
    uint32_t seq = gj_seq + 1, slot = gj_seq % (GJ_RING_DW / GJ_SLOT_DW), bytes = gj_bytes[lvl];
    gj_rec *r = (gj_rec *)(gj_mem + GJ_RECS) + seq % 64;
    r->t0 = r->t1 = r->label = 0;
    volatile uint64_t *d = (volatile uint64_t *)(gj_mem + GJ_DST);
    if (bytes) for (uint32_t j = 0; j < 16; j++) d[gj_spot(bytes, j)] = ~(uint64_t)seq;
    gj_build((uint32_t *)gj_mem + slot * GJ_SLOT_DW, lvl, (uint64_t)r, seq);
    gj_lvl = lvl; gj_seq = seq; gj_sent = t;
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
        uint64_t t0 = r->t0, t1 = r->t1; uint32_t bytes = gj_bytes[gj_lvl], bad = 0;
        if (bytes) for (uint32_t j = 0; j < 16; j++) bad += *(volatile uint64_t *)(gj_mem + GJ_DST + 8ull * gj_spot(bytes, j)) != gj_want(gj_lvl, gj_spot(bytes, j));
        if (bad) gj_kill(GJ_BAD);
        else if (!t0 || t1 < t0 || t1 - t0 > 0xffffffffull) gj_kill(GJ_CLOCK);
        else {
            uint64_t k = t1 - t0; bool first = !gj_done_n[gj_lvl];
            gj_done_n[gj_lvl]++; gj_ticks[gj_lvl] += k; if (k > gj_tmax[gj_lvl]) gj_tmax[gj_lvl] = k;
            if (us > gj_seen_max[gj_lvl]) gj_seen_max[gj_lvl] = (uint32_t)us;
            md_put(EV_JOBC, (uint32_t)(t0 >> 32), (uint32_t)t0); md_put(EV_JOBT, gj_lvl, (uint32_t)k);
            if (us > GJ_SLOW_US && ++gj_slow_n >= 3) gj_kill(GJ_SLOW);
            else __atomic_store_n(&gj_state, first ? GJ_CHECK : GJ_READY, __ATOMIC_SEQ_CST);   // la primera de cada escalon se compara entera
        }
    }
    gj_free();
}
// Se sube de escalon solo si el anterior acabo bien y el juego no perdio mas de 1 ms por fotograma.
static bool gj_rise(uint32_t lvl)
{
    bool ok = lvl == 1 ? gj_done_n[0] >= 20 : gj_done_n[lvl - 1] >= 100; int64_t diff = 0;
    if (ok && lvl > 1) {
        uint64_t us[2] = { 0, 0 }, n[2] = { 0, 0 };
        for (int i = 0; i < MD_N; i++) if (md_plan[i].level == lvl - 1) { int on = md_plan[i].load != 0; us[on] += md_st[i].us; n[on] += md_st[i].n; }
        if (n[0] && n[1]) diff = (int64_t)(us[1] / n[1]) - (int64_t)(us[0] / n[0]);
        ok = n[0] && n[1] && diff <= 1000;
    }
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, ok ? "CARGA: sube al escalon " : "CARGA: NO sube al escalon "); tx_u(&x, lvl);
    tx_s(&x, " terminadas_antes="); tx_u(&x, gj_done_n[lvl - 1]); tx_s(&x, " coste_us_por_fotograma="); if (diff < 0) tx_c(&x, '-'); tx_u(&x, (uint64_t)(diff < 0 ? -diff : diff)); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    if (ok) gj_top = lvl; else gj_hold = 1;
    return ok;
}
// Hilo del juego, al entregar cada fotograma: su dibujo ya ha terminado.
static void gj_frame(uint64_t t)
{
    if (!gj_vqid || gj_state == GJ_DEAD || gj_hold || !hs_faking() || !vr_real_first) return;
    gj_poll();
    uint64_t v = hs_since(t, vr_real_first); int k = md_where(v); uint32_t lvl;
    if (k == MD_IN_LEAD) { if (gj_seq >= GJ_MARKS || gj_top) return; lvl = 0; }
    else if (k < MD_N && md_plan[k].load) lvl = md_plan[k].load;
    else return;
    if (gj_state != GJ_READY || !gj_try()) { gj_skip++; return; }
    if (gj_state == GJ_READY && (lvl <= gj_top || (lvl == gj_top + 1 && gj_rise(lvl)))) gj_send(hs.now_us(), lvl);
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
            uint64_t r = map((uint64_t)p, 7, gj_mem, GJ_RING_DW, gj_mem + GJ_RPTR, 0); gj_maperr = (uint32_t)r;
            if ((uint32_t)r == (uint32_t)p * 8 + 8) { gj_pipe = (uint32_t)p; gj_queue = 7; gj_vqid = (uint32_t)r; break; }
            if ((uint32_t)r != GJ_BUSY_ID) break;
        }
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "COLA PROPIA: tuberia="); tx_u(&x, gj_pipe); tx_s(&x, " cola="); tx_u(&x, gj_queue); tx_s(&x, " respuesta="); tx_x(&x, gj_maperr);
        tx_s(&x, " evitada_de_la_reproyeccion="); tx_u(&x, gj_avoid); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        if (gj_vqid) __atomic_store_n(&gj_state, GJ_READY, __ATOMIC_SEQ_CST); else gj_kill(GJ_NOMAP);
    }
    if (gj_state == GJ_CHECK) { if (!gj_same(gj_lvl)) gj_kill(GJ_BAD); else __atomic_store_n(&gj_state, GJ_READY, __ATOMIC_SEQ_CST); }
    if (!hs_faking() && hs_fake_ever && gj_vqid && !gj_final && gj_state != GJ_WAIT) {
        uint32_t top = 0; for (uint32_t i = 1; i < 4; i++) if (gj_done_n[i]) top = i;
        gj_final = 1;
        if (!gj_guards()) { gj_final = 2; if (gj_state != GJ_DEAD) gj_kill(GJ_GUARDS); }
        else if (gj_state != GJ_DEAD && !gj_same(top)) { gj_final = 2; gj_kill(GJ_BAD); }
    }
}
static void gj_summary(void)
{
    mw_s("    carga: motivo_de_parada="); mw_s(gj_name(gj_why)); mw_s(" escalon_maximo="); mw_u(gj_top); mw_s(" retenida="); mw_u(gj_hold); mw_s(" enviadas="); mw_u(gj_seq); mw_s(" saltadas="); mw_u(gj_skip);
    mw_s(" tuberia="); mw_u(gj_pipe); mw_s(" cola="); mw_u(gj_queue); mw_s(" lectura="); mw_u(gj_vqid ? *(volatile uint32_t *)(gj_mem + GJ_RPTR) : 0); mw_s(" comprobacion_final="); mw_s(gj_final == 1 ? "BIEN" : gj_final ? "MAL" : "NO");
    if (gj_why == GJ_LATE) { mw_s(" llego_a_us="); mw_u(gj_late_at); } mw_c('\n');
    for (int i = 0; i < 4; i++) if (gj_done_n[i]) {
        mw_s("    carga_escalon_"); mw_u((uint64_t)i); mw_s(": KB="); mw_u(gj_bytes[i] >> 10); mw_s(" terminadas="); mw_u(gj_done_n[i]); mw_s(" ciclos_gpu_media="); mw_u(gj_ticks[i] / gj_done_n[i]); mw_s(" ciclos_gpu_peor="); mw_u(gj_tmax[i]); mw_s(" visto_peor_us="); mw_u(gj_seen_max[i]); mw_c('\n');
    }
}
