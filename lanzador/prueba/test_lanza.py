# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Lanzador y portadas en el PC. Uso: python test_lanza.py host.dll [IP de la PS4, solo lectura]
import ctypes as C, math, random, socket, struct, sys, threading
d = C.CDLL(sys.argv[1]); u64, f4, f3 = C.c_uint64, C.c_float * 4, C.c_float * 3; ok = 0
d.l_step.argtypes = [u64, C.c_void_p]; d.l_put.argtypes = [C.c_char_p, C.c_uint32, u64]; d.l_mine.argtypes = [C.c_char_p, C.c_int, C.c_uint32]; d.l_choose.argtypes = [C.c_int, u64]; d.l_up.argtypes = [u64]; d.s_packet.argtypes = [C.c_char_p, C.c_int, C.c_uint32, u64, C.c_int, C.c_char_p, C.c_void_p]; d.s_result.argtypes = [C.c_int]
d.ini.argtypes = [C.c_char_p]; d.g_new.argtypes = [C.c_uint32, C.c_void_p, C.c_void_p]; d.g_hand.argtypes = [C.c_int, C.c_int, C.c_void_p, C.c_void_p, C.c_int]; d.g_step.argtypes = [u64, C.c_int, C.c_float, C.c_float, C.c_void_p]; d.f_get.argtypes = [C.c_uint32, C.c_char_p, C.c_int, C.c_void_p, C.c_int]; d.f_png.argtypes = [C.c_char_p, C.c_int]
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, t); sys.exit(1)
    ok += 1; print("bien ", n)
ip = lambda s: struct.unpack("<I", socket.inet_aton(s))[0]; PS, QU, KEY = ip("192.168.1.5"), ip("192.168.1.9"), 0x5133535051334c31
SEARCH, CHOOSE, OPENING, OPENED, BUSY, REFUSED, SILENT, NEED = range(8)
class Mundo:                                            # la app y el lanzador, con una red que pierde y repite
    def __init__(m, loss=0, big=None, code=0, slow=3, seed=1): d.l_new(); d.s_new(); m.t = 10**7; m.loss, m.big, m.code, m.slow = loss, big, code, slow; m.r = random.Random(seed); m.runs = []; m.busy = 0; m.on = True; m.pend = None
    def go(m, s):
        end = m.t + int(s * 1e6)
        while m.t < end:
            m.t += 20000; o = C.create_string_buffer(40); r = C.create_string_buffer(48)
            if m.pend and m.t >= m.busy: d.s_result(m.code); m.big = m.pend if m.code >= 0 else m.big; m.pend = None
            if not d.l_step(m.t, o) or not m.on or m.pend: continue
            for _ in range(m.r.choice((1, 1, 2))):
                if m.r.random() < m.loss or m.pend: continue
                if d.s_packet(o.raw, 40, QU, m.t, m.big is not None, m.big, r):
                    if m.r.random() >= m.loss and d.l_mine(r.raw, 48, PS): d.l_put(r.raw, PS, m.t)
                    if d.s_want() >= 0: m.runs.append(d.s_want()); m.pend = [b"CUSA15089", b"CUSA07202", b"CUSA04508", b"CUSA04841"][d.s_want()]; m.busy = m.t + m.slow * 10**6
m = Mundo(); m.on = False; m.go(3); check("sin lanzador: buscando", d.l_st() == SEARCH); d.l_choose(0, m.t); check("elegir sin lanzador: lo dice y no envia ninguna orden", d.l_st() == NEED); m.go(8); check("... y vuelve a buscar solo", d.l_st() == SEARCH)
m.on = True; m.go(2); check("en cuanto contesta, a elegir", d.l_st() == CHOOSE and m.runs == [])
d.l_choose(1, m.t); m.go(6); check("se abre el elegido, una sola vez", m.runs == [1] and d.l_st() == OPENED, (m.runs, d.l_st()))
d.l_choose(0, m.t); m.go(3); check("mientras se abre uno no se puede pedir otro", m.runs == [1] and d.l_st() == OPENED)
m.on = False; m.go(230); check("el lanzador se calla al abrirse el juego: se sigue esperando al juego", d.l_st() == OPENED); m.go(15); check("... pero no para siempre", d.l_st() == SEARCH)
bad = [s for s in range(200) if (lambda w: (w.go(1), [w.go(.1) for _ in range(300) if d.l_st() != CHOOSE], d.l_choose(s % 4, w.t), w.go(9), w.runs != [s % 4] or d.l_st() != OPENED)[-1])(Mundo(.4, seed=s))]; check("200 veces perdiendo el 40 % de los paquetes: siempre se abre, y nunca dos veces", not bad, bad)
m = Mundo(big=b"CUSA04508"); m.go(2); d.l_choose(0, m.t); m.go(1); check("con otro juego abierto: no se toca y se avisa", m.runs == [] and d.l_st() == BUSY)
m = Mundo(big=b"CUSA15089"); m.go(2); d.l_choose(0, m.t); m.go(1); check("si ya esta abierto ese mismo, vale", m.runs == [] and d.l_st() == OPENED)
for c, e in ((-0x7f6bffff, REFUSED), (0x8094000c - 2**32, OPENED), (0x80940010 - 2**32, BUSY), (0x80940031 - 2**32, REFUSED)): m = Mundo(code=c); m.go(2); d.l_choose(2, m.t); m.go(5); check("respuesta de la PS4 %08x" % (c & 0xffffffff), m.runs == [2] and d.l_st() == e and d.l_code() == c, (m.runs, d.l_st()))
m.go(8); d.l_choose(2, m.t); m.go(5); check("tras un fallo se puede volver a intentar", m.runs == [2, 2])
m = Mundo(); m.go(2); m.on = False; d.l_choose(0, m.t); m.go(16); check("si deja de contestar: lo dice a los 15 s", d.l_st() == SILENT)
r = C.create_string_buffer(48); pk = lambda magic=0x314c5150, key=KEY, cmd=1, id=7, t=b"CUSA15089": struct.pack("<IIQII12sI", magic, 1, key, cmd, id, t, 0)
for n, b, a in (("otra marca", pk(magic=1), QU), ("otra clave", pk(key=5), QU), ("otra orden", pk(cmd=3), QU), ("corto", pk()[:39], QU), ("largo", pk() + b"x", QU), ("de Internet", pk(), ip("8.8.8.8"))): d.s_new(); check("el lanzador no contesta: " + n, not d.s_packet(b, len(b), a, 10**7, 0, None, r) and d.s_want() < 0)
for t in (b"CUSA00419", b"CUSA15089X", b"NPXS20001", b"../../../a", b""): d.s_new(); d.s_packet(pk(t=t), 40, QU, 10**7, 0, None, r); check("fuera de la lista no se abre nada: %r" % t, d.s_want() < 0 and struct.unpack_from("<H", r.raw, 18)[0] == 5)
d.s_new(); R = random.Random(3); check("100000 paquetes al azar: ninguna orden", all(not d.s_packet(R.randbytes(40), 40, QU, 10**7 + i, 0, None, r) for i in range(100000)))
real = b"[CUSA15089]\r\n/data/GoldHEN/plugins/psvr_probe.prx\r\n\r\n[CUSA07202]\n/data/GoldHEN/plugins/psvr_ac7.prx\n\n[CUSA04508]\n/data/GoldHEN/plugins/psvr_farpoint.prx\n"
for n, s, e in (("la de ahora", real, 7), ("con No Man's Sky activo", real + b"[CUSA04841]\n/data/GoldHEN/plugins/psvr_nms.prx", 15), ("el de solo observar no cuenta", b"[CUSA04841]\n/data/GoldHEN/plugins/psvr_nms_obs.prx\n", 0), ("comentado", b"[CUSA15089]\n;/data/GoldHEN/plugins/psvr_probe.prx\n", 0), ("plugin ajeno", b"[CUSA15089]\n/data/GoldHEN/plugins/fps.prx\n[default]\n/data/x/psvr_probe.prx\n", 0), ("vacia", b"", 0)): check("lista de plugins: " + n, d.ini(s) == e, d.ini(s))
# --- portadas y rayos ---
Q0 = f4(0, 0, 0, 1); tk = C.c_int()
def look(a, b):                                         # giro que apunta de a hacia b
    v = [b[i] - a[i] for i in range(3)]; n = math.sqrt(sum(x * x for x in v)); v = [x / n for x in v]; y, p = math.atan2(-v[0], -v[2]), math.asin(v[1]); sy, cy, sp, cp = math.sin(y / 2), math.cos(y / 2), math.sin(p / 2), math.cos(p / 2); return f4(cy * sp, sy * cp, -sy * sp, cy * cp)
def card(k, n, yaw, h): a = (k - (n - 1) / 2) * .37; x, z = 1.75 * math.sin(a), -1.75 * math.cos(a); return (h[0] + x * math.cos(yaw) + z * math.sin(yaw), h[1] - .04, h[2] - x * math.sin(yaw) + z * math.cos(yaw))
class Gal:
    def __init__(g, m, yaw=0, h=(0, 0, 0)): g.t = 10**7; g.y, g.h = yaw, h; d.g_new(m, f4(0, math.sin(yaw / 2), 0, math.cos(yaw / 2)), f3(*h)); g.n = d.g_n()
    def f(g, at=None, trig=0, ok=0, sx=0, hand=1, n=1, sy=0):
        p = (g.h[0] + .2 * (1 if hand else -1), g.h[1] - .35, g.h[2] - .2); out = []
        for _ in range(n): g.t += 11111; d.g_hand(hand ^ 1, 0, Q0, f3(), 0); d.g_hand(hand, at is not None, look(p, at) if at else Q0, f3(*p), trig); out.append(d.g_step(g.t, ok, sx, sy, C.byref(tk)))
        return out
for y, h in ((0, (0, 0, 0)), (2.1, (1.2, 1.6, -.7)), (-3.0, (-.4, .2, 2))):
    for M, ids in ((7, (0, 1, 2)), (15, (0, 1, 2, 3)), (2, (1,))):
        g = Gal(M, y, h); g.f(card(0, g.n, y, h), n=40); r_ = []
        for k in range(g.n): g.f(card(k, g.n, y, h), n=3); r_ += [x for x in g.f(card(k, g.n, y, h), trig=1, n=5) if x >= 0]; g.f(card(k, g.n, y, h), n=3)
        check("%d portadas, sala girada %.1f: cada una abre la suya, una vez por apreton" % (g.n, y), r_ == list(ids), r_)
g = Gal(7); c = card(1, 3, 0, (0, 0, 0)); r_ = g.f(c, trig=1, n=90); check("un gatillo que ya venia apretado no elige nada", all(x < 0 for x in r_)); g.f(c, n=2); check("... hasta soltarlo", 1 in g.f(c, trig=1, n=2))
g = Gal(7); g.f((0, 2, -1.7), n=40); check("apuntando fuera, el gatillo no hace nada", all(x < 0 for x in g.f((0, 2, -1.7), trig=1, n=5)) and d.g_focus() < 0)
g = Gal(7); g.f((c[0] + .28, c[1], c[2]), n=40); check("entre dos portadas no hay ninguna elegida", d.g_focus() < 0)
g = Gal(7); g.f(c, hand=0, n=40); check("con la mano izquierda tambien", d.g_focus() == 1 and 1 in g.f(c, hand=0, trig=1, n=2))
g = Gal(7); g.f(n=40); g.f(sx=1); a = d.g_focus(); g.f(sx=1, n=20); b = d.g_focus(); g.f(n=2); g.f(sx=1); e = d.g_focus(); check("joystick: una por empujon, y A la abre", (a, b, e) == (0, 0, 1) and g.f(ok=1)[0] == 1, (a, b, e))
for y, h in ((0, (0, 0, 0)), (2.1, (1.2, 1.6, -.7))):
    for M in (2, 7, 15):
        z = (h[0] - 1.75 * math.sin(y), h[1] - .57, h[2] - 1.75 * math.cos(y)); g = Gal(M, y, h); g.f(z, n=40); r_ = g.f(z, trig=1, n=5); check("cerrar la app: con el rayo, una vez (%d portadas)" % g.n, [x for x in r_ if x >= 0] == [100], r_)
g = Gal(7); g.f(n=40); g.f(sy=-1); g.f(n=2); check("cerrar la app: joystick abajo y A", g.f(ok=1)[0] == 100); g = Gal(7); g.f(n=40); g.f(sy=-1); g.f(n=2); g.f(sy=1); g.f(n=2); check("joystick arriba: vuelve a las portadas", g.f(ok=1)[0] == 1)
g = Gal(7); g.f(c, n=39); g.f(c); n_ = 0
for _ in range(30): g.f(c); n_ += tk.value
check("el toque al apuntar no se repite", n_ == 0)
# --- FTP inventado: orden, cortes y direcciones ajenas ---
data = {"/a": b"hola" * 5000, "/data/GoldHEN/plugins.ini": real}; log = []
def ftp(mode, port, ready):
    s = socket.socket(); s.bind(("127.0.0.1", port)); s.listen(1); ready.set(); c, _ = s.accept(); c.sendall(b"220-hola\r\n220 listo\r\n"); f = c.makefile("rb"); ds = None
    for l in f:
        l = l.decode().strip(); log.append(l); k = l.split(" ")[0]
        if k == "USER": c.sendall(b"230 ok\r\n")
        elif k == "TYPE": c.sendall(b"200 ok\r\n")
        elif k == "PASV": ds = socket.socket(); ds.bind(("127.0.0.1", 0)); ds.listen(1); p = ds.getsockname()[1]; c.sendall(("227 Entering (%s,%d,%d)\r\n" % ("8,8,8,8" if mode == "ajena" else "127,0,0,1", p >> 8, p & 255)).encode())
        elif k == "RETR":
            b = data.get(l[5:])
            if b is None: c.sendall(b"550 no\r\n"); continue
            c.sendall(b"150 va\r\n"); q, _ = ds.accept(); q.sendall(b[:100] if mode == "corte" else b); q.close(); c.sendall(b"426 corte\r\n" if mode == "corte" else b"226 fin\r\n")
    s.close()
def baja(path, mode="", mx=1 << 20):
    e = threading.Event(); threading.Thread(target=ftp, args=(mode, 2121, e), daemon=True).start(); e.wait(); o = C.create_string_buffer(1 << 20); n = d.f_get(ip("127.0.0.1"), path, mx, o, 1 << 20); return n, o.raw[:max(n, 0)]
check("FTP: archivo entero", baja(b"/a")[1] == data["/a"]); check("FTP: si no esta, no inventa", baja(b"/b")[0] == -2); check("FTP: a medias no vale", baja(b"/a", "corte")[0] == -2); check("FTP: limite de tamano", baja(b"/a", mx=1000)[0] == -2)
check("FTP: los datos van a la misma PS4 aunque diga otra direccion", baja(b"/a", "ajena")[1] == data["/a"]); check("FTP: fuera de la red local, ni se intenta", d.f_get(ip("8.8.8.8"), b"/a", 99, C.create_string_buffer(99), 99) == -1); check("FTP: solo ordenes de lectura", {l.split(" ")[0] for l in log} == {"USER", "TYPE", "PASV", "RETR"}, log)
if len(sys.argv) > 2:
    P = ip(sys.argv[2]); o = C.create_string_buffer(4 << 20); n = d.f_get(P, b"/data/GoldHEN/plugins.ini", 65536, o, 4 << 20); check("PS4 real: lista de plugins", n > 0 and d.ini(o.raw[:n]) > 0, n); print("      juegos con VR:", bin(d.ini(o.raw[:n])))
    for t in ("CUSA15089", "CUSA07202", "CUSA04508"): n = d.f_get(P, ("/user/appmeta/%s/icon0.png" % t).encode(), 4 << 20, o, 4 << 20); check("PS4 real: portada de " + t, n > 0 and d.f_png(o.raw[:n], n), n)
check("portadas con el juego abierto: solo si la VR acabo o no va a empezar", [k for k in range(12) if d.g_over(k)] == [4, 6, 7, 8])
tx = {}
for k in (4, 6, 7, 8): b_ = C.create_string_buffer(160); r_ = d.g_over_text(k, 0, b_); tx[k] = (r_, b_.value.decode())
check("... con su aviso, en dos lineas y de menos de 100 letras", all(t.count("\n") == 1 and len(t) < 100 for _, t in tx.values()) and tx[4] == (0, "VR finalizada\nCierra el juego en la PS4 para elegir otro") and all(tx[k][0] == 1 for k in (6, 7, 8)), tx)
d.c_sim.argtypes = [C.c_uint, C.c_double, C.c_int, C.c_uint, C.c_char_p, C.c_int, C.c_int, C.c_int, C.c_int, C.c_void_p]
def cierra(l0=1, code=4, game=b"CUSA15089", yes=1, loss=0., seed=1, gold=0, wf=0, old=0): o = (C.c_int * 8)(); return d.c_sim(seed, loss, l0, code, game, yes, gold, wf, old, o), list(o)
r, o = cierra(); check("cerrar: lanzador en pausa, se despierta una vez y cierra el juego", r == 3 and o[:6] == [1, 1, 1, 0, 1, 1], (r, o)); print("      tarda %.1f s en la simulacion" % (o[7] / 1000))
r, o = cierra(l0=0); check("cerrar: sin lanzador abierto, se abre", r == 3 and o[:4] == [0, 1, 1, 0], (r, o))
r, o = cierra(l0=2); check("cerrar: lanzador en marcha, no se toca", r == 3 and o[:4] == [0, 0, 1, 0] and o[4] == 0, (r, o))
r, o = cierra(yes=0); check("cerrar: si se dice que no, nada", r == 2 and o[:6] == [0] * 6, (r, o))
for k in (0, 1, 2, 3, 5, 9): r, o = cierra(code=k); check("cerrar: con la VR en estado %d el plugin no hace nada" % k, r == 4 and o[:6] == [0] * 6, (r, o))
r, o = cierra(game=b"CUSA99999"); check("cerrar: un juego que no es nuestro no se cierra, y se avisa", r == 4 and o[2] == 0, (r, o))
r, o = cierra(gold=1); check("cerrar: sin permiso de GoldHEN, nada, y se avisa", r == 4 and o[:4] == [0] * 4, (r, o))
r, o = cierra(wf=1); check("cerrar: si el lanzador no abre, se avisa y se devuelve el permiso", r == 4 and o[2] == 0 and o[4] == o[5] == 1, (r, o))
r, o = cierra(old=1); check("cerrar: con un lanzador anterior no se cierra nada, y se avisa", r == 4 and o[2] == 0, (r, o))
r, o = cierra(game=b"", l0=2); check("cerrar: si ya no hay juego, bien", r == 2 and o[2] == 0, (r, o))
z = [cierra(loss=.4, seed=k) for k in range(300)]; check("cerrar: 300 veces perdiendo el 40 %: siempre, y una sola vez", all(r == 3 and o[0] == o[1] == o[2] == 1 and o[3] == 0 for r, o in z), [x for x in z if x[0] != 3][:3])
cm = C.c_int(); check("cerrar: la orden nunca sale sin haber oido al lanzador hace 1 s", d.c_first(1, C.byref(cm)) == 0 and d.c_first(0, C.byref(cm)) == 0)
check("cerrar: 200000 paquetes al azar y uno de fuera de la red: ninguna orden", d.c_junk(7, 200000) == 0)
d.c_sure(1); r, o = cierra(); check("cerrar: igual si el lanzador ya tiene permiso para mirar", r == 3 and o[2] == 1, (r, o)); r, o = cierra(game=b"CUSA99999"); check("cerrar: y uno ajeno, tampoco", r == 4 and o[2] == 0, (r, o)); d.c_sure(0)
check("portada del juego abierto: lo que dice el plugin, y si no lo dice, el ultimo elegido", (d.g_run(0x104, 2), d.g_run(0x304, -1), d.g_run(4, 1), d.g_run(3, -1), d.g_run(0xff04, 1)) == (0, 2, 1, -1, 1))
z = [d.c_back(k) for k in (0, 1, 500, 11000, 40000)]; check("la hora de un hilo unas milesimas por detras de la del otro: no se da por vencido el plazo", not any(z), z)
def dos(M): g = Gal(M); d.g_buttons(2); return g
g = dos(7); g.f((0, -.57, -1.75), n=40); r_ = g.f((0, -.57, -1.75), trig=1, n=5); check("dos botones: el de arriba es el nuevo", [x for x in r_ if x >= 0] == [101], r_)
g = dos(7); g.f((0, -.70, -1.75), n=40); r_ = g.f((0, -.70, -1.75), trig=1, n=5); check("dos botones: el de abajo, el de siempre", [x for x in r_ if x >= 0] == [100], r_)
g = dos(7); g.f(n=40); g.f(sy=-1); g.f(n=2); a_ = g.f(ok=1)[0]; g.f(n=2); g.f(sy=-1); g.f(n=2); b_ = g.f(ok=1)[0]; g.f(n=2); g.f(sy=1); g.f(n=2); c_ = g.f(ok=1)[0]; check("dos botones: bajar, bajar y subir con el joystick", (a_, b_, c_) == (101, 100, 101), (a_, b_, c_))
g = dos(7); g.f((0, -.57, -1.75), n=40); g.f((0, -.57, -1.75), trig=1); d.g_hide(); r_ = g.f((0, -.57, -1.75), trig=1, n=60); check("al salir la pregunta, el mismo apreton no contesta", all(x < 0 for x in r_), r_)
d.g_buttons(1)
print("TODO BIEN:", ok)
