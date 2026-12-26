// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// receptor.h: lado de la Quest de la cadena minima, sin llamadas al sistema para poder probarlo en el PC.
// Junta paquetes, descomprime y deja lista la imagen mas nueva. Un paquete perdido nunca deja puntos de otra imagen.
#pragma once
#include "cadcomun.h"
#ifdef __ANDROID__
#include <string.h>
#endif
#define RX_W 512
#define RX_H 448
#define RX_WIN 256u                              // un paquete se da por perdido cuando han pasado otros 256: asi el desorden no cuenta y la cuenta nunca baja
typedef struct {
    uint32_t frame, headseq, level, w, h, read_us, age_us, game_us, got, want, t0[2]; float q[4], uv[8];
    cad_geo g; uint64_t at; uint32_t fixed;      // fixed: bloques que no llegaron y se rellenaron con la propia imagen
    uint8_t px[2][2][RX_H][RX_W][4];             // ojo, zona
} rx_img;
typedef struct {
    rx_img work; bool open; uint8_t seen[CAD_MAXPK];
    uint32_t got, lost, frames, partial, bad, last_done, max_sent, first; bool started;
    uint32_t dup, late, old, held; uint32_t win[RX_WIN / 32];      // repetidos; llegados tras darse por perdidos; de una imagen ya cerrada; imagenes que no se ensenaron
    uint32_t shown_got; uint64_t last_out, last_pk, t_us[256]; uint32_t t_seq[256];      // hora de cada giro enviado
} rx_state;
static bool rx_ok_q(const float *q) { float s = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]; return s > .9f && s < 1.1f; }
// Nunca se mezclan imagenes de momentos distintos. Una incompleta se guarda (la Quest sigue girando la ultima completa) y solo se ensena si
// llevamos RX_HOLD_US sin ninguna nueva y falta poco: lo que falta se rellena con la misma imagen, mas borroso pero del mismo instante.
#define RX_HOLD_US 70000
static bool rx_have(const rx_state *s, uint32_t blk) { return s->seen[blk / CAD_BLKS]; }
static bool rx_worth(const rx_state *s, uint64_t now)
{
    if (s->work.got == s->work.want) return true;
    if (now <= s->last_out + RX_HOLD_US) return false;
    uint32_t n = 0, miss = 0;
    for (uint32_t i = 0; i < s->work.g.nrows; i++) { const cad_row *q = &s->work.g.row[i]; if (q->zone) continue;
        n += q->n; for (uint32_t k = 0; k < q->n; k++) miss += !rx_have(s, q->base + k); }
    return miss * 4 <= n;                                          // de la vista completa falta como mucho un cuarto
}
static uint8_t *rx_at(rx_img *o, int e, int z, uint32_t x, uint32_t y) { return o->px[e][z][y < RX_H ? y : RX_H - 1][x < RX_W ? x : RX_W - 1]; }
static void rx_fill(const rx_state *s, rx_img *o)
{
    o->fixed = 0;
    if (o->got == o->want) return;
    // zona completa: entre la fila buena de encima y la de debajo, por columnas de bloques
    for (uint32_t i = 0; i < o->g.nrows; i++) {
        const cad_row *q = &o->g.row[i]; if (q->zone) continue;
        for (uint32_t k = 0; k < q->n; k++) {
            if (rx_have(s, q->base + k)) continue;
            uint32_t c = q->b0 + k; int a = -1, b = -1;
            for (uint32_t j = i; j-- > 0 && o->g.row[j].eye == q->eye && !o->g.row[j].zone; ) { const cad_row *p = &o->g.row[j]; if (c >= p->b0 && c < p->b0 + p->n && rx_have(s, p->base + c - p->b0)) { a = p->y * 4 + 3; break; } }
            for (uint32_t j = i + 1; j < o->g.nrows && o->g.row[j].eye == q->eye && !o->g.row[j].zone; j++) { const cad_row *p = &o->g.row[j]; if (c >= p->b0 && c < p->b0 + p->n && rx_have(s, p->base + c - p->b0)) { b = p->y * 4; break; } }
            for (uint32_t x = c * 4; x < c * 4 + 4; x++) for (uint32_t y = q->y * 4u; y < q->y * 4u + 4; y++) {
                uint8_t *d = rx_at(o, q->eye, 0, x, y); const uint8_t *u = rx_at(o, q->eye, 0, x, (uint32_t)(a < 0 ? b : a)), *v = rx_at(o, q->eye, 0, x, (uint32_t)(b < 0 ? a : b));
                int w = a < 0 || b < 0 ? 0 : ((int)y - a) * 256 / (b - a);
                for (int m = 0; m < 3; m++) d[m] = a < 0 && b < 0 ? 0 : (uint8_t)((u[m] * (256 - w) + v[m] * w) >> 8);
                d[3] = 255;
            }
            o->fixed++;
        }
    }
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
static bool rx_finish(rx_state *s, uint64_t now, rx_img *out)
{
    if (!s->open) return false;
    s->open = false; s->last_done = s->work.frame; s->frames++;
    if (s->work.got < s->work.want) s->partial++;
    if (s->work.got == s->shown_got) return false;
    if (!rx_worth(s, now)) { s->held++; return false; }
    s->last_out = now; *out = s->work; rx_fill(s, out); return true;
}
// Un paquete recibido. Devuelve cuantas imagenes salen: 0 o 1.
static int rx_packet(rx_state *s, const uint8_t *b, int32_t n, uint64_t now, rx_img *out)
{
    cad_img_pkt p; int r = 0; rx_img *w = &s->work;
    if (n < (int32_t)sizeof p) { s->bad++; return 0; }
    memcpy(&p, b, sizeof p);
    if (p.magic != CAD_MAGIC_F || p.key != CAD_KEY || !p.count || p.count > CAD_MAXPK || p.idx >= p.count || p.blocks > CAD_BLKS || n != (int32_t)(sizeof p + p.blocks * 8u) || !rx_ok_q(p.q) || p.w < 16 || p.h < 16 || p.w > 2048 || p.h > 1536) { s->bad++; return 0; }
    // perdidas por numero de paquete, tolera desorden
    if (!rx_count(s, p.sent)) return 0;
    if (s->frames && (int32_t)(p.frame - s->last_done) <= 0 && p.frame + 1000 > s->last_done) { s->old++; return 0; }   // tarde: esa imagen ya se mostro
    if (s->open && p.frame != w->frame) { if ((int32_t)(p.frame - w->frame) < 0 && p.frame + 1000 > w->frame) { s->old++; return 0; } r = rx_finish(s, now, out); }
    if (!s->open) {
        if (w->g.level != p.level || w->g.w != p.w || w->g.h != p.h) { memset(w->px, 0, sizeof w->px); if (!cad_make(&w->g, p.level, p.w, p.h, p.uv)) { w->g.level = 0; s->bad++; return r; } }
        s->open = true; s->shown_got = 0; memset(s->seen, 0, sizeof s->seen);
        w->frame = p.frame; w->headseq = p.headseq; w->level = p.level; w->w = p.w; w->h = p.h; w->read_us = p.read_us; w->age_us = p.age_us; w->game_us = p.game_us; w->got = 0; w->want = p.count; w->at = now;
        memcpy(w->t0, p.t0, sizeof w->t0); memcpy(w->q, p.q, sizeof w->q); memcpy(w->uv, p.uv, sizeof w->uv);
    }
    if (s->seen[p.idx] || p.count != w->want || p.first != p.idx * CAD_BLKS || p.first + p.blocks > w->g.nblk) return r;
    s->seen[p.idx] = 1; w->got++; s->last_pk = now;
    uint32_t i = 0; while (i + 1 < w->g.nrows && w->g.row[i + 1].base <= p.first) i++;
    for (uint32_t k = 0; k < p.blocks; k++) {
        uint32_t at = p.first + k; while (at >= w->g.row[i].base + w->g.row[i].n) i++;
        const cad_row *q = &w->g.row[i]; uint32_t x = (q->b0 + at - q->base) * 4u, y = q->y * 4u; uint64_t v; memcpy(&v, b + sizeof p + k * 8, 8);
        if (x + 4 <= RX_W && y + 4 <= RX_H) cad_dec(v, &w->px[q->eye][q->zone][y][x][0], RX_W * 4);
    }
    if (w->got == w->want && !r) r = rx_finish(s, now, out);
    return r;
}
// Si faltan paquetes: tras 14 ms sin nada nuevo se ensena lo que haya, sin cerrar la imagen; si llega el resto, sale otra vez completa.
static int rx_tick(rx_state *s, uint64_t now, rx_img *out)
{
    if (!s->open || s->work.got <= s->shown_got || now <= s->last_pk + 14000 || !rx_worth(s, now)) return 0;
    s->shown_got = s->work.got; s->last_out = now; *out = s->work; rx_fill(s, out); return 1;
}
// Paquete de cabeza que toca enviar. t_us: hora del reloj de la Quest.
static void rx_head(rx_state *s, cad_head_pkt *h, uint32_t seq, uint64_t t_us, const float *q, uint32_t flags, uint32_t lat_us)
{
    memset(h, 0, sizeof *h); h->magic = CAD_MAGIC_H; h->key = CAD_KEY; h->seq = seq; h->t_us = t_us; memcpy(h->q, q, sizeof h->q);
    h->flags = flags; h->last_frame = s->last_done; h->got = s->got; h->lost = s->lost; h->frames = s->frames; h->lat_us = lat_us;
    s->t_us[seq & 255] = t_us; s->t_seq[seq & 255] = seq;
}
static uint64_t rx_when(const rx_state *s, uint32_t seq) { return seq && s->t_seq[seq & 255] == seq ? s->t_us[seq & 255] : 0; }   // 0 = no se sabe
