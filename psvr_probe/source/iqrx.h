// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// iqrx.h: lado de la Quest del transporte comprimido. Lo incluye receptor.h. Sin llamadas al sistema.
// Un paquete solo cuenta si sus bloques dan la suma de los originales: lo que se ensena es identico a lo que hizo la PS4, o no se ensena.
#pragma once
static bool iq_got(const rx_slot *s, uint32_t blk) { return s->iq.map[blk >> 5] >> (blk & 31) & 1; }
static void iq_open(rx_slot *s) { memset(&s->iq, 0, __builtin_offsetof(rx_iq, acc)); }
static void iq_want(rx_slot *s)            // de un ojo del que no ha llegado nada se supone lo mismo que del otro: nunca puede dar por completa la imagen
{
    const rx_iq *q = &s->iq; s->img.got = q->got[0] + q->got[1]; s->img.want = (q->n[0] ? q->n[0] : q->n[1]) + (q->n[1] ? q->n[1] : q->n[0]);
}
// Guarda los bloques de un paquete de datos, recibido o rehecho. d: datos y suma.
static bool iq_store(rx_state *st, rx_slot *s, uint32_t e, uint32_t idx, uint32_t first, uint32_t blocks, bool raw, const uint8_t *d, uint32_t len, uint64_t now)
{
    static uint64_t b[IQ_MAXB]; rx_iq *q = &s->iq; const cad_geo *g = &s->img.g; const uint32_t b0 = iq_base(g, e), end = iq_end(g, e), at = idx + e * IQ_MAXEP; uint32_t sum;
    if (idx >= q->n[e] || s->seen[at] || !blocks || blocks > IQ_MAXB || first < b0 || first >= end || blocks > end - first || len < 5 || len > IQ_PAY + 4) return false;
    memcpy(&sum, d + len - 4, 4);
    if (raw) { if (len != blocks * 8 + 4) return false; memcpy(b, d, blocks * 8); } else if (!iq_unpack(d, len - 4, b, blocks)) { st->iqbad++; return false; }
    if (iq_sum(b, blocks) != sum) { st->iqbad++; return false; }
    for (uint32_t k = 0; k < blocks; k++) if (iq_got(s, first + k)) return false;      // dos paquetes no pueden llevar lo mismo
    s->seen[at] = 1; s->came[at] = now; q->got[e]++; if (idx + 1 > q->top[e]) q->top[e] = idx + 1;
    uint32_t i = 0; while (i + 1 < g->nrows && g->row[i + 1].base <= first) i++;
    for (uint32_t k = 0; k < blocks; ) {
        const uint32_t p = first + k; while (p >= g->row[i].base + g->row[i].n) i++;
        const cad_row *r = &g->row[i]; uint32_t in = p - r->base, m = r->n - in; if (m > blocks - k) m = blocks - k;
        memcpy(&rx_blk(&s->img, r->eye, r->zone)[r->y * (g->z[r->zone].nx / 4u) + r->b0 + in], b + k, m * 8u); k += m;
    }
    for (uint32_t k = first; k < first + blocks; k++) s->iq.map[k >> 5] |= 1u << (k & 31);
    const uint32_t c = b0 + g->ctr; if (first < c) q->cen[e] += (first + blocks < c ? first + blocks : c) - first;
    return true;
}
static uint32_t iq_size(const rx_iq *q, uint32_t e, uint32_t g) { return g < q->nc[e] ? (q->nc[e] - g + q->ng[e] - 1) / q->ng[e] : 0; }      // paquetes de datos del grupo
// Falta uno solo y esta la paridad: se rehace ya.
static void iq_mend(rx_state *st, rx_slot *s, uint32_t e, uint32_t g, uint64_t now)
{
    rx_iq *q = &s->iq; if (!q->par[e][g] || q->in[e][g] + 1 != iq_size(q, e, g)) return;
    uint32_t i = g; while (i < q->nc[e] && s->seen[i + e * IQ_MAXEP]) i += q->ng[e];
    const uint8_t *a = q->acc[e][g]; uint32_t first; uint16_t blocks, len; memcpy(&first, a, 4); memcpy(&blocks, a + 4, 2); memcpy(&len, a + 6, 2);
    if (i >= q->nc[e] || len > IQ_PAY + 4) return;
    if (iq_store(st, s, e, i, first, blocks, q->raw[e], a + IQ_XH, len, now)) { q->in[e][g]++; st->iqfix++; }
}
// Un paquete de una imagen ya abierta. Deja al dia got y want.
static void iq_take(rx_state *st, rx_slot *s, const cad_img_pkt *p, const uint8_t *d, uint32_t len, uint64_t now)
{
    rx_iq *q = &s->iq; const uint32_t e = p->state & IQ_EYE, ng = p->game_us >> 24; const bool raw = (p->state & IQ_RAWP) != 0; if (!p->count || p->count > IQ_MAXEP || ng > IQ_NG) return;
    if (!q->n[e]) { q->n[e] = p->count; q->ng[e] = (uint8_t)ng; q->raw[e] = raw; } else if (q->n[e] != p->count || q->ng[e] != ng || q->raw[e] != raw) return;
    q->last[e] = now;
    if (p->magic == CAD_MAGIC_X) {
        const uint32_t g = p->idx; if (g >= ng || q->par[e][g] || !p->first || p->first > p->count || len != p->blocks + IQ_XH || len > IQ_XH + IQ_PAY + 4 || (q->nc[e] && q->nc[e] != p->first)) return;
        q->nc[e] = (uint16_t)p->first; q->par[e][g] = 1; iq_xor(q->acc[e][g], d, len); iq_mend(st, s, e, g, now);
    } else {
        const uint32_t i = p->idx; const bool again = i < IQ_MAXEP && s->times[i + e * IQ_MAXEP];
        if (!again) { int64_t x = (int64_t)now - (int64_t)((uint64_t)p->t0[1] << 32 | p->t0[0]) - (int64_t)p->age_us; if (x < s->quick) s->quick = x; }
        if (!iq_store(st, s, e, i, p->first, p->blocks, raw, d, len, now)) return;
        st->saved += again;
        if (ng && p->first - iq_base(&s->img.g, e) < s->img.g.ctr) { const uint32_t g = i % ng; uint8_t x[IQ_XH]; iq_xh(x, p->first, p->blocks, len); iq_xor(q->acc[e][g], x, IQ_XH); iq_xor(q->acc[e][g] + IQ_XH, d, len); q->in[e][g]++; iq_mend(st, s, e, g, now); }
    }
    s->last_pk = now; s->img.read_us = p->read_us; s->img.age_us = p->age_us; iq_want(s);
}
static bool iq_center(const rx_slot *s) { return s->iq.cen[0] == s->img.g.ctr && s->iq.cen[1] == s->img.g.ctr; }
// Que pedir otra vez. Si la paridad puede arreglarlo y aun no ha llegado, se le da un margen corto; nunca se espera a la paridad para ensenar.
#define IQ_PARWAIT_US 5000
static bool iq_ask(rx_state *st, rx_slot *s, uint64_t now, cad_nack_pkt *o)
{
    rx_iq *q = &s->iq; memset(o, 0, sizeof *o); const uint32_t max = s->img.want / 4 + 4; uint8_t can[2][IQ_MAXEP]; uint32_t cnt[2];
    for (uint32_t e = 0; e < 2; e++) {
        const uint64_t idle = now > s->last_pk ? now - s->last_pk : 0; const bool lone = !q->n[e] && idle > 26000; const uint32_t n = cnt[e] = lone ? q->n[!e] : q->n[e]; uint64_t after = 0; bool past = !e && q->n[1];      // el otro ojo ya sale: de este no queda nada en camino      // lone: de este ojo no ha llegado nada y ya deberia
        for (uint32_t g = 0; g < q->ng[e]; g++) past |= q->par[e][g];
        const uint32_t end = past || idle > 6000 ? n : q->top[e]; if (past && q->top[e]) after = q->last[e];
        for (uint32_t i = n; i-- > 0; ) {
            const uint32_t at = i + e * IQ_MAXEP; can[e][i] = 0;
            if (s->seen[at]) { if (!after || s->came[at] < after) after = s->came[at]; continue; }
            if (i >= end || (idle <= 6000 && now <= after + 4000)) continue;
            if (q->ng[e] && (q->nc[e] ? i < q->nc[e] : true)) {      // tiene paridad pendiente y es el unico que falta de su grupo
                const uint32_t g = i % q->ng[e]; uint32_t miss = 0; for (uint32_t j = g; j < (q->nc[e] ? q->nc[e] : q->top[e]); j += q->ng[e]) miss += !s->seen[j + e * IQ_MAXEP];
                if (miss == 1 && !q->par[e][g] && !past && idle < IQ_PARWAIT_US) continue;
            }
            can[e][i] = s->times[at] < 3 && (!s->times[at] || now > s->asked[at] + 14000);
        }
    }
    for (uint32_t w = 0; w < 2; w++) for (uint32_t e = 0; e < 2; e++) for (uint32_t i = 0; i < cnt[e] && o->n < max; i++) {
        const uint32_t at = i + e * IQ_MAXEP; if (!can[e][i] || (o->bits[at / 32] >> (at & 31) & 1) || (!w && q->nc[e] && i >= q->nc[e])) continue;
        s->times[at]++; s->asked[at] = now; o->bits[at / 32] |= 1u << (at & 31); o->n++; can[e][i] = 0;
    }
    if (!o->n) return false;
    o->magic = CAD_MAGIC_N; o->key = CAD_KEY; o->seq = ++st->asks; o->frame = s->img.frame; st->asked += o->n; return true;
}
