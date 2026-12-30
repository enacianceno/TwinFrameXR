// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// Lanzador de TwinFrameXR para la PS4: una pantalla en la TV y un puerto en la red local. La app de la Quest le dice que juego de la lista abrir.
// No toca archivos, ni partidas, ni ajustes. Desde la v0.4 cierra el juego abierto si se lo piden desde la Quest y es de nuestra lista; como lo cierra la PS4. Los avisos tecnicos van al registro del sistema (klog).
// Permiso: primero se intenta sin nada. Solo si la PS4 lo rechaza (la red o abrir el juego) se pide a GoldHEN el permiso de siempre de las aplicaciones caseras, solo para este programa, y se devuelve.
// Si la PS4 tampoco deja usar la red ya abierta, se conserva hasta que el lanzador se cierre: muere con el.
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include "servidor.h"
#include "paginas.h"
static void say(const char *f, ...) { char s[256]; int k = snprintf(s, sizeof s, "[TwinFrameXR] "); va_list a; va_start(a, f); vsnprintf(s + k, sizeof s - (size_t)k - 2, f, a); va_end(a); strcat(s, "\n"); sceKernelDebugOutText(0, s); }
static volatile int g_page = PG_READY; static volatile uint64_t g_until = 0;
// --- lo que se usa del sistema (v0.2): una aplicacion no ve los modulos del sistema en la lista normal, asi que se cargan por su nombre desde su propia carpeta ---
typedef struct { uint32_t size, user, opt; uint64_t crash; uint32_t check; } lnc_param;
typedef char lnc_sz[sizeof(lnc_param) == 32 && offsetof(lnc_param, crash) == 16 ? 1 : -1];
typedef struct { uint8_t len, family; uint16_t port; uint32_t ip; uint16_t vport; uint8_t zero[6]; } net_addr;
// v0.3: enlazadas : estan en libSceSystemService.sprx pero en otra biblioteca, y buscarlas por nombre no las ve
int32_t sceLncUtilInitialize(void); int32_t sceLncUtilGetAppTitleId(int32_t, char *); int32_t sceLncUtilGetAppId(const char *);      // v0.3: enlazadas; estan en libSceSystemService.sprx pero en otra biblioteca, y buscarlas por nombre no las ve
static int32_t (*n_init)(void), (*n_socket)(const char *, int32_t, int32_t, int32_t), (*n_bind)(int32_t, const void *, uint32_t), (*n_opt)(int32_t, int32_t, int32_t, const void *, uint32_t),
               (*n_sendto)(int32_t, const void *, size_t, int32_t, const void *, uint32_t), (*n_recvfrom)(int32_t, void *, size_t, int32_t, void *, uint32_t *), (*n_close)(int32_t);
typedef struct { const char *n; void **p; } want;
static int load(const char *file, const want *f, int k)          // cuantas funciones faltan
{
    char s[128]; const char *w = sceKernelGetFsSandboxRandomWord(); int32_t h = -1; int miss = 0;
    for (int i = 0; i < 2 && h <= 0; i++) { if (i == 0 && !w) continue; snprintf(s, sizeof s, "/%s/common/lib/%s", i ? "system" : w, file); h = (int32_t)sceKernelLoadStartModule(s, 0, NULL, 0, NULL, NULL); say("modulo %s: %08x", file, h); }
    for (int i = 0; i < k; i++) { void *q = NULL; int32_t r = -1; if (h > 0) r = sceKernelDlsym(h, f[i].n, &q); if (r >= 0 && q) *f[i].p = q; else { miss++; say("falta %s: %08x", f[i].n, r); } }
    return miss;
}
static bool find_all(void)
{
    static const want b[] = { { "sceNetInit", (void **)&n_init }, { "sceNetSocket", (void **)&n_socket }, { "sceNetBind", (void **)&n_bind }, { "sceNetSetsockopt", (void **)&n_opt }, { "sceNetSendto", (void **)&n_sendto }, { "sceNetRecvfrom", (void **)&n_recvfrom }, { "sceNetSocketClose", (void **)&n_close } };
    const int y = load("libSceNet.sprx", b, 7); if (y == 0) say("red iniciada: %08x", n_init());
    say("iniciar: %08x; de red faltan %d", sceLncUtilInitialize(), y); return y == 0;
}
static bool g_held = false;            // con el permiso de GoldHEN puesto
static lz_now what_now(void)            // v0.5: sin permiso la PS4 no dice que hay abierto (0x8094000f), y eso no es "nada abierto"
{
    lz_now w; memset(&w, 0, sizeof w); w.game = -1; if (!g_held) return w;
    const int32_t id = sceSystemServiceGetAppIdOfBigApp(); if (id == (int32_t)0x8094000f) return w;
    w.sure = true; if (((uint32_t)id & 0xff000000u) != 0x60000000u) return w;
    char t[32]; memset(t, 0, sizeof t); if (sceLncUtilGetAppTitleId(id, t) == 0) { t[9] = 0; if (!strcmp(t, "TFXR00001")) return w; memcpy(w.title, t, 10); w.game = lz_find(w.title); }
    w.big = true; return w;
}
// --- permiso de GoldHEN (orden 500: 2 pedirlo, 3 devolverlo) ---
struct jail { uint32_t uid, ruid, rgid, groups; uint64_t paid, caps[2]; void *prison, *cdir, *jdir, *rdir; };
static int64_t gold(uint64_t cmd, void *d)
{ int64_t r; uint8_t bad; __asm__ volatile("syscall; setc %1" : "=a"(r), "=q"(bad) : "a"(500), "D"(cmd), "S"(d) : "rcx", "r11", "rdx", "r8", "r9", "r10", "memory", "cc"); return bad ? -1 : r; }
static struct jail g_jail;
static bool take(const char *why) { if (g_held) return true; memset(&g_jail, 0, sizeof g_jail); g_held = gold(2, &g_jail) == 0; say("permiso de GoldHEN para %s: %s", why, g_held ? "concedido" : "NO"); return g_held; }
static void give(void) { if (!g_held) return; const int e = (int)gold(3, &g_jail); if (e == 0) g_held = false; say("permiso devuelto: %d", e); }
static int32_t launch_once(int g)
{
    int32_t user = -1, u = sceUserServiceGetForegroundUser(&user); lnc_param p; memset(&p, 0, sizeof p); p.size = sizeof p; p.user = (uint32_t)user; p.check = 2;      // 2: sin buscar actualizaciones del sistema
    const int32_t i = sceLncUtilInitialize(), r = (int32_t)sceLncUtilLaunchApp(lz_games[g].title, NULL, (LncAppParam *)&p); say("abrir %s: usuario %08x, iniciar %08x, resultado %08x", lz_games[g].title, u, i, r); return r;
}
static int32_t launch(int g)
{
    int32_t r = launch_once(g); if (r >= 0 || lz_open_already(r) || r == (int32_t)0x80940031) return r;      // ya hay algo abierto, o el juego no esta: el permiso no lo arregla
    if (g_held || !take("abrir el juego")) return r;
    r = launch_once(g); give(); return r;
}
static bool is_app(int32_t id) { return ((uint32_t)id & 0xff000000u) == 0x60000000u; }
// v0.5: todo con el permiso puesto. Se cierra el juego de nuestra lista que siga abierto, en pantalla o en pausa, buscandolo por su nombre; y solo se dice "cerrado" cuando la PS4 ya no lo tiene.
static int32_t close_big(void)        // 0: ya no hay juego abierto; -2: hay otro que no es de la lista; -3: sigue abierto; -4: no se puede saber
{
    const bool had = g_held; if (!had && !take("cerrar el juego")) return -4;
    int32_t r = 0; const int32_t big = sceSystemServiceGetAppIdOfBigApp(); int32_t id = -1; int g = -1;
    for (int i = 0; i < LZ_N && g < 0; i++) { const int32_t a = sceLncUtilGetAppId(lz_games[i].title); if (is_app(a)) { id = a; g = i; } }
    say("abierto: %08x; de la lista: %08x %s", big, id, g >= 0 ? lz_games[g].title : "ninguno");
    if (g >= 0) {
        r = sceSystemServiceKillApp((uint32_t)id, -1, 0, 0); say("cerrar %s: %08x", lz_games[g].title, r);
        if (r >= 0) { r = -3; for (int i = 0; i < 100; i++) { if (!is_app(sceLncUtilGetAppId(lz_games[g].title))) { r = 0; break; } sceKernelUsleep(100000); } }
    } else if (is_app(big)) r = -2; else if (big == (int32_t)0x8094000f) r = -4;
    say("cerrado: %d", r); if (!had) give(); return r;
}
static uint64_t wall(void) { OrbisKernelTimeval v; memset(&v, 0, sizeof v); sceKernelGettimeofday(&v); return (uint64_t)v.tv_sec * 1000000u + (uint64_t)v.tv_usec; }      // sigue contando con el lanzador en pausa
// --- red: la misma que usa el plugin, sin esperas ---
#define NO_YET ((int32_t)0x80410123)
#define DENIED ((int32_t)0x8041010d)
static int32_t net_try(void)          // abre el puerto y se manda un byte a si mismo: asi se sabe si tambien puede enviar
{
    static int32_t told[4]; int32_t e[4] = { 0, 0, 0, 0 }; const int32_t k = n_socket("tfxr", 2, 2, 0), one = 1; e[0] = k < 0 ? k : 0;
    if (k >= 0) {
        net_addr a; memset(&a, 0, sizeof a); a.len = sizeof a; a.family = 2; a.port = __builtin_bswap16(LZ_PORT);
        e[1] = n_opt(k, 0xffff, 0x1200, &one, 4); if (e[1] >= 0) e[2] = n_bind(k, &a, sizeof a); if (e[1] >= 0 && e[2] >= 0) { a.ip = 0x0100007f; e[3] = n_sendto(k, "", 1, 0, &a, sizeof a); if (e[3] > 0) e[3] = 0; }
    }
    if (memcmp(e, told, sizeof e)) { memcpy(told, e, sizeof e); say("red: crear %08x, sin espera %08x, puerto %08x, enviar %08x", e[0], e[1], e[2], e[3]); }
    const int32_t bad = e[0] < 0 ? e[0] : e[1] < 0 ? e[1] : e[2] < 0 ? e[2] : e[3] == DENIED ? DENIED : 0; if (bad) { if (k >= 0) n_close(k); return bad; } return k;
}
// Tres pasos, y se para en el primero que sirva: sin permiso; con permiso solo para abrir el puerto; con permiso mientras el lanzador este abierto (si la PS4 tambien niega enviar o recibir).
static bool g_keep = false;
static bool can_talk(int32_t k) { net_addr a; memset(&a, 0, sizeof a); a.len = sizeof a; a.family = 2; a.port = __builtin_bswap16(LZ_PORT); a.ip = 0x0100007f; uint8_t b[128]; uint32_t l = sizeof a; const int32_t t = n_sendto(k, "", 1, 0, &a, sizeof a); sceKernelUsleep(20000); const int32_t r = n_recvfrom(k, b, sizeof b, 0, &a, &l); say("red sin el permiso: enviar %08x, recibir %08x", t, r); return t != DENIED && r != DENIED; }
static int32_t net_open(void)
{
    int32_t k = net_try(); if (k != DENIED || g_held || !take("la red")) return k;
    k = net_try(); if (k < 0) { give(); return k; } if (g_keep) return k;
    give(); if (can_talk(k)) return k;
    g_keep = true; if (!take("la red, mientras este abierto")) { n_close(k); return DENIED; } return k;
}
static void *net(void *x)
{
    (void)x; static lz_srv s; s.want = -1; int32_t k = -1, told = 1; int bad = 0; uint64_t beat = wall();
    for (;;) {
        if (k < 0) {
            k = net_open(); if (k != told) { told = k < 0 ? k : 1; say(k < 0 ? "red: el puerto no se abre, %08x" : "red: puerto abierto (%x)", k); }
            if (k < 0) { g_page = PG_NONET; sceKernelUsleep(2000000); continue; }
            if (g_page == PG_NONET) g_page = PG_READY;
            bad = 0;
        }
        const uint64_t w0 = wall(); const bool slept = w0 < beat || w0 - beat > 1500000; beat = w0;      // vuelve de una pausa: lo que llego mientras tanto es viejo y no se obedece
        if (slept) { uint8_t z[128]; int c = 0; while (c < 4096) { net_addr y; uint32_t m = sizeof y; if (n_recvfrom(k, z, sizeof z, 0, &y, &m) < 0) break; c++; } say("vuelta de una pausa: %d paquetes viejos tirados", c); }
        uint8_t b[128]; net_addr a; memset(&a, 0, sizeof a); uint32_t l = sizeof a; const int32_t n = n_recvfrom(k, b, sizeof b, 0, &a, &l);
        if (n < 0) { if (n != NO_YET && ++bad > 100) { say("red: se vuelve a abrir el puerto, %08x", n); n_close(k); k = -1; } sceKernelUsleep(15000); continue; }      // tras el reposo el puerto puede quedar muerto
        bad = 0; const lz_now w = what_now(); lz_rep_pkt r; const uint32_t old = s.last; static bool met = false; if (!lz_packet(&s, b, n, a.ip, sceKernelGetProcessTime(), &w, &r)) continue;
        if (!met) { met = true; say("la Quest pregunta"); }
        n_sendto(k, &r, sizeof r, 0, &a, sizeof a);
        if (s.last != old) say("peticion %u: estado %d", s.last, s.state);
        if (s.end) { const int32_t c = close_big(); lz_closed(&s, c); r.state = s.state; r.code = s.code; r.seq = ++s.seq; const lz_now v = what_now(); r.big = v.big; memcpy(r.title, v.title, sizeof r.title); n_sendto(k, &r, sizeof r, 0, &a, sizeof a); if (c == 0) g_page = PG_READY; beat = wall(); continue; }
        if (s.want < 0) continue;
        g_page = PG_OPENING; const int32_t c = launch(s.want); lz_result(&s, c); g_page = s.state == LZ_OPENED ? PG_OPENING : PG_REFUSED; g_until = sceKernelGetProcessTime() + 8000000;
        r.state = s.state; r.code = s.code; r.seq = ++s.seq; n_sendto(k, &r, sizeof r, 0, &a, sizeof a);
    }
    return NULL;
}
// --- pantalla ---
static void paint(uint32_t *o, int page)
{
    const uint8_t *p = pg_data[page]; uint32_t at = 0; const uint32_t all = 1920 * 1080;
    while (at < all) { uint32_t n = p[0] >> 4, c = p[0] & 15; p++; if (n == 15) { n = p[0] | (uint32_t)p[1] << 8; p += 2; } else n++; while (n-- && at < all) o[at++] = pg_pal[c]; }
}
int main(void)
{
    sceKernelUsleep(1000); say("inicio"); int32_t prio = 700; sceUserServiceInitialize(&prio); const bool ok = find_all(); if (!ok) g_page = PG_NONET;
    OrbisPthread th; const int32_t e = !ok ? 0 : scePthreadCreate(&th, NULL, net, NULL, "tfxr_red"); if (e) say("hilo: %08x", e);
    const int v = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, 0); void *mem = NULL; off_t off = 0; const size_t one = 0x800000, size = one * 2; bool draws = v >= 0;      // 1920x1080x4 cabe en 8 MB
    if (draws) draws = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), size, 0x200000, 3, &off) >= 0 && sceKernelMapDirectMemory(&mem, size, 0x33, 0, off, 0x200000) >= 0;
    if (draws) {
        void *fb[2] = { mem, (char *)mem + one }; OrbisVideoOutBufferAttribute at; memset(&at, 0, sizeof at); paint(fb[0], g_page); memcpy(fb[1], fb[0], 1920 * 1080 * 4);
        sceVideoOutSetFlipRate(v, 0); sceVideoOutSetBufferAttribute(&at, 0x80000000, 1, 0, 1920, 1080, 1920); draws = sceVideoOutRegisterBuffers(v, 0, fb, 2, &at) >= 0;
    }
    say("pantalla: %d", draws); sceSystemServiceHideSplashScreen(); int shown = g_page, cur = 0; int64_t n = 0;
    for (;;) {
        if (g_until && sceKernelGetProcessTime() > g_until) { g_until = 0; if (ok && g_page != PG_NONET) g_page = PG_READY; }
        if (draws) { const int p = g_page; if (p != shown) { cur ^= 1; paint((uint32_t *)((char *)mem + (size_t)cur * one), p); shown = p; } if (!sceVideoOutIsFlipPending(v)) sceVideoOutSubmitFlip(v, cur, ORBIS_VIDEO_OUT_FLIP_VSYNC, n++); }
        sceKernelUsleep(100000);
    }
}
