# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Farpoint (fp-0.2), con un juego y una Quest simulados. Uso: python test_farpoint.py fp02.dll"""
import ctypes as C, math, os, re, shutil, struct, sys, tempfile
U = C.c_uint64; L_ = C.CFUNCTYPE(C.c_int32, C.POINTER(C.c_int32), C.c_size_t, C.POINTER(C.c_size_t)); I_ = C.CFUNCTYPE(C.c_int32, C.c_int32, C.c_void_p)
NOW = C.CFUNCTYPE(U); EMIT = C.CFUNCTYPE(None, C.c_void_p, C.c_size_t); CB = C.CFUNCTYPE(None)
class Api(C.Structure): _fields_ = [("lp", L_), ("ip", I_), ("li", L_), ("ii", I_), ("now", NOW), ("emit", EMIT)]
ok = 0; SENDF = C.CFUNCTYPE(C.c_int32, C.c_void_p, C.c_uint32, C.c_uint32, C.c_uint32); IP = 192 | 168 << 8 | 68 << 16 | 50 << 24; PRT = 0x1234; KEY = 0x5133535032353337
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, "\n", t); sys.exit(1)
    ok += 1; print("bien ", n)
NOM = "Over Reset Light Info AInit AOpen AClose AOuts ADef POpen PClose PSet PAdv PPush PFlush Bed ORes OUnres OSet PCaps ATerm".split()
class Juego:
    n = 0
    def __init__(s, spoof=1, menu=False, quest=True):
        Juego.n += 1; d = s.d = C.CDLL(shutil.copy(sys.argv[1], os.path.join(tempfile.mkdtemp(), "f%d.dll" % Juego.n))); s.out = ""
        def emit(p, n): s.out += C.string_at(p, n).decode()
        s.api = Api(L_(), I_(), L_(), I_(), NOW(lambda: 0), EMIT(emit))
        for f in ("h_call", "z_open7", "z_same", "z_a7", "i_game", "k_eye", "d_now", "z_real"): getattr(d, f).restype = U
        d.h_call.argtypes = [C.c_int] + [U] * 6; d.z_open7.argtypes = [C.c_int] + [U] * 7; d.z_same.argtypes = [C.c_int, C.c_int, U]; d.h_advance.argtypes = [U]; d.z_val.argtypes = [U]
        d.h_init(C.byref(s.api)); d.h_status(2); d.i_real(0x81110003, 1); d.v_trkerr(0x81260803); d.v_err(0x81110003); d.o_val(0); d.c_gpu(0); d.w_init(0)
        for i, f in enumerate((3, 2, 4, 0, 1)): d.h_bind(64 + i, f)
        for i in range(64): d.h_bind(400 + i, 13 + i)
        F = d.z_fn()
        for i in range(21): d.h_bind(700 + i, F + i)
        [d.h_bind(610 + k, 114 + k) for k in range(4)]; d.q_ds.restype = C.POINTER(C.c_uint8)
        d.p_init(spoof); d.h_module(7); d.d_sysmodule(); d.o_libs(12); d.h_tick(); d.d_set(1, 0x7f, 0)
        s.cb = CB(lambda: (d.d_service(), d.s_tick())); d.d_sleepcb(s.cb); s.m = d.i_game(0); s.k = 0
        s.red = []; s.quest = quest; s.q = (0., 0., 0., 1.); s.pos = (0., 0., 0.); s.fl = 2 | 1024; s.sq = 0; s.lq = 0; d.k_feed.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, C.c_uint32]
        s.got = 0
        def send(p, n, ip, port): b = C.string_at(p, n); s.red.append(b); s.got += b[:4] == b'PQF1'; return n
        s.scb = SENDF(send); d.k_init(s.scb); d.g_on(0, 0, 3000); s.c1 = CB(lambda: (s.pulso(), d.d_service(), d.s_tick())); d.d_sleepcb(s.c1); s.t_ = 0
    def pulso(s):            # la Quest: cabeza 72 veces por segundo
        t = s.d.d_now()
        if s.quest and t - s.lq > 13000: s.lq = t; s.sq += 1; b = struct.pack("<IIQQ4f7I3f", 0x31485150, s.sq, KEY, t, *s.q, s.fl | 256, 0, s.got, 0, s.got // 40, 60000, 1000, *s.pos); s.d.k_feed(b, 80, IP, PRT)
        s.d.a_send(); s.d.s_status()
    def tipo(s, m): return [b for b in s.red if b[:4] == m]
    def c(s, slot, *a): return s.d.h_call(slot, *([x & (2**64 - 1) for x in a] + [0] * (6 - len(a)))) & 0xffffffff
    def w(s, at, fmt, *v): p = s.m + at * 8; C.memmove(p, struct.pack("<" + fmt, *v), struct.calcsize("<" + fmt)); return p
    def r(s, p, fmt): return struct.unpack("<" + fmt, C.string_at(p, struct.calcsize("<" + fmt)))
    def seg(s, t):
        for _ in range(int(t * 60)): s.d.h_advance(16683); s.pulso(); s.d.w_tick(); s.d.s_tick()
        s.d.h_tick()
    def juega(s, n, cada=None):      # n imagenes a 30 por segundo, con los hilos de lectura trabajando
        for i in range(n):
            lab, r = s.capas(1, i, True); assert r == 0; cada and cada(i)
            for _ in range(66): s.d.h_advance(500); s.pulso(); [s.d.k_work() for _ in range(12)]
            s.d.w_tick(); s.d.s_tick()
    def ventana(s):          # como el juego: carga la ventana y la abre enseguida
        s.c(205, 0xEB); s.c(206); p = s.w(7300, "7Q2I", 48, 0, 0, 0, 0, 0, 64, 0x10000001, 0); r = s.c(207, p); st = [s.c(208)]; s.seg(1); s.c(208); s.seg(1.5); st.append(s.c(208)); q = s.w(7320, "8I", *[9] * 8); return r, st, s.c(210, q), s.r(q, "I")[0]
    def tex(s, at, eye, w=1200, h=1080):
        a = s.d.k_eye(eye) >> 8 & (1 << 38) - 1; return s.w(at, "8I", a & 0xffffffff, a >> 32 | 10 << 20, w - 1 | h - 1 << 14, 0xfac | 10 << 20 | 9 << 28, w + 79 - 1 << 13, 0, 0, 0)
    UV = (.5, .5, .25, .5, .5, .5, .75, .5); POSE = (.1, 1.5, -.2, 0., .3826834, 0., .9238795)
    def etiqueta(s, v=1): s.k = (s.k + 1) % 6; return s.w(6260 + s.k, "Q", v)      # como Farpoint: seis, por turnos; no usa una que la GPU no haya soltado
    def lado(s, at, w=1920, h=1080):      # FP_obs1: una textura con los dos ojos lado a lado
        a = s.d.k_eye(1) >> 8 & (1 << 38) - 1; return s.w(at, "8I", a & 0xffffffff, a >> 32 | 10 << 20, w - 1 | h - 1 << 14, 0xf2e | 14 << 20 | 9 << 28, w - 1 << 13, 0, 0, 0)
    UV2 = (.2093, .3959, .2527, .5, .2093, .3959, .7473, .5)
    def capas(s, n=1, flip=77, lado=False):
        lab = s.etiqueta(); l, r = (s.lado(6200),) * 2 if lado else (s.tex(6200, 0), s.tex(6204, 1)); far = s.w(6210, "8f", *(0, .38, 0, .92) * 2); b = b""
        for k in range(n): b += struct.pack("<5Q8f", l, r, 0, 0, s.m, *(s.UV2 if lado else s.UV)) + bytes(0x70 - 72) + struct.pack("<Q", far) + bytes(0xa8 - 0x78)
        C.memmove(s.m + 6400 * 8, b, len(b)); com = s.w(6500, "Q2I3Q", lab, 3000, 0, 0, 0, 5); pose = s.w(6520, "14f", *(s.vista() if lado else s.POSE), *[0.] * 7)
        return lab, s.c(430, s.m + 6400 * 8, n, com, pose, flip, 0)
    def encima(s, flip=78):
        lab = s.etiqueta(); par = s.w(6600, "3Q8fQ6I", s.tex(6200, 0), s.tex(6204, 1), s.m, *s.UV, lab, 4000, 0, 0, 0, 0, 0); o = s.w(6620, "3Q8f10I", s.tex(6208 + 40, 2), s.tex(6208 + 44, 3), s.m, *s.UV, *[0] * 10); pose = s.w(6520, "14f", *s.POSE, *[0.] * 7)
        return lab, s.c(700, par, pose, flip, o, 0)
    def pregunta(s, h): p = s.w(7400, "2I2IQ2I2I3I", 0x38, h, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0); o = s.m + 7600 * 8; C.memset(o, 7, 1520); return s.c(448, p, o), o
    def vista(s): r, o = s.pregunta(s.h); assert r == 0; f = s.r(o, "40f"); return f[32:35] + f[36:40]
    def visor(s): s.h = s.c(65, 0x10000001, 0, 0, 0); q = s.w(7340, "8I", *[0] * 8); return s.c(66, s.h, q), s.r(q, "8I")

