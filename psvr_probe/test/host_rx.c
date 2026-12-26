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
X uint32_t r_n(int i) { const uint32_t v[] = { s.got, s.lost, s.frames, s.partial, s.bad, o.frame, o.headseq, o.level, o.read_us, o.age_us, o.game_us, o.got, o.want, o.g.z[0].nx, o.g.z[0].ny, o.g.z[1].nx, o.g.z[1].ny, s.dup, s.late, s.old, s.held, o.fixed }; return v[i]; }
X float r_q(int i) { return o.q[i]; }
X const uint8_t *r_px(int e, int z) { return &o.px[e][z][0][0][0]; }
X void r_dec(uint64_t v, uint8_t *p) { cad_dec(v, p, 16); }
