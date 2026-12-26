// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
#include "etc2gpu.h"
int _fltused;
void *memcpy(void *d, const void *s, unsigned long long n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long long n) { char *a = d; while (n--) *a++ = (char)c; return d; }
__declspec(dllexport) void enc(const uint8_t *p, int w, int h, uint32_t *o)
{
    for (int y = 0; y < h; y += 4) for (int x = 0; x < w; x += 4) { e2_v c[16]; for (int i = 0; i < 16; i++) { const uint8_t *q = p + ((y + (i & 3)) * w + x + (i >> 2)) * 3; c[i] = e2_mk(q[0], q[1], q[2]); } e2_block(c, o, o + 1); o += 2; }
}
