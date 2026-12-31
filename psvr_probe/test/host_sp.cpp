// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// altavoz.h y giro.h como DLL para probarlos en el PC.
#include <stddef.h>
extern "C" void *memcpy(void *d, const void *s, size_t n) { char *a = (char *)d; const char *b = (const char *)s; while (n--) *a++ = *b++; return d; }
extern "C" void *memset(void *d, int c, size_t n) { char *a = (char *)d; while (n--) *a++ = (char)c; return d; }
extern "C" float sqrtf(float x) { __asm__("sqrtss %0, %0" : "+x"(x)); return x; }
#include "../../quest_cadena/altavoz.h"
#include "../../quest_cadena/giro.h"
#include "../../quest_cadena/mandos.h"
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
static char mb[sizeof(Body)] __attribute__((aligned(16)));
#define B (*(Body *)mb)
X void b_new() { new (mb) Body(); }
X void b_again() { B.again(); }
X int b_step(const float *r, const float *w, int ok, int on, float dt, float lead, float *o) { int s = B.step(r, w, ok, on, dt, lead); B.get(o); return s; }
X void c_here(const float *q) { K.here(q); }
X void c_zero() { K.zero(); }
X void c_send(unsigned s, const float *w, float *g) { K.send(s, w, g); }
X void c_got(unsigned s, int k, const float *g, float *w) { K.got(s, k, g, w); }
static char mp[sizeof(Pad)] __attribute__((aligned(16))), mv[sizeof(Vib)] __attribute__((aligned(16)));
X void m_new() { new (mp) Pad(); new (mv) Vib(); }
X int m_step(const PadRaw *r, uint64_t t, int live, int en, void *out) { Pad &q = *(Pad *)mp; q.step(*r, t, live, en, (cad_pad_pkt *)out); return (int)q.nav | q.open << 8; }
static PadLost ml; X void l_new() { ml = PadLost(); }
X int l_step(const PadRaw *r, int on, uint64_t t, int live) { const bool c[2] = { (on & 1) != 0, (on & 2) != 0 }; return ml.step(c, *r, t, live); }
static Before mbf; X void bf_new() { mbf = Before(); } X int bf_step(int ready, int live, uint64_t t) { return mbf.step(ready, live, t); }
X void m_close() { ((Pad *)mp)->close(); }
X int m_vput(const uint8_t *b, int32_t n, uint64_t t) { return ((Vib *)mv)->put(b, n, t); }
X float m_amp(int h, uint64_t t) { return ((Vib *)mv)->amp(h, t); }
static char mm[sizeof(Menu)] __attribute__((aligned(16)));
#define G (*(Menu *)mm)
X void n_new() { new (mm) Menu(); }
X int n_step(uint32_t n) { return G.step(n); }
X int n_v(int i) { if (i == 6) return G.yes; if (i == 7) return G.rest; if (i == 8) return G.move; if (i == 9) return G.area; return i == 0 ? G.sel : i == 1 ? G.sure : i == 2 ? (int)G.want : i == 3 ? G.sharp : i == 4 ? G.sound : G.pads; }
static char mt[sizeof(Tester)] __attribute__((aligned(16)));
X void t_new() { new (mt) Tester(); }
X int t_put(const cad_pad_pkt *p) { if (p) ((Tester *)mt)->put(*p); return ((Tester *)mt)->count(); }

// Horas de sonido seguidas: paquetes de 256 muestras cada 5,333 ms de la PS4, con copia, retardo variable, perdidas y el reloj de la PS4 yendo ppm mas deprisa que el de la Quest.
// o: por cada hora, desfase medio y peor (us) entre lo que suena y la imagen del mismo instante. Devuelve los huecos.
X uint32_t p_long(int hours, double ppm, uint32_t loss, uint32_t pos0, uint64_t ps0, double *o, uint32_t *jumps)
{
    static float out[512]; uint8_t pk[32 + 1024]; cad_snd_pkt h; uint32_t r = 12345; auto rnd = [&] { r = r * 1664525u + 1013904223u; return r >> 8; };
    double k = 1 + ppm * 1e-6, q0 = 1e9; int64_t n = (int64_t)hours * 3600 * 1000000 / 4000; double nextpk = 0, nextim = 0; int64_t i = 0; struct { int64_t at; uint32_t pos; uint64_t t; } fl[64]; int nf = 0; double sum = 0, top = 0; int64_t cnt = 0; int hr = 0;
    __builtin_memset(pk, 0, sizeof pk);
    for (int64_t j = 0; j < n; j++) {                       // cada vuelta, 4 ms de la Quest: 192 muestras a sacar
        double t = (double)j * 4000;
        while (nextpk <= t) { for (int c = 0; c < 2; c++) if (rnd() % 10000 >= loss && nf < 64) { fl[nf].at = (int64_t)(q0 + nextpk + c * 16000 + 3000 + rnd() % 4000); fl[nf].pos = pos0 + (uint32_t)i * 256u; fl[nf].t = ps0 + (uint64_t)(nextpk * k); nf++; } i++; nextpk = (double)i * 256e6 / 48000 / k; }
        for (int a = 0; a < nf;) if (fl[a].at <= q0 + t) { h.magic = CAD_MAGIC_A; h.key = CAD_KEY; h.pos = fl[a].pos; h.t_us = fl[a].t; h.n = 256; h.rsv = 0; h.sent = 0; __builtin_memcpy(pk, &h, 32); S.put(pk, sizeof pk, fl[a].at); fl[a] = fl[--nf]; } else a++;
        if (nextim <= t) { nextim += 33333; S.image(ps0 + (uint64_t)((t - 70000 + rnd() % 3000) * k > 0 ? (t - 70000 + rnd() % 3000) * k : 1), (int64_t)(q0 + t)); }
        S.get(out, 192, (int64_t)(q0 + t));
        if (t > 60e6) { double e = (double)S.rp * 1e6 / 48000 / k + 70000 - t; e = e < 0 ? -e : e; sum += e; if (e > top) top = e; cnt++; }      // la muestra que suena ahora deberia ser la de hace 70 ms
        if ((int64_t)(t / 3600e6) != (int64_t)((t + 4000) / 3600e6)) { o[hr * 2] = sum / (double)(cnt ? cnt : 1); o[hr * 2 + 1] = top; hr++; sum = top = 0; cnt = 0; }
    }
    *jumps = S.n_jump; return S.n_gap;
}
static char mz[sizeof(Safe)] __attribute__((aligned(16)));
#define Z (*(Safe *)mz)
X void z_new() { new (mz) Safe(); }
X void z_mark(uint64_t t, int dark) { Z.mark(K, B, t, dark); }
X void z_drop() { Z.drop(); }
X int z_step(const float *w, int ok, int dark, uint64_t t) { return Z.step(K, B, w, ok, dark, t); }
X void z_get(float *o) { for (int i = 0; i < 4; i++) o[i] = K.ref[i]; for (int i = 0; i < 3; i++) o[4 + i] = B.at[i]; o[7] = B.set; }
static char mf[sizeof(Front)] __attribute__((aligned(16)));
#define FR (*(Front *)mf)
X void f_new() { new (mf) Front(); }
X int f_first(const float *q) { return FR.first(K, q); }
X int f_hold(int vr, uint64_t t) { return FR.hold(vr != 0, t); }
X void z_move(const float *q, const float *p) { Z.move(q, p); }
#include "../../quest_cadena/area.h"
static char mw_[sizeof(Area)] __attribute__((aligned(16)));
#define AR (*(Area *)mw_)
X void w_new() { new (mw_) Area(); }
X void w_size(float a, float b) { AR.size(a, b); }
X void w_center(float a, float b) { AR.center(a, b); }
X int w_step(const float *p, int has, int on, float dt, float *o) { const bool h[3] = { (has & 1) != 0, (has & 2) != 0, (has & 4) != 0 }; float q[3][3]; for (int i = 0; i < 9; i++) q[i / 3][i % 3] = p[i]; AreaQuad a[5]; int n = AR.step(q, h, dt, on != 0, a); for (int i = 0; i < n; i++, o += 11) { for (int k = 0; k < 4; k++) o[k] = a[i].q[k]; for (int k = 0; k < 3; k++) o[4 + k] = a[i].p[k]; o[7] = a[i].w; o[8] = a[i].h; o[9] = (float)a[i].lvl; o[10] = a[i].ring; } return n; }
X void w_paint(uint8_t *p, int n, int l, int r) { const uint8_t c[3] = { 0x22, 0xe0, 0xff }; area_paint(p, n, n, l, r != 0, c); }
