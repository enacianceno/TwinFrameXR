// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// busca.h de la app de la Quest como DLL, para probarlo en el PC.
#include <stddef.h>
extern "C" void *memcpy(void *d, const void *s, size_t n) { char *a = (char *)d; const char *b = (const char *)s; while (n--) *a++ = *b++; return d; }
extern "C" void *memset(void *d, int c, size_t n) { char *a = (char *)d; while (n--) *a++ = (char)c; return d; }
#include "../../quest_cadena/busca.h"
#define X extern "C" __declspec(dllexport)
static Search s;
X void b_start(uint32_t ip, uint32_t me, uint32_t mask) { s = Search(); s.start(ip, me, mask); }
X int b_put(const uint8_t *b, int32_t n, uint32_t ip, uint64_t t, int quiet) { return s.put(b, n, ip, t, quiet); }
X int b_tick(uint64_t t, int quiet, uint32_t *o) { return s.tick(t, quiet, o); }
X uint32_t b_n(int i) { return i == 0 ? s.peer : i == 1 ? s.saved : i == 2 ? s.fresh : i == 3 ? s.hosts() : s.met; }
