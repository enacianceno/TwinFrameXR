// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint_ganchos.h: ganchos propios de Farpoint (fp-0.2); que hacen y que no, en farpoint.h. Lo incluye hookslots.h detras de observe.h.
#pragma once
// Que se copia al registro de lo que senala un argumento: cual, cuantas palabras, y si es salida (se lee despues de una respuesta buena).
static const struct { int8_t n, dump, words, out; } fo_k[FO_N] = {
    [FO_OVER] = { 5, -1, 0, 0 }, [FO_RESET] = { 1, -1, 0, 0 }, [FO_LIGHT] = { 2, 1, 1, 0 }, [FO_INFO] = { 2, 1, 7, 1 }, [FO_AINIT] = { 1, -1, 0, 0 }, [FO_AOPEN] = { 6, -1, 0, 0 }, [FO_ACLOSE] = { 1, -1, 0, 0 },
    [FO_AOUTS] = { 2, 0, 8, 0 }, [FO_ADEF] = { 1, 0, 8, 1 }, [FO_POPEN] = { 3, 1, 8, 0 }, [FO_PCLOSE] = { 1, -1, 0, 0 }, [FO_PSET] = { 4, 2, 1, 0 }, [FO_PADV] = { 1, -1, 0, 0 }, [FO_PPUSH] = { 2, -1, 0, 0 }, [FO_PFLUSH] = { 1, -1, 0, 0 },
    [FO_BED] = { 5, -1, 0, 0 }, [FO_ORES] = { 2, 1, 1, 1 }, [FO_OUNRES] = { 2, -1, 0, 0 }, [FO_OSET] = { 4, 3, 12, 0 }, [FO_PCAPS] = { 3, 1, 8, 1 }, [FO_ATERM] = { 0, -1, 0, 0 },
};
#define FO_LINES 24u      // por funcion: las 4 primeras y los cambios de respuesta
static volatile uint32_t fo_ret[FO_N], fo_lines[FO_N];
static void fo_words(hs_txt *x, const char *s, uint64_t p, uint32_t n)
{
    if (!p) return;
    tx_s(x, s); if ((p & 3) || !vr_can(p, n * 4, HS_R, NULL)) { tx_s(x, "ilegible"); return; }
    for (uint32_t i = 0; i < n; i++) { if (i) tx_c(x, ','); tx_x(x, ((const volatile uint32_t *)p)[i]); }
}
static void fo_note(int k, uint32_t n, const uint64_t *a, uint64_t r, uint64_t more)
{
    uint32_t v = (uint32_t)r; bool err = (int32_t)v < 0, was = __atomic_exchange_n(&fo_ret[k], v, __ATOMIC_RELAXED) != v;
    bool plain = k == FO_AOUTS || k == FO_AOPEN;      // su respuesta es un numero que cambia siempre: solo cuenta el paso a error
    if (n > 4 && !(was && (err || !plain))) return;
    if (__atomic_add_fetch(&fo_lines[k], 1, __ATOMIC_RELAXED) > FO_LINES) return;
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "FP "); tx_s(&x, hs_f[FO_FIRST + k].name); tx_s(&x, " #"); tx_u(&x, n); tx_c(&x, '(');
    for (int i = 0; i < fo_k[k].n; i++) { if (i) tx_c(&x, ','); if (a[i] >> 32) tx_s(&x, "puntero"); else tx_x(&x, (uint32_t)a[i]); }
    if (k == FO_AOPEN) { tx_c(&x, ','); tx_x(&x, (uint32_t)more); }
    tx_s(&x, ") -> "); tx_x(&x, v); int d = fo_k[k].dump; if (d >= 0 && (!fo_k[k].out || !err)) fo_words(&x, " datos=", a[d], (uint32_t)fo_k[k].words);
    if (k == FO_POPEN && !err) fo_words(&x, " puerto=", a[2], 1);
    if (k == FO_PCAPS && !err) fo_words(&x, " cuantos=", a[2], 1);
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
static uint64_t fo_pass(int k, HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); hs_func *f = &hs_f[FO_FIRST + k]; uint32_t n = __atomic_add_fetch(&f->calls, 1, __ATOMIC_RELAXED);
    uint64_t r = f->real(a1, a2, a3, a4, a5, a6); const uint64_t a[6] = { a1, a2, a3, a4, a5, a6 };
    fo_note(k, n, a, r, 0); __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r;
}
#define FO_DEF(i) static __attribute__((noinline)) uint64_t fo_hook_##i(HS_ARGS) { return fo_pass(i, a1, a2, a3, a4, a5, a6); }
FO_DEF(1) FO_DEF(2) FO_DEF(3) FO_DEF(4) FO_DEF(8) FO_DEF(9) FO_DEF(10) FO_DEF(11) FO_DEF(12) FO_DEF(13) FO_DEF(14) FO_DEF(15) FO_DEF(16) FO_DEF(19) FO_DEF(20)
// --- entregas de imagen ---
static volatile uint32_t fo_over_n;
static bool fo_say(uint32_t n, uint32_t kind)      // las 3 primeras, una por minuto y los cambios de forma
{
    static volatile uint32_t was, lines; bool c = __atomic_exchange_n(&was, kind, __ATOMIC_RELAXED) != kind;
    return (n <= 3 || c || n % 3600 == 0) && __atomic_add_fetch(&lines, 1, __ATOMIC_RELAXED) <= 60;
}
static void fo_dump(const char *s, uint64_t p, uint32_t n)      // de 16 en 16 palabras
{
    for (uint32_t i = 0; i < n; i += 16) { hs_txt x; x.n = 0; tx_s(&x, i ? "          " : s); fo_words(&x, " ", p + i * 4, n - i < 16 ? n - i : 16); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
}
static void fo_tex(const char *s, uint64_t td)
{
    hs_txt x; x.n = 0; tx_s(&x, s); if ((td & 3) || !td || !vr_can(td, 32, HS_R, NULL)) tx_s(&x, " sin textura legible");
    else { vr_tex v; vr_decode((const uint32_t *)td, &v); tx_s(&x, " tamano="); tx_u(&x, v.w); tx_c(&x, 'x'); tx_u(&x, v.h); tx_s(&x, " paso="); tx_u(&x, v.pitch); tx_s(&x, " formato="); tx_u(&x, v.dfmt); tx_s(&x, " organizacion="); tx_u(&x, v.tile); tx_s(&x, " canales="); tx_x(&x, ((const uint32_t *)td)[3]); }
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
// StartMultilayer(capas, cuantas, comun, postura, flip, opcion). Capa de 0xa8 bytes: texturas +0, muestreador +0x20, uv +0x28, tipo +0x78. Comun: etiqueta +0, latencia +8.
static uint64_t fo_start_ml(uint64_t ls, uint32_t count, uint64_t common, uint64_t pose, uint64_t flip)
{
    uint32_t n = __atomic_add_fetch(&ml_n, 1, __ATOMIC_RELAXED);
    if ((ls & 7) || (common & 7) || (pose & 3) || !pose || count < 1 || count > 4 || !vr_can(ls, count * 0xa8, VR_RD, NULL) || !vr_can(common, 0x28, VR_RD, NULL)) return vr_start(true, 0, 0, flip);
    union { uint64_t q[12]; uint32_t w[24]; } p; const uint64_t *l = (const uint64_t *)ls; for (int i = 0; i < 12; i++) p.q[i] = 0;
    p.q[0] = l[0]; p.q[1] = l[1]; p.q[2] = l[4]; for (int i = 0; i < 4; i++) p.q[3 + i] = l[5 + i]; p.q[7] = *(const uint64_t *)common; p.w[16] = *(const uint32_t *)(common + 8);
    __atomic_add_fetch(&fl_n, 1, __ATOMIC_RELAXED); es_mark(ES_START, 0);
    if (fo_say(n, 0x100 + count)) {
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "FP CAPAS #"); tx_u(&x, n); tx_s(&x, " cuantas="); tx_u(&x, count); tx_s(&x, " flip="); tx_x(&x, (uint32_t)flip); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        for (uint32_t k = 0; k < count; k++) { const uint64_t c = ls + k * 0xa8; fo_tex("   izq", *(const uint64_t *)c); fo_tex("   der", *(const uint64_t *)(c + 8)); fo_dump("   capa:", c, 42); uint64_t far = *(const uint64_t *)(c + 0x70); if (far) fo_dump("   senalado en +0x70:", far, 16); }
        fo_dump("   comun:", common, 10); fo_dump("   postura:", pose, 14);
    }
    return vr_start(true, (uint64_t)&p, pose, flip);
}
// StartWithOverlay(param, postura, flip, segunda capa, opcion): los tres primeros, como Start. Segunda capa: texturas +0, muestreador +0x10, uv +0x18.
static __attribute__((noinline)) uint64_t fo_hook_over(HS_ARGS)
{
    (void)a6; __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); __atomic_add_fetch(&hs_f[FO_FIRST + FO_OVER].calls, 1, __ATOMIC_RELAXED); uint32_t n = __atomic_add_fetch(&fo_over_n, 1, __ATOMIC_RELAXED);
    if (__atomic_load_n(&hs_byh_fakes, __ATOMIC_SEQ_CST)) { __atomic_add_fetch(&hs_stage, 1, __ATOMIC_SEQ_CST); __atomic_add_fetch(&hs_nafter[FO_FIRST + FO_OVER], 1, __ATOMIC_RELAXED); }
    __atomic_add_fetch(&fl_n, 1, __ATOMIC_RELAXED); es_mark(ES_START, 0);
    if (fo_say(n, 0x200)) {
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "FP DOS CAPAS (WithOverlay) #"); tx_u(&x, n); tx_s(&x, " flip="); tx_x(&x, (uint32_t)a3); tx_s(&x, " opcion="); tx_x(&x, (uint32_t)a5); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        if (!(a1 & 7) && vr_can(a1, 0x60, HS_R, NULL)) { fo_tex("   escena izq", ((const uint64_t *)a1)[0]); fo_tex("   escena der", ((const uint64_t *)a1)[1]); } fo_dump("   escena:", a1, 24);
        if (!(a4 & 7) && vr_can(a4, 0x60, HS_R, NULL)) { fo_tex("   encima izq", ((const uint64_t *)a4)[0]); fo_tex("   encima der", ((const uint64_t *)a4)[1]); } fo_dump("   encima:", a4, 24);
        fo_dump("   postura:", a2, 14);
    }
    uint64_t r = vr_start(true, a1, a2, a3); __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r;
}
#define FO_HOOKS , fo_hook_over, fo_hook_1, fo_hook_2, fo_hook_3, fo_hook_4, (hs_fn)(void *)fo_hook_open7, fo_hook_6, fo_hook_7, fo_hook_8, fo_hook_9, fo_hook_10, fo_hook_11, fo_hook_12, fo_hook_13, fo_hook_14, fo_hook_15, fo_hook_16, fo_hook_17, fo_hook_18, fo_hook_19, fo_hook_20
