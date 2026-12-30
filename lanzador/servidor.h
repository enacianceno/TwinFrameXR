// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// servidor.h: que hace el lanzador con cada paquete. Sin llamadas al sistema, para poder probarlo en el PC.
#pragma once
#include "lanzcomun.h"
#define LZ_GAP 5000000ull                   // entre dos aperturas, 5 s como poco
typedef struct { uint32_t last, seq; uint16_t state; int32_t code; int want; bool end, any; uint64_t at; } lz_srv;
typedef struct { bool sure, big; int game; char title[12]; } lz_now;                  // lo que hay abierto ahora (sure: la PS4 lo ha dicho; sin permiso no lo dice, y entonces big no vale): game es su sitio en la lista, o -1
static void lz_zero(void *p, unsigned n) { unsigned char *q = (unsigned char *)p; while (n--) *q++ = 0; }
// Un paquete. Devuelve true si hay que contestar con r. Si s->want queda en 0 o mas, hay que abrir ese juego DESPUES de contestar y llamar a lz_result. Si s->end, hay que cerrar el que haya abierto y llamar a lz_closed.
static bool lz_packet(lz_srv *s, const void *b, int32_t n, uint32_t ip, uint64_t t, const lz_now *now, lz_rep_pkt *r)
{
    lz_ask_pkt a; s->want = -1; s->end = false; if (n != (int32_t)sizeof a || !lz_private(ip)) return false;
    __builtin_memcpy(&a, b, sizeof a); if (a.magic != LZ_MAGIC_Q || a.key != LZ_KEY || a.cmd > LZ_CLOSE) return false;
    if (a.cmd == LZ_LAUNCH && a.id && (!s->any || a.id != s->last)) {
        const int g = lz_find(a.title);
        if (s->state == LZ_OPENING || (s->any && s->at && t - s->at < LZ_GAP && g >= 0 && s->state == LZ_OPENED)) { }      // ya esta con otra: se contesta como va, sin apuntar esta
        else {
            s->any = true; s->last = a.id; s->code = 0;
            if (g < 0) s->state = LZ_UNKNOWN;
            else if (now->big) s->state = now->game == g ? LZ_OPENED : LZ_BUSY;      // nunca se cierra lo que haya abierto: podria perderse la partida
            else { s->state = LZ_OPENING; s->want = g; s->at = t; }
        }
    }
    if (a.cmd == LZ_CLOSE && a.id && (!s->any || a.id != s->last) && s->state != LZ_OPENING && s->state != LZ_CLOSING) {
        s->any = true; s->last = a.id; s->code = 0; s->at = t;
        if (now->sure && !now->big) s->state = LZ_CLOSED; else if (now->big && now->game < 0 && now->title[0]) s->state = LZ_UNKNOWN;      // un juego que no es nuestro no se toca
        else { s->state = LZ_CLOSING; s->end = true; }          // si no se sabe cual es, se mira otra vez con permiso antes de cerrarlo
    }
    lz_zero(r, sizeof *r); r->magic = LZ_MAGIC_R; r->seq = ++s->seq; r->key = LZ_KEY; r->ver = LZ_VER; r->state = s->state; r->id = s->any ? s->last : 0; r->code = s->code; r->big = now->big; __builtin_memcpy(r->title, now->title, sizeof r->title);
    return true;
}
static bool lz_open_already(int32_t c) { const uint32_t u = (uint32_t)c; return u == 0x8094000cu || u == 0x80940010u || u == 0x80940011u; }      // ya abierto; hay que cerrar o parar otro antes
static void lz_closed(lz_srv *s, int32_t code) { s->code = code; s->state = code == 0 ? LZ_CLOSED : LZ_REFUSED; s->end = false; }      // code: 0 cerrado; -2 no es de la lista; -3 sigue abierto; otro, lo que dijo la PS4
static void lz_result(lz_srv *s, int32_t code) { s->code = code; s->state = code >= 0 || (uint32_t)code == 0x8094000cu ? LZ_OPENED : lz_open_already(code) ? LZ_BUSY : LZ_REFUSED; s->want = -1; }
