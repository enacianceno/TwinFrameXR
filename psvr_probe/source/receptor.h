// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// receptor.h: lado de la Quest de la cadena minima, sin llamadas al sistema para poder probarlo en el PC.
// Junta paquetes, descomprime y deja lista la imagen mas nueva. Un paquete perdido nunca deja puntos de otra imagen.
#pragma once
#include "cadcomun.h"
#include "etc2gpu.h"
#ifndef INT64_MAX
#define INT64_MAX 0x7fffffffffffffffll
#endif
#ifdef __ANDROID__
#include <string.h>
#endif
#define RX_W 512
#define RX_H 448
#define RX_WIN 256u                              // un paquete se da por perdido cuando han pasado otros 256: asi el desorden no cuenta y la cuenta nunca baja
typedef struct {
    uint32_t frame, headseq, level, w, h, read_us, age_us, game_us, got, want, t0[2]; float q[4], uv[8];
    cad_geo g; uint64_t at; uint32_t fixed, old[2];      // fixed: bloques que no llegaron y se rellenaron con la propia imagen. old: a la vista completa de ese ojo le falta algo que se ve; la app puede poner la anterior girada
    union {
        uint8_t px[2][2][RX_H][RX_W][4];         // ojo, zona: niveles del procesador
        struct { uint64_t z0[2][81 * 72], z1[2][176 * 176]; } etc;      // niveles de la GPU: bloques ETC2 en orden, listos para la textura de la Quest
    };
} rx_img;
static void rx_copy(rx_img *o, const rx_img *i) { memcpy(o, i, __builtin_offsetof(rx_img, px) + (i->level >= CAD_GPU ? sizeof i->etc : sizeof i->px)); }
static uint64_t *rx_blk(rx_img *o, int e, int z) { return z ? o->etc.z1[e] : o->etc.z0[e]; }
typedef struct { uint32_t map[(CAD_MAXBLK + 31) / 32], cen[2]; uint64_t last[2]; uint16_t n[2], nc[2], got[2], top[2]; uint8_t ng[2], raw[2], par[2][IQ_NG], in[2][IQ_NG]; bool on; uint8_t acc[2][IQ_NG][IQ_XH + IQ_PAY + 8]; } rx_iq;
// Dos imagenes abiertas a la vez: la que llega y la anterior, que puede estar esperando paquetes pedidos otra vez.
typedef struct { rx_img img; bool open; uint8_t seen[CAD_MAXPK], times[CAD_MAXPK]; uint64_t asked[CAD_MAXPK], came[CAD_MAXPK], first_at, last_pk; int64_t quick; uint32_t top, shown_got;
    rx_iq iq;
} rx_slot;
typedef struct {
    rx_slot sl[2];
    uint32_t got, lost, frames, partial, bad, last_done, max_sent, first; bool started;
    uint32_t dup, late, old, held; uint32_t win[RX_WIN / 32];      // repetidos; llegados tras darse por perdidos; de una imagen ya cerrada; imagenes que no se ensenaron
    uint32_t iqfix, iqbad;                        // paquetes rehechos con la paridad y paquetes con la suma mal
    uint32_t asks, asked, saved;                  // peticiones, paquetes pedidos y paquetes que llegaron gracias a ellas
    int64_t base[2]; uint64_t base_at; uint32_t queue, queue1;      // v1.37: cola en la red (rx_queue)
    uint64_t last_out, t_us[256]; uint32_t t_seq[256];      // hora de cada giro enviado
} rx_state;
static bool rx_ok_q(const float *q) { float s = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]; return s > .9f && s < 1.1f; }
// Nunca se mezclan imagenes de momentos distintos. Una incompleta se guarda (la Quest sigue girando la ultima completa) y solo se ensena si
// llevamos RX_HOLD_US sin ninguna nueva y falta poco: lo que falta se rellena con la misma imagen, mas borroso pero del mismo instante.
#define RX_HOLD_US 70000
#include "iqrx.h"
static bool rx_have(const rx_slot *s, uint32_t blk) { return s->iq.on ? iq_got(s, blk) : s->seen[blk / CAD_BLKS]; }
// v1.37: el centro de los dos ojos esta entero (niveles de la GPU).
static bool rx_center(const rx_slot *s)
{
    if (s->img.level < CAD_GPU) return false;
    if (s->iq.on) return iq_center(s);
    for (uint32_t i = 0; i < s->img.want; i++) if (cad_mid(&s->img.g, i) && !s->seen[i]) return false;
    return true;
}
// v1.37: cuanto esperan los paquetes en la red. Cada paquete trae la hora de la PS4 en que salio (t0 + age). Los relojes son distintos, asi que solo
// cuenta la diferencia con el mas rapido de los ultimos 10 a 20 s. De cada imagen vale su paquete mas rapido: un silencio suelto no lo cambia, una cola que crece si.
#define RX_BASE_US 10000000u
static void rx_queue(rx_state *st, int64_t quick, uint64_t now)
{
    if (!st->base_at) { st->base_at = now; st->base[0] = st->base[1] = quick; }
    if (now > st->base_at + RX_BASE_US) { st->base[1] = now > st->base_at + 3 * RX_BASE_US ? quick : st->base[0]; st->base[0] = quick; st->base_at = now; }
    if (quick < st->base[0]) st->base[0] = quick;
    int64_t b = st->base[0] < st->base[1] ? st->base[0] : st->base[1]; uint32_t q = quick - b > 1000000 ? 1000000u : (uint32_t)(quick - b);
    st->queue = q < st->queue1 ? q : st->queue1; st->queue1 = q;      // la menor de las dos ultimas imagenes
}
static bool rx_worth(const rx_state *st, const rx_slot *s, uint64_t now)
{
    if (s->img.got == s->img.want || rx_center(s)) return true;      // solo falta borde: se ensena ya, con el borde anterior o el propio, borroso
    if (now <= st->last_out + RX_HOLD_US) return false;
    uint32_t n = 0, miss = 0;
    for (uint32_t i = 0; i < s->img.g.nrows; i++) { const cad_row *q = &s->img.g.row[i]; if (q->zone && !cad_is_tv(&s->img.g)) continue;
        n += q->n; for (uint32_t k = 0; k < q->n; k++) miss += !rx_have(s, q->base + k); }
    return miss * 4 <= n;                                          // de la vista completa falta como mucho un cuarto
}
static uint8_t *rx_at(rx_img *o, int e, int z, uint32_t x, uint32_t y) { return o->px[e][z][y < RX_H ? y : RX_H - 1][x < RX_W ? x : RX_W - 1]; }
// Niveles de la GPU: en la vista completa se repite el bloque bueno mas cercano; en el centro se rehace desde la vista completa.
// v1.37: si en su columna no hay ninguno bueno, el mas cercano, hasta 8 bloques; y si no hay, el color medio del centro.
// Nunca se deja lo que hubiera en la memoria: seria un trozo de otra imagen, con otra postura.
static void rx_far(const rx_slot *s, rx_img *o, const cad_row *q, uint32_t x, uint32_t *avg)
{
    const cad_geo *g = &o->g; uint32_t W = g->z[0].nx / 4u, C = g->z[1].nx / 4u; uint64_t *b = rx_blk(o, q->eye, 0); int best = 8 * 8 + 1; const uint64_t *from = NULL;
    for (uint32_t j = 0; j < g->nrows; j++) {
        const cad_row *p = &g->row[j]; if (p->eye != q->eye || p->zone) continue;
        int dy = (int)p->y - (int)q->y; if (dy * dy >= best) continue;
        for (uint32_t k = 0; k < p->n; k++) { int dx = (int)(p->b0 + k) - (int)x, d = dx * dx + dy * dy; if (d < best && rx_have(s, p->base + k)) { best = d; from = &b[p->y * W + p->b0 + k]; } }
    }
    if (from) { b[q->y * W + x] = *from; return; }
    if (!avg[2]) {                                                  // una vez por imagen y ojo: 1 de cada 8 bloques del centro
        uint32_t a[3] = { 0, 0, 0 }, n = 0, w[2]; uint8_t px[48];
        for (uint32_t j = 0; j < g->nrows; j++) { const cad_row *p = &g->row[j]; if (p->eye != q->eye || !p->zone || (p->y & 1)) continue; for (uint32_t k = p->y & 2 ? 2 : 0; k < p->n; k += 4) if (rx_have(s, p->base + k)) { memcpy(w, &rx_blk(o, q->eye, 1)[p->y * C + p->b0 + k], 8); e2_dec(w[0], w[1], px); for (uint32_t i = 0; i < 48; i++) a[i % 3] += px[i]; n += 16; } }
        e2_v t[16]; if (!n) n = 1;
        for (uint32_t i = 0; i < 16; i++) t[i] = e2_mk((float)(a[0] / n), (float)(a[1] / n), (float)(a[2] / n));
        e2_block(t, &avg[0], &avg[1]); avg[2] = 1;
    }
    memcpy(&b[q->y * W + x], avg, 8);
}
static void rx_fill_gpu(const rx_slot *s, rx_img *o)
{
    uint32_t avg[2][3] = { { 0 } };
    const cad_geo *g = &o->g; uint32_t W = g->z[0].nx / 4u, H = g->z[0].ny / 4u, C = g->z[1].nx / 4u;
    for (uint32_t i = 0; i < g->nrows; i++) {
        const cad_row *q = &g->row[i]; if (q->zone) continue;
        for (uint32_t k = 0; k < q->n; k++) if (!rx_have(s, q->base + k)) {
            uint32_t x = q->b0 + k; uint64_t *b = rx_blk(o, q->eye, 0); o->fixed++;
            bool hit = false;
            for (uint32_t d = 1; d < H && d <= 8 && !hit; d++) {
                for (int m = -1; m <= 1 && !hit; m += 2) { int j = (int)i + m * (int)d; if (j < 0 || j >= (int)g->nrows) continue; const cad_row *p = &g->row[j]; if (p->eye != q->eye || p->zone || x < p->b0 || x >= (uint32_t)p->b0 + p->n || !rx_have(s, p->base + x - p->b0)) continue; b[q->y * W + x] = b[p->y * W + x]; hit = true; }
            }
            if (!hit) rx_far(s, o, q, x, avg[q->eye]);
        }
    }
    for (uint32_t i = 0; i < g->nrows; i++) {
        const cad_row *q = &g->row[i]; if (!q->zone) continue;
        const float *c = g->rc[q->eye][1]; const uint64_t *b = rx_blk(o, q->eye, 0); int last = -1; uint8_t px[48]; 
        for (uint32_t k = 0; k < q->n; k++) if (!rx_have(s, q->base + k)) {
            e2_v v[16]; uint32_t w[2];
            for (uint32_t n = 0; n < 16; n++) {
                uint32_t X = (uint32_t)((c[0] + ((float)(k * 4 + (n >> 2)) + .5f) / (float)g->z[1].nx * c[2]) * (float)g->z[0].nx), Y = (uint32_t)((c[1] + ((float)(q->y * 4u + (n & 3)) + .5f) / (float)g->z[1].ny * c[3]) * (float)g->z[0].ny);
                if (X >= W * 4) X = W * 4 - 1;
                if (Y >= H * 4) Y = H * 4 - 1;
                int at = (int)(Y / 4 * W + X / 4); if (at != last) { memcpy(w, &b[at], 8); e2_dec(w[0], w[1], px); last = at; }
                const uint8_t *p = px + ((Y & 3) * 4 + (X & 3)) * 3; v[n] = e2_mk(p[0], p[1], p[2]);
            }
            e2_block(v, &w[0], &w[1]); memcpy(&rx_blk(o, q->eye, 1)[q->y * C + k], w, 8); o->fixed++;
        }
    }
}
static void rx_fill(const rx_slot *s, rx_img *o)
{
    o->fixed = o->old[0] = o->old[1] = 0;
    if (o->got == o->want) return;
    if (o->level >= CAD_GPU) {
        const cad_geo *g = &o->g;
        for (uint32_t i = 0; i < g->nrows; i++) {
            const cad_row *q = &g->row[i]; if (q->zone || o->old[q->eye]) continue;
            const float *c = g->rc[q->eye][1], W = (float)(g->z[0].nx / 4u), H = (float)(g->z[0].ny / 4u); bool in = (float)q->y > c[1] * H + 1.f && (float)(q->y + 1) < (c[1] + c[3]) * H - 1.f;      // lo tapado por el centro no se ve
            for (uint32_t k = 0; k < q->n; k++) if (!rx_have(s, q->base + k)) { float x = (float)(q->b0 + k); if (!(in && x > c[0] * W + 1.f && x + 1.f < (c[0] + c[2]) * W - 1.f)) { o->old[q->eye] = 1; break; } }
        }
        rx_fill_gpu(s, o); return;
    }
    // zona completa: entre la fila buena de encima y la de debajo, por columnas de bloques
    for (uint32_t i = 0; i < o->g.nrows; i++) {
        const cad_row *q = &o->g.row[i]; const int Z = q->zone; if (Z && !cad_is_tv(&o->g)) continue;
        for (uint32_t k = 0; k < q->n; k++) {
            if (rx_have(s, q->base + k)) continue;
            uint32_t c = q->b0 + k; int a = -1, b = -1;
            for (uint32_t j = i; j-- > 0 && o->g.row[j].eye == q->eye && o->g.row[j].zone == Z; ) { const cad_row *p = &o->g.row[j]; if (c >= p->b0 && c < p->b0 + p->n && rx_have(s, p->base + c - p->b0)) { a = p->y * 4 + 3; break; } }
            for (uint32_t j = i + 1; j < o->g.nrows && o->g.row[j].eye == q->eye && o->g.row[j].zone == Z; j++) { const cad_row *p = &o->g.row[j]; if (c >= p->b0 && c < p->b0 + p->n && rx_have(s, p->base + c - p->b0)) { b = p->y * 4; break; } }
            for (uint32_t x = c * 4; x < c * 4 + 4; x++) for (uint32_t y = q->y * 4u; y < q->y * 4u + 4; y++) {
                uint8_t *d = rx_at(o, q->eye, Z, x, y); const uint8_t *u = rx_at(o, q->eye, Z, x, (uint32_t)(a < 0 ? b : a)), *v = rx_at(o, q->eye, Z, x, (uint32_t)(b < 0 ? a : b));
                int w = a < 0 || b < 0 ? 0 : ((int)y - a) * 256 / (b - a);
                for (int m = 0; m < 3; m++) d[m] = a < 0 && b < 0 ? 0 : (uint8_t)((u[m] * (256 - w) + v[m] * w) >> 8);
                d[3] = 255;
            }
            o->fixed++;
        }
    }
    if (cad_is_tv(&o->g)) return;
    // centro: la misma parte de la zona completa, ampliada
    const cad_zone *A = &o->g.z[0], *Z = &o->g.z[1];
    for (uint32_t i = 0; i < o->g.nrows; i++) {
        const cad_row *q = &o->g.row[i]; if (!q->zone) continue;
        for (uint32_t k = 0; k < q->n; k++) {
            if (rx_have(s, q->base + k)) continue;
            for (uint32_t y = q->y * 4u; y < q->y * 4u + 4; y++) for (uint32_t x = (q->b0 + k) * 4; x < (q->b0 + k) * 4 + 4; x++) {
                // posicion en 1/256 de muestra de la zona completa
                int fx = (int)(((Z->x0 + x * Z->step) * 512u + Z->step * 256u) / (A->step * 2u)) - 128, fy = (int)(((Z->y0 + y * Z->step) * 512u + Z->step * 256u) / (A->step * 2u)) - 128;
                if (fx < 0) fx = 0;
                if (fy < 0) fy = 0;
                uint32_t X = (uint32_t)fx >> 8, Y = (uint32_t)fy >> 8; int wx = fx & 255, wy = fy & 255;
                const uint8_t *p = rx_at(o, q->eye, 0, X, Y), *r = rx_at(o, q->eye, 0, X + 1 < A->nx ? X + 1 : X, Y), *t = rx_at(o, q->eye, 0, X, Y + 1 < A->ny ? Y + 1 : Y), *v = rx_at(o, q->eye, 0, X + 1 < A->nx ? X + 1 : X, Y + 1 < A->ny ? Y + 1 : Y);
                uint8_t *d = rx_at(o, q->eye, 1, x, y);
                for (int m = 0; m < 3; m++) d[m] = (uint8_t)(((p[m] * (256 - wx) + r[m] * wx) * (256 - wy) + (t[m] * (256 - wx) + v[m] * wx) * wy) >> 16);
                d[3] = 255;
            }
            o->fixed++;
        }
    }
}
// Cuenta un paquete por su numero. Devuelve false si es repetido.
static bool rx_count(rx_state *s, uint32_t n)
{
    if (!s->started || (int32_t)(n - s->max_sent) > 1000000 || (int32_t)(s->max_sent - n) > 5000) {      // primera vez, o la PS4 empezo de nuevo
        s->started = true; memset(s->win, 0, sizeof s->win); s->first = n; s->max_sent = n - 1;
    }
    int32_t d = (int32_t)(n - s->max_sent);
    if (d > 0) {
        for (int32_t i = 1; i <= d; i++) {
            if (i > (int32_t)RX_WIN) { s->lost += (uint32_t)(d - i + 1); break; }      // un hueco enorme: el resto no cabe en la ventana
            uint32_t k = (s->max_sent + (uint32_t)i) % RX_WIN, m = 1u << (k & 31);
            if (!(s->win[k / 32] & m) && (int32_t)(s->max_sent + (uint32_t)i - RX_WIN - s->first) >= 0) s->lost++;
            s->win[k / 32] &= ~m;
        }
        s->max_sent = n;
    } else if (d <= -(int32_t)RX_WIN) { s->late++; return true; }
    uint32_t k = n % RX_WIN, m = 1u << (k & 31);
    if (s->win[k / 32] & m) { s->dup++; return false; }
    s->win[k / 32] |= m; s->got++; return true;
}
static bool rx_finish(rx_state *st, rx_slot *s, uint64_t now, rx_img *out)
{
    if (!s->open) return false;
    s->open = false; st->frames++;
    if (s->img.got < s->img.want) st->partial++;
    if ((int32_t)(s->img.frame - st->last_done) > 0 || s->img.frame + 1000 < st->last_done || st->frames == 1) st->last_done = s->img.frame;
    if (s->img.got == s->shown_got) return false;
    if (!rx_worth(st, s, now)) { st->held++; return false; }
    st->last_out = now; rx_copy(out, &s->img); rx_fill(s, out); return true;
}
static rx_slot *rx_old(rx_state *st)                    // de las abiertas, la mas antigua
{
    rx_slot *a = &st->sl[0], *b = &st->sl[1]; if (!a->open) return b->open ? b : NULL;
    return b->open && (int32_t)(b->img.frame - a->img.frame) < 0 ? b : a;
}
// Un paquete recibido. Devuelve cuantas imagenes salen: 0 o 1.
static int rx_packet(rx_state *st, const uint8_t *b, int32_t n, uint64_t now, rx_img *out)
{
    cad_img_pkt p; int r = 0;
    if (n < (int32_t)sizeof p) { st->bad++; return 0; }
    memcpy(&p, b, sizeof p);
    const bool iq = p.magic == CAD_MAGIC_I || p.magic == CAD_MAGIC_X; static bool ready;
    if (iq) { if (!ready && !(ready = iq_init(iq_len))) return 0; if (p.key != CAD_KEY || p.level < CAD_GPU || p.level > CAD_TOP || !p.count || p.count > IQ_MAXEP || p.idx >= p.count || n > (int32_t)(sizeof p + IQ_XH + IQ_PAY + 4) || !rx_ok_q(p.q) || p.w < 16 || p.h < 16 || p.w > 2048 || p.h > 1536) { st->bad++; return 0; } } else
    if (p.magic != CAD_MAGIC_F || p.key != CAD_KEY || !p.count || p.count > CAD_MAXPK || p.idx >= p.count || p.blocks > CAD_BLKS || n != (int32_t)(sizeof p + p.blocks * 8u) || !rx_ok_q(p.q) || p.w < 16 || p.h < 16 || p.w > 2048 || p.h > 1536) { st->bad++; return 0; }
    // perdidas por numero de paquete, tolera desorden
    if (!rx_count(st, p.sent)) return 0;
    if (st->frames && (int32_t)(p.frame - st->last_done) <= 0 && p.frame + 1000 > st->last_done) { st->old++; return 0; }   // tarde: esa imagen ya se mostro
    rx_slot *s = NULL; for (int i = 0; i < 2; i++) if (st->sl[i].open && st->sl[i].img.frame == p.frame) s = &st->sl[i];
    if (!s) {
        if (st->sl[0].open && st->sl[1].open) {
            rx_slot *o = rx_old(st); int32_t d = (int32_t)(p.frame - o->img.frame);
            if (d < 0 && d > -1000) { st->old++; return 0; }
            if (d < -1000) st->sl[0].open = st->sl[1].open = false;      // la PS4 empezo de nuevo
            else r = rx_finish(st, o, now, out);
        } else for (int i = 0; i < 2; i++) if (st->sl[i].open && p.frame + 1000 < st->sl[i].img.frame) st->sl[i].open = false;
        s = !st->sl[0].open ? &st->sl[0] : &st->sl[1]; rx_img *w = &s->img;
        if (w->g.level != p.level || w->g.w != p.w || w->g.h != p.h || (p.level == CAD_FLAT && cad_is_tv(&w->g) != (p.uv[0] > 1.5f))) { memset(w->px, 0, sizeof w->px); if (!cad_make(&w->g, p.level, p.w, p.h, p.uv)) { w->g.level = 0; st->bad++; return r; } }
        { rx_slot *o = s == &st->sl[0] ? &st->sl[1] : &st->sl[0]; if (o->img.want && o->quick != INT64_MAX) { rx_queue(st, o->quick, now); o->quick = INT64_MAX; } }
        s->open = true; s->quick = INT64_MAX; s->shown_got = 0; s->top = 0; s->first_at = now; memset(s->seen, 0, sizeof s->seen); memset(s->times, 0, sizeof s->times);
        w->frame = p.frame; w->headseq = p.headseq; w->level = p.level; w->w = p.w; w->h = p.h; w->read_us = p.read_us; w->age_us = p.age_us; w->game_us = p.game_us; w->got = 0; w->want = p.count; w->at = now;
        iq_open(s); memset(s->iq.acc, 0, sizeof s->iq.acc); s->iq.on = iq; if (iq) w->game_us &= 0xffffff;
        memcpy(w->t0, p.t0, sizeof w->t0); memcpy(w->q, p.q, sizeof w->q); memcpy(w->uv, p.uv, sizeof w->uv);
    }
    rx_img *w = &s->img;
    if (iq != s->iq.on) return r;
    if (iq) { iq_take(st, s, &p, b + sizeof p, (uint32_t)n - (uint32_t)sizeof p, now); } else {
    if (s->seen[p.idx] || p.count != w->want || p.count != cad_count(&w->g) || p.first != p.idx * CAD_BLKS || p.blocks != cad_in(&w->g, p.idx)) return r;
    if (!s->times[p.idx]) { int64_t d = (int64_t)now - (int64_t)((uint64_t)p.t0[1] << 32 | p.t0[0]) - (int64_t)p.age_us; if (d < s->quick) s->quick = d; }      // los reenviados no cuentan
    s->seen[p.idx] = 1; s->came[p.idx] = now; w->got++; s->last_pk = now; if (p.idx + 1u > s->top) s->top = p.idx + 1u; st->saved += s->times[p.idx] != 0; w->read_us = p.read_us; w->age_us = p.age_us;
    uint32_t i = 0; while (i + 1 < w->g.nrows && w->g.row[i + 1].base <= p.first) i++;
    if (p.level >= CAD_GPU) for (uint32_t k = 0; k < p.blocks; ) {                     // tal cual, por tiras
        uint32_t at = p.first + k; while (at >= w->g.row[i].base + w->g.row[i].n) i++;
        const cad_row *q = &w->g.row[i]; uint32_t in = at - q->base, m = q->n - in; if (m > p.blocks - k) m = p.blocks - k;
        memcpy(&rx_blk(w, q->eye, q->zone)[q->y * (w->g.z[q->zone].nx / 4u) + q->b0 + in], b + sizeof p + k * 8, m * 8u); k += m;
    }
    else for (uint32_t k = 0; k < p.blocks; k++) {
        uint32_t at = p.first + k; while (at >= w->g.row[i].base + w->g.row[i].n) i++;
        const cad_row *q = &w->g.row[i]; uint32_t x = (q->b0 + at - q->base) * 4u, y = q->y * 4u; uint64_t v; memcpy(&v, b + sizeof p + k * 8, 8);
        if (x + 4 <= RX_W && y + 4 <= RX_H) cad_dec(v, &w->px[q->eye][q->zone][y][x][0], RX_W * 4);
    }
    }
    if (w->got == w->want && !r) {
        rx_slot *o = s == &st->sl[0] ? &st->sl[1] : &st->sl[0];
        if (o->open && (int32_t)(o->img.frame - w->frame) < 0) { o->open = false; st->frames++; st->partial++; st->held++; }      // la anterior ya no hace falta
        r = rx_finish(st, s, now, out);
    }
    return r;
}
// Si faltan paquetes: tras 14 ms sin nada nuevo se ensena lo que haya, sin cerrar la imagen; si llega el resto, sale otra vez completa.
static int rx_tick(rx_state *st, uint64_t now, rx_img *out)
{
    rx_slot *s = rx_old(st); if (!s) return 0;
    if (st->sl[0].open && st->sl[1].open && now > s->first_at + 80000) {
        rx_slot *n = s == &st->sl[0] ? &st->sl[1] : &st->sl[0];
        if (now <= n->last_pk + 14000) return rx_finish(st, s, now, out);
        s->open = false; st->frames++; st->partial++; st->held++; st->last_done = s->img.frame; s = n;      // la nueva ya esta lista para ensenarse: la vieja sobra
    }
    if (s->img.got <= s->shown_got || now <= s->last_pk + 14000 || !rx_worth(st, s, now)) return 0;
    s->shown_got = s->img.got; st->last_out = now; rx_copy(out, &s->img); rx_fill(s, out); return 1;
}
// Paquetes que faltan y aun llegarian a tiempo. Un hueco se da por perdido 4 ms despues de llegar uno posterior (pueden venir desordenados). Cada uno se pide tres veces como mucho.
#define RX_LATE_US 75000                               // desde el primer paquete: mas tarde ya se esta ensenando la siguiente
static bool rx_ask(rx_state *st, uint64_t now, cad_nack_pkt *o)
{
    for (int z = 0; z < 2; z++) {
        rx_slot *s = rx_old(st); if (!s) return false;
        if (z) { s = s == &st->sl[0] ? &st->sl[1] : &st->sl[0]; if (!s->open) return false; }
        if (now > s->first_at + RX_LATE_US || s->img.got == s->img.want) continue;
        if (s->iq.on) { if (iq_ask(st, s, now, o)) return true; continue; }
        uint64_t idle = now > s->last_pk ? now - s->last_pk : 0; uint32_t half = s->img.g.half / CAD_BLKS, end = s->top;
        if (idle > 6000) end = half && s->top < half ? half : half && s->top == half ? idle > 26000 ? s->img.want : half : s->img.want;      // el ojo derecho sale un fotograma despues
        memset(o, 0, sizeof *o); uint32_t max = s->img.want / 4 + 4;
        uint64_t after = 0; uint8_t can[CAD_MAXPK];    // after: cuando llego el primero de los posteriores
        for (uint32_t i = end; i-- > 0; ) {
            can[i] = 0;
            if (s->seen[i]) { if (!after || s->came[i] < after) after = s->came[i]; continue; }
            if (i < s->top && now <= after + 4000) continue;
            can[i] = s->times[i] < 3 && (!s->times[i] || now > s->asked[i] + 14000);
        }
        // v1.37: primero el centro de los dos ojos; con lo que quede, el borde
        for (uint32_t w = 0; w < 2; w++) for (uint32_t i = 0; i < end && o->n < max; i++) if (can[i] && cad_mid(&s->img.g, i) == !w) { s->times[i]++; s->asked[i] = now; o->bits[i / 32] |= 1u << (i & 31); o->n++; }
        if (o->n) { o->magic = CAD_MAGIC_N; o->key = CAD_KEY; o->seq = ++st->asks; o->frame = s->img.frame; st->asked += o->n; return true; }
    }
    return false;
}
// Paquete de cabeza que toca enviar. t_us: hora del reloj de la Quest.
static void rx_head(rx_state *s, cad_head_pkt *h, uint32_t seq, uint64_t t_us, const float *q, uint32_t flags, uint32_t lat_us)
{
    memset(h, 0, sizeof *h); h->magic = CAD_MAGIC_H; h->key = CAD_KEY; h->seq = seq; h->t_us = t_us; memcpy(h->q, q, sizeof h->q);
    h->flags = flags; h->last_frame = s->last_done; h->got = s->got; h->lost = s->lost; h->frames = s->frames; h->lat_us = lat_us; h->queue_us = s->queue;
    s->t_us[seq & 255] = t_us; s->t_seq[seq & 255] = seq;
}
static uint64_t rx_when(const rx_state *s, uint32_t seq) { return seq && s->t_seq[seq & 255] == seq ? s->t_us[seq & 255] : 0; }   // 0 = no se sabe
