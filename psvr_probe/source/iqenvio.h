// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// iqenvio.h: lado de la PS4 del transporte comprimido. Lo incluye cadena.h. Memoria fija, ninguna reserva.
#pragma once
#define IQ_LIMIT_US 6000ull                // si comprimir un ojo tarda mas, ese ojo va sin comprimir
#define IQ_SLOW_MAX 8u                     // tantos ojos seguidos fuera de tiempo: no se vuelve a intentar hasta que se cambie de perfil
#define IQ_BUF   (CAD_MAXBLK / 2 * 8)
typedef struct { uint32_t first, off; uint16_t blocks, len; } iq_pk;
typedef struct { volatile uint32_t on, sent; uint32_t n, nc, ng, raw, used; iq_pk pk[IQ_MAXEP]; uint8_t buf[IQ_BUF + IQ_PAY + IQ_SLACK]; } iq_eye;
static iq_eye iq_ey[2][2];                 // imagen, ojo
static uint64_t iq_us; static uint32_t iq_n, iq_max, iq_norm, iq_late, iq_row, iq_par; static uint64_t iq_was, iq_now; static bool iq_ready;
static uint32_t iq_profile(void) { return cad_flags & CAD_F_IQ ? CAD_F_PROF(cad_flags) : 0; }
static void iq_build(cad_slot *s, uint32_t e)
{
    static uint32_t prof; iq_eye *q = &iq_ey[s - cad_sl][e]; const uint32_t p = iq_profile(); if (p != prof) { prof = p; iq_row = 0; }
    q->on = 0; q->sent = 0; if (!p || s->g.level < CAD_GPU) return;
    if (!iq_ready && !(iq_ready = iq_init(iq_len))) return;
    const uint32_t b0 = iq_base(&s->g, e), end = iq_end(&s->g, e), most = (end - b0 + CAD_BLKS - 1) / CAD_BLKS; if (most > IQ_MAXEP) return;
    const uint64_t t = hs.now_us(); uint32_t at = b0, n = 0, used = 0; bool ok = iq_profs[p].pack && iq_row < IQ_SLOW_MAX, slow = false;
    while (ok && at < end) {
        uint32_t left = end - at, m = left < IQ_MAXB ? left : IQ_MAXB, by, k;
        if (n * 10 >= most * 9 || used + IQ_PAY + IQ_SLACK > sizeof q->buf) { ok = false; break; }                       // no compensa
        if (hs_since(hs.now_us(), t) > IQ_LIMIT_US) { ok = false; slow = true; break; }
        k = iq_pack(s->blk + at, m, q->buf + used, IQ_PAY - 4, &by); uint32_t c = iq_sum(s->blk + at, k); __builtin_memcpy(q->buf + used + by, &c, 4); by += 4;
        q->pk[n].first = at; q->pk[n].off = used; q->pk[n].blocks = (uint16_t)k; q->pk[n++].len = (uint16_t)by; used += by; at += k;
    }
    const uint32_t us = (uint32_t)hs_since(hs.now_us(), t); iq_n++; iq_us += us; if (us > iq_max) iq_max = us;
    if (slow) { iq_late++; iq_row++; } else iq_row = iq_row < IQ_SLOW_MAX ? 0 : iq_row;
    if (!ok) { iq_norm++; for (n = 0, at = b0; at < end; n++) { uint32_t k = end - at < CAD_BLKS ? end - at : CAD_BLKS; q->pk[n].first = at; q->pk[n].blocks = (uint16_t)k; q->pk[n].len = (uint16_t)(k * 8 + 4); q->pk[n].off = iq_sum(s->blk + at, k); at += k; } }
    q->raw = !ok; q->n = n; q->used = used; q->nc = 0; while (q->nc < n && q->pk[q->nc].first - b0 < s->g.ctr) q->nc++;
    const uint32_t k = ok ? iq_profs[p].group : 0;      // sin comprimir no hay sitio para la paridad: nunca se gasta mas que hoy
    q->ng = k ? (q->nc + k - 1) / k : 0; if (q->ng > IQ_NG) q->ng = IQ_NG;
    iq_was += (uint64_t)(end - b0) * 8 + most * (sizeof(cad_img_pkt) + 42); __atomic_store_n(&q->on, 1, __ATOMIC_RELEASE);
}
static uint32_t iq_total(const cad_slot *s, uint32_t e) { const iq_eye *q = &iq_ey[s - cad_sl][e]; return q->n + q->ng; }
static uint32_t iq_data(const cad_slot *s, const iq_eye *q, uint32_t i, uint8_t *o)
{
    const iq_pk *k = &q->pk[i]; if (!q->raw) { for (uint32_t j = 0; j < k->len; j++) o[j] = q->buf[k->off + j]; return k->len; }
    for (uint32_t j = 0; j < k->blocks; j++) ((uint64_t *)o)[j] = s->blk[k->first + j];
    *(uint32_t *)(o + k->blocks * 8) = k->off; return k->len;
}
// Paquete i de un ojo: primero los datos y luego la paridad. 0 si esa imagen ya no esta.
static uint32_t iq_make(const cad_slot *s, uint32_t e, uint32_t i, uint32_t frame, uint8_t *buf)
{
    const iq_eye *q = &iq_ey[s - cad_sl][e]; if (!q->on || i >= q->n + q->ng) return 0;
    cad_img_pkt h = s->h; uint8_t *o = buf + sizeof h; uint32_t n; h.count = (uint16_t)q->n; h.state = (uint8_t)(e | (q->raw ? IQ_RAWP : 0)); h.game_us = (h.game_us & 0xffffff) | q->ng << 24;
    if (i < q->n) { h.magic = CAD_MAGIC_I; h.idx = (uint16_t)i; h.first = q->pk[i].first; h.blocks = q->pk[i].blocks; n = iq_data(s, q, i, o); }
    else {
        uint8_t t[IQ_PAY + 16] __attribute__((aligned(16))), x[IQ_XH]; uint32_t g = i - q->n, m = 0; for (uint32_t j = g; j < q->nc; j += q->ng) if (q->pk[j].len > m) m = q->pk[j].len;
        for (uint32_t j = 0; j < IQ_XH + m; j++) o[j] = 0;
        for (uint32_t j = g; j < q->nc; j += q->ng) { uint32_t l = iq_data(s, q, j, t); iq_xh(x, q->pk[j].first, q->pk[j].blocks, l); iq_xor(o, x, IQ_XH); iq_xor(o + IQ_XH, t, l); }
        h.magic = CAD_MAGIC_X; h.idx = (uint16_t)g; h.first = q->nc; h.blocks = (uint16_t)m; n = IQ_XH + m;
    }
    __atomic_thread_fence(__ATOMIC_SEQ_CST); if (frame && s->frame != frame) return 0;
    h.sent = __atomic_add_fetch(&cad_sent_pk, 1, __ATOMIC_SEQ_CST);
    for (uint32_t j = 0; j < sizeof h / 4; j++) ((uint32_t *)buf)[j] = ((const uint32_t *)&h)[j];
    return (uint32_t)sizeof h + n;
}
static void iq_send1(const cad_slot *s, uint32_t e, uint32_t i, uint32_t frame, uint32_t ip, uint16_t port)
{
    uint8_t buf[sizeof(cad_img_pkt) + IQ_PAY + 16] __attribute__((aligned(16))); uint32_t n = iq_make(s, e, i, frame, buf); if (!n) return;
    if (cad.send(buf, n, ip, port) < 0) cad_err_pk++; else { __atomic_add_fetch(&cad_bytes, n + 42, __ATOMIC_RELAXED); __atomic_add_fetch(&iq_now, n + 42, __ATOMIC_RELAXED); if (i >= iq_ey[s - cad_sl][e].n) iq_par++; }
}
static void iq_ship(cad_slot *s, uint32_t e, uint32_t from, uint32_t to)
{
    s->h.t0[0] = (uint32_t)s->t0; s->h.t0[1] = (uint32_t)(s->t0 >> 32); s->h.age_us = (uint32_t)hs_since(hs.now_us(), s->t0); s->frame = s->h.frame;
    for (uint32_t i = from; i < to; i++) { iq_send1(s, e, i, 0, cad_ip, cad_portn); __atomic_store_n(&iq_ey[s - cad_sl][e].sent, i + 1, __ATOMIC_RELEASE); }
}
// Pedidos de la Quest: primero el centro de los dos ojos, con el mismo tope que el camino normal. Devuelve false si esa imagen no iba comprimida.
static bool iq_again(cad_slot *s, const cad_nack_pkt *p, uint32_t ip)
{
    iq_eye *q = iq_ey[s - cad_sl]; if (!q[0].on && !q[1].on) return false;
    const uint32_t max = (q[0].on ? q[0].n : 0) / 2 + 4; uint32_t k = 0;
    for (uint32_t w = 0; w < 2; w++) for (uint32_t e = 0; e < 2; e++) for (uint32_t i = 0; q[e].on && i < q[e].n && i < q[e].sent && s->again < max; i++) {
        const uint32_t b = i + e * IQ_MAXEP; if (!(p->bits[b / 32] >> (b & 31) & 1) || (i < q[e].nc) == (w != 0)) continue;
        if (k++ && !(k & 3)) hs.sleep_us(100);
        s->again++; cad_re_n++; iq_send1(s, e, i, p->frame, ip, cad_portn);
    }
    return true;
}
static void iq_summary(void)
{
    if (!iq_n) return; mw_s("    iq: ojos="); mw_u(iq_n); mw_s(" sin_comprimir="); mw_u(iq_norm); mw_s(" fuera_de_tiempo="); mw_u(iq_late); mw_s(" comprimir_media_us="); mw_u((uint32_t)(iq_us / iq_n)); mw_s(" peor_us="); mw_u(iq_max); mw_s(" paridad="); mw_u(iq_par); mw_s(" KB_antes="); mw_u(iq_was >> 10); mw_s(" KB_ahora="); mw_u(iq_now >> 10); mw_c('\n');
}
