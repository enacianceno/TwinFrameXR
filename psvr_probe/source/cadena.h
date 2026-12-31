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
#ifdef AC7
#define CAD_LIMIT (cad_ema > 25000 ? 40000ull : CAD_DEAD_US)      // a 30 imagenes por segundo el juego tarda el doble en volver a pintar encima
#define CAD_AUTO_K 9u              // 65 grados, con la cuenta de los paquetes
#else
#define CAD_LIMIT CAD_DEAD_US
#endif
static volatile uint32_t gl_spread;       // gpulec.h
#if defined AC7 && !defined FARPOINT
static volatile uint32_t rt_set;          // ritmo.h
#endif
#ifdef PARTIDA
#define CAD_LOST_US 2000000ull             // el WiFi se queda mudo a ratos de hasta 0,6 s (T4a): la cabeza espera quieta donde estaba; solo a los 2 s vuelve al frente
#else
#define CAD_LOST_US 300000ull
#endif
#define CAD_BACK_US 700000ull
#define CAD_JOIN_US 300000ull
#ifdef PARTIDA
#ifndef CAD_GONE_US
#define CAD_GONE_US 1800000000ull          // v1.35: 30 minutos. En T5b la Quest se durmio 8 min; a los 2 se dejaba de fingir y ya no se podia volver
#endif
#else
#define CAD_GONE_US 30000000ull            // sin Quest durante 30 s: se sale de la VR
#endif
typedef struct {
    int32_t (*recv)(void *b, uint32_t n, uint32_t *ip, uint16_t *port);   // <0 nada; ip y puerto tal como van en la red
    int32_t (*send)(const void *b, uint32_t n, uint32_t ip, uint16_t port);
} cad_api;
static cad_api cad;
// --- cabeza recibida ---
static volatile uint32_t cad_seqlock, cad_ip, cad_rx_n, cad_rx_bad, cad_exit_n, cad_hseq, cad_got, cad_lost_pk, cad_lat_us, cad_shown, cad_req, cad_queue_us, cad_rearm_n; static volatile uint16_t cad_portn;
static volatile uint64_t cad_rx_at; static float cad_q[7] = { 0, 0, 0, 1, 0, 0, 0 };      // giro y desplazamiento
static volatile uint32_t cad_pos_n, cad_pos_mm[3];                                              // para el registro: cuantos paquetes lo traian y el mayor en cada eje
// Limite suave: hasta el 60 % del tope no se toca; despues frena poco a poco y nunca lo pasa. Asi no se atraviesa la cabina ni hay un golpe al llegar.
static float cad_soft(float x, float lo, float hi)      // lo y hi: metros, los dos positivos
{
    float m = x < 0 ? lo : hi, a = (x < 0 ? -x : x) / m; if (a > .6f) { float e = (a - .6f) / .4f; a = .6f + .4f * e / (1.f + e); }
    return x < 0 ? -a * m : a * m;
}
static void cad_place(const cad_head_pkt *p, float *o)
{
    o[0] = o[1] = o[2] = 0; if (!(p->flags & CAD_F_POS)) return;
    for (int i = 0; i < 3; i++) if (!(p->pos[i] > -10.f && p->pos[i] < 10.f)) return;                  // tambien descarta lo que no es un numero
    o[0] = cad_soft(p->pos[0], .35f, .35f); o[1] = cad_soft(p->pos[1], .35f, .20f); o[2] = cad_soft(p->pos[2], .40f, .15f);      // lados; abajo y arriba; adelante y atras
    cad_pos_n++; for (int i = 0; i < 3; i++) { uint32_t mm = (uint32_t)((o[i] < 0 ? -o[i] : o[i]) * 1000.f); if (mm > cad_pos_mm[i]) cad_pos_mm[i] = mm; }
}
static uint32_t cad_drops, cad_joins; static volatile uint32_t cad_flags;
static bool cad_alive(uint64_t t) { uint64_t r = __atomic_load_n(&cad_rx_at, __ATOMIC_ACQUIRE); return r && hs_since(t, r) < CAD_LOST_US; }
static bool cad_private(uint32_t ip) { uint32_t a = ip & 255, b = ip >> 8 & 255; return a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32); }
static bool cad_take(const cad_head_pkt *p, int32_t n, uint32_t ip, uint16_t port, uint64_t t)
{
    bool same = ip == cad_ip && port == cad_portn, live = cad_alive(t);
    float s = p->q[0] * p->q[0] + p->q[1] * p->q[1] + p->q[2] * p->q[2] + p->q[3] * p->q[3];
    if (n != (int32_t)sizeof *p || p->magic != CAD_MAGIC_H || p->key != CAD_KEY || !cad_private(ip) || !(s > .98f && s < 1.02f) || (live && !same)) { cad_rx_bad++; return false; }
    if (live && (int32_t)(p->seq - cad_hseq) <= 0) return false;       // viejo o repetido
    if (!live) { cad_joins++; cad_exit_n = cad_rearm_n = 0; }
    float at[3]; cad_place(p, at);
    __atomic_add_fetch(&cad_seqlock, 1, __ATOMIC_SEQ_CST);
    for (int i = 0; i < 7; i++) cad_q[i] = i < 4 ? p->q[i] : at[i - 4];
    cad_hseq = p->seq; cad_ip = ip; cad_portn = port;
    __atomic_add_fetch(&cad_seqlock, 1, __ATOMIC_SEQ_CST);
    cad_got = p->got; cad_lost_pk = p->lost; cad_lat_us = p->lat_us; cad_queue_us = p->queue_us; cad_shown = p->frames; if ((p->flags >> 4 & 15) <= CAD_RANKS) cad_req = p->flags >> 4 & 15; cad_rx_n++;
    cad_flags = p->flags; cad_exit_n = p->flags & CAD_F_EXIT ? cad_exit_n + 1 : 0; cad_rearm_n = p->flags & CAD_F_REARM ? cad_rearm_n + 1 : 0;
    __atomic_store_n(&cad_rx_at, t, __ATOMIC_RELEASE);
    return true;
}
// En T4a la cabeza llego 13 veces de golpe casi un segundo tarde. Para saber si la retiene la red o nuestro hilo: mayor pausa sin escuchar
// (cad_deaf) frente a mayor retraso del paquete respecto al mas rapido (cad_late_us). Escucha el hilo de red y, si se duerme, los de lectura.
static volatile uint32_t cad_ear, cad_deaf, cad_late_us, cad_late_pk; static volatile uint64_t cad_heard;
static void cad_again(const cad_nack_pkt *p, uint32_t ip, uint64_t t);
static bool pm_take(const cad_pad_pkt *p, uint32_t ip, uint64_t t);      // mando_ps4.h
// v1.37: en que punto esta el plugin, para que la app lo diga. Lo ponen fakeplan.h y main.c.
#ifdef PARTIDA
#include "despierta.h"
#ifdef FARPOINT
#define CAD_RSV (CAD_S_WAKE | CAD_S_GAME(2) | CAD_S_HAND | CAD_S_HAND2)
#elif defined AC7
#define CAD_RSV (CAD_S_WAKE | CAD_S_GAME(1))
#else
#define CAD_RSV (CAD_S_WAKE | CAD_S_GAME(0))
#endif
#else
#define CAD_RSV 0
#endif
static volatile uint32_t cad_code, cad_wait_s, cad_vr_s, cad_find_n;
static bool cad_status(uint32_t ip, uint16_t port)
{
    static uint32_t seq; cad_stat_pkt o = { CAD_MAGIC_S, __atomic_add_fetch(&seq, 1, __ATOMIC_RELAXED), CAD_KEY, CAD_VER, (uint8_t)cad_code, (uint8_t)gl_spread, cad_vr_s, cad_wait_s, CAD_RSV };
#ifdef FARPOINT
    o.rsv |= CAD_S_HAND | CAD_S_HAND2;
#endif
    return cad.send && cad.send(&o, sizeof o, ip, port) >= 0;
}
// La app busca la PS4 en la red local. Solo se contesta a direcciones privadas, a quien trae la marca, con un paquete del mismo tamano y 20 veces por segundo como mucho.
static void cad_find(const cad_find_pkt *p, uint32_t ip, uint16_t port, uint64_t t)
{
    static uint64_t from; static uint32_t n;
    if (p->key != CAD_KEY || !cad_private(ip)) { cad_rx_bad++; return; }
    if (!from || hs_since(t, from) > 1000000) { from = t; n = 0; }
    if (n++ < 20) { cad_find_n++; cad_status(ip, port); }
}
static void cad_status_tick(void)                                    // hilo de red
{
    static uint64_t at; static uint32_t was; uint64_t t = hs.now_us(); if (!cad_alive(t)) return;
    if (at && was == cad_code && hs_since(t, at) < 500000) return;
    at = t; was = cad_code; cad_status(cad_ip, cad_portn);
}
#ifdef FARPOINT
#include "farpoint_mano.h"
#endif
static void cad_listen(void)
{
    static int64_t base; static bool have;
    if (!cad.recv || __atomic_exchange_n(&cad_ear, 1, __ATOMIC_ACQUIRE)) return;
    cad_both_pkt b; uint32_t ip = 0; uint16_t port = 0; uint64_t t = hs.now_us();
    if (cad_heard && hs_faking() && hs_since(t, cad_heard) > cad_deaf) cad_deaf = (uint32_t)hs_since(t, cad_heard);
    for (int i = 0; i < 128; i++) {
        int32_t n = cad.recv(&b, sizeof b, &ip, &port); if (n < 0) break;
        cad_head_pkt p = b.h; const cad_pad_pkt *pad = NULL; if (n == (int32_t)sizeof b && p.magic == CAD_MAGIC_H) { pad = &b.p; n = (int32_t)sizeof p; }      // cabeza y mandos juntos
        if (n == (int32_t)sizeof(cad_find_pkt) && p.magic == CAD_MAGIC_D) { cad_find((const cad_find_pkt *)&b, ip, port, t); continue; }
#if defined PARTIDA && !defined AC7
        if (lw_take(&b, n, ip)) continue;
#endif
        if (n == (int32_t)sizeof(cad_pad_pkt) && p.magic == CAD_MAGIC_M) { pm_take((const cad_pad_pkt *)&b, ip, t); continue; }
#ifdef FARPOINT
        if (n == (int32_t)sizeof(cad_hand_pkt) && p.magic == CAD_MAGIC_C) { hd_take((const cad_hand_pkt *)&b, ip, t); continue; }
#endif
#if defined PARTIDA && defined AC7
        if (lw_take(&b, n, ip)) continue;
#endif
        if (n == (int32_t)sizeof p && p.magic == CAD_MAGIC_N) { cad_again((const cad_nack_pkt *)&b, ip, t); continue; }
        if (pad && pad->magic != CAD_MAGIC_M) { cad_rx_bad++; continue; }
        bool was = cad_alive(t); if (!cad_take(&p, n, ip, port, t)) continue;      // la copia de seguridad cae aqui: mismo numero
        if (pad) pm_take(pad, ip, t);
        int64_t d = (int64_t)(t - p.t_us); if (!have || !was || d < base) { base = d; have = true; }      // relojes distintos: solo cuenta la diferencia
        if (hs_faking() && d - base < 10000000) { if (d - base > cad_late_us) cad_late_us = (uint32_t)(d - base); cad_late_pk += d - base > 200000; }
    }
    __atomic_store_n(&cad_heard, t, __ATOMIC_RELEASE);
    __atomic_store_n(&cad_ear, 0, __ATOMIC_RELEASE);
}
static bool cad_read_q(float *q, uint32_t *seq)      // 7: giro y desplazamiento
{
    for (int i = 0; i < 1000; i++) {
        uint32_t a = __atomic_load_n(&cad_seqlock, __ATOMIC_SEQ_CST);
        for (int k = 0; k < 7; k++) q[k] = ((volatile float *)cad_q)[k];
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
static void cad_head(uint64_t t, float *q, float *pos)
{
    static float from[7] = { 0, 0, 0, 1 }, last[7] = { 0, 0, 0, 1 }; static bool was; static uint64_t since;
    while (__atomic_exchange_n(&cad_hl, 1, __ATOMIC_ACQUIRE)) { }
    float net[7], front[7] = { 0, 0, 0, 1 }; uint32_t seq = 0; bool live = cad_alive(t) && cad_read_q(net, &seq);
    if (live != was) { was = live; since = t; for (int i = 0; i < 7; i++) from[i] = last[i]; if (!live) cad_drops++; }
    uint64_t dt = hs_since(t, since), all = live ? CAD_JOIN_US : CAD_BACK_US; const float *to = live ? net : front;
    for (int i = 0; i < 4; i++) q[i] = from[i];
    float v = 1.f; if (!since || dt >= all) for (int i = 0; i < 4; i++) q[i] = to[i];
    else { float u = (float)dt / (float)all; v = u * u * (3.f - 2.f * u); cad_mix(q, to, v); }
    for (int i = 0; i < 3; i++) pos[i] = last[4 + i] = v == 1.f ? to[4 + i] : from[4 + i] + (to[4 + i] - from[4 + i]) * v;
    cad_out_t *o = &cad_out[cad_out_n++ & 63];
    for (int i = 0; i < 4; i++) { last[i] = q[i]; o->q[i] = q[i]; } o->seq = live ? seq : 0;
    __atomic_store_n(&cad_hl, 0, __ATOMIC_RELEASE);
}
#ifdef AC7
// Entrega por capas: no trae la postura de la cabeza en un sitio conocido. Se busca en la capa (floats 0x48 a 0xa8) una de las que se le han dado, casi exacta;
// si no esta, vale la ultima entregada. 1 = encontrada en la capa, 0 = la ultima.
static int cad_pose_ml(const float *f, uint32_t n, float *pose7, bool reset)
{
    int at = -1; float bd = 1e-7f; if (reset) { for (int i = 0; i < 7; i++) pose7[i] = 0.f; pose7[6] = 1.f; }
    while (__atomic_exchange_n(&cad_hl, 1, __ATOMIC_ACQUIRE)) { }
    if (reset && cad_out_n) for (int k = 0; k < 4; k++) pose7[3 + k] = cad_out[(cad_out_n - 1) & 63].q[k];
    for (uint32_t w = 0; w + 4 <= n; w++) for (uint32_t i = 0; i < 64 && i < cad_out_n; i++) {
        const cad_out_t *o = &cad_out[(cad_out_n - 1 - i) & 63]; float a = 0;
        for (int k = 0; k < 4; k++) { float d = o->q[k] - f[w + k]; a += d * d; }
        if (a < bd) { bd = a; at = (int)w; for (int k = 0; k < 4; k++) pose7[3 + k] = f[w + k]; }
    }
    __atomic_store_n(&cad_hl, 0, __ATOMIC_RELEASE); return at;
}
#endif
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
    float q[4], p[3]; cad_head(t, q, p);
    for (int i = 0; i < n; i++, o += stride) {
        o[0] = p[0] + ex[i] * (1.f - 2.f * (q[1] * q[1] + q[2] * q[2])); o[1] = p[1] + ex[i] * 2.f * (q[0] * q[1] + q[2] * q[3]); o[2] = 1.5f + p[2] + ex[i] * 2.f * (q[0] * q[2] - q[1] * q[3]);
        o[4] = q[0]; o[5] = q[1]; o[6] = q[2]; o[7] = q[3];
    }
}
// --- lectura ---
#include "mosaico.h"
#include "etc2gpu.h"
enum { CD_IDLE, CD_WORK, CD_SEND, CD_GPU };
#define CAD_NONE 0x40000000u
static volatile uint32_t cad_st, cad_next = CAD_NONE, cad_rows_done, cad_abort, cad_level_now, cad_auto_level, cad_sending;
// v0.5: segunda capa (menus y textos de Ace Combat 7), encima de la escena. on 0: no hay. Punto s de la escena (0 a 1) -> a[ojo] + b[ojo] * s de esta textura.
// mode 0: color ya multiplicado por su opacidad. 1: sin multiplicar. 2: su opacidad no sirve, se suma.
// v0.6: va, vb: lo mismo en vertical. part: 0 toda la textura es de este ojo; 1, 2: solo su mitad izquierda o derecha. Fuera de lo suyo no hay nada.
typedef struct { uint64_t addr; uint32_t on, pitch, w, h, w3, mode; float a[2], b[2], va, vb; uint32_t part; } cad_ui;
#ifdef AC7
static struct { bool on; vr_tex t; uint32_t w3, mode; float uv[8]; } cad_lay;      // la que acaba de entregar el juego (observe.h)
static uint32_t cad_top; static void cad_layer(cad_ui *u, const vr_tex *a, const float *uv, uint32_t w3);
// cad_letter: tamano de lo que va pegado a la vista, por ciento
static uint32_t cad_lay_n, cad_lay_no, cad_letter = 75, cad_lay_small, cad_ema = 16683; static struct { uint64_t a, n; } cad_lok[6]; static uint32_t cad_lokn;
#endif
// Dos imagenes guardadas: la que se envia y la anterior, por si la Quest pide algun paquete que se perdio.
typedef struct { cad_img_pkt h; cad_geo g; volatile uint32_t frame, bad, busy, sent, again; uint32_t pitch, lo[2], hi[2]; cad_ui u; uint32_t tw, th; float sa[2], sb; uint64_t t0; uint64_t blk[CAD_MAXBLK]; } cad_slot;      // lo, hi: columnas de la ventana que son de ese ojo (hi 0: todas)
static cad_slot cad_sl[2]; static uint32_t cad_cur;
#define cad_g   (cad_sl[cad_cur].g)
#define cad_h   (cad_sl[cad_cur].h)
#define cad_blk (cad_sl[cad_cur].blk)
static uint32_t cad_re_n, cad_re_ask, cad_re_old; static uint64_t cad_bytes;      // v1.34m: bytes de imagen enviados, con las cabeceras de red
static uint64_t cad_src[2], cad_ok[8], cad_t0; static uint32_t cad_pitch, cad_swap, cad_last_n, cad_nok;
static uint32_t cad_sent_pk, cad_sent_fr, cad_err_pk, cad_aborts, cad_badtex, cad_late_n;
typedef struct { uint64_t read, age; uint32_t n, max, late, got0, lost0, got1, lost1; } cad_stat; static cad_stat cad_s[CAD_TOP + 1];
static uint32_t cad_down, cad_fps_n[CAD_RANKS + 1]; static uint64_t cad_fps_us[CAD_RANKS + 1];
static void iq_off(uint32_t i);
static bool cad_flip(void)                                 // la otra; false: aun se esta enviando
{
    cad_slot *s = &cad_sl[cad_cur ^ 1]; if (s->busy) return false;
    s->frame = 0; s->bad = 0; s->sent = s->again = 0;
    iq_off((uint32_t)(s - cad_sl));
    __atomic_thread_fence(__ATOMIC_SEQ_CST); cad_cur ^= 1; return true;
}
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
#ifdef AC7
static uint32_t cad_skew;      // imagenes de «Cargando» enviadas entre medias: la numeracion nunca va hacia atras
#define CAD_SKEW cad_skew
#else
#define CAD_SKEW 0u
#endif
static uint32_t cad_flat_n, cad_flat_ab; 
#ifdef CAD_TV
#define CAD_NZ1 cad_g.nz != 1 ||
static volatile uint32_t cad_tv;      // se esta mandando la imagen de la TV (tv.h)
#else
#define cad_tv 0
#define CAD_NZ1
#endif
static uint32_t cad_lo[2], cad_hi[2], cad_off[2];      // cad_off: donde empieza la ventana, si no es al principio de la direccion
static bool cad_is_flat(bool two, const vr_tex *a) { return !two && hs_faking() && vr_real_first && a->w >= 1280 && a->w <= 1920 && a->h >= 720 && a->h <= 1080 && a->dfmt == 10 && a->tile == 10 && a->pitch >= a->w && a->pitch <= 2048 && !(a->pitch & 127) && !(a->addr & 255); }
static bool cad_flat_on(void) { return cad_flat_go != 0; }
static void cad_flat_frame(uint64_t t, uint32_t n, const vr_tex *a, uint32_t w3)
{
    static const float uv[8] = { 1, 1, .5f, .5f, 1, 1, .5f, .5f };
    if (!cad_flat_go) { cad_forget(); __atomic_store_n(&cad_flat_go, 1, __ATOMIC_SEQ_CST); }
    if (!cad_level_now || !cad.send || !cad_alive(t) || n - cad_last_n < 4 || cad_st != CD_IDLE || __atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE)) return;
    if (!cad_known(a->addr, (uint64_t)a->pitch * ((a->h + 63) & ~63u) * 4)) { cad_badtex++; return; }
    if (!cad_flip()) return;
    if ((cad_g.level != CAD_FLAT || CAD_NZ1 cad_g.w != a->w || cad_g.h != a->h) && !cad_make(&cad_g, CAD_FLAT, a->w, a->h, uv)) { cad_g.level = 0; cad_badtex++; return; }
#ifdef CAD_TV
    cad_lo[0] = cad_hi[0] = cad_off[0] = 0; cad_sl[cad_cur].u.on = 0;
#endif
    cad_last_n = n; cad_src[0] = cad_src[1] = a->addr; cad_pitch = a->pitch; cad_swap = (w3 & 7) == 6; cad_t0 = cad_sl[cad_cur].t0 = t; cad_flat_n++;
    cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = n + CAD_SKEW; cad_h.level = CAD_FLAT; cad_h.state = 1; cad_h.w = (uint16_t)a->w; cad_h.h = (uint16_t)a->h;
    for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
    cad_h.q[0] = cad_h.q[1] = cad_h.q[2] = 0; cad_h.q[3] = 1; cad_h.headseq = 0; cad_h.game_us = 16683;
    cad_abort = 0; cad_rows_done = 0;
    __atomic_store_n(&cad_next, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&cad_st, CD_WORK, __ATOMIC_SEQ_CST);
}
static uint32_t gl_gate(uint32_t l, uint64_t a, uint64_t b, uint32_t pitch, uint32_t w, uint32_t h, uint32_t w3); static void gl_note(uint64_t t);
#ifdef AC7
static bool gl_off(void);
#endif
static void gl_turn(uint64_t t); static bool gl_start(cad_slot *s, uint64_t t, uint64_t a, uint64_t b, uint32_t w3); static bool gl_work(void); static bool gl_ready(void); static void gl_summary(void); static void gl_tick(uint64_t t);      // gpulec.h
#ifdef AC7
// Los dos ojos en una textura, lado a lado (AC7_vr1: 2112x1188; AC7_vr3, en la mision: 1920x1080). Cada ojo pasa a ser su mitad, con sus propias coordenadas:
// la direccion no cambia; la GPU lee la textura entera y el procesador suma el principio de la mitad (cad_off). Vale para cualquier ancho.
static bool cad_split(const vr_tex *a, const vr_tex *b, const float *uv, vr_tex *l, float *o)
{
    if (a->addr != b->addr || a->w != b->w || a->h != b->h || a->pitch != b->pitch || (a->w & 7) || a->pitch < a->w || uv[2] >= .5f || uv[6] <= .5f) return false;
    *l = *a; l->w = a->w / 2; for (int i = 0; i < 8; i++) o[i] = uv[i];
    o[0] *= 2; o[4] *= 2; o[2] *= 2; o[6] = o[6] * 2 - 1; return true;
}
// Tamano con el que trabaja la GPU: el de la memoria de salida (cad_make). Una escena mayor o menor se lee entera y se ajusta al leer. Los puntos van de 0 a 1, asi que nada mas cambia.
static uint32_t cad_fit(uint32_t v, uint32_t lo, uint32_t hi) { return v < lo ? lo : v > hi ? hi : v & ~7u; }
static void cad_virtual(const vr_tex *a, const float *uv, uint32_t *w, uint32_t *h)
{
    *w = cad_fit(a->w, 848, 1160); *h = cad_fit(a->h, 848, 1300); if (a->w == *w && a->h == *h) return;
    float need = (float)*w * uv[0] / uv[1]; if (need > (float)*h) *h = cad_fit((uint32_t)need + 8, 848, 1300);      // el circulo que se envia se mide con el alto
}
// Lo que pide el juego y no se sabe leer: una linea por caso, para la version siguiente.
static uint32_t cad_odd_n;
static void cad_odd(uint64_t t, const char *why, const vr_tex *a, const vr_tex *b, const float *uv, uint32_t w3)
{
    static struct { uint32_t w, h, p, k; } seen[12]; uint32_t k = a->tile | a->dfmt << 8 | (a->addr == b->addr) << 16;
    for (uint32_t i = 0; i < cad_odd_n; i++) if (seen[i].w == a->w && seen[i].h == a->h && seen[i].p == a->pitch && seen[i].k == k) return;
    if (cad_odd_n == 12) return;
    seen[cad_odd_n].w = a->w; seen[cad_odd_n].h = a->h; seen[cad_odd_n].p = a->pitch; seen[cad_odd_n++].k = k;
    hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "TAMANO DESCONOCIDO ("); tx_s(&x, why); tx_s(&x, "): "); const vr_tex *v[2] = { a, b };
    for (int i = 0; i < 2; i++) { tx_s(&x, i ? " der=" : "izq="); tx_u(&x, v[i]->w); tx_c(&x, 'x'); tx_u(&x, v[i]->h); tx_s(&x, " paso="); tx_u(&x, v[i]->pitch); tx_s(&x, " mosaico="); tx_u(&x, v[i]->tile); tx_s(&x, " formato="); tx_u(&x, v[i]->dfmt); }
    tx_s(&x, a->addr == b->addr ? " misma_textura" : " separadas"); tx_s(&x, " canales="); tx_x(&x, w3); tx_s(&x, " uv_x10000="); for (int i = 0; i < 8; i++) { if (i) tx_c(&x, ','); if (uv[i] < 0) tx_c(&x, '-'); tx_u(&x, (uint64_t)(e2_abs(uv[i]) * 10000.f + .5f)); }
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
#endif
// Hilo del juego, con el cerrojo, en cada entrega. Solo apunta el trabajo.
static void cad_frame(uint64_t t, uint32_t n, bool big, const vr_tex *a, const vr_tex *b, const float *uv, const float *pose, uint32_t w3)
{
    static uint64_t prev; static uint32_t ema; if (prev && hs_since(t, prev) < 100000) ema = (uint32_t)((ema * 15ull + hs_since(t, prev)) / 16); else { ema = 16683; cad_forget(); } prev = t;   // tras un paron las texturas pueden ser otras
    if (!big) { cad_forget(); return; }
    gl_turn(t);
    uint32_t l = cad_wire(cad_level_now);
#ifdef AC7
#ifndef FARPOINT
    if (rt_set) { ema = rt_set; rt_set = 0; }      // ritmo.h acaba de cambiar el ritmo: no hace falta esperar a notarlo
#endif
    const uint32_t step = ema > 25000 ? 1 : 2; cad_ema = ema; vr_tex half; float suv[8]; const uint32_t full = a->w; const vr_tex *oa = a, *ob = b; const float *ouv = uv;
    const bool side = cad_split(a, b, uv, &half, suv); if (side) { a = b = &half; uv = suv; }
#else
    const uint32_t step = 2;
#endif
    if (!l || !hs_faking() || !pose || !cad.send || !cad_alive(t) || n - cad_last_n < step || cad_st != CD_IDLE || __atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE)) return;
#ifdef AC7
    const bool tiles = (a->tile == 10 || a->tile == 14) && a->tile == b->tile;
#else
    const bool tiles = a->tile == 10 && b->tile == 10;
#endif
    bool fmt = a->dfmt == 10 && b->dfmt == 10 && tiles && a->w == b->w && a->h == b->h && a->pitch == b->pitch && a->pitch >= a->w && !(a->pitch & 127) && !(a->addr & 255) && !(b->addr & 255);
    uint64_t bytes = (uint64_t)a->pitch * ((a->h + 63) & ~63u) * 4;
#ifdef AC7
    bool size = a->w >= 256 && a->h >= 256 && a->w <= 2048 && a->h <= 2048 && a->pitch <= 8192 && uv[0] > .05f && uv[1] > .05f && uv[4] > .05f && uv[5] > .05f;
    if (!fmt || !size) { cad_odd(t, fmt ? "tamano" : "formato", oa, ob, ouv, w3); cad_badtex++; return; }
    if (!cad_known(a->addr, bytes) || !cad_known(b->addr, bytes)) { cad_odd(t, "memoria", oa, ob, ouv, w3); cad_badtex++; return; }
#else
    if (!fmt || !cad_known(a->addr, bytes) || !cad_known(b->addr, bytes)) { cad_badtex++; return; }
#endif
    const uint32_t pit = a->pitch | (a->tile == 14 ? CAD_THIN : 0);
    if (cad_sl[cad_cur ^ 1].busy) return;
#ifdef AC7
    cad_ui u; cad_layer(&u, a, uv, w3); cad_top = u.on;
#endif
    l = gl_gate(l, a->addr, b->addr, pit, a->w, a->h, w3);
    if (!cad_flip()) return;
#ifdef AC7
    uint32_t vw = a->w, vh = a->h; bool same = true; if (l >= CAD_GPU) cad_virtual(a, uv, &vw, &vh);
    for (int i = 0; i < 8; i++) same &= cad_h.uv[i] == uv[i];
    if (cad_g.level != l || cad_g.w != vw || cad_g.h != vh || !same) {
        bool ok = (l >= CAD_GPU || l < 4 || vw <= 1900) && cad_make(&cad_g, l, vw, vh, uv);
        for (uint32_t k = l >= CAD_GPU ? CAD_AUTO_K : l < 4 ? l : 4; !ok && --k; ) if (l < CAD_GPU || k >= CAD_GPU) { ok = cad_make(&cad_g, k, vw, vh, uv); if (ok) l = k; }      // no cabe con ese nivel: el siguiente
        if (!ok) { cad_g.level = 0; cad_odd(t, "reparto", oa, ob, ouv, w3); cad_badtex++; return; }
    }
#else
    if ((cad_g.level != l || cad_g.w != a->w || cad_g.h != a->h) && !cad_make(&cad_g, l, a->w, a->h, uv)) { cad_g.level = 0; cad_badtex++; return; }
#endif
    cad_last_n = n; cad_src[0] = a->addr; cad_src[1] = b->addr; cad_pitch = pit; cad_swap = (w3 & 7) == 6; cad_t0 = cad_sl[cad_cur].t0 = t;
#ifdef AC7
    cad_slot *me = &cad_sl[cad_cur]; me->u = u; me->tw = full; me->th = a->h; me->sb = side ? .5f : 1.f;
    for (uint32_t e = 0; e < 2; e++) { cad_lo[e] = 0; cad_hi[e] = side ? a->w : 0; cad_off[e] = e && side ? a->w : 0; me->sa[e] = e && side ? .5f : 0.f; }
#endif
    cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = n + CAD_SKEW; cad_h.level = (uint8_t)l; cad_h.state = 1; cad_h.w = (uint16_t)cad_g.w; cad_h.h = (uint16_t)cad_g.h;
    for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
    for (int i = 0; i < 4; i++) cad_h.q[i] = pose[3 + i];
    cad_h.headseq = cad_which(pose + 3); cad_h.game_us = ema;
    if (l >= CAD_GPU) { cad_sl[cad_cur].pitch = pit; gl_start(&cad_sl[cad_cur], t, a->addr, b->addr, w3); return; }
    cad_abort = 0; cad_rows_done = 0;
    __atomic_store_n(&cad_next, 0, __ATOMIC_SEQ_CST);      // lo ultimo: un hilo rezagado no puede coger filas antes
    __atomic_store_n(&cad_st, CD_WORK, __ATOMIC_SEQ_CST);
}
// 4 puntos seguidos de una fila; x, multiplo de 4. En el mosaico 14 estan en dos lecturas de la misma linea de memoria.
static __m128i cad_four(uint64_t base, uint32_t x, uint32_t y, uint32_t pitch)
{
    if (!(pitch & CAD_THIN)) return _mm_stream_load_si128((__m128i *)(base + cad_at(x, y, pitch)));
    __m128i *q = (__m128i *)(base + cad_at(x, y & ~1u, pitch)), a = _mm_stream_load_si128(q), b = _mm_stream_load_si128(q + 1);
    return y & 1 ? _mm_unpackhi_epi64(a, b) : _mm_unpacklo_epi64(a, b);
}
#ifdef AC7
static uint8_t cad_u8(uint32_t v) { return (uint8_t)(v > 255 ? 255 : v); }
static uint32_t cad_over(uint32_t mode, uint32_t u, uint32_t v, uint32_t a) { return mode == 2 ? u + v : ((mode ? u * a : u * 255u) + v * (255u - a) + 127u) / 255u; }
// La segunda capa encima de 4 puntos seguidos de la escena, con el procesador: el punto mas cercano.
static void cad_top4(const cad_ui *u, uint32_t e, uint32_t x4, uint32_t y, uint8_t *c)
{
    float v = u->va + u->vb * ((float)y + .5f) / (float)cad_g.h, lo = u->part && e ? .5f : 0.f, hi = u->part && !e ? .5f : 1.f; if (v < 0 || v > 1.f) return;      // fuera de su parte no hay nada
    uint32_t uy = (uint32_t)(v * (float)u->h), at = ~0u; uint8_t q[16]; if (uy >= u->h) uy = u->h - 1;
    for (uint32_t k = 0; k < 4; k++) {
        float f = u->a[e] + u->b[e] * ((float)(x4 + k) + .5f) / (float)cad_g.w; if (f < lo || f > hi) continue;
        uint32_t ux = (uint32_t)(f * (float)u->w); if (ux >= u->w) ux = u->w - 1;
        if (ux >> 2 != at) { at = ux >> 2; _mm_storeu_si128((__m128i *)q, cad_four(u->addr, at * 4, uy, u->pitch)); }
        const uint8_t *s = q + (ux & 3) * 4; if (!*(const uint32_t *)s) continue;
        for (int j = 0; j < 3; j++) c[k * 4 + (uint32_t)j] = cad_u8(cad_over(u->mode, s[j], c[k * 4 + (uint32_t)j], s[3]));
    }
}
// Vale esta segunda capa para esta escena? Misma organizacion y orden de colores, mismas lineas, y memoria legible.
static void cad_layer(cad_ui *u, const vr_tex *a, const float *uv, uint32_t w3)
{
    u->on = 0; if (!cad_lay.on) return;
    const vr_tex *t = &cad_lay.t; const float *l = cad_lay.uv; bool ok = t->dfmt == 10 && t->tile == a->tile && !((cad_lay.w3 ^ w3) & 0x1ff) && t->w >= 256 && t->h >= 256 && t->pitch >= t->w && !(t->pitch & 127) && !(t->addr & 255);
    // Igual en los dos ojos: el juego la entrega pegada a la vista. Se encoge hacia el centro para que se lea sin perseguirla. Si es distinta por ojo puede marcar cosas de la escena: no se toca.
    u->part = l[2] < .5f && l[6] > .5f; bool stuck = !u->part; for (int i = 0; i < 4; i++) stuck &= e2_abs(l[i] - l[4 + i]) < .002f;
    float m = stuck ? (float)cad_letter / 100.f : 1.f;
    for (int e = 0; ok && e < 2; e++) {
        const float *o = uv + e * 4, *q = l + e * 4; ok = o[0] > .05f && q[0] > .05f && o[1] > .05f && q[1] > .05f && e2_abs(q[1] * uv[1] - l[1] * o[1]) < .002f && e2_abs(q[3] - l[3]) < .002f && e2_abs(o[3] - uv[3]) < .002f;
        if (ok) { u->b[e] = q[0] / (o[0] * m); u->a[e] = q[2] - u->b[e] * o[2]; u->vb = q[1] / (o[1] * m); u->va = q[3] - u->vb * o[3]; ok = u->b[e] < 8.f && u->vb < 8.f && u->a[e] > -8.f && u->a[e] < 8.f && u->va > -8.f && u->va < 8.f; }
    }
    uint64_t n = (uint64_t)t->pitch * ((t->h + 63) & ~63u) * 4; bool seen = false; if (!cad_nok) cad_lokn = 0;
    for (uint32_t i = 0; i < cad_lokn; i++) seen |= cad_lok[i].a == t->addr && cad_lok[i].n == n;
    if (ok && !seen) { for (uint64_t p = t->addr; ok && p < t->addr + n; ) { uint64_t s, e; int32_t q = 0; ok = hs.range(p, &s, &e, &q) && e > p && (q & VR_RD); p = e; } if (ok) { if (cad_lokn == 6) cad_lokn = 0; cad_lok[cad_lokn].a = t->addr; cad_lok[cad_lokn++].n = n; } }
    if (!ok) { cad_lay_no++; return; }
    u->addr = t->addr; u->pitch = t->pitch | (t->tile == 14 ? CAD_THIN : 0); u->w = t->w; u->h = t->h; u->w3 = cad_lay.w3; u->mode = (cad_lay.w3 >> 9 & 7) == 7 ? cad_lay.mode : 2; u->on = 1; cad_lay_n++; cad_lay_small += stuck;
}
#endif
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
            uint32_t x4 = x & ~3u, lo = cad_lo[r->eye], hi = cad_hi[r->eye]; if (hi) { if (x4 < lo) x4 = lo; if (x4 + 4 > hi) x4 = hi - 4; }
            __m128i v = cad_four(base, x4 + cad_off[r->eye], y, cad_pitch);   // 4 puntos seguidos: la lectura cuesta lo mismo que uno
            uint8_t c[16]; _mm_storeu_si128((__m128i *)c, v);
#ifdef AC7
            if (cad_sl[cad_cur].u.on) cad_top4(&cad_sl[cad_cur].u, r->eye, x4, y, c);
#endif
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
// Arma el paquete i de una imagen. Devuelve sus bytes, o 0 si esa imagen ya no esta.
static uint32_t cad_pack(const cad_slot *s, uint32_t i, uint32_t frame, uint8_t *buf)
{
    cad_img_pkt h = s->h; uint32_t f = i * CAD_BLKS, k = cad_in(&s->g, i); if (!k) return 0;
    h.count = (uint16_t)cad_count(&s->g); h.idx = (uint16_t)i; h.first = f; h.blocks = (uint16_t)k;
    for (uint32_t j = 0; j < k; j++) ((uint64_t *)(buf + sizeof h))[j] = s->blk[f + j];
    __atomic_thread_fence(__ATOMIC_SEQ_CST); if (frame && s->frame != frame) return 0;      // la cambiaron mientras se copiaba
    h.sent = __atomic_add_fetch(&cad_sent_pk, 1, __ATOMIC_SEQ_CST);
    for (uint32_t j = 0; j < sizeof h / 4; j++) ((uint32_t *)buf)[j] = ((const uint32_t *)&h)[j];
    return (uint32_t)sizeof h + k * 8;
}
static void cad_ship(cad_slot *s, uint32_t from, uint32_t to, uint32_t group, uint32_t rest)
{
    uint8_t buf[sizeof(cad_img_pkt) + CAD_BLKS * 8] __attribute__((aligned(16))); uint32_t ip = cad_ip; uint16_t port = cad_portn;
    s->h.t0[0] = (uint32_t)s->t0; s->h.t0[1] = (uint32_t)(s->t0 >> 32); s->h.age_us = (uint32_t)hs_since(hs.now_us(), s->t0); s->frame = s->h.frame;
    for (uint32_t i = from; i < to; i++) {
        uint32_t n = cad_pack(s, i, 0, buf); if (n) { if (cad.send(buf, n, ip, port) < 0) cad_err_pk++; else __atomic_add_fetch(&cad_bytes, n + 42, __ATOMIC_RELAXED); }
        __atomic_store_n(&s->sent, i + 1, __ATOMIC_RELEASE);
        if ((i & (group - 1)) == group - 1) hs.sleep_us(rest);      // en rafagas cortas
    }
}
#include "iqenvio.h"
static void iq_off(uint32_t i) { iq_ey[i][0].on = iq_ey[i][1].on = 0; }
// La Quest pide los paquetes que le faltan. Como mucho una cuarta parte de la imagen, y solo si sigue guardada.
static void cad_again(const cad_nack_pkt *p, uint32_t ip, uint64_t t)
{
    if (p->key != CAD_KEY || ip != cad_ip || !cad_alive(t) || !hs_faking()) { cad_rx_bad++; return; }
    cad_slot *s = NULL; for (int i = 0; i < 2; i++) if (cad_sl[i].frame && cad_sl[i].frame == p->frame) s = &cad_sl[i];
    cad_re_ask++; if (!s) { cad_re_old++; return; }
    if (iq_again(s, p, ip)) return;
    uint8_t buf[sizeof(cad_img_pkt) + CAD_BLKS * 8] __attribute__((aligned(16))); uint32_t max = cad_count(&s->g) / 4 + 4;
    // v1.37: primero el centro de los dos ojos, y en grupos de 4 para no dar otro golpe a una red que ya va llena.
    for (uint32_t w = 0, k = 0; w < 2; w++) for (uint32_t i = 0; i < CAD_MAXPK && i < s->sent && s->again < max; i++) if ((p->bits[i / 32] >> (i & 31) & 1) && cad_mid(&s->g, i) != (w != 0)) {
        if (k++ && !(k & 3)) hs.sleep_us(100);
        uint32_t n = cad_pack(s, i, p->frame, buf); if (!n) return;
        s->again++; cad_re_n++; if (cad.send(buf, n, ip, cad_portn) < 0) cad_err_pk++; else __atomic_add_fetch(&cad_bytes, n + 42, __ATOMIC_RELAXED);
    }
}
// Una vuelta de un hilo de lectura. Devuelve lo que conviene dormir.
static uint32_t cad_worker(void)
{
    if (hs_since(hs.now_us(), cad_heard) > 3000) cad_listen();
    if (gl_work()) return 0;
    if (__atomic_load_n(&cad_st, __ATOMIC_ACQUIRE) != CD_WORK) return (cad_level_now || cad_tv) && hs_faking() ? cad_level_now > CAD_LEVELS ? 200 : 300 : 5000;
    uint32_t i = __atomic_fetch_add(&cad_next, 1, __ATOMIC_SEQ_CST), total = cad_g.nrows;
    if (i >= total) return 300;
    __atomic_add_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    if (!cad_abort) {
        if (!__atomic_load_n(cad_g.level == CAD_FLAT ? &cad_flat_go : &md_go, __ATOMIC_SEQ_CST) || hs_since(hs.now_us(), cad_t0) > (cad_tv && cad_g.level == CAD_FLAT ? 78000ull : CAD_LIMIT)) cad_abort = 1; else cad_line(&cad_g.row[i]);
    }
    __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    if (__atomic_add_fetch(&cad_rows_done, 1, __ATOMIC_SEQ_CST) < total) return 0;
    uint32_t us = (uint32_t)hs_since(hs.now_us(), cad_t0); cad_stat *s = &cad_s[cad_g.level]; bool bad = cad_abort;
    s->n++; s->read += us; if (us > s->max) s->max = us; s->late += bad; cad_h.read_us = us;
    md_put(EV_CADR, cad_g.level | (uint32_t)bad << 8, us);
    if (bad) { if (cad_g.level == CAD_FLAT) cad_flat_ab++; else cad_aborts++; }      // las de la carga no hacen bajar el nivel de la partida
    else {
        __atomic_store_n(&cad_sending, 1, __ATOMIC_SEQ_CST);
        cad_ship(&cad_sl[cad_cur], 0, cad_count(&cad_g), 16, 200); cad_sent_fr++; us = (uint32_t)hs_since(hs.now_us(), cad_t0); s->age += us; md_put(EV_CADS, cad_h.headseq, us);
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
#define CAD_55   6u
#define CAD_AUTO 8u                        // v1.34m: solo, hasta 65 grados; el de 82 (9) se pide a mano
// v1.37: la Quest mide cuanto esperan los paquetes en la red (queue_us). Si esa espera crece, la red se esta llenando: se baja un escalon antes de que empiece a tirar.
#define CAD_QUEUE_US 12000u
#define CAD_CALM_US  120000000ull          // tras bajar por la red: 2 minutos seguidos limpios antes de subir un escalon; si vuelve a caer, 4 y luego 8
static uint32_t cad_early; static uint64_t cad_calm = CAD_CALM_US;
#ifdef CAD_TEST
static uint32_t cad_fixed; static uint32_t cad_noimg;                 // solo en el banco: nivel fijo, para medir el envio sin que cambie nada mas
#endif
static const char *cad_deg(uint32_t l) { static const char *const n[] = { "55", "60", "65", "82"
        , "62 sin reducir", "67 sin reducir"
        }; return l >= CAD_55 && l <= CAD_RANKS ? n[l - CAD_55] : "5"; }
static void cad_drop(uint64_t t, uint32_t from, uint32_t to, const char *why)
{ char b[64]; const char *p[] = { cad_deg(from), " BAJA A ", cad_deg(to), " por ", why }; uint32_t n = 0; for (int i = 0; i < 5; i++) for (const char *q = p[i]; *q && n < 63; q++) b[n++] = *q; b[n] = 0; cad_say(t, b, to); }
// Comparacion del envio repartido con el de golpes, en la misma partida: cambia cada 20 s durante los primeros CAD_ALT_US (config.txt: reparto=2).
#define CAD_ALT_US 240000000ull
typedef struct { uint64_t us, lat, queue; uint32_t got, lost, n; } cad_sp; static cad_sp cad_spm[2][CAD_RANKS + 1]; static uint32_t cad_alt;
static void cad_sp_text(hs_txt *x, uint32_t m, uint32_t l)
{
    const cad_sp *s = &cad_spm[m][l]; tx_s(x, m ? "ENVIO REPARTIDO nivel=" : "ENVIO A GOLPES nivel="); tx_u(x, l); tx_s(x, " segundos="); tx_u(x, s->us / 1000000); tx_s(x, " recibidos="); tx_u(x, s->got); tx_s(x, " perdidos="); tx_u(x, s->lost);
    tx_s(x, " perdidos_por_diez_mil="); tx_u(x, s->got + s->lost ? s->lost * 10000ull / (s->got + s->lost) : 0); tx_s(x, " retraso_us="); tx_u(x, s->lat / s->n); tx_s(x, " cola_us="); tx_u(x, s->queue / s->n); tx_c(x, '\n');
}
// v1.34m: medida por nivel, en ventanas de 2 s con el mismo nivel de principio a fin y sin pantalla plana.
typedef struct { uint64_t us, bytes, fus, lat; uint32_t sent, shown, got, lost, fr, n, latmax; } cad_lv; static cad_lv cad_m[CAD_RANKS + 1];
static void cad_lv_text(hs_txt *x, uint32_t l, const cad_lv *a, const cad_lv *b)
{
    uint64_t us = a->us - b->us, fr = a->fr - b->fr, n = a->n - b->n; uint32_t g = a->got - b->got, p = a->lost - b->lost; if (!us || !n) return;
    tx_s(x, "NIVEL "); tx_u(x, l); tx_s(x, ": segundos="); tx_u(x, us / 1000000); tx_s(x, " juego_x10="); tx_u(x, a->fus - b->fus ? fr * 10000000ull / (a->fus - b->fus) : 0); tx_s(x, " enviadas_x10="); tx_u(x, (uint64_t)(a->sent - b->sent) * 10000000ull / us); tx_s(x, " en_la_Quest_x10="); tx_u(x, (uint64_t)(a->shown - b->shown) * 10000000ull / us);
    tx_s(x, " retraso_us="); tx_u(x, (a->lat - b->lat) / n); tx_s(x, " peor_us="); tx_u(x, a->latmax); tx_s(x, " recibidos="); tx_u(x, g); tx_s(x, " perdidos="); tx_u(x, p); tx_s(x, " Mbit_x10="); tx_u(x, (a->bytes - b->bytes) * 80 / us); tx_c(x, '\n');
}
#define CAD_START 4u
#if defined AC7 && !defined FARPOINT
#define CAD_CPUPOOR 1      // el procesador no da para estos tamanos: no se espera de mas para volver a la GPU
#else
#define CAD_CPUPOOR 0
#endif
#ifdef AC7
#define CAD_EASY 2u                        // con dos capas el procesador no llega con mas (AC7_vr3)
static void cad_loading(uint64_t t); static void es_tick(uint64_t t, uint32_t img);
#ifndef FARPOINT
static void rt_tick(uint64_t t, uint32_t img);
#endif
static uint32_t fl_images(void); static void tv_tick(uint64_t t); static void tv_summary(void);
#endif
#define CAD_FORGET_US 1800000000ull        // v1.37: media hora sin bajadas y se olvidan las de antes; en una partida larga un mal rato no fija el nivel para siempre
#ifdef AC7
#define CAD_TIGHT_US (cad_ema > 25000 ? 36000u : 23500u)
#else
#define CAD_TIGHT_US 23500u                // media de lectura: el limite es 26 ms
#endif
// Partida. Sin peticion de la Quest (0), automatico: empieza en el 4 (T4b: 8 min sin fallos) y sube al 5 tras 10 s buenos.
// Con peticion (boton B o Y), ese nivel. Los cortes sueltos del WiFi no dependen del nivel (T4a): solo baja si 4 ventanas seguidas de 2 s
// pierden mas del 10 %, o si en 2 seguidas mas del 10 % de las lecturas no llega a tiempo. Tras una bajada, el siguiente intento de subir
// espera el doble, hasta 80 s: asi no va y viene.
static void cad_tick(uint64_t t)
{
    static int prev = -1; static uint64_t chk, good, hold = 10000000; static uint64_t r0, fu0; static uint32_t g0, l0, a0, n0, i0, fn0, fk, want, cap = CAD_START, bad, slow, p0, fail5, drag, latn, downs, qhi, gtop = CAD_RANKS; static uint8_t falls[CAD_RANKS + 1]; static uint64_t fsum, latsum, fs7, la7, qat, moved, calm_at;
#ifdef FARPOINT
    static uint64_t fp_at; static uint32_t fp_n;      // cuando cayo al procesador porque la GPU llegaba tarde, y cuantas veces
#endif
#ifdef AC7
#if defined PARTIDA && !defined FARPOINT
    tv_tick(t);
#endif
    cad_loading(t); es_tick(t, fl_images());
#ifndef FARPOINT
    rt_tick(t, fl_images());
#endif
#endif
    if (!hs_faking() || !vr_real_first) { cad_level_now = 0; return; }
    int k = md_where(hs_since(t, vr_real_first));
    if (k != prev) {                                                  // constancia en el disco cada 90 s, por si se cierra el juego sin salir
        if (prev >= 0 && prev < MD_N) { hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "PARTIDA tramo="); static uint32_t tn; tx_u(&x, ++tn); tx_s(&x, " fotogramas="); tx_u(&x, md_st[prev].n); tx_s(&x, " media_us="); tx_u(&x, cad_ms(prev)); tx_s(&x, " mas_de_20ms="); tx_u(&x, md_st[prev].late20); tx_s(&x, " peor_us="); tx_u(&x, md_st[prev].max); tx_s(&x, " en_2d="); tx_u(&x, vr_starts2d); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); cad_say(t, "sigue", cad_level_now); }
        if (k < MD_N) { md_stat *z = &md_st[(k + 1) % MD_N]; uint8_t *y = (uint8_t *)z; for (size_t i = 0; i < sizeof *z; i++) y[i] = 0; }      // el tramo que viene: dentro de una vuelta entera, aun no se usa
        prev = k;
    }
    gl_tick(t); gl_note(t);
    static uint32_t ln, sh0, ns0; static uint64_t by0; bool win = false;
    if (cad_req != want) { want = cad_req; cap = want ? CAD_RANKS : CAD_START; hold = 10000000; cad_calm = CAD_CALM_US; downs = qhi = 0; cad_say(t, want ? "pide la Quest" : "automatico", want); good = t; chk = 0; bad = slow = fail5 = drag = 0; gtop = CAD_RANKS; for (int i = 0; i <= CAD_RANKS; i++) falls[i] = 0; }
    static uint32_t dwn; if (cad_down != dwn) { dwn = cad_down; calm_at = t; } if (!calm_at) calm_at = t;
    if (hs_since(t, calm_at) > CAD_FORGET_US) { calm_at = t; if (downs || fail5 || gtop < CAD_RANKS) cad_say(t, "media hora buena: se olvidan las bajadas", cad_level_now); gtop = CAD_RANKS; downs = fail5 = 0; hold = 10000000; cad_calm = CAD_CALM_US; for (int i = 0; i <= CAD_RANKS; i++) falls[i] = 0; }
    const uint32_t iq_p = iq_profile(), iq_top = iq_profs[iq_p].rank; static uint32_t iq_pw; static bool iq_back;      // iq_back: bajo solo para comparar; puede volver a los 10 s
    if (iq_p != iq_pw) {      // otro perfil, elegido por quien juega: no hereda las esperas del anterior. Con 10 s limpios a 65 o mas se pone al momento; si no, se parte de 65 como mucho. Un nivel pedido a mano se respeta
        const bool calm = cap >= CAD_AUTO && hs_since(t, good) > 10000000; iq_pw = iq_p; iq_back = false; cad_say(t, iq_profs[iq_p].name, iq_top); gtop = CAD_RANKS; downs = 0; cad_calm = CAD_CALM_US; good = moved = t; bad = slow = drag = latn = qhi = 0;
        if (!want) { if (iq_p && calm) cap = iq_top; else if (cap > CAD_AUTO) cap = CAD_AUTO; }
    }
#define CAD_IQTOP iq_top
#define CAD_IQON (iq_p != 0)
#define CAD_CALM1 (iq_p && (!downs || iq_back) ? 10000000 : cad_calm)      // la primera subida al nivel del perfil, a los 10 s limpios; tras una caida, como siempre
    bool gpu = gl_ready() && (cad_flags & CAD_F_GPU); uint32_t top = want ? want : CAD_IQTOP; if (top > CAD_LEVELS && !gpu) top = CAD_LEVELS; if (top > gtop) top = gtop;      // gtop: dos caidas desde el mismo nivel por la red o por tiempo, y ese ya no se vuelve a probar
#ifdef AC7
    if (gpu && !want && !downs && cap < CAD_AUTO) { cap = CAD_AUTO; good = moved = t; bad = slow = 0; chk = 0; cad_say(t, "LA GPU YA LEE: directo a", cap); }      // v0.6: sin 10 s de prueba con el procesador
#ifdef FARPOINT
    // Farpoint, 30-12-2026: al cargar, la GPU va tarde unos segundos, se pasa al procesador y ahi se quedaba, borroso, porque el procesador tampoco llega y nunca hay 10 s limpios.
    // Se vuelve a la GPU a los 10 s de la caida, vaya como vaya el procesador; si vuelve a caer, a los 20, 40 y 80 s. gtop sigue mandando: dos caidas desde un nivel y ese ya no se prueba.
    if (cad_req != 0) fp_at = 0;
    if (fp_at && gpu && !want && cap <= CAD_LEVELS && !gl_off() && cad_alive(t) && !cad_flat_on() && hs_since(t, fp_at) > 10000000ull << (fp_n < 4 ? fp_n - 1 : 3)) { fp_at = 0; cap = top < CAD_AUTO ? top : CAD_AUTO; good = moved = t; bad = slow = drag = latn = qhi = 0; chk = 0; cad_say(t, "la GPU otra vez, tras la carga", cap); }
#endif
    if (gl_off() && !want && (cad_flags & CAD_F_GPU) && top > CAD_EASY) top = CAD_EASY;      // mientras se abre (1,5 s), algo ligero
#endif
    if (fail5 >= 3 && top == CAD_LEVELS) top--;      // tres veces lento: esta consola no da para el 5, no se insiste
#ifdef CAD_TEST
    if (cad_noimg) { cad_level_now = cad_auto_level = 0; return; }
    if (cad_fixed) { cad_level_now = cad_auto_level = gpu ? cad_fixed : CAD_LEVELS; return; }
#endif
    #define CAD_DOWN(to) do { cap = (to); good = moved = t; cad_down++; downs++; bad = slow = drag = latn = qhi = 0; if (downs > 1 && cad_calm < 480000000ull) cad_calm *= 2; } while (0)
    // Aviso temprano: tres medidas seguidas (0,3 s) con la cola crecida. Un silencio suelto del WiFi no llega a tres.
    if (hs_since(t, qat) >= 100000) {
        uint32_t now = top < cap ? top : cap; qat = t;
        if (now > CAD_55 && cad_alive(t) && !cad_flat_on() && hs_since(t, moved) > 1500000) {
            // Si acaba de bajar por esto y la espera sigue igual, no era por nuestro peso: bajar mas no la quita. Solo si ha crecido (o por perdidas, abajo).
            static uint64_t qlast; static uint32_t qref; uint32_t lim = qlast && hs_since(t, qlast) < 25000000 ? qref + 10000 : CAD_QUEUE_US;
            qhi = cad_queue_us > lim ? qhi + 1 : 0;
            if (qhi >= 3) { qlast = t; qref = cad_queue_us; uint32_t to = now - 1; cad_drop(t, now, to, "aviso de retraso"); cad_early++; if (now > CAD_AUTO && !CAD_IQON) gtop = CAD_AUTO; CAD_DOWN(to); }
        } else qhi = 0;
    }
    if (!chk || hs_since(t, chk) > 2000000) {
        uint32_t g = cad_got - g0, l = cad_new(cad_lost_pk, l0), a = cad_aborts - a0, n = cad_sent_fr - n0 + a, now = top < cap ? top : cap;
        const cad_stat *s5 = &cad_s[CAD_LEVELS]; uint32_t rn = s5->n - i0, rm = rn ? (uint32_t)((s5->read - r0) / rn) : 0;
        // Niveles 6 a 8: se quedan solo si la red y el juego los aguantan. Se comparan con lo visto en el 5 o menos.
        uint32_t fn = chk && fk == (uint32_t)k && k < MD_N ? md_st[k].n - fn0 : 0, fm = fn > 30 ? (uint32_t)((md_st[k].us - fu0) / fn) : 0, la = cad_lat_us; const char *out = NULL;
        if (chk && now <= CAD_LEVELS) { if (fm) fsum = fsum ? (fsum * 3 + fm) / 4 : fm; if (la) latsum = latsum ? (latsum * 3 + la) / 4 : la; latn = drag = 0; }
        else if (chk) { latn = latsum && la > latsum + 60000 ? latn + 1 : 0; drag = 0;      // v1.36: el 6 y el 7 no se comparan en fotogramas con el 5: en T5c el que frenaba al juego era el 5 (49 frente a 58)
            // v1.35: el 8 (82 grados) se compara con lo visto en el 7 (65), mas estricto, y vuelve al 7 sin insistir.
            if (now == CAD_AUTO) { if (fm) fs7 = fs7 ? (fs7 * 3 + fm) / 4 : fm; if (la) la7 = la7 ? (la7 * 3 + la) / 4 : la; }
            else if (now > CAD_AUTO && ln == now && fs7) { static uint32_t f8, l8; f8 = fm > fs7 + 1000 ? f8 + 1 : 0; l8 = la > la7 + 30000 ? l8 + 1 : 0; latn = l8; drag = f8 >= 2 ? 3 : 0; if (latn >= 2 || drag) f8 = l8 = 0; }
            if (now <= CAD_AUTO) latn = 0;      // v1.37: hasta 65, el retraso de la red lo vigila el aviso temprano; comparar el total con el del 5 mezclaba el ritmo del juego
            if (latn >= 2) out = "VUELVE AL 5 por retraso"; if (drag >= 3) out = "VUELVE AL 5 por fotogramas"; }
        if (chk && fk == (uint32_t)k && k < MD_N) { cad_fps_n[now] += md_st[k].n - fn0; cad_fps_us[now] += md_st[k].us - fu0; }   // ritmo del juego en cada nivel
        if (chk && ln == now && fn && cad_alive(t) && g < 1u << 30 && !cad_flat_on()) {
            static cad_lv old[CAD_RANKS + 1]; cad_lv *m = &cad_m[now]; m->us += hs_since(t, chk); m->bytes += cad_bytes - by0; m->fr += fn; m->fus += md_st[k].us - fu0; m->sent += cad_sent_fr - ns0; m->shown += cad_new(cad_shown, sh0); m->got += g; m->lost += l; m->lat += la; m->n++; if (la > m->latmax) m->latmax = la;
            if (m->n % 10 == 0) { hs_txt x; x.n = 0; tx_t(&x, t); cad_lv_text(&x, now, m, &old[now]); hs.disk(x.b, x.n); old[now] = *m; }      // cada 20 s, directo al disco
            static uint32_t sm = 2; uint32_t m2 = gl_spread;
            if (now > CAD_LEVELS && sm == m2) { cad_sp *q = &cad_spm[m2][now]; q->us += hs_since(t, chk); q->got += g; q->lost += l; q->lat += la; q->queue += cad_queue_us; if (++q->n % 30 == 0) { hs_txt x; x.n = 0; tx_t(&x, t); cad_sp_text(&x, m2, now); hs.disk(x.b, x.n); } }      // la ventana del cambio no cuenta
            sm = m2;
        }
        if (cad_alt == 2) { uint64_t v = hs_since(t, vr_real_first); __atomic_store_n(&gl_spread, v > CAD_ALT_US || (v / 20000000 & 1), __ATOMIC_SEQ_CST); }
        win = true; by0 = cad_bytes; sh0 = cad_shown; ns0 = cad_sent_fr;
        bool few = g + l <= 100;                                      // casi nada llega a la Quest: o no se envia (lecturas abandonadas) o se pierde todo
        if (chk && cad_alive(t) && g < 1u << 30 && (!few || n > 20)) {
            bool up = now > CAD_LEVELS, b = few ? cad_sent_pk - p0 > 300 : l * (now > CAD_AUTO && !CAD_IQON ? 50 : now >= CAD_AUTO && CAD_IQON ? 20 : now == CAD_AUTO ? 20 : now > CAD_55 ? 12 : up ? 7 : 10) > g + l, s = n > 20 && a * 10 > n; if (now == CAD_LEVELS && n > 20 && (a * 20 > n || rm > CAD_TIGHT_US)) { s = true; slow = 1; }   // el 5 va justo: basta una ventana
            bad = b ? bad + (up && l * 4 > g + l ? 2 : 1) : 0; slow = s ? slow + 1 : 0;      // en los de la GPU, mas del 25 % en una ventana ya basta
            if (b || s || (up && (l * 33 > g + l || cad_queue_us > CAD_QUEUE_US))) good = t;      // para subir: menos del 3 % y sin cola
            if (up && !out && (bad >= 2 || slow >= 2)) out = bad >= 2 ? "VUELVE AL 5 por perdidas" : "VUELVE AL 5 por lecturas fuera de tiempo";
            // Por fotogramas (o por el retraso que ellos traen) no se culpa al nivel sin mas: en Squadrons cada escena va a su ritmo, y comparar con otra anterior echaba el nivel del perfil a los 6 s (30-12-2026).
            // Se baja a 65 y se mide alli la MISMA escena unos 6 s. Si a 65 va igual de lento, era la escena: se vuelve a los 10 s y no se pregunta en un minuto. Tres veces seguidas mas rapido a 65: era el nivel, y se deja.
            static uint32_t iq_fm, iq_wn, iq_ws, iq_bad; static uint64_t iq_ok; static uint32_t iq_tp; if (iq_tp != iq_p) { iq_tp = iq_p; iq_fm = iq_bad = 0; iq_ok = 0; }
            if (iq_p && !want && now > CAD_AUTO && bad < 2 && slow < 2 && (drag >= 3 || (latn >= 2 && fm > fs7 + 1000))) {
                out = NULL; drag = latn = 0;
                if (!iq_ok || hs_since(t, iq_ok) > 60000000) { iq_fm = fm; iq_wn = iq_ws = 0; iq_back = true; cap = CAD_AUTO; good = moved = t; bad = slow = 0; cad_say(t, "perfil: baja a 65 para comparar la misma escena", CAD_AUTO); }
            } else if (now < CAD_AUTO) { iq_fm = 0; iq_back = false; }      // la red lo bajo mas: la comparacion ya no vale
            else if (iq_fm && now == CAD_AUTO && fm && ln == now) {
                if (iq_wn++) iq_ws += fm;      // la primera ventana aun lleva el cambio
                if (iq_wn == 4) { uint32_t m = iq_ws / 3; bool lv = iq_fm > m + 1000; iq_bad = lv ? iq_bad + 1 : 0; iq_fm = 0; if (!lv) { iq_ok = t; if (fs7 < m) fs7 = m; }
                    cad_say(t, !lv ? "perfil: era la escena, vuelve" : iq_bad < 3 ? "perfil: a 65 va mejor, se probara otra vez" : "perfil: era el nivel, se queda en 65", CAD_AUTO); if (iq_bad >= 3) { gtop = CAD_AUTO; iq_bad = 0; } }
            }
            if (up && out && now > CAD_AUTO) { cad_say(t, drag ? "82 VUELVE A 65 por fotogramas" : latn >= 2 ? "82 VUELVE A 65 por retraso" : bad >= 2 ? "82 VUELVE A 65 por perdidas" : "82 VUELVE A 65 por lecturas fuera de tiempo", CAD_AUTO); if (!CAD_IQON) gtop = CAD_AUTO; CAD_DOWN(CAD_AUTO); }
            // v1.37: por la red se baja un solo escalon (65, 60, 55) y no se sube hasta un rato largo limpio. Al 5 solo si la lectura llega tarde o si a 55 se pierde mas del 14 %.
            else if (up && out && now > CAD_55 && slow < 2) { cad_drop(t, now, now - 1, bad >= 2 ? "perdidas" : "retraso"); CAD_DOWN(now - 1); }
#if defined AC7 && !defined FARPOINT
            // ac7-0.12: en este juego el procesador no llega ni al 5 (AC7_60: de 55 grados cayo al 2 y no volvio en 10 minutos). Con la GPU leyendo a tiempo, 55 aguanta las rachas del WiFi: solo se baja si dura (unos 8 s perdiendo mas del 25 %, o 16 s perdiendo menos).
            else if (up && out && gpu && slow < 2 && bad < 8) { static uint32_t said; if (bad < 4 && said++ < 40) cad_say(t, "racha mala: se queda en 55", CAD_55); good = t; latn = 0; }
#endif
            else if (up && out) { cad_say(t, out, CAD_LEVELS);
#ifdef FARPOINT
                if (slow >= 2) { if (hs_since(t, moved) > 60000000) falls[now] = fp_n = 0; fp_at = t; fp_n++; }      // tras un minuto bueno, es otra carga: no se suma a las anteriores
#endif
                cap = CAD_LEVELS; good = moved = t; downs++; if (slow >= 2 && ++falls[now] >= 2) gtop = now - 1; cad_down++; bad = slow = drag = latn = 0; if (hold < 80000000) hold *= 2; }
#ifdef AC7
            else if (n > 20 && cad_ema > 25000 && a * 2 > n && now > CAD_EASY && now <= CAD_LEVELS) { cad_say(t, "BAJA: el procesador no llega", CAD_EASY); cap = CAD_EASY; cad_down++; bad = slow = 0; if (hold < 80000000) hold *= 2; }      // mas de la mitad sin acabar: no se baja de uno en uno, que son segundos sin imagen
#endif
            else if ((bad >= 4 || slow >= 2) && now > 1) { cad_say(t, bad >= 4 ? "BAJA por perdidas" : "BAJA por lectura lenta", now - 1); if (slow && now == CAD_LEVELS) fail5++; cap = now - 1; cad_down++; bad = slow = 0; if (hold < 80000000) hold *= 2; }
            else if (!b && !s && cap < top && hs_since(t, good) > (cap <= CAD_LEVELS ? gpu && (!downs || CAD_CPUPOOR) ? 10000000 : hold : CAD_CALM1)) { cap = cap <= CAD_LEVELS && gpu && !downs ? CAD_AUTO : cap + 1;
#if defined AC7 && !defined FARPOINT
                if (gpu && cap <= CAD_LEVELS) cap = CAD_55;      // si aun asi se bajo de la GPU, se vuelve directo a ella: los pasos de en medio son del procesador
#endif
                if (!want && cap > CAD_AUTO) cap = top;      // de 65 se pasa directo al nivel del perfil
                moved = t; if (cap > top) cap = top; good = t; cad_say(t, "SUBE", cap); }      // v1.35: 65 grados es el nivel por defecto, sin pasar por los otros
        } else good = t;
        g0 = cad_got; l0 = cad_lost_pk; p0 = cad_sent_pk; a0 = cad_aborts; n0 = cad_sent_fr; i0 = cad_s[CAD_LEVELS].n; r0 = cad_s[CAD_LEVELS].read; fk = (uint32_t)k; if (k < MD_N) { fn0 = md_st[k].n; fu0 = md_st[k].us; } chk = t;
    }
    uint32_t l = k == MD_IN_END ? 0 : top < cap ? top : cap; cad_auto_level = l; if (win) ln = l; else if (l != ln) ln = 99;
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
    gl_summary();
    iq_summary();
#ifdef PARTIDA
#if defined AC7 && !defined FARPOINT
    tv_summary();
#endif
    static const cad_lv zero; for (uint32_t i = 1; i <= CAD_RANKS; i++) if (cad_m[i].n) { hs_txt x; x.n = 0; tx_s(&x, "    "); cad_lv_text(&x, i, &cad_m[i], &zero); x.b[x.n] = 0; mw_s(x.b); }
    for (uint32_t m = 0; m < 2; m++) for (uint32_t i = 1; i <= CAD_RANKS; i++) if (cad_spm[m][i].n) { hs_txt x; x.n = 0; tx_s(&x, "    "); cad_sp_text(&x, m, i); x.b[x.n] = 0; mw_s(x.b); }
    mw_s("    aviso_temprano="); mw_u(cad_early); mw_s(" busquedas_contestadas="); mw_u(cad_find_n); mw_s(" espera_para_subir_s="); mw_u(cad_calm / 1000000); mw_c('\n');
#endif
    mw_s("    cadena: cabezas="); mw_u(cad_rx_n); mw_s(" con_posicion="); mw_u(cad_pos_n); mw_s(" mayor_mm="); for (int i = 0; i < 3; i++) { if (i) mw_c(','); mw_u(cad_pos_mm[i]); } mw_s(" rechazadas="); mw_u(cad_rx_bad); mw_s(" conexiones="); mw_u(cad_joins); mw_s(" perdidas_de_senal="); mw_u(cad_drops); mw_s(" imagenes="); mw_u(cad_sent_fr);
    mw_s(" paquetes="); mw_u(cad_sent_pk); mw_s(" errores_envio="); mw_u(cad_err_pk); mw_s(" perdidos_en_la_Quest="); mw_u(cad_lost_pk); mw_s(" abandonadas="); mw_u(cad_aborts); mw_s(" textura_no_valida="); mw_u(cad_badtex);
    mw_s(" nivel_final="); mw_u(cad_auto_level); mw_s(" bajadas="); mw_u(cad_down); mw_s(" ultimo_retraso_us="); mw_u(cad_lat_us); mw_s(" cabeza_peor_retraso_us="); mw_u(cad_late_us); mw_s(" cabezas_tarde="); mw_u(cad_late_pk); mw_s(" peor_pausa_sin_escuchar_us="); mw_u(cad_deaf); mw_s(" reenviados="); mw_u(cad_re_n); mw_s(" pedidos="); mw_u(cad_re_ask); mw_s(" pedidos_tarde="); mw_u(cad_re_old); mw_c('\n');
    for (int l = 1; l <= CAD_TOP; l++) if (cad_s[l].n) {
        int rk = l == CAD_FLAT ? 0 : l > CAD_FLAT ? l - 1 : l;
        const cad_stat *s = &cad_s[l]; if (rk) { mw_s("    cadena_nivel_"); mw_u((uint64_t)rk); } else mw_s("    cadena_plana"); mw_s(": imagenes="); mw_u(s->n); mw_s(" lectura_media_us="); mw_u(s->read / s->n); mw_s(" lectura_peor_us="); mw_u(s->max);
        mw_s(" abandonadas="); mw_u(s->late); mw_s(" hasta_enviar_us="); mw_u(s->n > s->late ? s->age / (s->n - s->late) : 0); if (s->got1) { mw_s(" perdidos_por_mil="); mw_u(cad_loss(s)); } if (rk && cad_fps_n[rk]) { mw_s(" fotogramas_del_juego="); mw_u(cad_fps_n[rk]); mw_s(" media_us="); mw_u(cad_fps_us[rk] / cad_fps_n[rk]); } mw_c('\n');
    }
}
#else
static void cad_tick(uint64_t t) { (void)t; }
static void cad_summary(void) { }
static bool cad_gone(uint64_t t) { (void)t; return false; }
#endif
