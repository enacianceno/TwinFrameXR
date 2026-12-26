// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// altavoz.h y giro.h como DLL para probarlos en el PC.
#include <stddef.h>
extern "C" void *memcpy(void *d, const void *s, size_t n) { char *a = (char *)d; const char *b = (const char *)s; while (n--) *a++ = *b++; return d; }
extern "C" void *memset(void *d, int c, size_t n) { char *a = (char *)d; while (n--) *a++ = (char)c; return d; }
extern "C" float sqrtf(float x) { __asm__("sqrtss %0, %0" : "+x"(x)); return x; }
#include "../../quest_cadena/altavoz.h"
#include "../../quest_cadena/giro.h"
extern "C" int _fltused; int _fltused;
#define X extern "C" __declspec(dllexport)
inline void *operator new(size_t, void *p) { return p; }
static char ms[sizeof(Speaker)] __attribute__((aligned(16))), mc[sizeof(Center)] __attribute__((aligned(16)));
#define S (*(Speaker *)ms)
#define K (*(Center *)mc)
X void p_new() { new (ms) Speaker(); new (mc) Center(); }
X int p_put(const uint8_t *b, int32_t n, int64_t t) { return S.put(b, n, t); }
X void p_image(uint64_t t0, int64_t show) { S.image(t0, show); }
X void p_get(float *o, int n, int64_t at) { S.get(o, n, at); }
X double p_v(int i) { return i == 0 ? S.rp : i == 1 ? S.rate : i == 2 ? (double)(S.want - S.floor_) : i == 3 ? S.n_gap : i == 4 ? S.n_jump : i == 5 ? S.n_dup : i == 6 ? (double)S.margin : i == 7 ? S.n_reset : S.n_bad; }
X void c_here(const float *q) { K.here(q); }
X void c_zero() { K.zero(); }
X void c_send(unsigned s, const float *w, float *g) { K.send(s, w, g); }
X void c_got(unsigned s, int k, const float *g, float *w) { K.got(s, k, g, w); }
