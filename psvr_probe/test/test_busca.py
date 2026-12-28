# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: la app busca la PS4 (quest_cadena/busca.h).
import ctypes as C, struct, os, sys, socket
d = C.CDLL(os.path.join(os.environ.get("TEMP") or "", "sim", "app.dll")); U = C.c_uint64; bad = n = 0
d.b_put.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, U, C.c_int]; d.b_tick.argtypes = [U, C.c_int, C.POINTER(C.c_uint32)]; d.b_n.restype = C.c_uint32; d.b_start.argtypes = [C.c_uint32] * 3
def check(t, ok, x=""):
    global bad, n; n += 1; bad += not ok; print("bien " if ok else "FALLO", t, "" if ok else x)
ip = lambda s: struct.unpack("<I", socket.inet_aton(s))[0]; st = lambda k=0x5133535032353337, m=0x31535150: struct.pack("<IIQHBBIII", m, 1, k, 137, 3, 1, 100, 0, 0); o = (C.c_uint32 * 3)()
def corre(t0, s, quiet=1, stop=None):
    q = []; t = t0
    while t < t0 + s * 10 ** 6:
        k = d.b_tick(U(t), quiet, o); q += [(t, o[i]) for i in range(k)]; t += 2000
        if stop and any(x == stop for _, x in q[-3:]): break
    return q, t
YO, M22, M24 = ip("192.168.70.5"), ip("255.255.252.0"), ip("255.255.255.0"); T = 10 ** 9; TODOS = 0xffffffff
d.b_start(ip("192.168.70.9"), YO, M22); q, _ = corre(T, 4); check("primero la direccion guardada y un aviso a la red, una vez por segundo", len(q) == 12 and {x for _, x in q} == {ip("192.168.70.9"), TODOS, ip("192.168.71.255")}, len(q))
q, t = corre(T + 4 * 10 ** 6, 8); s = [x for _, x in q if x not in (ip("192.168.70.9"), TODOS, ip("192.168.71.255"))]; check("sin respuesta en 5 s: pregunta una por una, dentro de su red y sin preguntarse a si misma", len(s) == len(set(s)) == 1020 and all((x & M22) == (YO & M22) for x in s) and YO not in s, len(s))
v = max(sum(1 for y, _ in q if x <= y < x + 100000) for x, _ in q[::50]); check("despacio: 300 preguntas por segundo como mucho", v <= 33, v)
nueva = ip("192.168.1.33"); check("contesta la PS4 desde otra direccion: se usa y se guarda", d.b_put(st(), 32, nueva, U(t), 1) == 1 and d.b_n(0) == nueva and d.b_n(1) == nueva and d.b_n(2) == 1); check("conectada: deja de buscar", not corre(t, 30, 0)[0])
check("otra PS4 no le quita el sitio en plena partida", d.b_put(st(), 32, ip("192.168.1.40"), U(t), 0) == 1 and d.b_n(0) == nueva); check("con 3 s de silencio, si", d.b_put(st(), 32, ip("192.168.1.40"), U(t), 1) == 1 and d.b_n(0) == ip("192.168.1.40"))
a = d.b_n(0); check("de Internet, con otra marca, cortado o de otro tipo: no se acepta", not any(d.b_put(b, l, i, U(t), 1) for b, l, i in ((st(), 32, ip("8.8.8.8")), (st(k=5), 32, YO), (st(), 31, YO), (st(m=1), 32, YO))) and d.b_n(0) == a)
q, _ = corre(t, 50); check("corte de menos de 1 minuto: solo direccion y aviso, sin recorrer la red", len({x for _, x in q}) == 3, len({x for _, x in q}))
d.b_start(0, YO, M24); q, _ = corre(T, 10); check("sin direccion guardada: no se escribe a una direccion vacia", 0 not in {x for _, x in q} and len({x for _, x in q}) == 253 + 2, len({x for _, x in q}))
d.b_start(ip("8.8.8.8"), YO, M24); check("una direccion guardada de Internet se ignora", d.b_n(0) == 0)
for me, m, t in ((YO, ip("255.0.0.0"), "red enorme"), (ip("100.64.1.2"), M24, "red de telefono"), (0, 0, "sin red")): d.b_start(0, me, m); q, _ = corre(T, 30); check(f"{t}: solo el aviso", {x for _, x in q} <= {TODOS, me | (~m & TODOS)} or me == 0, len(q))
print("PARTE CORRECTA:" if not bad else "HAY FALLOS:", n)
