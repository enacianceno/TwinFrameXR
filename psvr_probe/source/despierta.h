// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// despierta.h: despertar el lanzador desde el juego (v1.45). Lo incluye main.c con PARTIDA.
//
// La PS4 deja en pausa el lanzador mientras hay un juego. Cuando la VR ha terminado y la persona pide en la Quest cerrar el juego, el plugin cierra ese lanzador
// en pausa y lo abre de nuevo; al salir en pantalla, el lanzador cierra el juego. El plugin nunca cierra el juego ni toca otro programa que el lanzador.
// Solo con la VR acabada (o que ya no va a empezar), una vez por peticion y desde la red local. Pide a GoldHEN el permiso de las aplicaciones caseras y lo devuelve.
#pragma once
#include "lanzcomun.h"
#define LW_TITLE "TFXR00001"
static volatile uint32_t lw_id; static uint32_t lw_done;
static bool lw_over(uint32_t c) { return c == CS_DONE || c == CS_LATE || c == CS_ERROR || c == CS_OTHER; }
static bool lw_take(const void *b, int32_t n, uint32_t ip)      // hilo de red o del juego: solo se apunta
{
    lz_ask_pkt a; if (n != (int32_t)sizeof a) return false;
    __builtin_memcpy(&a, b, sizeof a); if (a.magic != LZ_MAGIC_Q) return false;
    if (a.key == LZ_KEY && a.cmd == LZ_WAKE && a.id && lz_private(ip)) lw_id = a.id;
    return true;                                                 // era para esto, valga o no
}
#ifndef LW_TEST
typedef struct { uint32_t size, user, opt; uint64_t crash; uint32_t check; } lw_param; _Static_assert(sizeof(lw_param) == 32, "LncAppParam");
struct lw_jail { uint32_t uid, ruid, rgid, groups; uint64_t paid, caps[2]; void *prison, *cdir, *jdir, *rdir; };
int32_t sceLncUtilInitialize(void); int32_t sceLncUtilGetAppId(const char *); int32_t sceSystemServiceKillApp(uint32_t, int, int, int); int32_t sceLncUtilLaunchApp(const char *, const char **, lw_param *);
static int64_t lw_gold(uint64_t cmd, void *d)
{ int64_t r; uint8_t bad; __asm__ volatile("syscall; setc %1" : "=a"(r), "=q"(bad) : "a"(500), "D"(cmd), "S"(d) : "rcx", "r11", "rdx", "r8", "r9", "r10", "memory", "cc"); return bad ? -1 : r; }
static void lw_say(const char *s, int32_t r) { mw_line(mw.now_us()); mw_s("LANZADOR: "); mw_s(s); mw_s(" -> "); mw_x((uint32_t)r); mw_c('\n'); mw_flush(); }
static int32_t lw_user(void) { int32_t (*f)(int32_t *) = NULL, u = -1; const int32_t h = mw_find("libSceUserService"); if (h >= 0 && sceKernelDlsym(h, "sceUserServiceGetForegroundUser", (void **)&f) >= 0 && f) f(&u); return u; }
#endif
static bool lw_is(int32_t id) { return ((uint32_t)id & 0xff000000u) == 0x60000000u; }
static void lw_tick(uint32_t code)                               // hilo de red
{
    const uint32_t id = lw_id; if (!id || id == lw_done) return;
    if (!lw_over(code)) { lw_done = id; lw_say("no: la VR sigue en marcha", (int32_t)code); return; }
    lw_done = id; static struct lw_jail j; __builtin_memset(&j, 0, sizeof j); if (lw_gold(2, &j) != 0) { lw_say("GoldHEN no dio el permiso", -1); return; }
    int32_t r = sceLncUtilInitialize(), a = sceLncUtilGetAppId(LW_TITLE); lw_say("preparar", r); lw_say("en pausa", a); bool gone = !lw_is(a);
    if (!gone) { r = sceSystemServiceKillApp((uint32_t)a, -1, 0, 0); lw_say("cerrar el lanzador", r); for (int i = 0; r >= 0 && i < 50 && !gone; i++) { sceKernelUsleep(100000); gone = !lw_is(sceLncUtilGetAppId(LW_TITLE)); } }
    if (gone) { lw_param p; __builtin_memset(&p, 0, sizeof p); p.size = sizeof p; p.user = (uint32_t)lw_user(); p.check = 2; r = sceLncUtilLaunchApp(LW_TITLE, NULL, &p); lw_say("abrir el lanzador", r); }
    else lw_say("el lanzador no se cerro", a);
    lw_say("permiso devuelto", (int32_t)lw_gold(3, &j));
}
