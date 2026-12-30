// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// tv.h: la imagen de la TV en la Quest, antes de la VR (ac7-0.14). Lo incluye hookslots.h, delante de gnmtap.h.
//
// Ace Combat 7 pide un boton y elegir VR en su menu de la TV. Con el visor ya fingido y hasta la primera imagen de VR, se manda esa pantalla como una plana mas.
// - Donde esta: el juego registra sus imagenes de TV antes de que lleguen los ganchos. Se miran sus ordenes de dibujo (solo lectura, una de cada 7 imagenes): la ultima
//   superficie del tamano de la TV en la que dibuja, y el numero de imagen que ensena. Vale si cada numero repite siempre la misma direccion y no la comparte.
// - Si no se encuentra, no se lee nada y todo sigue como en la 0.13; el registro dice que se vio.
// - Se deja de leer ANTES de que el juego retire esas imagenes (sceVideoOutUnregisterBuffers), que es lo primero que hace al entrar en la VR.
#pragma once
#define TV_GAP_US 80000ull              // 12 por segundo: es un menu
#define TV_TAIL   65536u                // palabras del final de cada lista
#define TV_TRIES  400u
typedef struct { uint64_t addr; uint32_t n, pitch, h, swap; } tv_buf;
static tv_buf tv_b[8], tv_cand; static volatile uint32_t tv_dead, tv_ok, tv_hist, tv_flips, tv_in; static uint32_t tv_try, tv_bad, tv_sent, tv_small; static struct { uint32_t pitch, slice, info, attr; } tv_odd[8]; static uint32_t tv_nodd;
static bool tv_want(uint64_t t) { return hs_faking() && !vr_real_first && !tv_dead && (cad_flags & CAD_F_TV) && cad.send && cad_alive(t); }
// CB_COLOR0_BASE, PITCH, SLICE, VIEW, INFO, ATTRIB (Linux cikd.h y sid.h)
static bool tv_surface(const uint32_t *w, tv_buf *o)
{
    uint32_t pitch = ((w[1] & 0x7ff) + 1) * 8, h = (uint32_t)(((uint64_t)(w[2] & 0x3fffff) + 1) * 64 / pitch), H = pitch * 9 / 16; if (pitch < 1280 || pitch > 2048 || h < 720) return false;
    if ((pitch & 127) || h < H || h > H + 64 || (w[4] >> 2 & 31) != 10 || (w[5] & 31) != 10 || !w[0]) {
        uint32_t i = 0; while (i < tv_nodd && !(tv_odd[i].pitch == pitch && tv_odd[i].slice == h && tv_odd[i].info == w[4] && tv_odd[i].attr == w[5])) i++;
        if (i == tv_nodd && i < 8) { tv_odd[i].pitch = pitch; tv_odd[i].slice = h; tv_odd[i].info = w[4]; tv_odd[i].attr = w[5]; tv_nodd++; }
        return false;
    }
    o->addr = (uint64_t)w[0] << 8; o->n = 0; o->pitch = pitch; o->h = H & ~7u; o->swap = (w[4] >> 11 & 3) == 1; return true;
}
static bool tv_look(uint64_t c, uint64_t d, uint64_t z, tv_buf *o)      // de la ultima lista a la primera, y cada una de atras adelante
{
    if (!c || c > 64 || (d & 7) || (z & 3) || !vr_can(d, c * 8, VR_RD, NULL) || !vr_can(z, c * 4, VR_RD, NULL)) return false;
    uint64_t t0 = hs.now_us();
    for (uint64_t i = c, k = 0; i-- > 0 && k < 8; k++) {
        uint64_t a = ((const uint64_t *)d)[i], n = ((const uint32_t *)z)[i] / 4; uint32_t m = n < TV_TAIL ? (uint32_t)n : TV_TAIL;
        if (m < 8 || (a & 3) || !vr_can(a + (n - m) * 4, m * 4ull, VR_RD, NULL)) continue;
        const uint32_t *w = (const uint32_t *)(a + (n - m) * 4);
        for (uint32_t j = m - 7; j-- > 0; ) {
            if (!(j & 4095) && hs_since(hs.now_us(), t0) > 1500) return false;
            if ((w[j + 1] & 0xffff) != 0x318 || (w[j] & 0xc000ff00u) != 0xc0006900u || (w[j] >> 16 & 0x3fff) < 6) continue;
            if (tv_surface(w + j + 2, o)) return true;
        }
    }
    return false;
}
static void tv_say(const char *s)
{
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "TV: "); tx_s(&x, s); tx_s(&x, " miradas="); tx_u(&x, tv_try); tx_s(&x, " descartes="); tx_u(&x, tv_bad);
    for (uint32_t i = 0; i < 8; i++) if (tv_b[i].n) { tx_s(&x, " ["); tx_u(&x, i); tx_s(&x, "] "); tx_x(&x, (uint32_t)(tv_b[i].addr >> 32)); tx_c(&x, ':'); tx_x(&x, (uint32_t)tv_b[i].addr); tx_c(&x, ' '); tx_u(&x, tv_b[i].pitch); tx_c(&x, 'x'); tx_u(&x, tv_b[i].h); }
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    if (!tv_ok) for (uint32_t i = 0; i < tv_nodd; i++) { x.n = 0; tx_s(&x, "    TV vista: paso="); tx_u(&x, tv_odd[i].pitch); tx_s(&x, " alto="); tx_u(&x, tv_odd[i].slice); tx_s(&x, " formato="); tx_x(&x, tv_odd[i].info); tx_s(&x, " mosaico="); tx_x(&x, tv_odd[i].attr); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
}
static void tv_pair(uint32_t i)
{
    bool bad = tv_b[i].n && tv_b[i].addr != tv_cand.addr; for (uint32_t j = 0; j < 8; j++) bad |= j != i && tv_b[j].n && tv_b[j].addr == tv_cand.addr;
    if (bad) { for (uint32_t j = 0; j < 8; j++) tv_b[j].n = 0; tv_bad++; return; }
    uint32_t n = tv_b[i].n + 1; tv_b[i] = tv_cand; tv_b[i].n = n;
    uint32_t good = 0, h = tv_hist; for (uint32_t j = 0; j < 8; j++) { if (tv_b[j].n && (tv_b[j].n < 3 || tv_b[j].pitch != tv_cand.pitch)) return; good += tv_b[j].n != 0; }
    if (good < 2 || tv_flips < 3) return;
    for (uint32_t j = 0; j < 3; j++) if (!tv_b[h >> (j * 4) & 7].n) return;
    __atomic_store_n(&tv_ok, 1, __ATOMIC_RELEASE); tv_say("encontrada");
}
// Hilo del juego, en cada envio a la GPU. count, listas, tamanos, listas 2, tamanos 2, salida, numero de imagen (shadPS4 gnmdriver.h). o: 1 si delante va la carga de trabajo.
static void tv_tap(bool flip, bool work, const uint64_t *a)
{
    if (tv_dead || vr_real_first || !hs_faking() || __atomic_exchange_n(&tv_in, 1, __ATOMIC_ACQUIRE)) return;
    const uint64_t *p = a + work; bool learn = !tv_ok && (cad_flags & CAD_F_TV) && tv_flips % 7 == 0;
    if (learn) { tv_buf c; if (tv_look((uint32_t)p[0], p[1], p[2], &c)) tv_cand = c; }
    if (flip) {
        uint32_t i = (uint32_t)p[6]; if (i < 8) tv_hist = tv_hist << 4 | i;
        if (learn) { if (tv_cand.addr && i < 8) tv_pair(i); if (!tv_ok && ++tv_try >= TV_TRIES) { __atomic_store_n(&tv_dead, 1, __ATOMIC_SEQ_CST); tv_say("NO encontrada; se sigue sin ella"); } }
        tv_cand.addr = 0; __atomic_store_n(&tv_flips, tv_flips + 1, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&tv_in, 0, __ATOMIC_RELEASE);
}
// Hilo de observacion: encarga una lectura. La anterior a la ultima entregada (o la de dos antes, si hay tres): ya esta terminada y el juego aun no pinta encima.
static void tv_tick(uint64_t t)
{
    static uint64_t last; static const float half[8] = { 2, 1, .5f, .5f, 1, 1, .5f, .5f }, quart[8] = { 1, 1, .5f, .5f, 1, 1, .5f, .5f }; static uint32_t ab, run;
    if (!tv_ok || !tv_want(t)) { cad_tv = 0; return; }
    cad_tv = 1; if (last && hs_since(t, last) < TV_GAP_US) return;
    if (!vr_lock()) return;
    if (!tv_dead && !vr_real_first && cad_st == CD_IDLE && !__atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE)) {
        if (cad_flat_ab != ab) { ab = cad_flat_ab; if (++run == 3 && !tv_small) { tv_small = 1; tv_say("no llega a tiempo a 960x540; pasa a 480x270"); } } else run = 0;
        const float *uv = tv_small ? quart : half; uint32_t nb = 0; for (uint32_t i = 0; i < 8; i++) nb += tv_b[i].n != 0;
        const tv_buf *b = &tv_b[tv_hist >> (nb > 2 ? 8 : 4) & 7]; cad_forget();
        if (b->n && cad_known(b->addr, (uint64_t)b->pitch * ((b->h + 63) & ~63u) * 4) && cad_flip()) {
            if (cad_make(&cad_g, CAD_FLAT, b->pitch, b->h, uv)) {
                last = t; tv_sent++; cad_src[0] = cad_src[1] = b->addr; cad_pitch = b->pitch; cad_swap = b->swap; cad_t0 = cad_sl[cad_cur].t0 = t; cad_sl[cad_cur].u.on = 0;
                cad_lo[0] = cad_lo[1] = cad_hi[0] = cad_hi[1] = cad_off[0] = 0; cad_off[1] = b->pitch / 2;
                cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = cad_last_n + ++cad_skew; cad_h.level = CAD_FLAT; cad_h.state = 1; cad_h.w = (uint16_t)b->pitch; cad_h.h = (uint16_t)b->h; for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
                cad_h.q[0] = cad_h.q[1] = cad_h.q[2] = 0; cad_h.q[3] = 1; cad_h.headseq = 0; cad_h.game_us = 16683;
                cad_abort = 0; cad_rows_done = 0; __atomic_store_n(&cad_flat_go, 1, __ATOMIC_SEQ_CST); __atomic_store_n(&cad_next, 0, __ATOMIC_SEQ_CST); __atomic_store_n(&cad_st, CD_WORK, __ATOMIC_SEQ_CST);
            } else cad_g.level = 0;
        }
    }
    vr_unlock();
}
// Hilo del juego, justo antes de retirar las imagenes de la TV: nadie sigue leyendo cuando vuelve.
static __attribute__((used, sysv_abi, noinline)) void tv_gone(void)
{
    if (vr_real_first || tv_dead) return;
    __atomic_store_n(&tv_dead, 1, __ATOMIC_SEQ_CST); cad_tv = 0; if (!tv_ok) return;
    if (vr_lock()) vr_unlock();      // si justo se estaba encargando una, que acabe
    md_quit(); tv_say("el juego la retira; se deja de leer");
}
static void tv_summary(void) { if (!tv_try && !tv_ok) return; mw_s("    tv: encontrada="); mw_u(tv_ok); mw_s(" miradas="); mw_u(tv_try); mw_s(" descartes="); mw_u(tv_bad); mw_s(" imagenes="); mw_u(tv_sent); mw_s(" a_medias="); mw_u(cad_flat_ab); mw_s(" lectura_media_us="); mw_u(cad_s[CAD_FLAT].n ? (uint32_t)(cad_s[CAD_FLAT].read / cad_s[CAD_FLAT].n) : 0); mw_s(" peor_us="); mw_u(cad_s[CAD_FLAT].max); mw_s(" pequena="); mw_u(tv_small); mw_s(" cambios="); mw_u(tv_flips); mw_c('\n'); }
