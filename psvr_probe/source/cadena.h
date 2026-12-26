// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// cadena.h: cadena minima por WiFi (v1.26, T3w). Lo incluye hookslots.h; solo se activa con CADENA.
//
// PS4 -> Quest: 3 hilos propios LEEN con el procesador una version muy reducida de los dos ojos del mismo fotograma, la comprimen
//   y la envian por UDP a la Quest, 30 por segundo como mucho. Ninguna orden a la GPU. No se retiene ninguna etiqueta.
// Quest -> PS4: giro de la cabeza. Si faltan paquetes durante 300 ms, la cabeza vuelve sola al frente en 0,7 s.
// - La PS4 no habla con nadie hasta recibir un paquete valido de una direccion de la red local, y solo contesta a esa.
// - Lectura con las mismas protecciones que la v1.23: md_go/md_busy y nada pasados 26 ms desde la entrega (T2m: se repinta a los 28).
// - El nivel baja solo si se pierden paquetes o si el juego se resiente.
#pragma once
#include "cadcomun.h"
#include <smmintrin.h>
#define CAD_DEAD_US 26000ull
#ifdef PARTIDA
#define CAD_LOST_US 2000000ull             // el WiFi se queda mudo a ratos de hasta 0,6 s (T4a): la cabeza espera quieta donde estaba; solo a los 2 s vuelve al frente
#else
#define CAD_LOST_US 300000ull
#endif
#define CAD_BACK_US 700000ull
#define CAD_JOIN_US 300000ull
#ifdef PARTIDA
#define CAD_GONE_US 120000000ull           // en una partida: 2 minutos, para poder quitarse las gafas un momento
#else
#define CAD_GONE_US 30000000ull            // sin Quest durante 30 s: se sale de la VR
#endif
typedef struct {
    int32_t (*recv)(void *b, uint32_t n, uint32_t *ip, uint16_t *port);   // <0 nada; ip y puerto tal como van en la red
    int32_t (*send)(const void *b, uint32_t n, uint32_t ip, uint16_t port);
} cad_api;
static cad_api cad;
// --- cabeza recibida ---
static volatile uint32_t cad_seqlock, cad_ip, cad_rx_n, cad_rx_bad, cad_exit_n, cad_hseq, cad_got, cad_lost_pk, cad_lat_us, cad_shown, cad_req; static volatile uint16_t cad_portn;
static volatile uint64_t cad_rx_at; static float cad_q[4] = { 0, 0, 0, 1 };
static uint32_t cad_drops, cad_joins; static volatile uint32_t cad_flags;
static bool cad_alive(uint64_t t) { uint64_t r = __atomic_load_n(&cad_rx_at, __ATOMIC_ACQUIRE); return r && hs_since(t, r) < CAD_LOST_US; }
static bool cad_private(uint32_t ip) { uint32_t a = ip & 255, b = ip >> 8 & 255; return a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32); }
static bool cad_take(const cad_head_pkt *p, int32_t n, uint32_t ip, uint16_t port, uint64_t t)
{
    bool same = ip == cad_ip && port == cad_portn, live = cad_alive(t);
    float s = p->q[0] * p->q[0] + p->q[1] * p->q[1] + p->q[2] * p->q[2] + p->q[3] * p->q[3];
    if (n != (int32_t)sizeof *p || p->magic != CAD_MAGIC_H || p->key != CAD_KEY || !cad_private(ip) || !(s > .98f && s < 1.02f) || (live && !same)) { cad_rx_bad++; return false; }
    if (live && (int32_t)(p->seq - cad_hseq) <= 0) return false;       // viejo o repetido
    if (!live) { cad_joins++; cad_exit_n = 0; }
    __atomic_add_fetch(&cad_seqlock, 1, __ATOMIC_SEQ_CST);
    for (int i = 0; i < 4; i++) cad_q[i] = p->q[i];
    cad_hseq = p->seq; cad_ip = ip; cad_portn = port;
    __atomic_add_fetch(&cad_seqlock, 1, __ATOMIC_SEQ_CST);
    cad_got = p->got; cad_lost_pk = p->lost; cad_lat_us = p->lat_us; cad_shown = p->frames; if ((p->flags >> 4 & 7) <= CAD_LEVELS) cad_req = p->flags >> 4 & 7; cad_rx_n++;
    cad_flags = p->flags; cad_exit_n = p->flags & CAD_F_EXIT ? cad_exit_n + 1 : 0;
    __atomic_store_n(&cad_rx_at, t, __ATOMIC_RELEASE);
    return true;
}
// En T4a la cabeza llego 13 veces de golpe casi un segundo tarde. Para saber si la retiene la red o nuestro hilo: mayor pausa sin escuchar
// (cad_deaf) frente a mayor retraso del paquete respecto al mas rapido (cad_late_us). Escucha el hilo de red y, si se duerme, los de lectura.
static volatile uint32_t cad_ear, cad_deaf, cad_late_us, cad_late_pk; static volatile uint64_t cad_heard;
static void cad_listen(void)
{
    static int64_t base; static bool have;
    if (!cad.recv || __atomic_exchange_n(&cad_ear, 1, __ATOMIC_ACQUIRE)) return;
    cad_head_pkt p; uint32_t ip = 0; uint16_t port = 0; uint64_t t = hs.now_us();
    if (cad_heard && hs_faking() && hs_since(t, cad_heard) > cad_deaf) cad_deaf = (uint32_t)hs_since(t, cad_heard);
    for (int i = 0; i < 128; i++) {
        int32_t n = cad.recv(&p, sizeof p, &ip, &port); if (n < 0) break;
        bool was = cad_alive(t); if (!cad_take(&p, n, ip, port, t)) continue;
        int64_t d = (int64_t)(t - p.t_us); if (!have || !was || d < base) { base = d; have = true; }      // relojes distintos: solo cuenta la diferencia
        if (hs_faking() && d - base < 10000000) { if (d - base > cad_late_us) cad_late_us = (uint32_t)(d - base); cad_late_pk += d - base > 200000; }
    }
    __atomic_store_n(&cad_heard, t, __ATOMIC_RELEASE);
    __atomic_store_n(&cad_ear, 0, __ATOMIC_RELEASE);
}
static bool cad_read_q(float *q, uint32_t *seq)
{
    for (int i = 0; i < 1000; i++) {
        uint32_t a = __atomic_load_n(&cad_seqlock, __ATOMIC_SEQ_CST);
        for (int k = 0; k < 4; k++) q[k] = ((volatile float *)cad_q)[k];
        *seq = cad_hseq;
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        if (!(a & 1) && a == __atomic_load_n(&cad_seqlock, __ATOMIC_SEQ_CST)) return true;
    }
    return false;
}
static float cad_rsqrt(float x) { return _mm_cvtss_f32(_mm_div_ss(_mm_set_ss(1.f), _mm_sqrt_ss(_mm_set_ss(x)))); }
static void cad_mix(float *a, const float *b, float u)      // a hacia b por el camino corto
{
    float d = 0; for (int i = 0; i < 4; i++) d += a[i] * b[i];
    float s = 0; for (int i = 0; i < 4; i++) { a[i] = a[i] * (1.f - u) + (d < 0 ? -b[i] : b[i]) * u; s += a[i] * a[i]; }
    s = s > 1e-6f ? cad_rsqrt(s) : 0.f;
    if (s == 0.f) { a[0] = a[1] = a[2] = 0; a[3] = 1; } else for (int i = 0; i < 4; i++) a[i] *= s;
}
typedef struct { float q[4]; uint32_t seq; } cad_out_t;
static cad_out_t cad_out[64]; static uint32_t cad_out_n; static volatile uint32_t cad_hl;
// Cabeza que se da al juego en este momento. Se apunta para saber despues con cual dibujo cada fotograma.
static void cad_head(uint64_t t, float *q)
{
    static float from[4] = { 0, 0, 0, 1 }, last[4] = { 0, 0, 0, 1 }; static bool was; static uint64_t since;
    while (__atomic_exchange_n(&cad_hl, 1, __ATOMIC_ACQUIRE)) { }
    float net[4], front[4] = { 0, 0, 0, 1 }; uint32_t seq = 0; bool live = cad_alive(t) && cad_read_q(net, &seq);
    if (live != was) { was = live; since = t; for (int i = 0; i < 4; i++) from[i] = last[i]; if (!live) cad_drops++; }
    uint64_t dt = hs_since(t, since), all = live ? CAD_JOIN_US : CAD_BACK_US; const float *to = live ? net : front;
    for (int i = 0; i < 4; i++) q[i] = from[i];
    if (!since || dt >= all) for (int i = 0; i < 4; i++) q[i] = to[i];
    else { float u = (float)dt / (float)all; cad_mix(q, to, u * u * (3.f - 2.f * u)); }
    cad_out_t *o = &cad_out[cad_out_n++ & 63];
    for (int i = 0; i < 4; i++) { last[i] = q[i]; o->q[i] = q[i]; } o->seq = live ? seq : 0;
    __atomic_store_n(&cad_hl, 0, __ATOMIC_RELEASE);
}
static uint32_t cad_which(const float *q)  // numero del paquete de cabeza con que se dibujo; el mas reciente si empatan
{
    // Por diferencia y no por producto: con la cabeza quieta todas se parecen y el producto premia a la que viene un pelo mas larga (T4b: 100 s mal etiquetados).
    uint32_t best = 0; float bd = 2e-4f;
    while (__atomic_exchange_n(&cad_hl, 1, __ATOMIC_ACQUIRE)) { }
    for (uint32_t i = 0; i < 64 && i < cad_out_n; i++) {
        const cad_out_t *o = &cad_out[(cad_out_n - 1 - i) & 63]; float a = 0, b = 0;
        for (int k = 0; k < 4; k++) { float d = o->q[k] - q[k], s = o->q[k] + q[k]; a += d * d; b += s * s; }
        if (b < a) a = b;
        if (a < bd) { bd = a; best = o->seq; if (a == 0.f) break; }
    }
    __atomic_store_n(&cad_hl, 0, __ATOMIC_RELEASE);
    return best;
}
static void cad_pose(uint64_t t, float *o, const float *ex, int n, uint32_t stride)   // n posturas de 7: posicion x,y,z y giro
{
    float q[4]; cad_head(t, q);
    for (int i = 0; i < n; i++, o += stride) {
        o[0] = ex[i] * (1.f - 2.f * (q[1] * q[1] + q[2] * q[2])); o[1] = ex[i] * 2.f * (q[0] * q[1] + q[2] * q[3]); o[2] = 1.5f + ex[i] * 2.f * (q[0] * q[2] - q[1] * q[3]);
        o[4] = q[0]; o[5] = q[1]; o[6] = q[2]; o[7] = q[3];
    }
}
// --- lectura ---
#include "mosaico.h"
enum { CD_IDLE, CD_WORK, CD_SEND };
#define CAD_NONE 0x40000000u
static volatile uint32_t cad_st, cad_next = CAD_NONE, cad_rows_done, cad_abort, cad_level_now, cad_auto_level, cad_sending;
static cad_geo cad_g; static uint64_t cad_blk[CAD_MAXBLK]; static cad_img_pkt cad_h;
static uint64_t cad_src[2], cad_ok[8], cad_t0; static uint32_t cad_pitch, cad_swap, cad_last_n, cad_nok;
static uint32_t cad_sent_pk, cad_sent_fr, cad_err_pk, cad_aborts, cad_badtex, cad_late_n;
typedef struct { uint64_t read, age; uint32_t n, max, late, got0, lost0, got1, lost1; } cad_stat; static cad_stat cad_s[CAD_FLAT + 1];
static uint32_t cad_down, cad_fps_n[CAD_LEVELS + 1]; static uint64_t cad_fps_us[CAD_LEVELS + 1];
static void cad_forget(void) { cad_nok = 0; }                      // las texturas cambiaron: hay que volver a comprobarlas
static bool cad_known(uint64_t a, uint64_t n)
{
    for (uint32_t i = 0; i < cad_nok; i++) if (cad_ok[i] == a) return true;
    for (uint64_t p = a; p < a + n; ) { uint64_t s, e; int32_t q = 0; if (!hs.range(p, &s, &e, &q) || e <= p || !(q & VR_RD)) return false; p = e; }
    if (cad_nok < 8) cad_ok[cad_nok++] = a;
    return true;
}
// Pantalla plana de las cargas: 1920x1080, mismo formato y mosaico que las de los ojos (visto en T3w, T4a, T4b y T4c). 15 por segundo, para
// no alargar la carga. Tiene su propio permiso de lectura (cad_flat_go): md_go abriria tambien la vigilancia de las imagenes de los ojos.
static uint32_t cad_flat_n, cad_flat_ab;
static bool cad_is_flat(bool two, const vr_tex *a) { return !two && hs_faking() && vr_real_first && a->w >= 1280 && a->w <= 1920 && a->h >= 720 && a->h <= 1080 && a->dfmt == 10 && a->tile == 10 && a->pitch >= a->w && a->pitch <= 2048 && !(a->pitch & 127) && !(a->addr & 255); }
static bool cad_flat_on(void) { return cad_flat_go != 0; }
static void cad_flat_frame(uint64_t t, uint32_t n, const vr_tex *a, uint32_t w3)
{
    static const float uv[8] = { 1, 1, .5f, .5f, 1, 1, .5f, .5f };
    if (!cad_flat_go) { cad_forget(); __atomic_store_n(&cad_flat_go, 1, __ATOMIC_SEQ_CST); }
    if (!cad_level_now || !cad.send || !cad_alive(t) || n - cad_last_n < 4 || cad_st != CD_IDLE || __atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE)) return;
    if (!cad_known(a->addr, (uint64_t)a->pitch * ((a->h + 63) & ~63u) * 4)) { cad_badtex++; return; }
    if ((cad_g.level != CAD_FLAT || cad_g.w != a->w || cad_g.h != a->h) && !cad_make(&cad_g, CAD_FLAT, a->w, a->h, uv)) { cad_g.level = 0; cad_badtex++; return; }
    cad_last_n = n; cad_src[0] = cad_src[1] = a->addr; cad_pitch = a->pitch; cad_swap = (w3 & 7) == 6; cad_t0 = t; cad_flat_n++;
    cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = n; cad_h.level = CAD_FLAT; cad_h.state = 1; cad_h.w = (uint16_t)a->w; cad_h.h = (uint16_t)a->h;
    for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
    cad_h.q[0] = cad_h.q[1] = cad_h.q[2] = 0; cad_h.q[3] = 1; cad_h.headseq = 0; cad_h.game_us = 16683;
    cad_abort = 0; cad_rows_done = 0;
    __atomic_store_n(&cad_next, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&cad_st, CD_WORK, __ATOMIC_SEQ_CST);
}
// Hilo del juego, con el cerrojo, en cada entrega. Solo apunta el trabajo.
static void cad_frame(uint64_t t, uint32_t n, bool big, const vr_tex *a, const vr_tex *b, const float *uv, const float *pose, uint32_t w3)
{
    static uint64_t prev; static uint32_t ema; if (prev && hs_since(t, prev) < 100000) ema = (uint32_t)((ema * 15ull + hs_since(t, prev)) / 16); else { ema = 16683; cad_forget(); } prev = t;   // tras un paron las texturas pueden ser otras
    if (!big) { cad_forget(); return; }
    uint32_t l = cad_level_now;
    if (!l || !hs_faking() || !pose || !cad.send || !cad_alive(t) || n - cad_last_n < 2 || cad_st != CD_IDLE || __atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE)) return;
    bool fmt = a->dfmt == 10 && b->dfmt == 10 && a->tile == 10 && b->tile == 10 && a->w == b->w && a->h == b->h && a->pitch == b->pitch && a->pitch >= a->w && !(a->pitch & 127) && !(a->addr & 255) && !(b->addr & 255);
    uint64_t bytes = (uint64_t)a->pitch * ((a->h + 63) & ~63u) * 4;
    if (!fmt || !cad_known(a->addr, bytes) || !cad_known(b->addr, bytes)) { cad_badtex++; return; }
    if ((cad_g.level != l || cad_g.w != a->w || cad_g.h != a->h) && !cad_make(&cad_g, l, a->w, a->h, uv)) { cad_g.level = 0; cad_badtex++; return; }
    cad_last_n = n; cad_src[0] = a->addr; cad_src[1] = b->addr; cad_pitch = a->pitch; cad_swap = (w3 & 7) == 6; cad_t0 = t;
    cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = n; cad_h.level = (uint8_t)l; cad_h.state = 1; cad_h.w = (uint16_t)a->w; cad_h.h = (uint16_t)a->h;
    for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
    for (int i = 0; i < 4; i++) cad_h.q[i] = pose[3 + i];
    cad_h.headseq = cad_which(pose + 3); cad_h.game_us = ema;
    cad_abort = 0; cad_rows_done = 0;
    __atomic_store_n(&cad_next, 0, __ATOMIC_SEQ_CST);      // lo ultimo: un hilo rezagado no puede coger filas antes
    __atomic_store_n(&cad_st, CD_WORK, __ATOMIC_SEQ_CST);
}
static void cad_line(const cad_row *r)     // una fila de bloques: leer 4 filas de muestras y comprimir
{
    const cad_zone *z = &cad_g.z[r->zone]; uint64_t base = cad_src[r->eye]; uint8_t px[4][4 * 160][3]; uint32_t n = r->n * 4u;
    int R = cad_swap ? 2 : 0, L = 2 - R;
    if (n > 640) return;
    for (uint32_t j = 0; j < 4; j++) {
        uint32_t sy = r->y * 4u + j; if (sy >= z->ny) sy = z->ny - 1u;
        uint32_t y = z->y0 + sy * z->step + (z->step > 2 ? z->step / 2 : 0);
        for (uint32_t i = 0; i < n; ) {
            uint32_t sx = r->b0 * 4u + i; if (sx >= z->nx) sx = z->nx - 1u;
            uint32_t x = z->x0 + sx * z->step, two = z->step == 2;
            __m128i v = _mm_stream_load_si128((__m128i *)(base + cad_at(x & ~3u, y, cad_pitch)));   // 4 puntos seguidos: la lectura cuesta lo mismo que uno
            uint8_t c[16]; _mm_storeu_si128((__m128i *)c, v);
            if (z->step == 1) for (uint32_t k = 0; k < 4 && i < n; k++, i++) { const uint8_t *s = c + k * 4; px[j][i][0] = s[R]; px[j][i][1] = s[1]; px[j][i][2] = s[L]; }
            else if (two) for (uint32_t k = 0; k < 2 && i < n; k++, i++) { const uint8_t *s = c + k * 8; px[j][i][0] = (uint8_t)((s[R] + s[R + 4] + 1) >> 1); px[j][i][1] = (uint8_t)((s[1] + s[5] + 1) >> 1); px[j][i][2] = (uint8_t)((s[L] + s[L + 4] + 1) >> 1); }
            else { px[j][i][0] = (uint8_t)((c[R] + c[R + 4] + c[R + 8] + c[R + 12] + 2) >> 2); px[j][i][1] = (uint8_t)((c[1] + c[5] + c[9] + c[13] + 2) >> 2); px[j][i][2] = (uint8_t)((c[L] + c[L + 4] + c[L + 8] + c[L + 12] + 2) >> 2); i++; }
        }
    }
    for (uint32_t b = 0; b < r->n; b++) {
        uint8_t q[48]; for (int j = 0; j < 4; j++) for (int i = 0; i < 12; i++) q[j * 12 + i] = ((const uint8_t *)px[j][b * 4])[i];
        cad_blk[r->base + b] = cad_enc(q);
    }
}
static void cad_ship(void)
{
    static uint8_t buf[sizeof(cad_img_pkt) + CAD_BLKS * 8];
    uint32_t ip = cad_ip; uint16_t port = cad_portn; uint32_t n = cad_g.nblk, cnt = (n + CAD_BLKS - 1) / CAD_BLKS;
    cad_h.t0[0] = (uint32_t)cad_t0; cad_h.t0[1] = (uint32_t)(cad_t0 >> 32); cad_h.count = (uint16_t)cnt; cad_h.age_us = (uint32_t)hs_since(hs.now_us(), cad_t0);
    for (uint32_t i = 0; i < cnt; i++) {
        uint32_t f = i * CAD_BLKS, k = n - f < CAD_BLKS ? n - f : CAD_BLKS;
        cad_h.idx = (uint16_t)i; cad_h.first = f; cad_h.blocks = (uint16_t)k; cad_h.sent = ++cad_sent_pk;
        for (uint32_t j = 0; j < sizeof cad_h / 4; j++) ((uint32_t *)buf)[j] = ((const uint32_t *)&cad_h)[j];
        for (uint32_t j = 0; j < k; j++) ((uint64_t *)(buf + sizeof cad_h))[j] = cad_blk[f + j];
        if (cad.send(buf, (uint32_t)sizeof cad_h + k * 8, ip, port) < 0) cad_err_pk++;
        if ((i & 15) == 15) hs.sleep_us(200);                       // rafagas de 16 paquetes
    }
    cad_sent_fr++;
}
// Una vuelta de un hilo de lectura. Devuelve lo que conviene dormir.
static uint32_t cad_worker(void)
{
    if (hs_since(hs.now_us(), cad_heard) > 3000) cad_listen();
    if (__atomic_load_n(&cad_st, __ATOMIC_ACQUIRE) != CD_WORK) return cad_level_now && hs_faking() ? 300 : 5000;
    uint32_t i = __atomic_fetch_add(&cad_next, 1, __ATOMIC_SEQ_CST), total = cad_g.nrows;
    if (i >= total) return 300;
    __atomic_add_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    if (!cad_abort) {
        if (!__atomic_load_n(cad_g.level == CAD_FLAT ? &cad_flat_go : &md_go, __ATOMIC_SEQ_CST) || hs_since(hs.now_us(), cad_t0) > CAD_DEAD_US) cad_abort = 1; else cad_line(&cad_g.row[i]);
    }
    __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    if (__atomic_add_fetch(&cad_rows_done, 1, __ATOMIC_SEQ_CST) < total) return 0;
    uint32_t us = (uint32_t)hs_since(hs.now_us(), cad_t0); cad_stat *s = &cad_s[cad_g.level]; bool bad = cad_abort;
    s->n++; s->read += us; if (us > s->max) s->max = us; s->late += bad; cad_h.read_us = us;
    md_put(EV_CADR, cad_g.level | (uint32_t)bad << 8, us);
    if (bad) { if (cad_g.level == CAD_FLAT) cad_flat_ab++; else cad_aborts++; }      // las de la carga no hacen bajar el nivel de la partida
    else {
        __atomic_store_n(&cad_sending, 1, __ATOMIC_SEQ_CST);
        cad_ship(); us = (uint32_t)hs_since(hs.now_us(), cad_t0); s->age += us; md_put(EV_CADS, cad_h.headseq, us);
        __atomic_store_n(&cad_sending, 0, __ATOMIC_SEQ_CST);
    }
    __atomic_store_n(&cad_next, CAD_NONE, __ATOMIC_SEQ_CST);
    __atomic_store_n(&cad_st, CD_IDLE, __ATOMIC_SEQ_CST);
    return 100;
}
// --- nivel ---
#ifdef CADENA
static void cad_say(uint64_t t, const char *what, uint32_t l) { hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "CADENA "); tx_s(&x, what); tx_s(&x, " nivel="); tx_u(&x, l); tx_s(&x, " paquetes="); tx_u(&x, cad_sent_pk); tx_s(&x, " perdidos_en_la_Quest="); tx_u(&x, cad_lost_pk); tx_s(&x, " retraso_us="); tx_u(&x, cad_lat_us); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
static uint32_t cad_ms(int k) { return md_st[k].n ? (uint32_t)(md_st[k].us / md_st[k].n) : 0; }
// La Quest corrige sus perdidos a la baja si llegan paquetes atrasados: una resta negativa es cero, no miles de millones.
static uint32_t cad_new(uint32_t now, uint32_t old) { int32_t d = (int32_t)(now - old); return d > 0 ? (uint32_t)d : 0; }
static uint32_t cad_loss(const cad_stat *s) { uint32_t g = s->got1 - s->got0, l = cad_new(s->lost1, s->lost0); return g + l ? (uint32_t)(l * 1000ull / (g + l)) : 1000; }   // por mil
// Hilo de observacion. Tramos 1-3: cada nivel. Despues, el mejor que no frene al juego ni pierda paquetes.
#ifdef PARTIDA
static uint32_t cad_changes;
#define CAD_START 4u
#define CAD_TIGHT_US 23500u                // media de lectura: el limite es 26 ms
// Partida. Sin peticion de la Quest (0), automatico: empieza en el 4 (T4b: 8 min sin fallos) y sube al 5 tras 10 s buenos.
// Con peticion (boton B o Y), ese nivel. Los cortes sueltos del WiFi no dependen del nivel (T4a): solo baja si 4 ventanas seguidas de 2 s
// pierden mas del 10 %, o si en 2 seguidas mas del 10 % de las lecturas no llega a tiempo. Tras una bajada, el siguiente intento de subir
// espera el doble, hasta 80 s: asi no va y viene.
static void cad_tick(uint64_t t)
{
    static int prev = -1; static uint64_t chk, good, hold = 10000000; static uint64_t r0, fu0; static uint32_t g0, l0, a0, n0, i0, fn0, fk, want, cap = CAD_START, bad, slow, p0, fail5;
    if (!hs_faking() || !vr_real_first) { cad_level_now = 0; return; }
    int k = md_where(hs_since(t, vr_real_first));
    if (k != prev) {                                                  // constancia en el disco cada 90 s, por si se cierra el juego sin salir
        if (prev >= 0 && prev < MD_N) { hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "PARTIDA tramo="); tx_u(&x, (uint64_t)prev + 1); tx_s(&x, " fotogramas="); tx_u(&x, md_st[prev].n); tx_s(&x, " media_us="); tx_u(&x, cad_ms(prev)); tx_s(&x, " mas_de_20ms="); tx_u(&x, md_st[prev].late20); tx_s(&x, " peor_us="); tx_u(&x, md_st[prev].max); tx_s(&x, " en_2d="); tx_u(&x, vr_starts2d); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); cad_say(t, "sigue", cad_level_now); }
        prev = k;
    }
    if (cad_req != want) { want = cad_req; cap = want ? CAD_LEVELS : CAD_START; hold = 10000000; cad_say(t, want ? "pide la Quest" : "automatico", want); good = t; chk = 0; bad = slow = fail5 = 0; }
    uint32_t top = want ? want : CAD_LEVELS; if (fail5 >= 3 && top == CAD_LEVELS) top--;      // tres veces lento: esta consola no da para el 5, no se insiste
    if (!chk || hs_since(t, chk) > 2000000) {
        uint32_t g = cad_got - g0, l = cad_new(cad_lost_pk, l0), a = cad_aborts - a0, n = cad_sent_fr - n0 + a, now = top < cap ? top : cap;
        const cad_stat *s5 = &cad_s[CAD_LEVELS]; uint32_t rn = s5->n - i0, rm = rn ? (uint32_t)((s5->read - r0) / rn) : 0;
        if (chk && fk == (uint32_t)k && k < MD_N) { cad_fps_n[now] += md_st[k].n - fn0; cad_fps_us[now] += md_st[k].us - fu0; }   // ritmo del juego en cada nivel
        bool few = g + l <= 100;                                      // casi nada llega a la Quest: o no se envia (lecturas abandonadas) o se pierde todo
        if (chk && cad_alive(t) && g < 1u << 30 && (!few || n > 20)) {
            bool b = few ? cad_sent_pk - p0 > 300 : l * 10 > g + l, s = n > 20 && a * 10 > n; if (now == CAD_LEVELS && n > 20 && (a * 20 > n || rm > CAD_TIGHT_US)) { s = true; slow = 1; }   // el 5 va justo: basta una ventana
            bad = b ? bad + 1 : 0; slow = s ? slow + 1 : 0;
            if (b || s) good = t;
            if ((bad >= 4 || slow >= 2) && now > 1) { cad_say(t, bad >= 4 ? "BAJA por perdidas" : "BAJA por lectura lenta", now - 1); if (slow && now == CAD_LEVELS) fail5++; cap = now - 1; cad_down++; bad = slow = 0; if (hold < 80000000) hold *= 2; }
            else if (!b && !s && cap < top && hs_since(t, good) > hold) { cap++; good = t; cad_say(t, "SUBE", cap); }
        } else good = t;
        g0 = cad_got; l0 = cad_lost_pk; p0 = cad_sent_pk; a0 = cad_aborts; n0 = cad_sent_fr; i0 = cad_s[CAD_LEVELS].n; r0 = cad_s[CAD_LEVELS].read; fk = (uint32_t)k; if (k < MD_N) { fn0 = md_st[k].n; fu0 = md_st[k].us; } chk = t;
    }
    uint32_t l = k == MD_IN_END ? 0 : top < cap ? top : cap; cad_auto_level = l;
    if (l != cad_level_now) { __atomic_store_n(&cad_level_now, l, __ATOMIC_SEQ_CST); if (cad_changes++ < 200) cad_say(t, "pasa a", l); }
}
#else
static void cad_tick(uint64_t t)
{
    static int prev = -1; static uint64_t chk; static uint32_t g0, l0;
    if (!hs_faking() || !vr_real_first) { cad_level_now = 0; return; }
    int k = md_where(hs_since(t, vr_real_first)); uint32_t want = k < MD_N ? md_plan[k].load : k == MD_IN_LEAD ? 1 : 0;
    if (k != prev) {
        if (prev >= 0 && prev < MD_N && md_plan[prev].load && md_plan[prev].load != 9) { cad_stat *s = &cad_s[md_plan[prev].load]; s->got1 = cad_got; s->lost1 = cad_lost_pk; }
        if (k < MD_N && md_plan[k].load && md_plan[k].load != 9) { cad_stat *s = &cad_s[md_plan[k].load]; s->got0 = cad_got; s->lost0 = cad_lost_pk; }
        prev = k;
    }
    if (want == 9 && !cad_auto_level) {
        uint32_t base = (cad_ms(0) + cad_ms(4)) / 2, best = 1;
        for (uint32_t l = 2; l <= CAD_LEVELS; l++) { const cad_stat *s = &cad_s[l]; if (s->n > 50 && s->late * 20 < s->n && cad_loss(s) < 30 && cad_ms((int)l) <= base + 1000) best = l; }
        cad_auto_level = best; g0 = cad_got; l0 = cad_lost_pk; chk = t; cad_say(t, "elige", best);
    }
    if (want == 9 && hs_since(t, chk) > 2000000) {                    // la red no alcanza: un escalon menos
        uint32_t g = cad_got - g0, l = cad_new(cad_lost_pk, l0);
        if (cad_alive(t) && g + l > 100 && l * 10 > g + l && cad_auto_level > 1) { cad_auto_level--; cad_down++; cad_say(t, "BAJA por perdidas", cad_auto_level); }
        g0 = cad_got; l0 = cad_lost_pk; chk = t;
    }
    uint32_t l = want == 9 ? cad_auto_level : want;
    if (l != cad_level_now) { __atomic_store_n(&cad_level_now, l, __ATOMIC_SEQ_CST); cad_say(t, "pasa a", l); }
}
#endif
static bool cad_gone(uint64_t t) { return cad_rx_at && hs_since(t, cad_rx_at) > CAD_GONE_US; }
static void cad_summary(void)
{
    mw_s("    cadena: cabezas="); mw_u(cad_rx_n); mw_s(" rechazadas="); mw_u(cad_rx_bad); mw_s(" conexiones="); mw_u(cad_joins); mw_s(" perdidas_de_senal="); mw_u(cad_drops); mw_s(" imagenes="); mw_u(cad_sent_fr);
    mw_s(" paquetes="); mw_u(cad_sent_pk); mw_s(" errores_envio="); mw_u(cad_err_pk); mw_s(" perdidos_en_la_Quest="); mw_u(cad_lost_pk); mw_s(" abandonadas="); mw_u(cad_aborts); mw_s(" textura_no_valida="); mw_u(cad_badtex);
    mw_s(" nivel_final="); mw_u(cad_auto_level); mw_s(" bajadas="); mw_u(cad_down); mw_s(" ultimo_retraso_us="); mw_u(cad_lat_us); mw_s(" cabeza_peor_retraso_us="); mw_u(cad_late_us); mw_s(" cabezas_tarde="); mw_u(cad_late_pk); mw_s(" peor_pausa_sin_escuchar_us="); mw_u(cad_deaf); mw_c('\n');
    for (int l = 1; l <= CAD_FLAT; l++) if (cad_s[l].n) {
        const cad_stat *s = &cad_s[l]; mw_s("    cadena_nivel_"); mw_u((uint64_t)l); mw_s(": imagenes="); mw_u(s->n); mw_s(" lectura_media_us="); mw_u(s->read / s->n); mw_s(" lectura_peor_us="); mw_u(s->max);
        mw_s(" abandonadas="); mw_u(s->late); mw_s(" hasta_enviar_us="); mw_u(s->n > s->late ? s->age / (s->n - s->late) : 0); if (s->got1) { mw_s(" perdidos_por_mil="); mw_u(cad_loss(s)); } if (l <= CAD_LEVELS && cad_fps_n[l]) { mw_s(" fotogramas_del_juego="); mw_u(cad_fps_n[l]); mw_s(" media_us="); mw_u(cad_fps_us[l] / cad_fps_n[l]); } mw_c('\n');
    }
}
#else
static void cad_tick(uint64_t t) { (void)t; }
static void cad_summary(void) { }
static bool cad_gone(uint64_t t) { (void)t; return false; }
#endif
