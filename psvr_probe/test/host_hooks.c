// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// Juego simulado para probar hookslots.h en Windows (sin libc).
#define VR_ADDR(x) vr_sim_addr(x)
#define MD_CLOCK clock_us
#define VR_REAL_MIN 32   // aqui "tamano real" son 64x32: la memoria simulada es de 64 KB
#include <stdint.h>
static uint64_t clock_us;
static uint64_t vr_sim_addr(uint64_t x);   // las direcciones de Windows no caben en 46 bits
#include "fakeplan.h"
int _fltused;
#define X __declspec(dllexport)
#define N 8192
static uint8_t eyes[4][8355840] __attribute__((aligned(4096))); static int eyes_no;   // imagenes de tamano real
static uint64_t raw[N + 2048];                  // "datos de eboot.bin": 4 paginas alineadas
#define game ((uint64_t *)(((uint64_t)raw + 0x3fff) & ~0x3fffull))
static uint64_t vr_sim_addr(uint64_t x) { return x | ((uint64_t)raw & ~((1ull << 46) - 1)); }
static int32_t page_prot[4];
static int protect_fail, protect_calls, bad_write;
static uint32_t now_step = 1; static void (*trap)(void); static int trap_n;
// trap: lo que hace otro hilo justo despues de que este haya leido la hora (una sola vez).
static uint64_t now(void) { uint64_t t = __atomic_add_fetch(&clock_us, now_step, __ATOMIC_RELAXED); void (*f)(void) = trap; if (f && --trap_n <= 0) { trap = 0; f(); } return t; }
// Libreria simulada: comprueba los argumentos en la respuesta (64 bits completos).
#define MIX(k) (0xABCD000000000000ull ^ (a * 3) ^ (b * 5) ^ (c * 7) ^ (d * 11) ^ (e * 13) ^ (f * 17) ^ k)
#define ARGS uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f
static uint64_t l0(ARGS) { return MIX(0) & ~0x80000000ull; }
static uint64_t l1(ARGS) { return MIX(1) & ~0x80000000ull; }
static uint32_t open_ok_v(void);
static uint64_t l2(ARGS) { if (open_ok_v()) return 0x0f010000ull; return MIX(2) | 0x80000000ull; }
static uint32_t status = 2, byh_err, open_ok;
static void fill(uint32_t *i) { for (int k = 0; k < 8; k++) i[k] = 0; i[0] = status; i[1] = 0x10000001; }
static uint32_t open_ok_v(void) { return open_ok; }
static uint64_t l3(ARGS) { (void)b; (void)c; (void)d; (void)e; (void)f; if (!a) return 0x81110001ull; fill((uint32_t *)a); return 0xFEED00000000ull; }
static uint64_t l4(ARGS) { (void)a; (void)c; (void)d; (void)e; (void)f; if (byh_err) return byh_err; if (!b) return 0x81110001ull; fill((uint32_t *)b); return 0; }
// Ventana simulada: la "consola" abre la suya y se queda esperando (como en T2d).
static uint32_t r_st; static int r_opens, r_calls, dlg_loaded, svc, load_err; static uint32_t load_bind = 0x7f;
static uint64_t dq(void) { __atomic_add_fetch(&r_calls, 1, __ATOMIC_RELAXED); return 0; }
#define NOARGS (void)a; (void)b; (void)c; (void)d; (void)e; (void)f
static uint64_t g0(ARGS) { NOARGS; dq(); if (r_st) return 0x80B80004ull; r_st = 1; return 0; }
static uint64_t g1(ARGS) { NOARGS; dq(); if (!a) return 0x80B8000Dull; if (r_st != 1 && r_st != 3) return 0x80B80006ull; r_st = 2; r_opens++; return 0; }
static uint64_t g2(ARGS) { NOARGS; dq(); return r_st; }
static uint64_t g3(ARGS) { NOARGS; dq(); return __atomic_load_n(&r_st, __ATOMIC_RELAXED) + 0ull; }
static uint64_t g4(ARGS) { NOARGS; dq(); if (r_st != 3) return 0x80B80005ull; *(uint32_t *)a = 1; return 0; }
static uint64_t g5(ARGS) { NOARGS; dq(); if (r_st != 2) return 0x80B8000Bull; r_st = 3; return 0; }
static uint64_t g6(ARGS) { NOARGS; dq(); r_st = 0; return 0; }
static uint64_t ld(ARGS);
// Funciones observadas: respuesta que depende de todos los argumentos; rellenan su salida.
static uint32_t trk_err;   // seguimiento sin visor registrado
static uint32_t ob_val = 1, ob_err;   // ob_err: lo que da la optica sin visor
static uint32_t real_n[64]; static int sim_vb;
static uint64_t ob_fake(int i, ARGS)
{
    const uint64_t v[4] = { a, b, c, d };
    __atomic_add_fetch(&real_n[i], 1, __ATOMIC_RELAXED);
    if (i == 61 && sim_vb && b) { *(uint64_t *)b = 1000 + clock_us / 16683; return 0; }
    if (trk_err && (i == 48 || i == 59)) return trk_err;
    int o = ob_k[i].out;
    if (ob_err && (i == 15 || i == 16)) return ob_err;
    if (o >= 0) { if (!v[o]) return 0x80AA0001ull; for (int k = 0; k < ob_k[i].words; k++) ((uint32_t *)v[o])[k] = ob_val + (uint32_t)k; }
    return (MIX((uint64_t)i) & ~0xffffffffull) | (ob_val & 0x7fffffff);
}
#define OF(i) static uint64_t o##i(ARGS) { return ob_fake(i, a, b, c, d, e, f); }
OF(0) OF(1) OF(2) OF(3) OF(4) OF(5) OF(6) OF(7) OF(8) OF(9) OF(10) OF(11) OF(12) OF(13) OF(14) OF(15) OF(16) OF(17) OF(18) OF(19) OF(20) OF(21) OF(22) OF(23) OF(24) OF(25) OF(26) OF(27) OF(28) OF(29) OF(30) OF(31) OF(32) OF(33) OF(34) OF(35) OF(36) OF(37) OF(38) OF(39) OF(40) OF(41) OF(42) OF(43) OF(44) OF(45) OF(46) OF(47) OF(48) OF(49) OF(50) OF(51) OF(52) OF(53) OF(54) OF(55) OF(56) OF(57) OF(58) OF(59) OF(60) OF(61) OF(62) OF(63)
#define TF(i) static uint64_t t##i(ARGS) { return MIX(1000 + i); }
TF(0) TF(1) TF(2) TF(3) TF(4) TF(5) TF(6) TF(7) TF(8) TF(9) TF(10) TF(11) TF(12) TF(13)
#define SF(i) static uint64_t s##i(ARGS) { return MIX(2000 + i); }
// --- v1.25: GPU simulada. Interpreta el anillo palabra por palabra y rechaza todo lo que no sea lo previsto.
static uint64_t gpu_mem_a; static uint8_t gpu_raw[GJ_MEM + 0x10000];
static int gpu_on, gpu_bad, gpu_maps, gpu_jobs, gpu_pend, gpu_mode, gpu_at; static uint32_t gpu_busy, gpu_size, gpu_rd, gpu_next; static uint64_t gpu_ring, gpu_rp, gpu_vq, gpu_t, gpu_due, gpu_us, gpu_total;
static uint32_t gpu_base = 5, gpu_mbps = 4000;
enum { GM_OK, GM_HANG, GM_LATE, GM_CORRUPT, GM_NOCOPY, GM_CLOCK, GM_SLOW, GM_GUARD, GM_SRC, GM_MID };
static bool gpu_in(uint64_t a, uint64_t n, uint32_t lo, uint32_t hi) { return a >= gpu_mem_a + lo && a + n <= gpu_mem_a + hi && a + n > a; }
static uint32_t gpu_reg[0x100]; static int gpu_disp;
static uint32_t gpu_w(uint32_t i);
// Orden del compresor: se comprueba cada registro y se hace lo que haria la GPU leyendo la imagen con SU descriptor.
static void gpu_etc(uint32_t p, int doit)
{
    #define R(i) gpu_reg[(i) - 0x200]
    static const uint32_t code_n = sizeof etc2_gcn / 4; uint64_t code = (uint64_t)R(0x20c) << 8 | (uint64_t)R(0x20d) << 40, tex = (uint64_t)R(0x240) << 8 | (uint64_t)(R(0x241) & 255) << 40, out = R(0x24c) | (uint64_t)R(0x24d) << 32;
    uint32_t w = (R(0x242) & 0x3fff) + 1, h = (R(0x242) >> 14 & 0x3fff) + 1, pitch = (R(0x244) >> 13 & 0x3fff) + 1, ow = R(0x24e) & 0xffff, oh = R(0x24e) >> 16;
    bool ok = R(0x215) == 0x170 && R(0x216) == ~0u && R(0x217) == ~0u && R(0x207) == 8 && R(0x208) == 8 && R(0x209) == 1 && !(code & 255) && !(tex & 255) && gpu_in(code, code_n * 4, GJ_CODE, GJ_TEX) && gpu_in(tex, (uint64_t)pitch * ((h + 63) & ~63u) * 4, GJ_TEX, GJ_REF)
        && (R(0x241) & ~255u) == 10u << 20 && R(0x243) == 0x90A00FACu && !R(0x245) && !R(0x246) && !R(0x247) && R(0x248) == 0x92 && !R(0x249) && !R(0x24a) && !R(0x24b) && !R(0x24f) && w == ow && h == oh && gpu_in(out, (uint64_t)ow * oh / 2, GJ_DST, GJ_DST + GJ_COPY)
        && gpu_w(p + 1) == (ow / 4 + 7) / 8 && gpu_w(p + 2) == (oh / 4 + 7) / 8 && gpu_w(p + 3) == 1 && gpu_w(p + 4) == 0x45
        && (R(0x212) & 63) * 4 + 4 >= ETC2_GCN_VGPRS && (R(0x212) >> 6 & 15) * 8 + 8 >= ETC2_GCN_SGPRS && (R(0x212) >> 12) == (0xF0u | 1u << 9) && R(0x213) == (16u << 1 | 1u << 7 | 1u << 8 | 1u << 11);
    if (ok) for (uint32_t i = 0; i < code_n; i++) ok &= ((uint32_t *)code)[i] == etc2_gcn[i];
    if (!ok) { gpu_bad++; return; }
    #undef R
    if (!doit) return;
    gpu_disp++; static uint8_t done; static uint32_t memo[GJ_ETC / 4]; uint32_t *o = done ? memo : memo;      // el resultado es siempre el mismo: se calcula una vez
    if (!done) for (uint32_t y = 0; y < oh; y += 4) for (uint32_t x = 0; x < ow; x += 4, o += 2) { e2_v c[16]; for (uint32_t i = 0; i < 16; i++) { const uint8_t *q = (const uint8_t *)tex + cad_at(x + (i >> 2), y + (i & 3), pitch); c[i] = e2_mk(q[0], q[1], q[2]); } e2_block(c, o, o + 1); }
    done = 1; for (uint32_t i = 0; i < GJ_ETC / 4; i++) ((uint32_t *)out)[i] = memo[i];
}
static uint32_t gpu_w(uint32_t i) { return ((volatile uint32_t *)gpu_ring)[i & (gpu_size - 1)]; }
static void gpu_exec(int doit)           // doit=0: solo mirar y sumar lo que copia
{
    uint32_t p = gpu_rd, n = 0, eops = 0, etc = 0; uint64_t bytes = 0;
    bool hit = gpu_mode && gpu_jobs == gpu_at;
    while (p != gpu_next && n < gpu_size) {
        uint32_t h = gpu_w(p), op = h >> 8 & 0xff, len = (h >> 16 & 0x3fff) + 2; uint64_t w[7];
        if (h >> 30 != 3 || (h & 0xff)) { gpu_bad++; break; }
        for (uint32_t i = 0; i < 7; i++) w[i] = gpu_w(p + i);
        if (op == 0x49) {
            uint64_t at = w[3] | w[4] << 32, v = w[5] | w[6] << 32; uint32_t sel = (uint32_t)w[2] >> 29;
            if (len != 7 || (w[1] != 0x528 && !(w[1] == 0x30514 && etc && eops)) || (w[2] & 0x1fffffff) || (sel != 2 && sel != 3) || (at & 7) || !gpu_in(at, 8, GJ_RECS, GJ_SRC)) gpu_bad++;
            else if (doit) { uint64_t c = (gpu_t + 7 + (eops ? gpu_us : 0)) * 100; if (hit && gpu_mode == GM_CLOCK) c = eops ? 1 : 5000; *(volatile uint64_t *)at = sel == 3 ? c : v; }
            eops++;
        } else if (op == 0x50) {
            uint64_t s = w[2] | w[3] << 32, d = w[4] | w[5] << 32, k = w[6];
            if (len != 7 || w[1] || (k & ~0x1fffffull) || !k || (k & 3) || (s & 3) || (d & 3) || !gpu_in(s, k, GJ_SRC, GJ_SRC + GJ_COPY) || !gpu_in(d, k, GJ_DST, GJ_DST + GJ_COPY)) gpu_bad++;
            else if (doit && !(hit && gpu_mode == GM_NOCOPY)) for (uint64_t i = 0; i < k / 8; i++) ((uint64_t *)d)[i] = ((uint64_t *)s)[i];
            bytes += k;
        } else if (op == 0x58) { if (len != 7 || (w[1] != 0x28C00000 && !(gpu_disp && w[1] == 0x00400000)) || w[2] != ~0u || w[3] != 0xff || w[4] || w[5] || w[6] != 10) gpu_bad++; }
        else if (op == 0x76) { if (w[1] < 0x200 || w[1] + len - 2 > 0x300) gpu_bad++; else for (uint32_t i = 0; i < len - 2; i++) gpu_reg[w[1] - 0x200 + i] = gpu_w(p + 2 + i); }
        else if (op == 0x15) { if (len != 5 || etc++) gpu_bad++; else if (!(hit && gpu_mode == GM_NOCOPY)) gpu_etc(p, doit); bytes += 4 << 20; }
        else if (op != 0x10) gpu_bad++;
        p += len; n += len; if ((p & (gpu_size - 1)) == gpu_next) p = gpu_next;
    }
    if (p != gpu_next || eops != 3) gpu_bad++;
    if (!doit) { gpu_us = gpu_base + bytes / gpu_mbps; return; }
    uint64_t *D = (uint64_t *)(gpu_mem_a + GJ_DST);
    if (hit && gpu_mode == GM_CORRUPT) D[0] ^= 1;
    if (gpu_mode == GM_MID && gpu_jobs >= gpu_at) D[777] ^= 1;
    if (hit && gpu_mode == GM_GUARD) D[GJ_COPY / 8 + 9] = 0;
    if (hit && gpu_mode == GM_SRC) ((uint64_t *)(gpu_mem_a + GJ_SRC))[7000] = 0;
    gpu_rd = gpu_next; *(volatile uint32_t *)gpu_rp = gpu_rd; gpu_total += bytes;
}
static volatile uint32_t gpu_lk; static void gpu_take(void) { while (__atomic_exchange_n(&gpu_lk, 1, __ATOMIC_ACQUIRE)) { } } static void gpu_give(void) { __atomic_store_n(&gpu_lk, 0, __ATOMIC_RELEASE); }   // la llaman varios hilos de verdad
static void gpu_step1(void) { if (gpu_pend && clock_us >= gpu_due) { gpu_pend = 0; gpu_exec(1); } }
static void gpu_step(void) { gpu_take(); gpu_step1(); gpu_give(); }
static uint64_t gpu_map(ARGS)
{
    (void)f; gpu_maps++;
    if (a > 6) return 0x80d17000ull; if (b > 7) return 0x80d17001ull;
    if (!c || !d || !e) { gpu_bad += 100; return 0x80d17004ull; }
    if (d & (d - 1)) return 0x80d17002ull; if (c & 255) return 0x80d17003ull; if (e & 3) return 0x80d17004ull;
    if (!gpu_in(c, d * 4, 0, GJ_RPTR) || !gpu_in(e, 4, GJ_RPTR, GJ_RECS)) gpu_bad++;
    if (gpu_busy >> a & 1) return 0x80d170ffull;
    gpu_ring = c; gpu_size = (uint32_t)d; gpu_rp = e; gpu_rd = 0; return gpu_vq = a * 8 + b + 1;
}
static uint64_t gpu_ding1(uint64_t b)
{
    gpu_step1(); gpu_jobs++;
    if (gpu_pend) gpu_bad++;               // nunca dos en vuelo
    if (b >= gpu_size) { gpu_bad++; return 0; }
    gpu_next = (uint32_t)b; gpu_t = clock_us; gpu_exec(0); bool hit = gpu_mode && gpu_jobs == gpu_at;
    if (gpu_mode == GM_SLOW && gpu_jobs >= gpu_at) gpu_us = 9500;
    gpu_due = hit && gpu_mode == GM_HANG ? ~0ull : clock_us + (hit && gpu_mode == GM_LATE ? 40000 : gpu_us + 10); gpu_pend = 1; return 0;
}
static uint64_t gpu_ding(uint64_t b) { gpu_take(); uint64_t r = gpu_ding1(b); gpu_give(); return r; }
static uint64_t s7(ARGS) { if (gpu_on && gpu_vq && a == gpu_vq) return gpu_ding(b); return MIX(2007); }
static uint64_t s9(ARGS) { if (gpu_on) return gpu_map(a, b, c, d, e, f); return MIX(2009); }
SF(0) SF(1) SF(2) SF(3) SF(4) SF(5) SF(6) SF(8) SF(10) SF(11) SF(12) SF(13) SF(14) SF(15) SF(16)
// Sonido simulado: puertos que tardan lo que dura su bloque y apuntan lo que les llega.
static uint32_t au_opens, au_n, au_chan = 8; static uint64_t au_ptr; static int32_t au_h[4]; static const void *au_last[4];
static uint64_t a0(ARGS) { NOARGS; return 0x20000000ull | (uint32_t)b << 16 | ++au_opens; }
static uint64_t a1_(ARGS) { NOARGS; return 0; }
static uint64_t a2_(ARGS) { NOARGS; au_n++; au_h[0] = (int32_t)a; au_last[0] = (void *)b; return 256; }
static uint64_t a3_(ARGS) { NOARGS; au_n++; for (uint32_t i = 0; i < (uint32_t)b && i < 4; i++) { au_h[i] = *(int32_t *)(a + i * 16); au_last[i] = *(void **)(a + i * 16 + 8); } au_ptr = a; return 256; }
static uint64_t a4_(ARGS) { NOARGS; return 0 * a; }
static uint64_t a5_(ARGS) { NOARGS; ((uint32_t *)b)[0] = 1 | au_chan << 16; return 0; }
static const hs_fn lib[HS_NFUNC] = { l0, l1, l2, l3, l4, ld, g0, g1, g2, g3, g4, g5, g6,
    o0, o1, o2, o3, o4, o5, o6, o7, o8, o9, o10, o11, o12, o13, o14, o15, o16, o17, o18, o19, o20, o21, o22, o23, o24, o25, o26, o27, o28, o29, o30, o31, o32, o33, o34, o35, o36, o37, o38, o39, o40, o41, o42, o43, o44, o45, o46, o47, o48, o49, o50, o51, o52, o53, o54, o55, o56, o57, o58, o59, o60, o61, o62, o63,
    t0, t1, t2, t3, t4, t5, t6, t7, t8, t9, t10, t11, t12, t13,
    s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, s12, s13, s14, s15, s16 
#ifdef CADENA
    , a0, a1_, a2_, a3_, a4_, a5_
#endif
};
static int trk_bind, trk_loaded;
static char inv_fake[INV_N];   // direcciones inventadas para el inventario
// El cargador: rellena los punteros del juego (huecos 200+fn), como el enlazador de la consola.
static uint64_t ld(ARGS)
{
    NOARGS;
    if ((a & 0xffff) == 0xED && trk_bind) { for (int i = 0; i < 6; i++) __atomic_store_n(&game[220 + i], (uint64_t)lib[20 + i], __ATOMIC_SEQ_CST); __atomic_store_n(&trk_loaded, 1, __ATOMIC_SEQ_CST); return 0; }
    if ((a & 0xffff) != 0xEB) return a * 3;
    if (load_err) return 0x805a1000ull;
    for (int i = 0; i < 7; i++) if (load_bind >> i & 1) __atomic_store_n(&game[206 + i], (uint64_t)lib[6 + i], __ATOMIC_SEQ_CST);
    __atomic_store_n(&dlg_loaded, 1, __ATOMIC_SEQ_CST);
    return 0;
}
static int missing = -1;
static void *sym(int32_t m, const char *n, int32_t *err)
{
    (void)m;
    for (int i = 0; i < HS_NFUNC; i++) if (mw_eq(n, hs_f[i].name) && i != missing) return (void *)lib[i];
    for (int i = 0; i < INV_N; i++) if (mw_eq(n, inv_f[i].name)) return &inv_fake[i];
    *err = (int32_t)0x80020003; return NULL;
}
static bool range(uint64_t p, uint64_t *s, uint64_t *e, int32_t *prot)
{
    if (p >= (uint64_t)eyes && p < (uint64_t)eyes + sizeof eyes) { *s = (uint64_t)eyes; *e = *s + sizeof eyes; *prot = eyes_no ? 0 : 0x33; return true; }
    uint64_t b = (uint64_t)game;
    if (p < b || p >= b + (N * 8ull)) return false;
    uint64_t k = (p - b) / HS_PAGE; *s = b + k * HS_PAGE; *e = *s + HS_PAGE; *prot = page_prot[k]; return true;
}
static int32_t protect(uint64_t page, size_t size, int32_t prot)
{
    protect_calls++;
    if (protect_fail) return (int32_t)0x8002000d;
    if (size != HS_PAGE || (page & (HS_PAGE - 1)) || !(prot & HS_R)) bad_write++;
    page_prot[(page - (uint64_t)game) / HS_PAGE] = prot; return 0;
}
// --- v1.23: memoria y archivos simulados ---
static uint8_t med_raw[MD_BYTES + 64]; static int mem_no, open_err, write_fail_at, writes, closes, opens; static uint32_t open_pair; static void (*on_write)(void);
static uint8_t disk[4][MD_BYTES + 1024]; static uint32_t disk_n[4];
static bool f_memory(void) { if (mem_no) return false; md_buf = ((uint64_t)med_raw + 63) & ~63ull; return true; }
static uint64_t f_unix(void) { return 1766700000000000ull + clock_us; }
static int32_t f_open(uint32_t p) { opens++; if (open_err || p > 3 || disk_n[p]) return (int32_t)0x80020011; open_pair = p; return (int32_t)p; }
static int32_t f_write(int32_t fd, const void *b, uint32_t n) { void (*w)(void) = on_write; if (w) w(); if (++writes == write_fail_at || disk_n[fd] + n > sizeof disk[0]) return (int32_t)0x8002001c; for (uint32_t i = 0; i < n; i++) disk[fd][disk_n[fd]++] = ((const uint8_t *)b)[i]; return 0; }
static int32_t f_close(int32_t fd) { (void)fd; closes++; return 0; }
static int prep_ok = 1, prep_n;
static void f_notify(const char *t) { mw_s("NOTIF "); mw_s(t); mw_c('\n'); mw_flush(); }
static bool f_prepare(uint32_t *u) { prep_n++; *u = 0x10000001; return prep_ok; }
static void (*real_sleep)(void);
static void service(void)     // una vuelta del hilo de observacion, en el mismo orden que main.c
{
    const uint64_t s[1][2] = {{ (uint64_t)game, (uint64_t)game + (N * 8ull) }};
    uint32_t rq = hs_request();
    hs_update_lib(HS_DIALOG, __atomic_load_n(&dlg_loaded, __ATOMIC_SEQ_CST) ? 9 : -1);
    if (trk_bind) hs_update_lib(HS_TRACKER, __atomic_load_n(&trk_loaded, __ATOMIC_SEQ_CST) ? 11 : -1);
    hs_tick(s, 1);
    hs_done(rq);
}
static void f_sleep(uint32_t us) { __atomic_add_fetch(&clock_us, us, __ATOMIC_RELAXED); if (real_sleep) real_sleep(); else if (svc) service(); }
X void d_service(void) { service(); }
X void d_sleepcb(void (*f)(void)) { real_sleep = f; }
X void d_set(int s, int bind, int err) { svc = s; load_bind = (uint32_t)bind; load_err = err; }
X void d_sysmodule(void) { __atomic_store_n(&game[205], (uint64_t)ld, __ATOMIC_SEQ_CST); hs_update_lib(HS_SYSMODULE, 8); service(); }
X void o_libs(int32_t m) { for (int l = HS_CAMERA; l < HS_NLIB; l++) hs_update_lib(l, m); hs_update_lib(HS_SYSMODULE, 8); service(); }
X void o_val(uint32_t v) { ob_val = v; }
X int o_n(void) { return OB_N; }
X int o_first(void) { return OB_FIRST; }
X int o_out(int i) { return ob_k[i].out; }
X int o_words(int i) { return ob_k[i].words; }
X uint32_t o_camgaps(void) { return ob_cam_gaps; }
X uint32_t o_camfakes(void) { return ob_cam_fakes; }
X uint32_t o_gapcalls(int i) { return ob_gap_calls[i]; }
X int o_inv(const char *n, int slot) { for (int i = 0; i < INV_N; i++) if (mw_eq(n, inv_f[i].name)) { game[slot] = (uint64_t)&inv_fake[i]; return 1; } return 0; }
X void o_invrun(uint32_t libs) { const uint64_t s[1][2] = {{ (uint64_t)game, (uint64_t)game + (N * 8ull) }}; inv_run(libs, s, 1); }
X int o_same(const uint64_t *copy) { int d = 0; for (int i = 0; i < N; i++) d += copy[i] != game[i]; return d; }
X void o_copy(uint64_t *copy) { for (int i = 0; i < N; i++) copy[i] = game[i]; }
X int d_opens(void) { return r_opens; }
X int d_rcalls(void) { return r_calls; }
X int d_rst(void) { return (int)r_st; }
X uint64_t d_now(void) { return clock_us; }
X void h_removef(void) { hs_remove(true); }
X void h_init(mw_api *m) { mw = *m; hs.disk = m->emit; mw.emit = md_emit; hs.symbol = sym; hs.range = range; hs.protect = protect; hs.now_us = now; hs.emit_now = md_emit; hs.sleep_us = f_sleep; fp.notify = f_notify; fp.prepare = f_prepare; fp.memory = f_memory; hs.unix_us = f_unix; hs.file_open = f_open; hs.file_write = f_write; hs.file_close = f_close; for (int i = 0; i < 4; i++) page_prot[i] = 1 | 2; }
X void h_prot(int page, int prot) { page_prot[page] = prot; }
X int  h_getprot(int page) { return page_prot[page]; }
X void h_fail(int v) { protect_fail = v; }
X void h_missing(int v) { missing = v; }
X void h_status(uint32_t v) { status = v; }
X int  h_bad(void) { return bad_write; }
X void h_bind(int slot, int fn) { __atomic_store_n(&game[slot], (uint64_t)lib[fn], __ATOMIC_SEQ_CST); }
X int  h_is(int slot, int fn) { return game[slot] == (uint64_t)lib[fn] ? 1 : game[slot] == (uint64_t)hs_hooks[fn] ? 2 : 0; }
X void h_module(int32_t m) { hs_update_lib(HS_HMD, m); }
X void h_tick(void) { const uint64_t s[1][2] = {{ (uint64_t)game, (uint64_t)game + (N * 8ull) }}; hs_next_scan = 0; hs_tick(s, 1); }
X void h_remove(void) { hs_remove(false); }
X void h_summary(void) { hs_summary(); }
X uint32_t h_calls(int f) { return hs_f[f].calls; }
X uint32_t h_dropped(void) { return hs_dropped; }
X int  h_inside(void) { return hs_inside; }
X uint64_t h_call(int slot, ARGS) { return ((hs_fn)__atomic_load_n(&game[slot], __ATOMIC_SEQ_CST))(a, b, c, d, e, f); }
// Llama sin parar por el puntero; devuelve cuantas respuestas no son las esperadas.
X uint64_t h_stress(int slot, int fn, uint64_t n, uint64_t seed)
{
    uint64_t bad = 0;
    for (uint64_t i = 0; i < n; i++) {
        uint64_t a = seed + i, b = i * 7, c = ~i, d = i << 20, e = seed ^ i, f = i * i;
        if (h_call(slot, a, b, c, d, e, f) != lib[fn](a, b, c, d, e, f)) bad++;
    }
    return bad;
}
static volatile int stop_flip; static uint64_t flips;
X void h_flipstop(void) { stop_flip = 1; }
X uint64_t h_flip(int slot, int fn)   // instala y retira sin parar mientras otros llaman
{
    uint64_t at = (uint64_t)&game[slot];
    page_prot[slot * 8 / HS_PAGE] = 1;
    while (!stop_flip) {
        if (hs_swap(at, (uint64_t)lib[fn], (uint64_t)hs_hooks[fn]) != 0) bad_write++;
        hs_drain();
        if (hs_swap(at, (uint64_t)hs_hooks[fn], (uint64_t)lib[fn]) != 0) bad_write++;
        flips++;
    }
    return flips;
}

X void p_init(int spoof) { fp_init(spoof); }
X void p_prep(int v) { prep_ok = v; }
X int  p_prepn(void) { return prep_n; }
X int  p_state(void) { return fp_st; }
X int  p_cfg(const char *b) { return cfg_spoof(b); }
X uint32_t h_fakes(void) { return hs_fakes; }
X void h_advance(uint64_t us) { __atomic_add_fetch(&clock_us, us, __ATOMIC_RELAXED); }
// Un segundo de juego: `calls` consultas y una vuelta del hilo de observacion.
X void p_second(int slot, int calls, int thread_runs)
{
    static uint32_t w[8];
    for (int i = 0; i < calls; i++) h_call(slot, (uint64_t)w, 0, 0, 0, 0, 0);
    __atomic_add_fetch(&clock_us, 1000000, __ATOMIC_RELAXED);
    if (thread_runs) { hs_drain(); fp_tick(hs_rate_tick()); }
}
X void h_fakewin(int64_t us) { if (us) hs_fake_start(now() + (uint64_t)us, 0x10000001); else hs_fake_stop(); }
// Cada respuesta debe ser entera real o entera fingida, nunca una mezcla.
X uint64_t h_stress_info(int slot, uint64_t n)
{
    static const uint32_t rl[8] = { 2, 0x10000001, 0, 0, 0, 0, 0, 0 };
    static const uint32_t fk[8] = { 0, 0x10000001, 0, 1920, 1080, 13000u | (10000u << 16), 1, 0 };
    uint64_t bad = 0;
    for (uint64_t i = 0; i < n; i++) {
        uint32_t w[8]; int a = 0, b = 0;
        if (h_call(slot, (uint64_t)w, 0, 0, 0, 0, 0) != 0xFEED00000000ull) bad++;
        for (int k = 0; k < 8; k++) { a += w[k] == rl[k]; b += w[k] == fk[k]; }
        if (a != 8 && b != 8) bad++;
    }
    return bad;
}

// --- v1.18 ---
X void i_real(uint32_t e, uint32_t o) { byh_err = e; open_ok = o; }
X void i_trk(int v) { trk_bind = v; }
X uint64_t i_game(int slot) { return (uint64_t)&game[slot]; }
X uint32_t i_fakes(void) { return hs_byh_fakes; }
X uint32_t i_stage(void) { return hs_stage; }
X int i_handle(void) { return hs_handle; }
X int i_trfirst(void) { return TR_FIRST; }
X int i_trn(void) { return TR_N; }
X int i_trlib(int k) { return hs_f[TR_FIRST + k].lib; }
X uint64_t i_trstress(int slot, uint64_t n, uint64_t seed) {
    uint64_t bad = 0;
    for (uint64_t i = 0; i < n; i++) for (int k = 0; k < TR_N; k++) {
        uint64_t a = seed + i, b = i * 7, c = ~i, d = i << 20, e = seed ^ i, f = i * i;
        if (h_call(slot + k, a, b, c, d, e, f) != lib[TR_FIRST + k](a, b, c, d, e, f)) bad++;
    }
    return bad;
}
// Funcion con decimales y 10 argumentos: los que no caben en registros van en la pila.
typedef double (*mixfn)(double, uint64_t, float, uint64_t, double, uint64_t, uint64_t, double, uint64_t, double);
static double mixreal(double a, uint64_t b, float c, uint64_t d, double e, uint64_t f, uint64_t g, double h, uint64_t i, double j)
{ return a * 2 + (double)b * 3 + c * 5 + (double)d * 7 + e * 11 + (double)f * 13 + (double)g * 17 + h * 19 + (double)i * 23 + j * 29; }
X int i_mix(void) {
    hs_fn keep = hs_f[TR_FIRST + 6].real; hs_f[TR_FIRST + 6].real = (hs_fn)(void *)mixreal;
    mixfn q = (mixfn)(void *)hs_hooks[TR_FIRST + 6]; int ok = 1;
    for (int i = 0; i < 1000; i++) ok &= q(i + .5, 2, 3.25f, i, 5.5, 6, 7, 8.125, 9, i) == mixreal(i + .5, 2, 3.25f, i, 5.5, 6, 7, 8.125, 9, i);
    hs_f[TR_FIRST + 6].real = keep; return ok;
}

// --- v1.19 ---
X void v_err(uint32_t e) { ob_err = e; }
X uint32_t v_part(void) { return hs_part; }
X uint32_t v_fov(void) { return ob_fov_fakes; }
X uint32_t v_eye(void) { return ob_eye_fakes; }
X int v_stopped(void) { return (int)hs_stopped; }
X int v_faking(void) { return hs_faking(); }
X int v_trk(void) { const uint64_t s[1][2] = {{ (uint64_t)game, (uint64_t)game + (N * 8ull) }}; return inv_tracker(11, s, 1); }

// --- v1.20 ---
static int wake_n, wake_err; static uint64_t wake_eq; static int32_t wake_id;
static int32_t f_wake(uint64_t eq, int32_t id) { wake_n++; wake_eq = eq; wake_id = id; return wake_err ? (int32_t)0x80020003 : 0; }
X void w_init(int err) { hs.wake = f_wake; wake_err = err; }
X void w_vb(int v) { sim_vb = v; }
X int w_wakes(void) { return wake_n; }
X uint64_t w_eq(void) { return wake_eq; }
X int w_id(void) { return wake_id; }
X uint32_t w_real(int i) { return real_n[i]; }
X void w_tick(void) { vr_tick(); hs_drain(); }
X int w_port(void) { return vr_port; }
X uint32_t w_held(void) { return vr_held; }
X uint32_t w_samples(void) { return vr_samples; }
X int w_ok(void) { return vr_ok_at != 0; }
X int w_lock(void) { return (int)vr_lock_v; }
X uint32_t w_released(void) { return vr_released; }
X uint32_t w_nosync(void) { return vr_nosync; }
X int w_keep(int i) { return ob_keep(OB_FIRST + i); }
X void w_decode(const uint32_t *t, uint64_t *o) { vr_tex k; vr_decode(t, &k); o[0] = k.addr & ((1ull << 46) - 1); o[1] = k.w; o[2] = k.h; o[3] = k.pitch; o[4] = k.dfmt; o[5] = k.nfmt; o[6] = k.tile; o[7] = k.type; o[8] = k.slice; o[9] = k.bytes; }
// Pide un modo VR sin parar desde un hilo; devuelve respuestas que no son 0 ni NO DISPONIBLE.
X uint64_t w_modes(uint64_t port, uint64_t mode, uint64_t n) { uint64_t bad = 0; for (uint64_t i = 0; i < n; i++) { uint64_t r = h_call(427, port, 0, mode, 0, 0, 0); bad += r != 0 && r != 0x80290019ull; } return bad; }
// Un juego que entrega fotogramas: dos juegos de etiqueta; espera a que se libere la que va a reutilizar.
X int w_game(uint64_t param, uint64_t pose, const uint64_t *labels, int nl, int frames, int late)
{
    for (int i = 0; i < frames; i++) {
        volatile uint64_t *l = (volatile uint64_t *)labels[i % nl]; int spin = 0;
        while (*l) { hs.sleep_us(100); w_tick(); if (++spin > 2000) return i; }
        ((uint64_t *)param)[7] = (uint64_t)l;
        if (!late) *l = 1;                     // la GPU termina antes de entregar
        if (h_call(430, param, pose, (uint64_t)i, 0, 0, 0) != 0) return -1;
        if (late) { w_tick(); *l = 1; }        // o despues
        h_advance(16683);
    }
    return frames;
}

// --- v1.22 ---
static uint8_t gpu_img[CAM_IMG]; static int gpu_no, gpu_n;
static uint64_t f_gpu(uint32_t n) { gpu_n++; return gpu_no || n > sizeof gpu_img ? 0 : (uint64_t)gpu_img; }
X void c_gpu(int no) { gpu_no = no; hs.gpu_mem = f_gpu; }
X int c_gpun(void) { return gpu_n; }
X uint64_t c_img(void) { return (uint64_t)gpu_img; }
X int c_refs(void) { return cam_refs; }
X uint32_t c_head(void) { return head_n; }
X uint32_t c_real(void) { return vr_real_n; }
X int c_need(int i) { return ob_need(OB_FIRST + i); }
X uint32_t c_dialogs(void) { return dl_count; }
// Un hilo de camara: abre, configura, inicia, pide imagenes y cierra. Devuelve respuestas inesperadas.
X uint64_t c_cycle(uint64_t cfg, uint64_t st, uint64_t fd, uint64_t n)
{
    uint64_t bad = 0;
    for (uint64_t i = 0; i < n; i++) {
        uint32_t h = (uint32_t)h_call(401, 0xff, 0, 0, 0, 0, 0);
        bad += h != CAM_H; bad += h_call(443, h, cfg, 0, 0, 0, 0) != 0; bad += h_call(405, h, st, 0, 0, 0, 0) != 0;
        ((uint32_t *)fd)[0] = 584; ((uint32_t *)fd)[1] = 0x10;
        uint32_t r = (uint32_t)h_call(442, h, fd, 0, 0, 0, 0); bad += r != 0 && r != CAM_E_NOT_START;   // otro hilo pudo cerrar
        bad += h_call(402, h, 0, 0, 0, 0, 0) != 0;
    }
    return bad;
}
X void v_trkerr(uint32_t e) { trk_err = e; }

// --- v1.23 ---
X void e_trap(void (*f)(void), int n) { trap_n = n; trap = f; }
X void e_step(uint32_t us) { now_step = us; }
X void e_mem(int no) { mem_no = no; if (!no) f_memory(); }
X void e_disk(int oe, int wf) { open_err = oe; write_fail_at = wf; }
X uint32_t m_poll(void) { gpu_step(); gj_poll(); return md_poll(); }
X uint64_t e_file(int p) { return (uint64_t)disk[p]; }
X uint32_t e_size(int p) { return disk_n[p]; }
X void e_onwrite(void (*f)(void)) { on_write = f; }
X int e_opens(void) { return opens; }
X int e_closes(void) { return closes; }
X uint64_t e_real0(void) { return vr_real_first; }
X void e_yaw(uint64_t at, float *o) { rot_pose(rot_yaw(at), 0.0315f, o); }
X int m_where(uint64_t v) { return md_where(v); }
X uint64_t m_start(int k) { return md_start(k); }
X int m_plan(int k) { return md_plan[k].turned | md_plan[k].full << 1; }
X int m_quiet(void) { return (int)md_quiet; }
X uint32_t m_busy(void) { return md_busy; }
X uint32_t m_go(void) { return md_go; }
X uint32_t m_head(void) { return md_head; }
X void m_sethead(uint32_t v) { md_head = v; }
X uint32_t m_lost(void) { return md_ev_lost; }
X uint32_t m_skipped(void) { return md_skipped; }
X uint32_t m_ram(void) { return md_ram_n; }
X uint32_t m_ramlost(void) { return md_ram_lost; }
X uint32_t m_filest(void) { return md_file; }
X uint64_t m_stat(int k, int f) { const md_stat *p = &md_st[k]; return f == 0 ? p->n : f == 1 ? p->us : f == 2 ? p->max : f == 3 ? p->late20 : f == 4 ? p->own : f == 5 ? p->own_max : p->vbl; }
X void m_emit(const char *b, uint64_t n) { md_emit(b, n); }
X void m_gnm(int m) { hs_update_lib(HS_GNM, m); }
X uint32_t m_looks(void) { return gn_looks; }
X uint32_t m_nfound(void) { return gn_nfound; }
X uint32_t m_hit(void) { return gn_hit; }
X int m_need(int i) { return ob_need(GN_FIRST + i); }
// Envio con 10 argumentos y decimales por el gancho: nada debe cambiar.
X int m_mix(int k) {
    hs_fn keep = hs_f[GN_FIRST + k].real; hs_f[GN_FIRST + k].real = (hs_fn)(void *)mixreal;
    mixfn q = (mixfn)(void *)hs_hooks[GN_FIRST + k]; int ok = 1;
    for (int i = 0; i < 1000; i++) ok &= q(i + .5, 2, 3.25f, i, 5.5, 6, 7, 8.125, 9, i) == mixreal(i + .5, 2, 3.25f, i, 5.5, 6, 7, 8.125, 9, i);
    hs_f[GN_FIRST + k].real = keep; return ok;
}
X uint64_t m_stress(int slot, uint64_t n, uint64_t seed) {
    uint64_t bad = 0;
    for (uint64_t i = 0; i < n; i++) for (int k = 0; k < GN_N; k++) {
        uint64_t a = seed + i, b = i * 7, c = ~i, d = i << 20, e = seed ^ i, f = i * i;
        if (h_call(slot + k, a, b, c, d, e, f) != lib[GN_FIRST + k](a, b, c, d, e, f)) bad++;
    }
    return bad;
}
X uint64_t e_since(uint64_t a, uint64_t b) { return hs_since(a, b); }

// --- v1.25 ---
X void j_on(int mode, int at, uint32_t busy, uint32_t mbps) { gpu_mem_a = ((uint64_t)gpu_raw + 0xffff) & ~0xffffull; gj_mem = gpu_mem_a; gj_prepare(); gpu_on = 1; gpu_mode = mode; gpu_at = at; gpu_busy = busy; if (mbps) gpu_mbps = mbps; }
X int j_bad(void) { return gpu_bad; }
X int j_jobs(void) { return gpu_jobs; }
X int j_maps(void) { return gpu_maps; }
X int j_pend(void) { return gpu_pend; }
X uint32_t j_state(void) { return gj_state; }
X uint32_t j_why(void) { return gj_why; }
X uint32_t j_top(void) { return gj_top; }
X uint32_t j_done(int i) { return gj_done_n[i]; }
X uint32_t j_final(void) { return gj_final; }
X uint32_t j_pipe(void) { return gj_pipe; }
X uint32_t j_skip(void) { return gj_skip; }
X uint64_t j_late(void) { return gj_late_at; }
X uint64_t j_us(void) { return gpu_us; }
X void j_avoid(uint32_t p) { gj_avoid = p; }
X uint32_t j_avoided(void) { return gj_avoid; }
X void j_queues(uint64_t q) { gn_queues = q; }
X int j_level(int k) { return md_plan[k].level | md_plan[k].load << 4 | md_plan[k].turned << 8 | md_plan[k].full << 9; }
// Construye una orden de cada escalon y cuenta las palabras utiles; el hueco debe quedar lleno y bien cerrado.
X int j_disp(void) { return gpu_disp; }
X uint32_t j_words(int lvl) { static uint32_t w[GJ_SLOT_DW + 1]; w[GJ_SLOT_DW] = 0x5a5a5a5a; uint32_t u = gj_build(w, (uint32_t)lvl, gj_mem + GJ_RECS, 1); return w[GJ_SLOT_DW] == 0x5a5a5a5a && ((w[u] >> 16 & 0x3fff) + 2 == GJ_SLOT_DW - u) ? u : 0; }

#ifdef CADENA
// --- v1.26: cadena minima ---
typedef int32_t (*k_sendfn)(const void *, uint32_t, uint32_t, uint32_t);
static k_sendfn k_send; static uint8_t k_in[64][256]; static int32_t k_len[64]; static uint32_t k_src[64], k_w, k_r; static uint16_t k_prt[64];
static int32_t k_recv(void *b, uint32_t n, uint32_t *ip, uint16_t *port) { if (k_r == k_w) return -1; uint32_t i = k_r++ & 63; for (uint32_t j = 0; j < n && j < 256; j++) ((uint8_t *)b)[j] = k_in[i][j]; *ip = k_src[i]; *port = k_prt[i]; return k_len[i]; }
static int32_t k_out(const void *b, uint32_t n, uint32_t ip, uint16_t port) { return k_send ? k_send(b, n, ip, port) : -1; }
X void k_init(k_sendfn f) { k_send = f; cad.recv = k_recv; cad.send = k_out; }
X void k_feed(const uint8_t *b, int32_t n, uint32_t ip, uint32_t port) { uint32_t i = k_w & 63; for (int32_t j = 0; j < n && j < 256; j++) k_in[i][j] = b[j]; k_len[i] = n; k_src[i] = ip; k_prt[i] = (uint16_t)port; k_w++; cad_listen(); }
X uint64_t k_eye(int i) { return (uint64_t)eyes[i]; }
X void k_noread(int v) { eyes_no = v; }
X uint32_t k_work(void) { return cad_worker(); }
X uint64_t k_loop(volatile int *stop) { uint64_t n = 0; while (!*stop) { cad_worker(); n++; } return n; }
X uint32_t a_n(int i) { return i == 0 ? sn_blocks : i == 1 ? sn_sent : i == 2 ? sn_muted : i == 3 ? sn_src : i == 4 ? sn_w : i == 5 ? sn_np : i == 6 ? sn_p[0].fmt : i == 7 ? sn_p[0].len : i == 8 ? sn_p[0].known : i == 9 ? au_n : sn_skip; }
X uint64_t a_last(int i) { return (uint64_t)au_last[i]; }
X uint64_t a_zero(void) { return (uint64_t)sn_zero; }
X void a_send(void) { sn_send(); }
X void a_chan(uint32_t c) { au_chan = c; }
X uint32_t k_flat(int i) { return i == 0 ? cad_flat_n : i == 1 ? cad_flat_ab : cad_flat_go; }
X uint32_t k_state(void) { return cad_st; }
X uint32_t k_level(void) { return cad_level_now; }
X void k_setlevel(uint32_t v) { cad_level_now = v; }
X uint32_t k_auto(void) { return cad_auto_level; }
X uint32_t k_down(void) { return cad_down; }
X uint32_t k_n(int i) { return i == 0 ? cad_sent_fr : i == 1 ? cad_sent_pk : i == 2 ? cad_aborts : i == 3 ? cad_badtex : i == 4 ? cad_rx_n : i == 5 ? cad_rx_bad : i == 6 ? cad_drops : i == 7 ? cad_joins : cad_err_pk; }
X void k_head(uint64_t t, float *q) { cad_head(t, q); }
X int k_alive(void) { return cad_alive(hs.now_us()); }
X uint32_t k_at(uint32_t x, uint32_t y, uint32_t p) { return cad_at(x, y, p); }
X int k_geo(uint32_t l, uint32_t w, uint32_t h, const float *uv, uint32_t *o) { static cad_geo g; bool ok = cad_make(&g, l, w, h, uv); o[0] = g.nblk; o[1] = g.nrows; uint32_t m = 0; for (uint32_t i = 0; i < g.nrows; i++) if (g.row[i].n > m) m = g.row[i].n; o[2] = m; return ok; }
X uint64_t k_enc(const uint8_t *p) { return cad_enc(p); }
X uint32_t k_stop(void) { return hs_stopped; }
X uint64_t k_real0(void) { return vr_real_first; }
#endif
