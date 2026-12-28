// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// busca.h: encontrar la PS4 en la red local, aunque cambie de direccion (v1.37). Sin sockets ni Android, para poder probarlo en el PC.
// 1) la direccion guardada; 2) un aviso a toda la red; 3) si en 5 s no contesta nadie, se pregunta una por una, despacio, solo dentro de la propia red.
// Se deja de preguntar en cuanto contesta. Lo unico que se envia es la marca: ningun dato de la persona ni de la Quest.
#pragma once
#include "cadcomun.h"
static uint32_t bs_sw(uint32_t v) { return __builtin_bswap32(v); }
static bool bs_private(uint32_t ip) { uint32_t a = ip & 255, b = ip >> 8 & 255; return a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32); }
struct Search {
    uint32_t saved = 0, me = 0, mask = 0, peer = 0; bool met = false, fresh = false;      // direcciones como van en la red. peer: a quien se habla. fresh: hay una nueva que guardar
    uint32_t left = 0, next = 0; uint64_t since = 0, ask = 0, sweep = 0; cad_stat_pkt st{}; uint64_t st_at = 0;
    void start(uint32_t ip, uint32_t own, uint32_t m) { saved = peer = bs_private(ip) ? ip : 0; me = own; mask = m; }
    uint32_t hosts() const { uint32_t h = ~bs_sw(mask); return mask && bs_private(me) && h >= 3 && h <= 1023 ? h - 1 : 0; }      // como mucho una red /22
    // Un paquete recibido. true: era de estado y es nuestro.
    bool put(const uint8_t *b, int32_t n, uint32_t ip, uint64_t t, bool quiet)
    {
        cad_stat_pkt p; if (n != (int32_t)sizeof p) return false; __builtin_memcpy(&p, b, sizeof p); if (p.magic != CAD_MAGIC_S || p.key != CAD_KEY || !bs_private(ip)) return false;
        if (ip != peer) { if (peer && met && !quiet) return true; peer = ip; }                // otra PS4 no le quita el sitio a la que ya esta hablando
        if (ip != saved) { saved = ip; fresh = true; }
        met = true; st = p; st_at = t; left = 0; return true;
    }
    // quiet: hace 3 s que no llega nada de la PS4. Devuelve cuantas direcciones hay que preguntar ahora (hasta 3) y las deja en o.
    int tick(uint64_t t, bool quiet, uint32_t *o)
    {
        int n = 0; if (!quiet) { since = 0; left = 0; return 0; }
        if (!since) { since = t; ask = sweep = 0; }
        if (!ask || t - ask >= 1000000) { ask = t; if (saved) o[n++] = saved; o[n++] = 0xffffffffu; if (hosts()) o[n++] = me | ~mask; return n; }
        if (!left && hosts() && t - since > (met ? 60000000u : 5000000u) && (!sweep || t - sweep > 20000000)) { left = hosts(); next = 1; sweep = t; }
        if (left && t - sweep >= next * 4000ull) { uint32_t ip = (me & mask) | bs_sw(next); next++; left--; if (ip != me) o[n++] = ip; }
        return n;
    }
};
