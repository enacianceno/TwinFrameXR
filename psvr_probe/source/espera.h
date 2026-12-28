// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// espera.h: donde se para el juego y cuanto (v0.6). Solo Ace Combat 7 y solo MIDE: cada funcion se llama tal cual y se devuelve lo que conteste. Lo incluye hookslots.h.
//
// El juego va a 30 y podria ir a 60. Sus hilos esperan avisos: aqui se apunta en que funcion, desde que punto del programa, en que hilo, cuanto y que aviso los desperto
// (cambio de pantalla, refresco de la TV o uno propio). Con un PSVR los refrescos llegan 120 veces por segundo; con la TV, 60.
// - Diez segundos de cada sesenta, y solo con la VR en marcha. Fuera de ahi, cada funcion pasa de largo.
// - Los hilos que esperan dentro no se cuentan en hs_inside: pueden quedarse minutos.
#pragma once
#define ES_N 11
enum { ES_EQ, ES_EF, ES_SEMA, ES_COND, ES_CONDT, ES_SLEEP, ES_PCOND, ES_PCONDT, ES_ADDF, ES_ADDV, ES_ISF };
enum { ES_START, ES_COUNT, ES_STATUS, ES_DONE, ES_MARKS };      // marcas: entrega de la imagen, cuenta de refrescos, estado del cambio, fin de las ordenes de dibujo
enum { EK_NONE, EK_FLIP, EK_VBL, EK_USER, EK_OTHER, EK_FAIL, EK_N };
#define ES_ROWS 96u
#define ES_SEQ 240u
#ifndef ES_FROM_US
#define ES_FROM_US 15000000ull
#define ES_LEN_US  10000000ull
#define ES_GAP_US  60000000ull
#endif
#define ES_WINDOWS 20u
static const char *const es_mark_name[ES_MARKS] = { "ENTREGA la imagen", "cuenta de refrescos", "estado del cambio de pantalla", "FIN de las ordenes de dibujo" };
static const char *const es_kind_name[EK_N] = { "", " (cambio)", " (refresco)", " (propio)", " (otro)", " (sin aviso)" };
typedef struct { volatile uint32_t used; uint32_t fn, n, max, kind[EK_N], more; uint64_t from, tid, us; char name[24]; } es_row;
typedef struct { uint64_t t; uint32_t us, what, kind; uint64_t tid; } es_ev;
static es_row es_t[ES_ROWS]; static es_ev es_q[ES_SEQ]; static volatile uint32_t es_on, es_lk, es_full, es_qn, es_qst; static volatile uint64_t es_who[ES_MARKS];
static uint32_t es_count[4], es_wins;      // refrescos por suceso: total, de 1, de 2, de mas
// Un hilo del juego nunca espera aqui: si otro esta apuntando, se deja sin apuntar (es_full).
static bool es_try(void) { for (int i = 0; i < 100; i++) { if (!__atomic_exchange_n(&es_lk, 1, __ATOMIC_ACQUIRE)) return true; __asm__ volatile("pause"); } return false; }
static void es_free(void) { __atomic_store_n(&es_lk, 0, __ATOMIC_RELEASE); }
static uint64_t es_self(void) { return hs.self ? hs.self() : 1; }
static void es_put(uint64_t t, uint32_t us, uint32_t what, uint32_t kind, uint64_t tid)
{
    if (es_qst != 2) return;
    uint32_t i = __atomic_fetch_add(&es_qn, 1, __ATOMIC_RELAXED); if (i >= ES_SEQ) return;
    es_ev *e = &es_q[i]; e->t = t; e->us = us; e->what = what; e->kind = kind; e->tid = tid;
}
static void es_mark(uint32_t m, uint32_t v)      // desde los ganchos que ya habia
{
    if (!es_on) return;
    uint64_t me = es_self(); es_who[m] = me;
    if (m == ES_START && es_qst == 1) es_qst = 2;      // el paso a paso empieza en una entrega y dura lo que quepa
    es_put(hs.now_us(), v, 100 + m, 0, me);
}
static void es_add(uint32_t k, uint64_t from, uint64_t t0, uint64_t t1, uint64_t r, uint64_t ev, uint64_t out)
{
    uint64_t me = es_self(); uint32_t us = (uint32_t)hs_since(t1, t0), kind = EK_NONE, more = 0;
    if (k <= ES_PCONDT && k != ES_SLEEP && (int32_t)r) kind = EK_FAIL;
    else if (k == ES_EQ && ev && out && *(const int32_t *)out > 0) {      // la consola acaba de rellenar los dos
        const uint64_t *e = (const uint64_t *)ev; uint32_t id = (uint32_t)(e[0] >> 48); int16_t filter = (int16_t)e[1];
        kind = filter == -11 ? EK_USER : id == 6 ? EK_FLIP : id == 7 ? EK_VBL : EK_OTHER; more = (kind == EK_FLIP || kind == EK_VBL) && (e[2] >> 12 & 15) > 1;
    }
    if (es_try()) {
    es_row *w = NULL;
    for (uint32_t i = 0; i < ES_ROWS && !w; i++) {
        es_row *q = &es_t[i]; if (q->used && (q->fn != k || q->from != from || q->tid != me)) continue;
        if (!q->used) { for (uint32_t j = 0; j < sizeof *q; j++) ((uint8_t *)q)[j] = 0; q->fn = k; q->from = from; q->tid = me; if (hs.tname) hs.tname(q->name); q->name[23] = 0; q->used = 1; }
        w = q;
    }
    if (!w) es_full++; else { w->n++; w->us += us; if (us > w->max) w->max = us; w->kind[kind]++; w->more += more; }
    es_free();
    } else es_full++;
    if (us >= 200 && es_qst == 2) for (int i = 0; i < ES_MARKS; i++) if (es_who[i] == me) { es_put(t0, us, k, kind, me); break; }
}
#ifndef FARPOINT
#include "ritmo.h"
#endif
static uint64_t es_pass(int k, uint64_t from, HS_ARGS)
{
    hs_func *f = &hs_f[ES_FIRST + k]; __atomic_add_fetch(&f->calls, 1, __ATOMIC_RELAXED); uint32_t w = es_on;
#ifndef FARPOINT
    if (k == ES_EQ && rt_give(a1, a2, a3, a4)) return 0;      // ritmo.h: el segundo refresco de un PSVR
    if (!w) { uint64_t r = f->real(a1, a2, a3, a4, a5, a6); if (k == ES_EQ) rt_seen(a1, a2, a4, a3, r); return r; }
#else
    if (!w) return f->real(a1, a2, a3, a4, a5, a6);
#endif
    uint64_t t0 = hs.now_us(), r = f->real(a1, a2, a3, a4, a5, a6), t1 = hs.now_us();
#ifndef FARPOINT
    if (k == ES_EQ) rt_seen(a1, a2, a4, a3, r);
#endif
    if (es_on == w) es_add((uint32_t)k, from, t0, t1, r, a2, a4);
    return r;
}
#define ES_DEF(i) static __attribute__((noinline)) uint64_t es_hook_##i(HS_ARGS) { return es_pass(i, (uint64_t)__builtin_return_address(0), a1, a2, a3, a4, a5, a6); }
ES_DEF(0) ES_DEF(1) ES_DEF(2) ES_DEF(3) ES_DEF(4) ES_DEF(5) ES_DEF(6) ES_DEF(7) ES_DEF(8) ES_DEF(9) ES_DEF(10)
#define ES_HOOKS , es_hook_0, es_hook_1, es_hook_2, es_hook_3, es_hook_4, es_hook_5, es_hook_6, es_hook_7, es_hook_8, es_hook_9, es_hook_10
// sceVideoOutGetEventCount(suceso): refrescos que resume ese suceso. Pasa tal cual; solo se cuenta. (La v0.5 los contaba dobles: no cambio el ritmo.)
static __attribute__((noinline)) uint64_t ec_hook(HS_ARGS)
{
    __atomic_add_fetch(&hs_f[EC_FIRST].calls, 1, __ATOMIC_RELAXED); uint64_t r = hs_f[EC_FIRST].real(a1, a2, a3, a4, a5, a6); uint32_t n = (uint32_t)r;
    es_count[0]++; es_count[n == 1 ? 1 : n == 2 ? 2 : 3]++; 
#ifndef FARPOINT
    rt_asked(n);
#endif
    es_mark(ES_COUNT, n); return r;
}
static const char *es_role(uint64_t tid) { return tid == es_who[ES_START] ? "ENTREGA" : tid == es_who[ES_DONE] ? "ORDENES" : tid == es_who[ES_COUNT] ? "REFRESCOS" : tid == es_who[ES_STATUS] ? "CAMBIO" : "-"; }
static void es_report(uint64_t t, uint64_t us, uint32_t img)
{
    uint32_t eq[EK_N] = { 0 }; for (uint32_t i = 0; i < ES_ROWS; i++) if (es_t[i].used && es_t[i].fn == ES_EQ) for (int k = 0; k < EK_N; k++) eq[k] += es_t[i].kind[k];
    hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "ESPERAS ventana="); tx_u(&x, es_wins); tx_s(&x, " imagenes_x10="); tx_u(&x, us ? img * 10000000ull / us : 0); tx_s(&x, " avisos_por_segundo_x10: cambio="); tx_u(&x, us ? eq[EK_FLIP] * 10000000ull / us : 0); tx_s(&x, " refresco="); tx_u(&x, us ? eq[EK_VBL] * 10000000ull / us : 0); tx_s(&x, " propio="); tx_u(&x, us ? eq[EK_USER] * 10000000ull / us : 0); tx_s(&x, " otro="); tx_u(&x, us ? eq[EK_OTHER] * 10000000ull / us : 0);
    tx_s(&x, " cuenta_de_refrescos="); tx_u(&x, es_count[0]); tx_s(&x, " (de_1="); tx_u(&x, es_count[1]); tx_s(&x, " de_2="); tx_u(&x, es_count[2]); tx_s(&x, " otros="); tx_u(&x, es_count[3]); tx_s(&x, ") sin_sitio="); tx_u(&x, es_full); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    // Primero los hilos que hacen la imagen; de cada grupo, lo que mas tiempo se lleva. Un hilo que solo espera trabajo tambien sale: lo que dice algo es el de ENTREGA.
    for (int g = 0; g < 2; g++) for (int k = 0; k < (g ? 8 : 14); k++) {
        es_row *b = NULL; for (uint32_t i = 0; i < ES_ROWS; i++) { es_row *q = &es_t[i]; if (q->used == 1 && (es_role(q->tid)[0] == '-') == g && (!b || q->us > b->us)) b = q; }
        if (!b) break;
        b->used = 2; x.n = 0; tx_s(&x, "   "); tx_s(&x, hs_f[ES_FIRST + b->fn].name); tx_s(&x, " desde="); tx_x(&x, (uint32_t)(b->from - hs_code_base)); tx_s(&x, " hilo="); tx_s(&x, b->name); tx_c(&x, '/'); tx_s(&x, es_role(b->tid)); tx_s(&x, " veces="); tx_u(&x, b->n); tx_s(&x, " us_por_imagen="); tx_u(&x, img ? b->us / img : 0); tx_s(&x, " media_us="); tx_u(&x, b->us / b->n); tx_s(&x, " peor_us="); tx_u(&x, b->max);
        static const char *const nm[EK_N] = { "", " cambio=", " refresco=", " propio=", " otro=", " sin_aviso=" }; for (int j = 1; j < EK_N; j++) if (b->kind[j]) { tx_s(&x, nm[j]); tx_u(&x, b->kind[j]); }
        if (b->more) { tx_s(&x, " de_dos_o_mas="); tx_u(&x, b->more); }
        tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    uint32_t n = es_qn < ES_SEQ ? es_qn : ES_SEQ; if (!n) return;
    x.n = 0; tx_s(&x, "   PASO A PASO (us desde la primera entrega; espera: cuando empezo y cuanto):\n"); hs.emit_now(x.b, x.n); x.n = 0;
    for (uint32_t i = 0; i < n; i++) {
        const es_ev *e = &es_q[i]; if (e->t < es_q[0].t) continue;
        tx_s(&x, "      +"); tx_u(&x, e->t - es_q[0].t); tx_c(&x, ' '); tx_s(&x, es_role(e->tid)); tx_c(&x, ' ');
        if (e->what >= 100) { tx_s(&x, es_mark_name[e->what - 100]); if (e->what - 100 == ES_COUNT) { tx_c(&x, '='); tx_u(&x, e->us); } } else { tx_s(&x, hs_f[ES_FIRST + e->what].name); tx_c(&x, ' '); tx_u(&x, e->us); tx_s(&x, es_kind_name[e->kind]); }
        tx_c(&x, '\n'); if (x.n > 280 || i + 1 == n) { hs.emit_now(x.b, x.n); x.n = 0; }
    }
    if (x.n) hs.emit_now(x.b, x.n);
}
static void es_tick(uint64_t t, uint32_t img)      // hilo de observacion. img: imagenes entregadas hasta ahora
{
    static uint64_t next, from, off; static uint32_t i0;
    if (!hs_faking() || !vr_real_first) { es_on = 0; next = 0; off = 0; return; }
    if (!next) next = vr_real_first + ES_FROM_US;
    if (es_on) {
        if (!es_qst && hs_since(t, from) > ES_LEN_US / 5 && (es_wins == 1 || es_wins == 3 || es_wins == 6 || es_wins == 12)) es_qst = 1;
        if (hs_since(t, from) < ES_LEN_US) return;
        es_on = 0; off = t; next = from + ES_GAP_US; return;
    }
    if (off) { if (hs_since(t, off) < 20000) return; es_report(t, off - from, img - i0); off = 0; return; }      // un respiro: que acabe de apuntar quien estaba en ello
    if (t < next || es_wins >= ES_WINDOWS) return;
    for (uint32_t i = 0; i < ES_ROWS; i++) es_t[i].used = 0;
    for (int i = 0; i < 4; i++) es_count[i] = 0;
    es_full = es_qn = es_qst = 0; i0 = img; from = t; es_wins++; __atomic_store_n(&es_on, es_wins, __ATOMIC_SEQ_CST);
}
