// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// gnmtap.h: hora de cada envio del juego a la GPU (v1.24). Lo incluye hookslots.h.
//
// Cada gancho guarda TODOS los registros de argumentos, llama a gn_pre (que solo apunta), los repone y SALTA a la
// funcion real: la pila queda igual y sirve para cualquier numero de argumentos. No se cambia, anade ni quita ningun envio.
// Durante los 4 primeros segundos de VR se leen ademas los ultimos 1024 bytes de algunas listas de ordenes, para saber que
// envio escribe la etiqueta y si el juego ya apunta el reloj de la GPU. Solo lectura, con tope.
// Firmas: shadPS4 gnmdriver.h. Formato de las ordenes: Linux cikd.h y shadPS4 pm4_cmds.h.
#pragma once
#define GN_FIRST 91
#define GN_N     17
enum { GN_SUB, GN_SUBW, GN_SUBF, GN_SUBFW, GN_DONE, GN_RFLIP, GN_RFLIPW, GN_DING, GN_DINGW, GN_MAP, GN_MAPP, GN_UNMAP, GN_SDMA };
#define GN_TAIL  256                 // palabras del final de cada lista
#define GN_LOOKS 400                 // listas miradas como mucho
typedef struct { uint64_t addr, data; uint32_t op, sel, n, k; } gn_eop;
static gn_eop gn_found[24];
static volatile uint32_t gn_looks, gn_nfound, gn_more, gn_busy1, gn_nmap, gn_hit;
static volatile uint64_t gn_queues;  // colas de computo que usa el juego (identificador 0-63)
static uint32_t gn_map[16];
#ifdef _WIN32                        // banco de pruebas: la ABI de Windows pasa los argumentos por otros registros
static uint64_t gn_arg(const uint64_t *r, int i) { static const uint8_t at[4] = { 5, 4, 6, 7 }; return i < 4 ? r[at[i]] : r[9 + 1 + i]; }
#else
static uint64_t gn_arg(const uint64_t *r, int i) { return i < 6 ? r[2 + i] : r[9 + 1 + i - 6]; }
#endif
static void gn_note(uint32_t op, uint64_t addr, uint32_t sel, uint64_t data, uint32_t k)
{
    for (uint32_t i = 0; i < gn_nfound; i++) if (gn_found[i].addr == addr && gn_found[i].op == op && gn_found[i].sel == sel) { gn_found[i].n++; return; }
    if (gn_nfound >= 24) { gn_more++; return; }
    gn_eop *e = &gn_found[gn_nfound]; e->addr = addr; e->data = data; e->op = op; e->sel = sel; e->n = 1; e->k = k; gn_nfound++;
}
// Busca escrituras al terminar (EVENT_WRITE_EOP 0x47, RELEASE_MEM 0x49) en el final de una lista.
static void gn_scan(const uint32_t *w, uint32_t n, uint32_t k)
{
    for (uint32_t i = 0; i + 6 <= n; i++) {
        uint32_t h = w[i] & 0xffffff00u;   // los bits bajos son el tipo de sombreado y la condicion
        if (h == 0xC0044700u) gn_note(0x47, w[i + 2] | (uint64_t)(w[i + 3] & 0xffff) << 32, w[i + 3] >> 29, w[i + 4] | (uint64_t)w[i + 5] << 32, k);
        else if (h == 0xC0054900u && i + 7 <= n) gn_note(0x49, w[i + 3] | (uint64_t)(w[i + 4] & 0xffff) << 32, w[i + 2] >> 29, w[i + 5] | (uint64_t)w[i + 6] << 32, k);
        for (uint32_t j = 0; j < md_nlab; j++) if (w[i] == (uint32_t)md_lab[j] && (w[i + 1] & 0xffff) == (uint32_t)(md_lab[j] >> 32)) gn_hit |= 1u << k;
    }
}
static void gn_look(uint32_t k, const uint64_t *r)
{
    int o = k == GN_SUBW || k == GN_SUBFW;
    uint64_t c = (uint32_t)gn_arg(r, o), d = gn_arg(r, o + 1), z = gn_arg(r, o + 2);
    if (!c || c > 64 || (d & 7) || (z & 3) || !vr_can(d, c * 8, VR_RD, NULL) || !vr_can(z, c * 4, VR_RD, NULL)) return;
    for (uint64_t i = c > 8 ? c - 8 : 0; i < c && gn_looks < GN_LOOKS; i++) {
        uint64_t a = ((const uint64_t *)d)[i], n = ((const uint32_t *)z)[i] / 4;
        uint32_t m = n < GN_TAIL ? (uint32_t)n : GN_TAIL;
        if (!m || (a & 3) || !vr_can(a + (n - m) * 4, m * 4ull, VR_RD, NULL)) continue;
        gn_looks++;
        gn_scan((const uint32_t *)(a + (n - m) * 4), m, k);
    }
}
static __attribute__((used, sysv_abi, noinline)) void gn_pre(uint32_t k, const uint64_t *r)
{
    uint64_t t = md_tsc();
    __atomic_add_fetch(&hs_f[GN_FIRST + k].calls, 1, __ATOMIC_RELAXED);
    if (k == GN_DING || k == GN_DINGW) __atomic_or_fetch(&gn_queues, 1ull << (gn_arg(r, 0) & 63), __ATOMIC_RELAXED);
    if (k == GN_MAP || k == GN_MAPP) { uint32_t i = __atomic_fetch_add(&gn_nmap, 1, __ATOMIC_RELAXED); if (i < 16) gn_map[i] = (uint32_t)(gn_arg(r, 0) << 8 | (gn_arg(r, 1) & 255)); }
#ifdef AC7
    if (k == GN_DONE || k == GN_RFLIP || k == GN_RFLIPW) es_mark(ES_DONE, 0);
#endif
#if defined AC7 && defined PARTIDA && !defined FARPOINT
    if (k <= GN_SUBFW && !vr_real_first && !tv_dead && hs_faking()) { uint64_t a[8]; for (int i = 0; i < 8; i++) a[i] = gn_arg(r, i); tv_tap(k >= GN_SUBF, k == GN_SUBW || k == GN_SUBFW, a); }
#endif
    if (md_running() && !md_quiet) {
#ifndef PARTIDA                       // una partida entera no cabe: solo entregas, lecturas y envios
        md_put(EV_GNM, k, (uint32_t)gn_arg(r, 0));
#endif
        if (k <= GN_SUBFW && gn_looks < GN_LOOKS && md_nlab && hs_since(hs.now_us(), vr_real_first) < MD_LEAD_US && !__atomic_exchange_n(&gn_busy1, 1, __ATOMIC_ACQUIRE)) {
            gn_look(k, r); __atomic_store_n(&gn_busy1, 0, __ATOMIC_RELEASE);
        }
    }
    md_cost(t, 0);
#ifdef MD_CLOCK                      // banco de pruebas: se ensucian los registros a proposito
    __asm__ volatile("pcmpeqd %%xmm0,%%xmm0\n\tmovaps %%xmm0,%%xmm1\n\tmovaps %%xmm0,%%xmm2\n\tmovaps %%xmm0,%%xmm3\n\tmovaps %%xmm0,%%xmm4\n\tmovaps %%xmm0,%%xmm5\n\tmovl $-1,%%eax\n\tmovl %%eax,%%r8d\n\tmovl %%eax,%%r9d\n\tmovl %%eax,%%r10d\n\tmovl %%eax,%%ecx\n\tmovl %%eax,%%edx"
        : : : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "rax", "rcx", "rdx", "r8", "r9", "r10");
#endif
}
#define GN_X(op) op(0) op(1) op(2) op(3) op(4) op(5) op(6) op(7) op(8) op(9) op(10) op(11) op(12) op(13) op(14) op(15)
#define GN_SAVE(i) "movups %%xmm" #i ", 16*" #i "(%%rsp)\n\t"
#define GN_LOAD(i) "movups 16*" #i "(%%rsp), %%xmm" #i "\n\t"
// En la pila, desde rbp: rbp r10 rdi rsi rdx rcx r8 r9 rax | direccion de vuelta | argumentos en pila
#define GN_DEF(k) static __attribute__((naked, used)) uint64_t gn_hook_##k(HS_ARGS) { __asm__( \
    "pushq %%rax\n\t" "pushq %%r9\n\t" "pushq %%r8\n\t" "pushq %%rcx\n\t" "pushq %%rdx\n\t" "pushq %%rsi\n\t" "pushq %%rdi\n\t" "pushq %%r10\n\t" "pushq %%rbp\n\t" \
    "movq %%rsp, %%rbp\n\t" "subq $256, %%rsp\n\t" "andq $-16, %%rsp\n\t" GN_X(GN_SAVE) \
    "movl %0, %%edi\n\t" "movq %%rbp, %%rsi\n\t" "cld\n\t" "callq gn_pre\n\t" GN_X(GN_LOAD) \
    "movq %%rbp, %%rsp\n\t" "popq %%rbp\n\t" "popq %%r10\n\t" "popq %%rdi\n\t" "popq %%rsi\n\t" "popq %%rdx\n\t" "popq %%rcx\n\t" "popq %%r8\n\t" "popq %%r9\n\t" "popq %%rax\n\t" \
    "movq hs_f+%c1(%%rip), %%r11\n\t" "jmpq *%%r11" \
    : : "i"(k), "i"((GN_FIRST + (k)) * sizeof(hs_func) + offsetof(hs_func, real))); }
GN_DEF(0) GN_DEF(1) GN_DEF(2) GN_DEF(3) GN_DEF(4) GN_DEF(5) GN_DEF(6) GN_DEF(7) GN_DEF(8) GN_DEF(9) GN_DEF(10) GN_DEF(11) GN_DEF(12) GN_DEF(13) GN_DEF(14) GN_DEF(15) GN_DEF(16)
#define GN_HOOKS gn_hook_0, gn_hook_1, gn_hook_2, gn_hook_3, gn_hook_4, gn_hook_5, gn_hook_6, gn_hook_7, gn_hook_8, gn_hook_9, gn_hook_10, gn_hook_11, gn_hook_12, gn_hook_13, gn_hook_14, gn_hook_15, gn_hook_16

static void gn_summary(void)
{
    mw_s("    gpu: listas_miradas="); mw_u(gn_looks); mw_s(" escrituras_al_terminar="); mw_u(gn_nfound); mw_s(" mas="); mw_u(gn_more); mw_s(" etiqueta_en_envio="); mw_x(gn_hit);
    mw_s(" colas_de_computo="); mw_x((uint32_t)(gn_queues >> 32)); mw_c(':'); mw_x((uint32_t)gn_queues); mw_s(" creadas="); mw_u(gn_nmap);
    for (uint32_t i = 0; i < gn_nmap && i < 16; i++) { mw_c(' '); mw_u(gn_map[i] >> 8); mw_c('/'); mw_u(gn_map[i] & 255); }
    mw_c('\n');
    for (uint32_t i = 0; i < gn_nfound; i++) {
        const gn_eop *e = &gn_found[i]; bool lab = false;
        for (uint32_t j = 0; j < md_nlab; j++) lab |= md_lab[j] == e->addr;
        mw_s("    gpu_escribe: orden="); mw_x(e->op); mw_s(" destino="); mw_x((uint32_t)(e->addr >> 32)); mw_c(':'); mw_x((uint32_t)e->addr); mw_s(" dato="); mw_u(e->sel);
        mw_s(e->sel == 3 ? "(RELOJ_GPU)" : e->sel == 2 ? "(64b)" : e->sel == 1 ? "(32b)" : e->sel == 4 ? "(CONTADOR)" : "(nada)"); mw_s(" valor="); mw_x((uint32_t)e->data); mw_s(" veces="); mw_u(e->n);
        mw_s(" envio="); mw_s(hs_f[GN_FIRST + e->k].name); mw_s(lab ? " ES_LA_ETIQUETA\n" : "\n");
    }
}
