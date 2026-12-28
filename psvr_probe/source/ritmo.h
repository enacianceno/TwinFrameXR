// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// ritmo.h (AC7 v0.11): el juego a 60 imagenes por segundo. Lo incluye espera.h.
//
// Medido (AC7_vr4 y AC7_sesion_2026-12-27): el hilo RHIThread, en cada imagen, espera un refresco de la pantalla, pregunta cuantos resume (1) y espera otro mas.
// Con un PSVR (120 por segundo) son 16,7 ms; con la TV (60) son 33,3: por eso va a 30. Aqui la segunda espera se contesta al momento con una copia del refresco que
// acaba de llegar: dos refrescos de PSVR por cada uno de la TV. La primera es siempre la real, asi que el juego nunca corre sin freno.
// Vuelve solo a 30 si no aguanta: entre 30 y 60 el envio (una de cada dos) seria peor que 30 fijas. ritmo=30 en config.txt lo apaga.
#pragma once
#ifndef RT_FROM_US
#define RT_FROM_US 20000000ull      // desde que empieza la VR
#endif
#define RT_WIN_US  2000000ull
#define RT_HOLD_US 30000000ull      // tras volver a 30, lo que tarda en probar otra vez; se dobla
#define RT_HOLD_MAX 480000000ull
#define RT_GOOD_US 60000000ull      // un minuto entero a 60: se olvida lo anterior
static bool rt_cfg = true; static volatile uint32_t rt_on, rt_given, rt_backs; static volatile uint64_t rt_tid; static uint64_t rt_ev[4], rt_eq, rt_at; static uint32_t rt_arm;      // rt_arm: 1 llego un refresco, 2 el juego ya pregunto cuantos eran. Solo lo toca su hilo
static uint64_t rt_total;
static void rt_seen(uint64_t eq, uint64_t ev, uint64_t out, uint64_t n, uint64_t r)      // tras una espera real
{
    if (!hs.self || !rt_tid || hs.self() != rt_tid) return;
    rt_arm = 0; if ((int32_t)r || n != 1 || !ev || !out || *(const int32_t *)out != 1) return;
    const uint64_t *e = (const uint64_t *)ev; if ((e[0] >> 48) != 7 || (int16_t)e[1] == -11) return;
    for (int i = 0; i < 4; i++) rt_ev[i] = e[i];
    rt_eq = eq; rt_arm = 1;
}
static void rt_asked(uint32_t n)      // el juego pregunto cuantos refrescos resume el aviso
{
    if (!hs.self) return;
    uint64_t me = hs.self(); if (rt_tid != me) { rt_tid = me; rt_arm = 0; return; }
    rt_arm = rt_arm == 1 && n == 1 ? 2 : 0; rt_at = hs.now_us();
}
static bool rt_give(uint64_t eq, uint64_t ev, uint64_t n, uint64_t out)      // true: contestada aqui
{
    if (!rt_on || !hs.self || hs.self() != rt_tid || rt_arm != 2) return false;
    rt_arm = 0; if (eq != rt_eq || n != 1 || !ev || !out || hs_since(hs.now_us(), rt_at) > 2000) return false;
    for (int i = 0; i < 4; i++) ((uint64_t *)ev)[i] = rt_ev[i];
    *(int32_t *)out = 1; rt_given++; return true;
}
static void rt_say(uint64_t t, const char *w, uint32_t v)
{
    static uint32_t lines; if (lines++ > 80) return;
    hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "RITMO DEL JUEGO: "); tx_s(&x, w); tx_s(&x, " imagenes_x10="); tx_u(&x, v); tx_s(&x, " refrescos_contestados="); tx_u(&x, rt_given); tx_s(&x, " vueltas_a_30="); tx_u(&x, rt_backs); tx_s(&x, " segundos_a_60="); tx_u(&x, rt_total / 1000000); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
static void rt_put(uint64_t t, uint32_t on) { rt_set = on ? 16683 : 33367; __atomic_store_n(&rt_on, on, __ATOMIC_SEQ_CST); (void)t; }
static void rt_tick(uint64_t t, uint32_t img)      // hilo de observacion
{
    static uint64_t w0, until, hold = RT_HOLD_US, since; static uint32_t i0, bad, skip;
    if (!rt_cfg || !hs_faking() || !vr_real_first) { if (rt_on) rt_put(t, 0); w0 = 0; until = 0; hold = RT_HOLD_US; bad = skip = 0; return; }
    if (hs_since(t, vr_real_first) < RT_FROM_US) return;
    if (!w0) { w0 = t; i0 = img; return; }
    const uint64_t us = hs_since(t, w0); if (us < RT_WIN_US) return;
    const uint32_t v = (uint32_t)((uint64_t)(img - i0) * 10000000ull / us); w0 = t; i0 = img; const bool gpu = cad_level_now > CAD_LEVELS;
    if (rt_on) {
        rt_total += us; if (skip) { skip--; return; }
        if (v < 50 && gpu) { bad = 0; return; }      // cargando: no dice nada
        if (v < 540 || !gpu) bad++; else { bad = 0; if (hs_since(t, since) > RT_GOOD_US) hold = RT_HOLD_US; }
        if (bad >= 2) { rt_backs++; rt_put(t, 0); rt_say(t, gpu ? "vuelve a 30, no llegaba a 60;" : "vuelve a 30, sin la GPU;", v); until = t + hold; hold = hold * 2 > RT_HOLD_MAX ? RT_HOLD_MAX : hold * 2; bad = 0; }
    } else if (t >= until && gpu && v >= 285 && v < 400 && rt_tid) { since = t; skip = 1; bad = 0; rt_put(t, 1); rt_say(t, "pasa a 60;", v); }
}
