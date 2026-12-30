// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// host.cpp: la logica de las portadas y del lanzador para probarla en el PC, y el dibujo real apuntado orden por orden.
#include "../../quest_cadena/ftp.h"
#include "../../quest_cadena/lanza.h"
#include "../servidor.h"
#define X extern "C" __declspec(dllexport)
static Launch L; static Gallery G; static lz_srv S;
X void l_new() { L = Launch(); } X int l_step(uint64_t t, void *o) { return L.step(t, (lz_ask_pkt *)o); } X int l_mine(const uint8_t *b, int n, uint32_t ip) { return Launch::mine(b, n, ip); }
X void l_put(const uint8_t *b, uint32_t ip, uint64_t t) { L.put(b, ip, t); } X void l_choose(int g, uint64_t t) { L.choose(g, t); } X int l_st() { return L.st; } X int l_code() { return L.code; } X int l_up(uint64_t t) { return L.up(t); } X uint32_t l_ip() { return L.ip; }
X void s_new() { S = lz_srv(); S.want = -1; } X int s_packet(const void *b, int n, uint32_t ip, uint64_t t, int big, const char *title, void *r) { lz_now w{}; w.big = big; w.game = -1; if (title) { strncpy(w.title, title, 11); w.game = lz_find(w.title); } return lz_packet(&S, b, n, ip, t, &w, (lz_rep_pkt *)r); }
X int s_want() { return S.want; } X void s_result(int c) { lz_result(&S, c); }
X uint32_t ini(const char *s) { return lz_active(s); }
X void g_new(uint32_t m, const float *hq, const float *hp) { G = Gallery(); G.games(m); G.place(hq, hp); }
X void g_hand(int h, int on, const float *q, const float *p, int trig) { G.set_hand(h, on, q, p, trig); } X int g_step(uint64_t t, int ok, float sx, float sy, int *tick) { return G.step(t, 1 / 90.f, ok, sx, sy, tick); }
X int g_focus() { return G.focus; } X int g_n() { return G.n; } X void g_hide() { G.hide(); }
X int f_get(uint32_t ip, const char *path, int max, void *o, int cap) { static bool w = [] { WSADATA d; return WSAStartup(0x202, &d) == 0; }(); (void)w; Ftp f; std::vector<uint8_t> b; if (!f.start(ip)) return -1; if (!f.get(path, (size_t)max, b)) return -2; if ((int)b.size() <= cap) memcpy(o, b.data(), b.size()); return (int)b.size(); }
X int f_png(const uint8_t *b, int n) { return ft_png(std::vector<uint8_t>(b, b + n)); }
X int g_over(unsigned c) { return gal_over(c); }
X int g_over_text(unsigned c, int can, char *o) { return gal_over_text(c, can, can ? 0 : -1, o, 160); }

// --- cerrar el juego: app, plugin y lanzador de verdad, con una PS4 simulada (v1.45) ---
#define LW_TEST
struct lw_jail { int x; }; typedef struct { uint32_t size, user, opt; uint64_t crash; uint32_t check; } lw_param;
static struct World { bool l_on, l_pause, g_on, g_pause, g_perm; int l_kills, l_opens, g_kills, foreign, takes, gives, gold_no, wake_fail; int32_t l_id; uint64_t born; } W; static uint64_t now_; static bool sure_ = false; X void c_sure(int v) { sure_ = v; } X int g_run(unsigned r, int p) { return gal_running(r, p); }
static int64_t lw_gold(uint64_t c, void *) { if (c == 2) { if (W.gold_no) return -1; W.takes++; W.g_perm = true; } else { W.gives++; W.g_perm = false; } return 0; }
static void lw_say(const char *, int32_t) {} static int32_t lw_user(void) { return 1; } static int32_t sceLncUtilInitialize(void) { return 0; }
static int32_t sceLncUtilGetAppId(const char *t) { return !strcmp(t, "TFXR00001") && W.l_on ? W.l_id : -1; }
static int32_t sceSystemServiceKillApp(uint32_t id, int, int, int) { if (!W.g_perm) return (int32_t)0x8094000f; if (W.l_on && (int32_t)id == W.l_id) { W.l_on = false; W.l_kills++; return 0; } W.foreign++; return -1; }
static int32_t sceLncUtilLaunchApp(const char *t, const char **, lw_param *) { if (!W.g_perm || strcmp(t, "TFXR00001")) return -1; if (W.wake_fail) return -5; if (W.l_on) return (int32_t)0x8094000c; W.l_on = true; W.l_pause = false; W.l_id += 256; W.l_opens++; W.born = now_; W.g_pause = true; return W.l_id; }
static void sceKernelUsleep(unsigned) {}
#include "../../psvr_probe/source/despierta.h"
// Devuelve lo que paso en bits: 1 el juego se cerro, 2 la app acabo bien, 4 la app aviso del fallo. o: cierres del lanzador, aperturas, cierres del juego, otros programas tocados, permisos pedidos, devueltos, estado final, ms
X int c_sim(unsigned seed, double loss, int l0, unsigned code, const char *game, int say_yes, int gold_no, int wake_fail, int old_l, int *o)      // l0: 0 lanzador cerrado, 1 en pausa, 2 en marcha
{
    memset(&W, 0, sizeof W); W.l_on = l0 > 0; W.l_pause = l0 == 1; W.g_on = game[0] != 0; W.l_id = 0x6000800c; W.born = (uint64_t)-10000000; W.gold_no = gold_no; W.wake_fail = wake_fail; lw_id = 0; lw_done = 0;
    Closer c; lz_srv s; memset(&s, 0, sizeof s); s.want = -1; lz_ask_pkt a; uint32_t rnd = seed * 2654435761u + 1; auto drop = [&] { rnd = rnd * 1664525u + 1013904223u; return (rnd >> 8 & 0xffff) / 65536. < loss; };
    uint64_t t0 = 1000000, end = 0; bool fail = false; c.ask(t0); if (say_yes) c.yes(t0 + 1000); else c.no(); const uint32_t ip = 0x7744a8c0;
    for (uint64_t t = t0 + 1000; t < t0 + 45000000; t += 20000) {
        now_ = t; const int k = c.step(t, &a); if (c.st == CL_FAIL) fail = true; if (c.st == CL_NO && !end) end = t;
        if (k == 2 && W.g_on && !W.g_pause && !drop()) lw_take(&a, sizeof a, ip);
        if (W.g_on && !W.g_pause) lw_tick(code);
        if (k == 1 && W.l_on && !W.l_pause && t - W.born > 2500000 && !drop()) {      // el lanzador tarda en arrancar
            if (old_l && a.cmd > LZ_LAUNCH) continue;
            lz_now n; memset(&n, 0, sizeof n); n.sure = sure_; n.big = sure_ && W.g_on; n.game = n.big ? lz_find((std::string(game) + std::string(3, '\0')).data()) : -1; if (n.big) memcpy(n.title, game, 9);
            lz_rep_pkt r; if (!lz_packet(&s, &a, sizeof a, ip, t, &n, &r)) continue; if (!drop() && Launch::mine((uint8_t *)&r, sizeof r, ip)) c.put((uint8_t *)&r, t);
            if (s.end) { const bool ours = W.g_on && !strncmp(game, "CUSA15089", 9); if (ours) { W.g_on = false; W.g_kills++; } lz_closed(&s, W.g_on ? -2 : 0); r.state = s.state; r.code = s.code; if (!drop()) c.put((uint8_t *)&r, t); }
        }
    }
    const int v[8] = { W.l_kills, W.l_opens, W.g_kills, W.foreign, W.takes, W.gives, c.st, (int)((end - t0) / 1000) }; memcpy(o, v, sizeof v); return (game[0] && !W.g_on) | (!fail && c.st == CL_NO) << 1 | fail << 2;
}
X int c_first(int recent, int *cmd) { Closer c; lz_ask_pkt a; c.ask(1000000); c.yes(1000000); if (recent) { c.heard = 1900000; c.sent = 0; } int bad = 0; for (uint64_t t = 1900000; t < 12000000; t += 50000) if (c.step(t, &a) == 1 && a.cmd == LZ_CLOSE && (!c.heard || t - c.heard >= 1000000)) bad++; *cmd = (int)a.cmd; return bad; }
X int c_junk(unsigned seed, int n) { std::string b; uint32_t r = seed; int hit = 0; lz_srv s; memset(&s, 0, sizeof s); lw_id = 0; for (int i = 0; i < n; i++) { uint8_t p[40]; for (uint8_t &x : p) { r = r * 1664525u + 1013904223u; x = r >> 16; } lz_now w; memset(&w, 0, sizeof w); w.big = true; w.game = 0; lz_rep_pkt o; lz_packet(&s, p, 40, 0x7744a8c0, i, &w, &o); lw_take(p, 40, 0x7744a8c0); hit += s.end || lw_id; } lz_ask_pkt a{}; a.magic = LZ_MAGIC_Q; a.key = LZ_KEY; a.cmd = LZ_WAKE; a.id = 5; lw_take(&a, 40, 0x08080808); return hit + (lw_id != 0); }
X void g_buttons(int b) { G.buttons(b); }

// v1.47: el dibujo y la red son dos hilos: la hora de uno puede ir unas milesimas por detras de la del otro
X int c_back(int back) { int bad = 0; lz_ask_pkt a; Launch l; l.ip = 0x7744a8c0; l.heard = 5000000; l.st = GS_CHOOSE; l.choose(0, 5000000 - back); if (l.st != GS_OPENING) bad |= 1; l = Launch(); l.ip = 0x7744a8c0; l.heard = 4900000; l.st = GS_CHOOSE; l.choose(0, 5000000); bool go = l.step(5000000 - back, &a); if (l.st != GS_OPENING || !go || a.cmd != LZ_LAUNCH) bad |= 2;
  Closer c; c.ask(5000000); c.step(5000000 - back, &a); if (c.st != CL_ASK) bad |= 4; c.yes(6000000); c.step(6000000 - back, &a); if (c.st != CL_GO) bad |= 8; return bad; }
