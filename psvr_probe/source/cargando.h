// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// cargando.h: la palabra «Cargando…» mientras el juego esta en VR y no hay imagen suya que ensenar (v0.6, Ace Combat 7). Lo incluye hookslots.h.
// La dibuja el plugin, con trazos propios, y sale como una pantalla plana de carga de las de siempre: la app de la Quest no cambia.
// Sale al empezar la VR hasta la primera imagen, y cuando pasan 2 s sin que salga ninguna.
#pragma once
#define CG_W 480
#define CG_H 270
#define CG_K 44.f                       // puntos por unidad: la altura de la C
#define CG_R 3.2f                       // medio grosor del trazo
#define CG_WAIT_US 2000000ull
#define CG_FIRST_US 300000ull
#define CG_MAX_US 90000000ull
static uint8_t cg_ink[CG_H][CG_W]; static uint64_t cg_blk[(CG_W / 4) * ((CG_H + 3) / 4)]; static bool cg_ready; static uint32_t cg_n, cg_times;
static void cg_line(float x0, float y0, float x1, float y1)
{
    float ax = x0 < x1 ? x0 : x1, bx = x0 < x1 ? x1 : x0, ay = y0 < y1 ? y0 : y1, by = y0 < y1 ? y1 : y0, dx = x1 - x0, dy = y1 - y0, n = dx * dx + dy * dy, R = CG_R + 1.f;
    for (int y = (int)(ay - R) < 0 ? 0 : (int)(ay - R); y < CG_H && (float)y <= by + R; y++) for (int x = (int)(ax - R) < 0 ? 0 : (int)(ax - R); x < CG_W && (float)x <= bx + R; x++) {
        float px = (float)x + .5f - x0, py = (float)y + .5f - y0, u = n > 0 ? (px * dx + py * dy) / n : 0.f; u = u < 0 ? 0 : u > 1.f ? 1.f : u; px -= u * dx; py -= u * dy;
        float c = CG_R + .5f - _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(px * px + py * py))); c = c < 0 ? 0 : c > 1.f ? 1.f : c; uint8_t v = (uint8_t)(c * 255.f + .5f); if (v > cg_ink[y][x]) cg_ink[y][x] = v;
    }
}
static void cg_draw(void)
{
    float ox = 76.f, oy = 108.f;
    #define CG_L(a, b, c, d) cg_line(ox + (a) * CG_K, oy + (b) * CG_K, ox + (c) * CG_K, oy + (d) * CG_K)
    for (const char *p = "Cargando."; *p; p++) {
        // Curva: del paso i0 al i1, de 15 en 15 grados, en el sentido del reloj desde la derecha.
        float cx = .3f, cy = .7f, rx = .3f, ry = .3f, wide = .6f; int i0 = 0, i1 = 24;
        switch (*p) {
        case 'C': cx = .42f; cy = .5f; rx = .42f; ry = .5f; i0 = 3; i1 = 21; wide = .76f; break;
        case 'a': CG_L(.6f, .4f, .6f, 1.f); break;
        case 'r': CG_L(0, .4f, 0, 1.f); i0 = 12; i1 = 20; wide = .42f; break;
        case 'g': CG_L(.6f, .4f, .6f, 1.05f); break;
        case 'n': CG_L(0, .4f, 0, 1.f); CG_L(.6f, .7f, .6f, 1.f); i0 = 12; i1 = 24; break;
        case 'd': CG_L(.6f, 0, .6f, 1.f); break;
        case '.': for (int i = 0; i < 3; i++) CG_L((float)i * .28f, 1.f, (float)i * .28f, 1.f); i1 = 0; break;
        default: break;
        }
        for (int turn = 0; turn < (*p == 'g' ? 2 : 1); turn++) {
            if (turn) { cy = 1.05f; i0 = 0; i1 = 10; }
            float c = 1.f, s = 0.f, lx = 0, ly = 0; const float C = .9659258f, S = .2588190f;
            for (int i = 0; i <= i1; i++) { float x = cx + rx * c, y = cy + ry * s, q = c * C - s * S; if (i > i0) CG_L(lx, ly, x, y); lx = x; ly = y; s = s * C + c * S; c = q; }
        }
        ox += (wide + .26f) * CG_K;
    }
    #undef CG_L
    for (int by = 0; by < (CG_H + 3) / 4; by++) for (int bx = 0; bx < CG_W / 4; bx++) {
        uint8_t q[48]; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { int y = by * 4 + j; uint32_t v = cg_ink[y < CG_H ? y : CG_H - 1][bx * 4 + i]; uint8_t *o = q + (j * 4 + i) * 3; o[0] = (uint8_t)(8 + v * 224 / 255); o[1] = (uint8_t)(10 + v * 228 / 255); o[2] = (uint8_t)(16 + v * 234 / 255); }
        cg_blk[by * (CG_W / 4) + bx] = cad_enc(q);
    }
    cg_ready = true;
}
// Hilo de observacion.
static bool cg_send(uint64_t t)
{
    static const float uv[8] = { 1, 1, .5f, .5f, 1, 1, .5f, .5f };
    if (!cg_ready) cg_draw();
    if (!vr_lock()) return false;
    bool ok = cad_st == CD_IDLE && !__atomic_load_n(&cad_sending, __ATOMIC_ACQUIRE) && cad_flip(); if (ok) __atomic_store_n(&cad_sending, 1, __ATOMIC_SEQ_CST);      // mientras vale 1, nadie empieza otra imagen
    vr_unlock(); if (!ok) return false;
    ok = cad_make(&cad_g, CAD_FLAT, CG_W * 4, CG_H * 4, uv) && cad_g.nblk == sizeof cg_blk / 8;
    if (ok) {
        for (uint32_t i = 0; i < cad_g.nblk; i++) cad_blk[i] = cg_blk[i];
        cad_h.magic = CAD_MAGIC_F; cad_h.key = CAD_KEY; cad_h.frame = cad_last_n + ++cad_skew; cad_h.level = CAD_FLAT; cad_h.state = 1; cad_h.w = CG_W * 4; cad_h.h = CG_H * 4; for (int i = 0; i < 8; i++) cad_h.uv[i] = uv[i];
        cad_h.q[0] = cad_h.q[1] = cad_h.q[2] = 0; cad_h.q[3] = 1; cad_h.headseq = 0; cad_h.game_us = 16683; cad_h.read_us = 0; cad_sl[cad_cur].t0 = t; cad_sl[cad_cur].u.on = 0;
        cad_ship(&cad_sl[cad_cur], 0, cad_count(&cad_g), 16, 200); cg_n++;
    } else cad_g.level = 0;
    __atomic_store_n(&cad_sending, 0, __ATOMIC_SEQ_CST); return ok;
}
static void cad_loading(uint64_t t)
{
    static uint64_t last, at; static uint32_t fr, sent; static bool on, ever, live;
    if (!hs_faking() || !cad.send || !fl_images()) { live = on = false; return; }      // el juego aun no entrega nada: la app ya dice que se espera
    if (!cad_alive(t)) { live = on = false; return; }
    if (!live) { live = true; last = t; fr = cad_sent_fr; }
    if (cad_sent_fr != fr) { fr = cad_sent_fr; last = t; ever = true; on = false; return; }
    if (hs_since(t, last) > CG_MAX_US) return;      // demasiado para una carga: que hable la app
    if (hs_since(t, last) < (ever ? CG_WAIT_US : CG_FIRST_US) || (on && hs_since(t, at) < (sent < 3 ? 500000u : 2000000u))) return;
    if (!on) { on = true; sent = 0; if (cg_times++ < 40) { hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "CARGANDO: sin imagen del juego; se avisa en la Quest\n"); hs.emit_now(x.b, x.n); } }
    if (cg_send(t)) { sent++; at = t; }      // si pilla una lectura a medias, se prueba en la vuelta siguiente
}
