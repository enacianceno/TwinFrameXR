// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// medida.h: mide el ritmo del juego, nuestro propio coste y el trabajo de la GPU (v1.24, T2m; guion nuevo en v1.25, T2n).
// T2n: cabeza de frente y registro completo siempre; 3 escalones de carga (gpujob.h), cada uno con 8 tramos de 2 s con y sin ella.
// El guion de T2m sigue disponible con MD_T2M, solo para repetir sus pruebas en el PC.
// Lo incluye hookslots.h tras vrmode.h. Sustituye a eyecap.h: aqui no se copian imagenes ni se retienen etiquetas.
//
// - Aqui no se envia ninguna orden a la GPU (eso es gpujob.h). Los ganchos de envio (gnmtap.h) apuntan la hora y saltan a la funcion real.
// - 8 tramos de 4 s que cruzan cabeza (frente o girada 20 grados) y registro (completo o minimo). El orden es simetrico:
//   cada combinacion sale dos veces y la suma de sus puestos es la misma (9). Un calentamiento gradual no favorece a ninguna.
// - La postura sale solo de la hora y de la tabla: no hay estado compartido entre hilos.
// - Registro completo: texto, disco, linea por segundo, vigilancia de etiquetas y horas de envio.
//   Registro minimo: nada de eso. Solo lo imprescindible para mantener la VR, la hora de cada fotograma y contadores.
//   El texto que salga en un tramo minimo se guarda en memoria y se escribe en la pausa siguiente.
// - Los sucesos van a memoria (16 bytes cada uno) y al archivo medida_v125.bin al terminar la VR. Se analizan en el PC.
#pragma once
#ifdef MD_CLOCK
static uint64_t md_tsc(void) { return __atomic_load_n(&MD_CLOCK, __ATOMIC_RELAXED); }
#else
static uint64_t md_tsc(void) { uint32_t a, d; __asm__ volatile("rdtsc" : "=a"(a), "=d"(d)); return (uint64_t)d << 32 | a; }
#endif

// --- guion --------------------------------------------------------------------------------
#ifdef MD_T2M
#define MD_N       8
#define MD_BLK_US  4000000ull
#define MD_NAME    "T2m"
#elif defined PARTIDA                 // v1.37: tramos seguidos de 6 minutos, sin final: tras el 40 se vuelve al 1 (hasta la v1.36, 40 de 90 s y se acababa la VR a la hora)
#define MD_N       40
#ifndef MD_BLK_US
#define MD_BLK_US  360000000ull
#endif
#define MD_NAME    "T4d"
#elif defined CADENA
#define MD_N       18
#define MD_BLK_US  10000000ull
#define MD_NAME    "T3w"
#else
#define MD_N       24
#define MD_BLK_US  2000000ull
#define MD_NAME    "T2o"
#define MD_LEAD_US 10000000ull       // aqui va la subida de tamanos (gpujob.h)
#endif
#ifndef MD_LEAD_US
#define MD_LEAD_US 4000000ull        // al entrar: no cuenta; se miran las ordenes del juego
#endif
#define MD_TURN_US 2000000ull        // lo que dura un giro
#define MD_GAP_US  2500000ull        // pausa con giro
#ifdef MD_T2M
#define MD_GAP0_US 500000ull         // pausa sin giro
#else
#define MD_GAP0_US 0ull              // un tramo sigue a otro
#endif
typedef struct { uint8_t turned, full, level, load; } md_blk;   // level: escalon del grupo; load: el mismo si hay carga, 0 si no
#ifdef MD_T2M
static const md_blk md_plan[MD_N] = { {0,1}, {1,0}, {0,0}, {1,1}, {1,1}, {0,0}, {1,0}, {0,1} };
#elif defined PARTIDA
#define MD_P5 { 0, 1, 0, 9 }, { 0, 1, 0, 9 }, { 0, 1, 0, 9 }, { 0, 1, 0, 9 }, { 0, 1, 0, 9 }
static const md_blk md_plan[MD_N] = { MD_P5, MD_P5, MD_P5, MD_P5, MD_P5, MD_P5, MD_P5, MD_P5 };
#elif defined CADENA
// load: nivel de la cadena; 0 = no se lee ni se envia nada (ritmo de referencia); 9 = el mejor de los probados
#define MD_L(l) { 0, 1, 0, l }
static const md_blk md_plan[MD_N] = { MD_L(0), MD_L(1), MD_L(2), MD_L(3), MD_L(0), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9), MD_L(9) };
#else
// sin, con, con, sin, con, sin, sin, con: los puestos de "con" y "sin" suman lo mismo (18) en cada grupo.
#define MD_OFF(l) { 0, 1, l, 0 }
#define MD_ON(l)  { 0, 1, l, l }
#define MD_GROUP(l) MD_OFF(l), MD_ON(l), MD_ON(l), MD_OFF(l), MD_ON(l), MD_OFF(l), MD_OFF(l), MD_ON(l)
static const md_blk md_plan[MD_N] = { MD_GROUP(2), MD_GROUP(3), MD_GROUP(4) };
#endif

enum { MD_IN_LEAD = MD_N, MD_IN_GAP, MD_IN_END, MD_STATS };
static uint64_t md_start(int k)      // inicio del tramo k, desde el primer fotograma real; k = MD_N: el final
{
    uint64_t t = MD_LEAD_US;
#ifdef PARTIDA
    return t + (uint64_t)k * MD_BLK_US;
#endif
    for (int i = 0; i < k; i++) { t += MD_BLK_US; if (i + 1 < MD_N) t += md_plan[i].turned != md_plan[i + 1].turned ? MD_GAP_US : MD_GAP0_US; }
    return t;
}
static int md_where(uint64_t v)      // v: microsegundos desde el primer fotograma real
{
    if (v < MD_LEAD_US) return MD_IN_LEAD;
#ifdef PARTIDA
    return (int)((v - MD_LEAD_US) / MD_BLK_US % MD_N);
#endif
    for (int i = 0; i < MD_N; i++) { uint64_t s = md_start(i); if (v < s) return MD_IN_GAP; if (v < s + MD_BLK_US) return i; }
    return MD_IN_END;
}
// 0 = de frente, 1 = girada del todo; entre medias, girando. Arranca y frena suave.
static float md_turn(uint64_t at)
{
    uint64_t v = vr_real_first ? hs_since(at, vr_real_first) : 0;
    float now = 0.f;
#ifdef PARTIDA
    return now;
#endif
    for (int i = 0; i + 1 < MD_N; i++) {
        uint64_t s = md_start(i) + MD_BLK_US;
        if (v < s) break;
        if (md_plan[i].turned == md_plan[i + 1].turned) continue;
        float u = (float)(v - s) / (float)MD_TURN_US;
        if (u > 1.f) u = 1.f;
        u = u * u * (3.f - 2.f * u);
        now = md_plan[i + 1].turned ? u : 1.f - u;
    }
    return now;
}
static void cad_summary(void);
static const char *et_name(void) { float a = md_turn(hs.now_us()); return a <= 0.f ? "FRENTE" : a >= 1.f ? "GIRADA" : "GIRANDO"; }

// --- nivel de registro y texto en memoria ----------------------------------------------------
#define MD_RAM 65536u
static volatile uint32_t md_ram_n, md_ram_busy, md_ram_lost;
static char md_ram[MD_RAM];
static void md_emit(const char *b, size_t n)
{
    __atomic_add_fetch(&md_ram_busy, 1, __ATOMIC_SEQ_CST);
    bool ram = __atomic_load_n(&md_quiet, __ATOMIC_SEQ_CST) != 0;
    if (ram) {
        uint32_t at = __atomic_load_n(&md_ram_n, __ATOMIC_SEQ_CST);
        do { if (n > MD_RAM - at) { __atomic_add_fetch(&md_ram_lost, 1, __ATOMIC_SEQ_CST); goto out; } }
        while (!__atomic_compare_exchange_n(&md_ram_n, &at, at + (uint32_t)n, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST));
        for (size_t i = 0; i < n; i++) md_ram[at + i] = b[i];
    }
out:
    __atomic_sub_fetch(&md_ram_busy, 1, __ATOMIC_SEQ_CST);
    if (!ram) hs.disk(b, n);
}
static void md_ram_flush(void)       // hilo de observacion, ya con registro completo
{
    if (md_quiet || !md_ram_n || md_ram_busy) return;
    uint32_t n = md_ram_n;
    hs.disk(md_ram, n);
    __atomic_store_n(&md_ram_n, 0, __ATOMIC_SEQ_CST);
}

// --- sucesos -----------------------------------------------------------------------------------
enum { EV_START = 1, EV_GNM, EV_LABEL, EV_PAINT, EV_BLOCK, EV_LATE, EV_FREE, EV_VBL, EV_FLIP, EV_JOB, EV_JOBT, EV_JOBC, EV_CADR, EV_CADS };
typedef struct { uint64_t tsc; uint32_t ka, b; } md_event;       // ka = tipo << 24 | a
#define MD_BYTES (4u << 20)
#ifndef MD_CAP
#define MD_CAP (MD_BYTES / sizeof(md_event))
#endif
static uint64_t md_buf;              // memoria de los sucesos
static volatile uint32_t md_head, md_ev_lost, md_on;             // md_on: se admiten sucesos
static void md_put(uint32_t kind, uint32_t a, uint32_t b)
{
    if (!__atomic_load_n(&md_on, __ATOMIC_ACQUIRE)) return;
    uint64_t t = md_tsc();
    uint32_t i = __atomic_fetch_add(&md_head, 1, __ATOMIC_SEQ_CST);
    if (i >= MD_CAP) { __atomic_sub_fetch(&md_head, 1, __ATOMIC_SEQ_CST); __atomic_add_fetch(&md_ev_lost, 1, __ATOMIC_RELAXED); return; }
    md_event *e = (md_event *)md_buf + i;
    e->b = b; e->ka = kind << 24 | (a & 0xffffff);
    __atomic_store_n(&e->tsc, t, __ATOMIC_RELEASE);
}

// --- coste propio y ritmo por tramo ---------------------------------------------------------------
typedef struct { uint64_t us, max, own, own_max, vbl; uint32_t n, late20, late33; } md_stat;
static md_stat md_st[MD_STATS];
static uint64_t md_last, md_own0, md_vbl0, md_tsc0, md_us0, md_tsc1, md_us1;
static volatile uint64_t md_own, md_vbl;         // en ticks del procesador, sumados entre hilos
static void md_cost(uint64_t from, uint64_t real) { uint64_t d = md_tsc() - from; if (d > real) __atomic_add_fetch(&md_own, d - real, __ATOMIC_RELAXED); }
static uint64_t md_ns(uint64_t ticks)            // sin depender de la frecuencia declarada: dos parejas de horas
{
    uint64_t dt = md_tsc1 - md_tsc0, du = md_us1 - md_us0;
    return dt && du ? (uint64_t)((double)ticks * (double)du * 1000.0 / (double)dt) : 0;
}

// --- etiquetas y puntos de las imagenes -------------------------------------------------------------
#define MD_PTS 12
static uint64_t md_lab[4], md_img[8], md_seen_img[8][MD_PTS], md_seen_lab[4];
static uint32_t md_img_bytes[8];
static void sn_summary(void); static void pm_summary(void); static volatile uint32_t cad_flat_go;                            // lo mismo, para la pantalla plana de las cargas (cadena.h)
static volatile uint32_t md_nlab, md_nimg, md_busy, md_go;       // md_go: se puede leer esa memoria
static volatile uint32_t md_polls;
static uint64_t md_pt(int i, int j) { return md_img[i] + ((((uint64_t)(j * 2 + 1) * (md_img_bytes[i] / (MD_PTS * 2)) + 64ull * (uint32_t)(j * 7)) % (md_img_bytes[i] - 8)) & ~7ull); }   // nunca fuera de la imagen
static uint32_t md_find(uint64_t *t, volatile uint32_t *n, uint32_t max, uint64_t a, uint32_t bytes)
{
    for (uint32_t i = 0; i < *n; i++) if (t[i] == a) return i;
    if (*n >= max) return 255;
    t[*n] = a; if (t == md_img) md_img_bytes[*n] = bytes;
    __atomic_store_n(n, *n + 1, __ATOMIC_RELEASE);
    return *n - 1;
}
// El juego puede devolver esa memoria: nadie debe seguir leyendola.
static void md_quit(void)
{
    __atomic_store_n(&md_go, 0, __ATOMIC_SEQ_CST); __atomic_store_n(&cad_flat_go, 0, __ATOMIC_SEQ_CST);
    for (int i = 0; i < 500 && __atomic_load_n(&md_busy, __ATOMIC_SEQ_CST); i++) hs.sleep_us(100);
}
static void md_freed(uint64_t label) { if (!md_quiet) for (uint32_t i = 0; i < md_nlab; i++) if (md_lab[i] == label) md_put(EV_FREE, i, 0); }
static bool md_running(void) { return vr_real_first && md_on; }
// Hilo del juego, con el cerrojo, en cada fotograma. addr: imagen de cada ojo.
static void md_frame(uint64_t t, bool big, uint32_t n, uint64_t label, const vr_tex *a, const vr_tex *b)
{
    uint64_t last = md_last; md_last = big ? t : 0;
    if (!big) { md_quit(); return; }
    uint64_t own = md_own, vbl = md_vbl, down = own - md_own0, dvbl = vbl - md_vbl0; md_own0 = own; md_vbl0 = vbl;
    if (md_on) {
        uint32_t l = md_find(md_lab, &md_nlab, 4, label, 0), i = md_find(md_img, &md_nimg, 8, a->addr, (uint32_t)a->bytes), j = md_find(md_img, &md_nimg, 8, b->addr, (uint32_t)b->bytes);
        md_put(EV_START, n, l | i << 8 | j << 16 | (uint32_t)(*(volatile uint64_t *)label != 0) << 24);
        __atomic_store_n(&md_go, 1, __ATOMIC_SEQ_CST);
    }
    if (!last || t <= last || !hs_faking()) return;
    int k = md_where(hs_since(t, vr_real_first)), k0 = md_where(hs_since(last, vr_real_first));
    if (k != k0) k = MD_IN_GAP;
    uint64_t d = t - last; md_stat *p = &md_st[k];
    p->n++; p->us += d; if (d > p->max) p->max = d; p->late20 += d > 20000; p->late33 += d > 33400;
    p->own += down; if (down > p->own_max) p->own_max = down; p->vbl += dvbl;
}
// Una vuelta del hilo que vigila. Solo lee. Devuelve los microsegundos que conviene dormir.
static uint32_t md_poll(void)
{
    static uint64_t was; static uint32_t valid, nl, ni;
    if (md_quiet || !md_running() || !hs_faking()) { was = 0; return 5000; }
    __atomic_add_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    uint32_t us = 2000; uint64_t t = hs.now_us();
    // Sin fotogramas durante 100 ms el juego podria estar saliendo de la VR: no se lee nada.
    if (__atomic_load_n(&md_go, __ATOMIC_SEQ_CST) && hs_since(t, vr_last_start) < 100000) {
        us = 100;
        if (was && t - was > 1000) md_put(EV_LATE, 0, (uint32_t)(t - was));
        was = t;
        uint32_t l = __atomic_load_n(&md_nlab, __ATOMIC_ACQUIRE), m = __atomic_load_n(&md_nimg, __ATOMIC_ACQUIRE);
        bool look = !(md_polls++ & 63) || l != nl || m != ni;   // de vez en cuando se confirma que se puede leer
        if (look) {
            valid = 0;
            for (uint32_t i = 0; i < l; i++) if (vr_can(md_lab[i], 8, VR_RD, NULL)) valid |= 1u << i;
            for (uint32_t i = 0; i < m; i++) if (md_img_bytes[i] >= 4096 && vr_can(md_img[i], md_img_bytes[i], VR_RD, NULL)) valid |= 256u << i;
        }
        for (uint32_t i = 0; i < l; i++) if (valid >> i & 1) {
            uint64_t v = *(volatile uint64_t *)md_lab[i];
            if (v != md_seen_lab[i] || i >= nl) { md_seen_lab[i] = v; md_put(EV_LABEL, i, (uint32_t)v ? (uint32_t)v : (uint32_t)(v >> 32)); }
        }
        for (uint32_t i = 0; i < m; i++) if (valid >> (8 + i) & 1) {
            uint32_t ch = 0;
            for (int j = 0; j < MD_PTS; j++) { uint64_t v = *(volatile uint64_t *)md_pt((int)i, j); if (v != md_seen_img[i][j]) { md_seen_img[i][j] = v; ch |= 1u << j; } }
            if (ch && i < ni) md_put(EV_PAINT, i, ch);
        }
        nl = l; ni = m;
    } else was = 0;
    __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    return us;
}

// --- hilo de observacion -----------------------------------------------------------------------------
typedef struct {
    char magic[8]; uint32_t version, header, n, lost, points, blocks;
    uint64_t tsc0, us0, tsc1, us1, first; uint64_t lab[4], img[8]; uint32_t img_bytes[8];
#ifdef MD_T2M
    uint8_t turned[MD_N], full[MD_N]; uint32_t start_ms[MD_N + 1]; uint8_t pad[512 - 72 - 96 - 32 - 16 - 36];
#else
    uint8_t level[MD_N], load[MD_N]; uint32_t start_ms[MD_N + 1]; uint8_t pad[512 - 72 - 96 - 32 - 2 * MD_N - 4 * (MD_N + 1)];
#endif
} md_hdr;
_Static_assert(sizeof(md_hdr) == 512, "md_hdr");
enum { MDF_NONE, MDF_OPEN, MDF_WRITE, MDF_OK, MDF_BAD };
static uint32_t md_file, md_blk_now = MD_STATS, md_written, md_err;
static int32_t md_fd = -1;
#ifdef PARTIDA
static bool md_done(uint64_t t) { (void)t; return false; }      // la partida no tiene duracion
#else
static bool md_done(uint64_t t) { return vr_real_first && hs_since(t, vr_real_first) >= md_start(MD_N); }
#endif
static void md_say(uint64_t t, const char *s, int k)
{
    hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "MARCA ======== "); tx_s(&x, s);
    if (k < MD_N) { tx_u(&x, (uint64_t)k + 1); tx_s(&x, md_plan[k].turned ? ": GIRADA, REGISTRO " : ": FRENTE, REGISTRO "); tx_s(&x, md_plan[k].full ? "COMPLETO" : "MINIMO"); if (md_plan[k].level) { tx_s(&x, ", ESCALON "); tx_u(&x, md_plan[k].level); tx_s(&x, md_plan[k].load ? " CON CARGA" : " SIN CARGA"); } }
    tx_s(&x, " ========\n"); hs.emit_now(x.b, x.n);
}
static void md_finish(uint32_t st, int32_t e) { if (md_fd >= 0) { int32_t c = hs.file_close(md_fd); if (c < 0 && st == MDF_OK) { st = MDF_BAD; e = c; } md_fd = -1; } md_file = st; md_err = (uint32_t)(e < 0 ? e : 0); }
static void md_tick(uint64_t t)
{
    if (!md_tsc0 && md_buf && hs_faking()) { md_us0 = hs.now_us(); md_tsc0 = md_tsc(); __atomic_store_n(&md_on, 1, __ATOMIC_SEQ_CST); }
    if (hs_faking() && vr_real_first) {
        uint64_t v = hs_since(t, vr_real_first); int k = md_where(v), next = k;
        if (k == MD_IN_GAP) for (next = 0; next < MD_N && md_start(next) < v; next++) { }
        bool quiet = next < MD_N && !md_plan[next].full;         // el nivel cambia ya en la pausa previa
        if ((uint32_t)k != md_blk_now) {
            if (k < MD_N) { md_say(t, "TRAMO ", k); md_put(EV_BLOCK, (uint32_t)k, md_plan[k].turned | (uint32_t)md_plan[k].full << 1); }
            else if (k == MD_IN_GAP) md_put(EV_BLOCK, 255, 0);
            md_blk_now = (uint32_t)k;
            // Pausa entre dos tramos minimos: se escribe lo pendiente y en la vuelta siguiente se vuelve al minimo.
            if (k == MD_IN_GAP && md_quiet) { __atomic_store_n(&md_quiet, 0, __ATOMIC_SEQ_CST); return; }
        }
        if (quiet && !md_quiet) { md_ram_flush(); mw_flush(); __atomic_store_n(&md_quiet, 1, __ATOMIC_SEQ_CST); }
        else if (!quiet && md_quiet) __atomic_store_n(&md_quiet, 0, __ATOMIC_SEQ_CST);
        else md_ram_flush();
        return;
    }
    if (hs_faking()) return;
    __atomic_store_n(&md_quiet, 0, __ATOMIC_SEQ_CST);
    md_ram_flush();
    if (md_tsc0 && md_on) { __atomic_store_n(&md_on, 0, __ATOMIC_SEQ_CST); md_us1 = hs.now_us(); md_tsc1 = md_tsc(); md_quit(); md_file = md_head && vr_real_first ? MDF_OPEN : MDF_NONE; return; }
    uint32_t total = md_head * (uint32_t)sizeof(md_event);
    if (md_file == MDF_OPEN) {
        static md_hdr h; static const char mg[8] = { 'P', 'S', 'V', 'R', 'Q', 'M', 'E', 'D' };
        for (int i = 0; i < 8; i++) { h.magic[i] = mg[i]; h.img[i] = md_img[i]; h.img_bytes[i] = md_img_bytes[i]; }
        for (int i = 0; i < 4; i++) h.lab[i] = md_lab[i];
        for (int i = 0; i < MD_N; i++) { 
#ifdef MD_T2M
            h.turned[i] = md_plan[i].turned; h.full[i] = md_plan[i].full;
#else
            h.level[i] = md_plan[i].level; h.load[i] = md_plan[i].load;
#endif
        }
        for (int i = 0; i <= MD_N; i++) h.start_ms[i] = (uint32_t)(md_start(i) / 1000);
#ifdef MD_T2M
        h.version = 1;
#elif defined CADENA
        h.version = 3;
#else
        h.version = 2;
#endif
        h.header = 512; h.n = md_head; h.lost = md_ev_lost; h.points = MD_PTS; h.blocks = MD_N;
        h.tsc0 = md_tsc0; h.us0 = md_us0; h.tsc1 = md_tsc1; h.us1 = md_us1; h.first = vr_real_first;
        md_fd = hs.file_open ? hs.file_open(0) : -1;
        int32_t r = md_fd < 0 ? md_fd : hs.file_write(md_fd, &h, sizeof h);
        if (r < 0) md_finish(MDF_BAD, r); else { md_file = MDF_WRITE; md_written = 0; }
    } else if (md_file == MDF_WRITE) {                            // 64 KB por vuelta: el hilo sigue atendiendo lo demas
        uint32_t n = total - md_written < 65536u ? total - md_written : 65536u;
        int32_t r = n ? hs.file_write(md_fd, (const void *)(md_buf + md_written), n) : 0;
        if (r < 0) md_finish(MDF_BAD, r); else if ((md_written += n) >= total) md_finish(MDF_OK, 0);
    } else return;
    if (md_file == MDF_OK || md_file == MDF_BAD) {
        hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, md_file == MDF_OK ? "MEDIDA GUARDADA: sucesos=" : "MEDIDA NO GUARDADA: sucesos="); tx_u(&x, md_head); tx_s(&x, " perdidos="); tx_u(&x, md_ev_lost);
        tx_s(&x, " error="); tx_x(&x, md_err); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
}
static bool md_writing(void) { return md_file == MDF_OPEN || md_file == MDF_WRITE; }
static void md_dec(uint64_t hundredths) { mw_u(hundredths / 100); mw_c('.'); mw_c((char)('0' + hundredths / 10 % 10)); mw_c((char)('0' + hundredths % 10)); }
static void md_summary(void)
{
    if (md_on) { md_us1 = hs.now_us(); md_tsc1 = md_tsc(); }
    uint32_t full = 0;
    for (int i = 0; i < MD_STATS; i++) {
        const md_stat *p = &md_st[i]; uint32_t n = p->n ? p->n : 1;
        mw_s("    ritmo "); if (i < MD_N) { mw_s("tramo_"); mw_u((uint64_t)i + 1); mw_s(md_plan[i].turned ? "_girada" : "_frente"); mw_s(md_plan[i].full ? "_completo" : "_minimo"); if (md_plan[i].level) { mw_s("_escalon"); mw_u(md_plan[i].level); mw_s(md_plan[i].load ? "_con" : "_sin"); } else if (md_plan[i].load) { mw_s("_nivel"); mw_u(md_plan[i].load); } }
        else mw_s(i == MD_IN_LEAD ? "entrada_4s" : i == MD_IN_GAP ? "pausas" : "final");
        mw_s(": fotogramas="); mw_u(p->n); mw_s(" por_segundo="); md_dec(p->us ? (uint64_t)p->n * 100000000ull / p->us : 0);
        mw_s(" peor_us="); mw_u(p->max); mw_s(" mas_de_20ms="); mw_u(p->late20); mw_s(" mas_de_33ms="); mw_u(p->late33);
        mw_s(" nuestro_us="); md_dec(md_ns(p->own / n) / 10); mw_s(" nuestro_peor_us="); mw_u(md_ns(p->own_max) / 1000); mw_s(" espera_vblank_us="); mw_u(md_ns(p->vbl / n) / 1000); mw_c('\n');
        full += i < MD_N && p->n >= (MD_BLK_US < 4000000 ? 40u : 60u);   // tramo de 2 s: el juego puede ir a 30
    }
    mw_s("    medida: sucesos="); mw_u(md_head); mw_s(" perdidos="); mw_u(md_ev_lost); mw_s(" vueltas_de_vigilancia="); mw_u(md_polls); mw_s(" etiquetas="); mw_u(md_nlab); mw_s(" imagenes="); mw_u(md_nimg);
    mw_s(" lineas_omitidas="); mw_u(md_skipped); mw_s(" texto_perdido="); mw_u(md_ram_lost); mw_s(" archivo="); mw_s(md_file == MDF_OK ? "SI" : md_file == MDF_BAD ? "ERROR" : md_writing() ? "ESCRIBIENDO" : "NO"); mw_c('\n');
    gj_summary(); cad_summary(); sn_summary(); pm_summary();
    mw_s("    " MD_NAME "="); mw_s(!hs_fake_ever ? "SIN_FINGIR" : !vr_real_first ? "SIN_TEXTURAS_REALES" : full == MD_N && md_file == MDF_OK ? "EXITO" : full == MD_N ? "TRAMOS_SIN_ARCHIVO" : "INCOMPLETA"); mw_c('\n');
}
