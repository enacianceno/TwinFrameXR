// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// receptor.h: lado de la Quest de la cadena minima, sin llamadas al sistema para poder probarlo en el PC.
// Junta paquetes, descomprime y deja lista la imagen mas nueva. Un paquete perdido deja en su sitio los puntos anteriores.
#pragma once
#include "cadcomun.h"
#ifdef __ANDROID__
#include <string.h>
#endif
#define RX_W 512
#define RX_H 384
typedef struct {
    uint32_t frame, headseq, level, w, h, read_us, age_us, game_us, got, want; float q[4], uv[8];
    cad_geo g; uint64_t at;
    uint8_t px[2][2][RX_H][RX_W][4];             // ojo, zona
} rx_img;
typedef struct {
    rx_img work; bool open; uint8_t seen[128];
    uint32_t got, lost, frames, partial, bad, last_done, max_sent, base_sent, rx_total; bool started;
    uint32_t shown_got; uint64_t last_out, last_pk, t_us[256]; uint32_t t_seq[256];      // hora de cada giro enviado
} rx_state;
static bool rx_ok_q(const float *q) { float s = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]; return s > .9f && s < 1.1f; }
// Una imagen incompleta mezcla puntos viejos con el giro nuevo y se ve como un salto: mejor seguir con la ultima completa, que la Quest
// sabe girar. Solo se ensena incompleta si llevamos 150 ms sin ninguna nueva.
static bool rx_worth(const rx_state *s, uint64_t now) { return s->work.got == s->work.want || now > s->last_out + 150000; }
static bool rx_finish(rx_state *s, uint64_t now, rx_img *out)
{
    if (!s->open) return false;
    s->open = false; s->last_done = s->work.frame; s->frames++;
    if (s->work.got < s->work.want) s->partial++;
    if (s->work.got == s->shown_got || !rx_worth(s, now)) return false;
    s->last_out = now; *out = s->work; return true;
}
// Un paquete recibido. Devuelve cuantas imagenes salen: 0 o 1.
static int rx_packet(rx_state *s, const uint8_t *b, int32_t n, uint64_t now, rx_img *out)
{
    cad_img_pkt p; int r = 0; rx_img *w = &s->work;
    if (n < (int32_t)sizeof p) { s->bad++; return 0; }
    memcpy(&p, b, sizeof p);
    if (p.magic != CAD_MAGIC_F || p.key != CAD_KEY || !p.count || p.count > 128 || p.idx >= p.count || p.blocks > CAD_BLKS || n != (int32_t)(sizeof p + p.blocks * 8u) || !rx_ok_q(p.q) || p.w < 16 || p.h < 16 || p.w > 1536 || p.h > 1536) { s->bad++; return 0; }
    // perdidas por numero de paquete, tolera desorden
    if (!s->started || p.sent + 5000 < s->max_sent) { s->started = true; s->base_sent = p.sent - 1; s->max_sent = p.sent - 1; s->rx_total = 0; }
    s->rx_total++; if (p.sent > s->max_sent) s->max_sent = p.sent;
    s->got = s->rx_total; s->lost = s->max_sent - s->base_sent > s->rx_total ? s->max_sent - s->base_sent - s->rx_total : 0;
    if (s->frames && (int32_t)(p.frame - s->last_done) <= 0 && p.frame + 1000 > s->last_done) return 0;   // tarde: esa imagen ya se mostro
    if (s->open && p.frame != w->frame) { if ((int32_t)(p.frame - w->frame) < 0 && p.frame + 1000 > w->frame) return 0; r = rx_finish(s, now, out); }
    if (!s->open) {
        if (w->g.level != p.level || w->g.w != p.w || w->g.h != p.h) { memset(w->px, 0, sizeof w->px); if (!cad_make(&w->g, p.level, p.w, p.h, p.uv)) { w->g.level = 0; s->bad++; return r; } }
        s->open = true; s->shown_got = 0; memset(s->seen, 0, sizeof s->seen);
        w->frame = p.frame; w->headseq = p.headseq; w->level = p.level; w->w = p.w; w->h = p.h; w->read_us = p.read_us; w->age_us = p.age_us; w->game_us = p.game_us; w->got = 0; w->want = p.count; w->at = now;
        memcpy(w->q, p.q, sizeof w->q); memcpy(w->uv, p.uv, sizeof w->uv);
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
    s->shown_got = s->work.got; s->last_out = now; *out = s->work; return 1;
}
// Paquete de cabeza que toca enviar. t_us: hora del reloj de la Quest.
static void rx_head(rx_state *s, cad_head_pkt *h, uint32_t seq, uint64_t t_us, const float *q, uint32_t flags, uint32_t lat_us)
{
    memset(h, 0, sizeof *h); h->magic = CAD_MAGIC_H; h->key = CAD_KEY; h->seq = seq; h->t_us = t_us; memcpy(h->q, q, sizeof h->q);
    h->flags = flags; h->last_frame = s->last_done; h->got = s->got; h->lost = s->lost; h->frames = s->frames; h->lat_us = lat_us;
    s->t_us[seq & 255] = t_us; s->t_seq[seq & 255] = seq;
}
static uint64_t rx_when(const rx_state *s, uint32_t seq) { return seq && s->t_seq[seq & 255] == seq ? s->t_us[seq & 255] : 0; }   // 0 = no se sabe
