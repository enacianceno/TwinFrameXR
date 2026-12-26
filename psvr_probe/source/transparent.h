// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// transparent.h: funciones que solo se cuentan (v1.20). Lo incluye hookslots.h.
//
// Las fuentes no coinciden en su firma, la declaran sin argumentos o llevan decimales. Por
// eso no se interpretan: cada gancho suma uno, apunta su numero en una cola y SALTA a la
// funcion real. No cambia ningun registro de argumentos ni la pila (solo r11, que la ABI
// permite usar a quien entra en una funcion), asi que vale para cualquier firma.
// Se sabe que se llamaron y en que orden, pero no sus argumentos ni su respuesta.
#pragma once
#include <stddef.h>
#define TR_FIRST 77
#define TR_N     14
#define TR_RING  1024     // potencia de 2
#define TR_MARK  255      // en la cola: primera consulta por identificador contestada
#define TR_LOG   4        // anotadas por funcion antes y despues de la marca
static __attribute__((used)) volatile uint32_t tr_seq;
static __attribute__((used)) volatile uint8_t  tr_ring[TR_RING];
static uint32_t tr_tail, tr_lost;
static bool     tr_after;
static uint8_t  tr_logged[TR_N][2];
static uint32_t tr_count[TR_N];

static void tr_mark(void)
{
    uint32_t s = __atomic_fetch_add(&tr_seq, 1, __ATOMIC_SEQ_CST);
    __atomic_store_n(&tr_ring[s % TR_RING], TR_MARK, __ATOMIC_SEQ_CST);
}
#define TR_DEF(k) static __attribute__((naked, used)) uint64_t tr_hook_##k(HS_ARGS) { __asm__( \
    "pushq %%rax\n\t" \
    "movl $1, %%eax\n\t" \
    "lock xaddl %%eax, tr_seq(%%rip)\n\t" \
    "andl $1023, %%eax\n\t" \
    "leaq tr_ring(%%rip), %%r11\n\t" \
    "movb %0, (%%r11,%%rax)\n\t" \
    "lock incl hs_f+%c1(%%rip)\n\t" \
    "popq %%rax\n\t" \
    "movq hs_f+%c2(%%rip), %%r11\n\t" \
    "jmpq *%%r11" \
    : : "i"((k) + 1), "i"((TR_FIRST + (k)) * sizeof(hs_func) + offsetof(hs_func, calls)), \
        "i"((TR_FIRST + (k)) * sizeof(hs_func) + offsetof(hs_func, real))); }
TR_DEF(0) TR_DEF(1) TR_DEF(2) TR_DEF(3) TR_DEF(4) TR_DEF(5) TR_DEF(6) TR_DEF(7) TR_DEF(8) TR_DEF(9) TR_DEF(10) TR_DEF(11) TR_DEF(12) TR_DEF(13)
#define TR_HOOKS tr_hook_0, tr_hook_1, tr_hook_2, tr_hook_3, tr_hook_4, tr_hook_5, tr_hook_6, tr_hook_7, tr_hook_8, tr_hook_9, tr_hook_10, tr_hook_11, tr_hook_12, tr_hook_13

// Hilo de observacion: vacia la cola en orden. La hora es la de lectura (cada 5 ms).
static void tr_drain(void)
{
    uint32_t end = __atomic_load_n(&tr_seq, __ATOMIC_SEQ_CST);
    if (end - tr_tail > TR_RING) { tr_lost += end - tr_tail - TR_RING; tr_tail = end - TR_RING; if (hs_byh_fakes) tr_after = true; }
    while (tr_tail != end) {
        uint8_t v = __atomic_exchange_n(&tr_ring[tr_tail % TR_RING], 0, __ATOMIC_SEQ_CST);
        if (!v) break;                       // otro hilo aun no ha escrito su numero
        tr_tail++;
        if (v == TR_MARK) { tr_after = true; continue; }
        int k = v - 1;
        if (k >= TR_N) continue;
        tr_count[k]++;
        if (tr_after && hs_f[TR_FIRST + k].nargs) {
            __atomic_add_fetch(hs_f[TR_FIRST + k].nargs == 1 ? &hs_stage : &hs_part, 1, __ATOMIC_SEQ_CST);
            __atomic_add_fetch(&hs_nafter[TR_FIRST + k], 1, __ATOMIC_RELAXED);
        }
        if (tr_logged[k][tr_after] >= TR_LOG) continue;
        tr_logged[k][tr_after]++;
        mw_line(hs.now_us()); mw_s(tr_after ? "PASO " : "PASO_ANTES "); mw_s(hs_f[TR_FIRST + k].name);
        mw_s(" #"); mw_u(tr_count[k]); mw_s(" (solo contada)\n");
    }
}
