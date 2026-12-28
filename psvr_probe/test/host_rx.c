// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// Receptor de la Quest (receptor.h) como DLL, para probarlo en el PC con los paquetes que emite la PS4 simulada.
#include <stddef.h>
void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, size_t n) { char *a = d; while (n--) *a++ = (char)c; return d; }
#include "receptor.h"
int _fltused;
#define X __declspec(dllexport)
static rx_state s; static rx_img o;
X int r_packet(const uint8_t *b, int32_t n, uint64_t t) { return rx_packet(&s, b, n, t, &o); }
X int r_tick(uint64_t t) { return rx_tick(&s, t, &o); }
X void r_head(uint8_t *b, uint32_t seq, uint64_t t, const float *q, uint32_t fl, uint32_t lat) { rx_head(&s, (cad_head_pkt *)b, seq, t, q, fl, lat); }
X uint64_t r_when(uint32_t q) { return rx_when(&s, q); }
X uint32_t r_n(int i) { const uint32_t v[] = { s.got, s.lost, s.frames, s.partial, s.bad, o.frame, o.headseq, o.level, o.read_us, o.age_us, o.game_us, o.got, o.want, o.g.z[0].nx, o.g.z[0].ny, o.g.z[1].nx, o.g.z[1].ny, s.dup, s.late, s.old, s.held, o.fixed, s.asks, s.asked, s.saved, s.queue, o.old[0], o.old[1] }; return v[i]; }
X float r_q(int i) { return o.q[i]; }
X const uint8_t *r_px(int e, int z) { return &o.px[e][z][0][0][0]; }
X void r_dec(uint64_t v, uint8_t *p) { cad_dec(v, p, 16); }
X int r_ask(uint64_t t, uint8_t *b) { return rx_ask(&s, t, (cad_nack_pkt *)b); }
// Zona de un nivel de la GPU, descomprimida. o: ancho x alto x 3.
X void r_etc(int e, int z, uint8_t *p) { uint32_t W = o.g.z[z].nx / 4u, H = o.g.z[z].ny / 4u; for (uint32_t y = 0; y < H; y++) for (uint32_t x = 0; x < W; x++) { uint32_t w[2]; uint8_t d[48]; memcpy(w, &rx_blk(&o, e, z)[y * W + x], 8); e2_dec(w[0], w[1], d); for (uint32_t j = 0; j < 4; j++) memcpy(p + ((y * 4 + j) * W * 4 + x * 4) * 3, d + j * 12, 12); } }
X float r_rc(int e, int z, int i) { return o.g.rc[e][z][i]; }
X void r_e2(const uint32_t *b, uint32_t n, uint8_t *o) { for (uint32_t i = 0; i < n; i++) e2_dec(b[i * 2], b[i * 2 + 1], o + i * 48); }
X int r_mid(uint32_t i) { return cad_mid(&o.g, i); }
