# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: horas de VR sin limite, busqueda de la PS4, cabeza y mandos por duplicado, y menu de la PS4 en el mando.
import struct
K = 0x5133535032353337; HORA = 3600 * 10 ** 6; st = []
exec(open("test_gpu.py", encoding="utf-8").read())
c = Gpu(win=100000, rank=8); d = c.d; d.s_mark(1, 0, 0); d.s_start(); d.s_jump.argtypes = [U]; f0 = c.cb
def send(p, n, ip, port):
    b = C.string_at(p, n)
    if b[:4] == b"PQS1": st.append((ip, port) + struct.unpack("<IIQHBBIII", b)[1:]); return n
    c.dn.put(d.d_now(), b); c.out += 1; return n
c.cb2 = SENDF(send); d.k_init(c.cb2); d.s_plan(4); c.play(7); d.s_tick(); check("en VR: se cuenta el tiempo jugado", 1 <= d.s_n(4) <= 9 and d.s_n(3) == 3, (d.s_n(3), d.s_n(4)))
def salta(us):                                         # a trozos de 20 minutos con juego entre medias: 30 seguidos sin la Quest cierran la VR
    while us > 0: k = min(us, 1200 * 10 ** 6); salto(k); us -= k; c.play(.4)
def salto(us):
    for x in c.up, c.dn: x.q = [(t + us, k, b) for t, k, b in x.q]
    d.s_jump(us); c.nq += us; c.nw += us; c.nv += us; c.v0 += us; c.t0 += us
def mira(n):
    k = c.shown; c.play(1.5); k = c.shown; c.play(2); d.s_tick(); return d.v_faking() == 1 and 55 <= c.shown - k <= 62 and c.g()["malas"] == 0 and c.g()["sin_permiso"] == 0 and c.stall == 0
v = []
for h in range(3): salta(HORA); v.append((mira(h), d.s_n(4) // 60, d.k_level()))      # el reloj pasa de 2^32 us (71 minutos) y de 2^33
check("a 1, 2 y 3 horas: 30 imagenes por segundo, sin fallos", all(x[0] for x in v) and [x[1] for x in v] == [60, 120, 180], v)
salta(2 * HORA); check("a las 5 horas sigue, sin un solo aviso de final", mira(4) and "quedan" not in c.s.out and "OBJETIVO" not in c.s.out and d.s_n(4) // 60 == 300, d.s_n(4))
c.quest = False; c.play(1); f = d.v_faking(); salto(1500 * 10 ** 6); c.play(1); g_ = d.v_faking(); salto(400 * 10 ** 6); c.play(2); check("30 minutos sin la Quest: entonces si acaba", f and g_ and d.v_faking() == 0 and d.v_stopped() == 6 and "MEDIDA GUARDADA" in c.s.out, (f, g_, d.v_faking(), d.v_stopped()))
# busqueda
c = Gpu(rank=8); d = c.d; c.cb2 = SENDF(send); d.k_init(c.cb2); st.clear(); q = struct.pack("<IIQII", 0x31445150, 1, K, 137, 0); OTRA = IPQ + (7 << 24)
d.k_feed(q, 24, OTRA, 0x2211); check("busqueda: se contesta una vez, a quien pregunta", len(st) == 1 and st[0][:2] == (OTRA, 0x2211) and st[0][3] == K and st[0][4] == 137, st)
st.clear(); d.k_feed(q, 24, 8 | 8 << 8 | 8 << 16 | 8 << 24, 1); d.k_feed(q[:8] + b"\1" * 8 + q[16:], 24, OTRA, 1); d.k_feed(q[:20], 20, OTRA, 1); check("de Internet, con otra marca o cortada: silencio", not st, st)
for _ in range(60): d.k_feed(q, 24, OTRA, 1)
check("60 de golpe: 20 respuestas como mucho", len(st) <= 20, len(st)); c.play(3); check("buscar no corta la partida en marcha", c.shown > 20 and d.k_alive() == 1); st.clear()
for _ in range(20): c.step(100); d.s_status()
check("conectada: el estado cada medio segundo", 3 <= len(st) <= 5 and all(x[0] == IPQ for x in st), len(st))
# cabeza y mandos juntos, y la copia
c = Chain().play(1); d = c.d; c.quest = False; r = c.rx; n = d.k_n(4); p0 = d.q_n(0); pad = lambda s, b=0x4000: struct.pack("<IIQQI6B3H", 0x314d5150, s, K, 0, b, *(128,) * 4, 0, 0, 1, 0, 0)
j = r.head(c.seq + 50, 0, yaw_q(10)) + pad(900); d.k_feed(j, 120, IPQ, PRT); d.k_feed(j, 120, IPQ, PRT); check("cabeza y mandos juntos: entran los dos; la copia no cuenta ni molesta", d.k_n(4) == n + 1 and d.q_n(0) == p0 + 1 and d.k_n(5) == 0, (d.k_n(4) - n, d.q_n(0) - p0, d.k_n(5)))
j = r.head(c.seq + 51, 0, yaw_q(10)) + b"X" * 40; d.k_feed(j, 120, IPQ, PRT); check("si la parte de los mandos esta rota, no entra nada", d.k_n(4) == n + 1 and d.k_n(5) == 1)
# perdidas de ida del 10 %: con la copia casi no se nota
def huecos(copia):
    c = Gpu(rank=8, up=Red(loss=.10, seed=4)); f = c.up.put; pend = []
    def put(t, b):
        f(t, b)
        if copia and len(b) == 80 and b[:4] == b"PQH1": heapq.heappush(c.up.q, (t + 8000, c.up.k + 10 ** 6, b)) if c.up.r.random() > .1 else None
    c.up.put = put; c.play(6); return c.d.k_n(4) / c.seq
a, b = huecos(False), huecos(True); check("con un 10 % de perdidas de ida llega el 90 % de las cabezas; con copia, el 98 % o mas", a < .93 and b > .98, (a, b))
# menu de la PS4 en el mando
c = Chain().play(1); d = c.d; s = c.s; PD = 114; d.q_ds.restype = C.POINTER(C.c_uint8); [d.h_bind(610 + k, PD + k) for k in range(4)]; d.o_libs(12); s.do("h_tick"); d.s_mark(1, 0, 0); d.s_start(); ds = d.q_ds(); d.s_plan(4); buf = d.i_game(0) + 6400 * 8
def dual(b): C.memmove(ds, struct.pack("<I6BH40xB7x16xB3xQ16xB15x", b, *(128,) * 4, 0, 0, 0, 0, 1, 1000, 1), 120); d.q_set(1, 0x31)
d.h_call(610, 0x10000000, 0, 0, 0, 0, 0); q = pad(1, 0x4000); d.k_feed(q, 40, IPQ, PRT); dual(0); d.h_call(612, 0x31, buf, 0, 0, 0, 0); a = struct.unpack("<I", C.string_at(buf, 4))[0], d.s_ps(); dual(1 << 31); d.h_call(612, 0x31, buf, 0, 0, 0, 0); b = struct.unpack("<I", C.string_at(buf, 4))[0], d.s_ps()
check("con el menu de la PS4 abierto: se sabe, y la Quest no pulsa nada", a == (0x4000, 0) and b == (1 << 31, 1), (a, b))
def corre(n):
    for _ in range(n): c.step(20); d.s_tick()
corre(1); d.s_go(ord("C")); corre(3); e = chr(d.s_get()); dual(0); d.h_call(612, 0x31, buf, 0, 0, 0, 0); corre(3); f = chr(d.s_get()); check("marca: M con el menu abierto, y al volver al juego la de antes", e == "M" and f == "C", (e, f))
