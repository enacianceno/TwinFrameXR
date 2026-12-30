# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Mandos de la Quest en el PC: la conversion a mando de PS4. Uso: python test_mandos.py sp.dll
import ctypes as C, struct, sys, random
d = C.CDLL(sys.argv[1]); d.m_amp.restype = C.c_float; d.m_amp.argtypes = [C.c_int, C.c_uint64]; d.m_vput.argtypes = [C.c_char_p, C.c_int32, C.c_uint64]; ok = 0
class R(C.Structure): _fields_ = [(n, C.c_bool) for n in ("a", "b", "x", "y", "ls", "rs", "menu")] + [(n, C.c_float) for n in ("lt", "rt", "lg", "rg", "lx", "ly", "rx", "ry")]
d.m_step.argtypes = [C.POINTER(R), C.c_uint64, C.c_int, C.c_int, C.c_void_p]
L3, R3, OPT, UP, RIGHT, DOWN, LEFT, L2, R2, L1, R1, TRI, CIR, CRO, SQU, TOUCH = 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 0x100000
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, t); sys.exit(1)
    ok += 1; print("bien ", n)
class M:
    def __init__(m): d.m_new(); m.t = 10_000_000; m.go(.05)
    def raw(m, **k): b = C.create_string_buffer(40); d.m_step(C.byref(R(**k)), m.t, 1, 1, b); m.t += 11111; return b.raw
    def one(m, live=1, en=1, **k):
        b = C.create_string_buffer(40); r = d.m_step(C.byref(R(**k)), m.t, live, en, b); m.t += 11111
        v = struct.unpack("<IIQQI4B2B3H", b.raw); m.nav, m.open = r & 255, r >> 8; return dict(b=v[4], st=v[5:9], l2=v[9], r2=v[10], fl=v[11], xy=v[12:14], seq=v[1])
    def go(m, s, **k): return [m.one(**k) for _ in range(max(1, round(s * 90)))]
N = (128, 128, 128, 128)
m = M(); o = m.one(); check("en reposo: manda la Quest, nada apretado", o["fl"] == 1 and o["b"] == 0 and o["st"] == N and o["l2"] == o["r2"] == 0, o)
check("cada boton es el suyo", all(m.one(**{k: True})["b"] == v and m.one()["b"] == 0 for k, v in dict(a=CRO, b=CIR, x=SQU, y=TRI, ls=L3, rs=R3).items()))
o = m.one(lt=.5, rt=1); check("gatillos: recorrido y boton", o["b"] == L2 | R2 and 120 < o["l2"] < 136 and o["r2"] == 255, o); m.go(.05)
check("laterales L1 y R1, sin rebotes a medio apretar", m.one(lg=.7)["b"] == L1 and m.one(lg=.45)["b"] == L1 and m.one(lg=.3)["b"] == 0 and m.one(lg=.45)["b"] == 0 and m.one(rg=.9)["b"] == R1); m.go(.05)
o = m.one(lx=1, ry=1); check("joysticks: derecha 255, arriba 0", o["st"] == (255, 128, 128, 1) or o["st"] == (255, 128, 128, 0), o); m.go(.05)
check("zona muerta: un joystick que no vuelve del todo no mueve nada", m.one(lx=.09, ry=-.06)["st"] == N)
check("un dato imposible no mueve nada", m.one(lx=float("nan"), rx=float("inf"))["st"] == N); m.go(.05)
r = m.go(.2, menu=True); q = m.go(.3); check("toque de menu: Options un momento, al soltar", all(x["b"] == 0 for x in r) and 11 <= sum(x["b"] == OPT for x in q) <= 16 and q[-1]["b"] == 0, [x["b"] for x in q])
for k, v in ((dict(ry=1), UP), (dict(ry=-1), DOWN), (dict(rx=-1), LEFT), (dict(rx=1), RIGHT), (dict(rx=.7, ry=.7), UP | RIGHT)):
    m.go(.1, menu=True); o = m.go(.1, menu=True, **k); f = m.go(.1, **k); z = m.go(.3); check("menu + joystick derecho: cruceta %#x, sin mover la vista ni dejar Options" % v, all(x["b"] == v and x["st"] == N for x in o) and all(x["b"] == 0 and x["st"] == N for x in f + z), (o[-1], f[-1]))
check("con la cruceta, el joystick izquierdo sigue pilotando", (m.go(.1, menu=True), m.one(menu=True, ry=1, lx=1))[1]["st"][0] == 255); m.go(.3)
for k, x in (("a", 960), ("x", 480), ("b", 1440)):
    m.go(.1, menu=True); o = m.one(menu=True, **{k: True}); f = m.go(.1, **{k: True}); m.go(.3); check("menu + %s: clic en el panel tactil en %d" % (k, x), o["b"] == TOUCH and o["fl"] == 3 and o["xy"] == (x, 471) and all(z["b"] == 0 for z in f), (o, f[-1]))
for s_ in (.5, .7, .9, 1.1): r = m.go(s_, menu=True); q = m.go(.4); check("soltado a los %.1f s tambien es Options" % s_, not m.open and all(x["b"] == 0 for x in r) and any(x["b"] == OPT for x in q) and q[-1]["b"] == 0)
r = m.go(1.4, menu=True); check("menu 1,2 s: se abre el nuestro y al juego no le llega nada", m.open and all(x["b"] == 0 and x["st"] == N for x in r)); r = m.go(.3); check("al soltarlo no sale Options ni se cierra", m.open and all(x["b"] == 0 for x in r))
o = m.one(ly=-1, a=True, rt=1); check("dentro: se navega y el juego sigue en reposo, con la Quest al mando", m.nav == 2 | 16 and o["b"] == 0 and o["st"] == N and o["r2"] == 0 and o["fl"] == 1, (m.nav, o)); n = 0
for _ in range(90): m.one(ly=-1, a=True); n += m.nav == 2; assert not m.nav & 16
check("mantener el joystick repite, mantener A no", 3 <= n <= 5, n); m.one(); m.one(b=True); check("B: volver", m.nav == 32)
d.m_close(); r = m.go(.2, b=True, lx=1); check("al cerrar, lo que sigue apretado no llega al juego hasta soltarlo", all(x["b"] == 0 and x["st"] == N for x in r) and not m.open); m.go(.05); check("y despues si", m.one(b=True)["b"] == CIR); m.go(.05)
m.go(1.4, menu=True); m.go(.1); r = m.go(.1, menu=True); z = m.go(.3); check("otro toque de menu tambien lo cierra, sin Options", not m.open and all(x["b"] == 0 for x in r + z))
o = m.one(live=0, a=True, lx=1); check("sin imagen del juego: no manda la Quest", o["fl"] == 0 and o["b"] == 0); r = m.go(.1, a=True, lx=1); check("lo apretado antes de que llegue la imagen no cuenta", all(x["b"] == 0 and x["st"] == N for x in r)); m.go(.05)
o = m.one(en=0, a=True); check("mandos de la Quest apagados: solo el DualShock", o["fl"] == 0 and o["b"] == 0); m.go(1.4, en=0, menu=True); check("pero nuestro menu se puede abrir para encenderlos", m.open)
m = M(); random.seed(3); bad = 0
for _ in range(20000):
    k = {n: random.random() < .2 for n in ("a", "b", "x", "y", "ls", "rs")}; k["menu"] = random.random() < .6; k.update({n: random.uniform(-1, 1) for n in ("lx", "ly", "rx", "ry")}); k.update({n: random.random() for n in ("lt", "rt", "lg", "rg")}); o = m.one(**k); bad += bool(o["b"] & ~0x10fffe) or (m.open and (o["b"] or o["st"] != N))
m.go(1); d.m_close(); o = m.go(.5)[-1]; check("20 000 estados al azar: nada raro, y al soltar todo queda en reposo", bad == 0 and o["b"] == 0 and o["st"] == N, (bad, o))
V = lambda s, a, b, k=0x5133535032353337: struct.pack("<IIQBB6x", 0x31565150, s, k, a, b)
check("vibracion: grande a la izquierda, pequena a la derecha", d.m_vput(V(5, 255, 51), 24, 1000) and d.m_amp(0, 2000) == 1 and abs(d.m_amp(1, 2000) - .2) < .01)
check("una vieja no la cambia; si no llegan mas, se para", d.m_vput(V(4, 0, 0), 24, 3000) and d.m_amp(0, 4000) == 1 and d.m_amp(0, 400000) == 0)
check("un paquete ajeno no se acepta", not d.m_vput(V(9, 9, 9, 1), 24, 5000) and not d.m_vput(V(9, 9, 9)[:20], 20, 5000))
d.n_new(); g = lambda i: d.n_v(i); U_, D_, L_, R_, A_, B_ = 1, 2, 4, 8, 16, 32
check("menu: empieza en Volver, nitidez automatica, sonido en los dos y mandos encendidos", [g(i) for i in (0, 1, 2, 4, 5)] == [0, 0, 0, 0, 1])
check("A en Volver cierra; izquierda o derecha ahi no hacen nada", d.n_step(R_) == -1 and d.n_step(A_) == 0 and d.n_step(B_) == 0)
d.n_step(D_); check("centrar", g(0) == 1 and d.n_step(A_) == 1); d.n_step(D_); v = []
for _ in range(10): d.n_step(R_); v.append(g(2))
check("nitidez: 1 a 5, los cuatro de la GPU y automatica, y al reves", v == [1, 2, 3, 4, 5, 6, 7, 8, 9, 0] and d.n_step(L_) == -1 and g(2) == 9)
d.n_step(D_); a = g(3); d.n_step(A_); check("realce", g(3) == 1 - a); d.n_step(D_); d.n_step(R_); check("sonido: solo Quest", g(4) == 1); d.n_step(D_); d.n_step(A_); check("apagar los mandos de la Quest", g(5) == 0)
d.n_step(D_); a = g(8); d.n_step(A_); b = g(8); d.n_step(R_); check("mover la cabeza: encendido de serie, y se apaga", (a, b, g(8)) == (1, 0, 1))
d.n_step(D_); a = g(9); d.n_step(A_); b = g(9); d.n_step(R_); check("malla del borde: encendida de serie, y se apaga", (a, b, g(9)) == (1, 0, 1))
d.n_step(D_); a = g(7); d.n_step(A_); b = g(7); d.n_step(R_); check("recordar un descanso: encendido de serie, y se apaga", (a, b, g(7)) == (1, 0, 1))
d.n_step(D_); check("probar los mandos", d.n_step(A_) == 9); d.n_step(D_); check("salir abre su propia pregunta, que empieza en No", g(0) == 10 and d.n_step(A_) == -1 and g(1) == 1 and g(6) == 0); check("A en No: no sale", d.n_step(A_) == -1 and g(1) == 0 and g(0) == 10)
check("B cancela", d.n_step(A_) == -1 and d.n_step(R_) == -1 and g(6) == 1 and d.n_step(B_) == -1 and g(1) == 0); check("y al volver a entrar empieza otra vez en No", d.n_step(A_) == -1 and g(6) == 0)
check("cambiar a Si y A: sale", d.n_step(R_) == -1 and g(6) == 1 and d.n_step(A_) == 10 and g(1) == 0); check("A apretada 20 veces no sale nunca", all(d.n_step(A_) == -1 for _ in range(20)) and g(1) == 0)
d.n_step(D_); check("la lista no da la vuelta: abajo se queda en Salir", g(0) == 10); [d.n_step(U_) for _ in range(12)]; check("y arriba en Volver", g(0) == 0)
d.t_new(); m = M(); f = lambda **k: d.t_put(C.create_string_buffer(m.raw(**k), 40))
for b in ("a", "b", "x", "y", "ls", "rs"): f(**{b: True}); f()
f(lt=1, rt=1, lg=1, rg=1); f(); f(lx=1, ry=-1); f(); check("pantalla de prueba: botones, gatillos, laterales y joysticks", d.t_put(None) == 12, d.t_put(None))
[f(menu=True) for _ in range(5)]; [f() for _ in range(20)]
for k in (dict(ry=1), dict(ry=-1), dict(rx=1), dict(rx=-1), dict(a=True), dict(x=True), dict(b=True)):
    [f(menu=True) for _ in range(4)]; [f(menu=True, **k) for _ in range(4)]; [f() for _ in range(20)]
check("y Options, cruceta y las tres zonas del panel: 20 de 20", d.t_put(None) == 20, d.t_put(None))
d.l_step.argtypes = [C.POINTER(R), C.c_int, C.c_uint64, C.c_int]
class L:
    def __init__(m): d.l_new(); m.t = 10_000_000
    def go(m, s, on=3, live=1, **k): o = [d.l_step(C.byref(R(**k)), on, m.t + i * 11111, live) for i in range(max(1, round(s * 90)))]; m.t += len(o) * 11111; return [x for x in o if x]
m = L(); check("los dos conectados: ningun aviso", m.go(5, rt=1) == []); check("se va el izquierdo: un solo aviso, al segundo y medio", m.go(1.4, 2) == [] and m.go(.3, 2) == [1] and m.go(600, 2, rt=1) == [])
check("vuelve y se va otra vez: otro aviso", m.go(5) == [] and m.go(3, 2, rt=1) == [1]); check("si va y viene a cada momento (pila agotandose), no se repite", sum((m.go(.5) + m.go(2, 2) for _ in range(20)), []) == [])
m = L(); m.go(3, a=True); check("se va el derecho", m.go(3, 1, x=True) == [2]); m = L(); m.go(3, a=True); check("se van los dos a la vez: un aviso", m.go(3, 0) == [3])
m = L(); m.go(3, a=True); check("un corte de un segundo no avisa", m.go(1, 2) == [] and m.go(5) == [])
m = L(); m.go(3, a=True); m.go(70); check("jugando con el DualShock, los mandos se duermen y no se avisa", m.go(300, 0) == [])
m = L(); check("un mando que nunca estuvo no avisa", m.go(60, 2, a=True) == []); m = L(); m.go(3, a=True); check("fuera de la partida no avisa, ni despues al entrar", m.go(5, 2, 0) == [] and m.go(5, 2, a=True) == [])
m = L(); m.go(3); m.go(59, a=False, rt=.5); check("con el gatillo apretado al irse tambien avisa", m.go(3, 2) == [1])
# v1.48: los mandos antes de la VR (Ace Combat 7 pide un boton y elegir VR en su menu)
d.bf_step.argtypes = [C.c_int, C.c_int, C.c_uint64]; d.bf_new(); T0 = 50_000_000; q = lambda s, r=1, l=0: d.bf_step(r, l, T0 + int(s * 1e6))
check("antes de la VR: nada hasta 4 s con el visor listo y sin imagen", [q(0), q(2), q(3.9), q(4), q(600)] == [0, 0, 0, 1, 1])
check("con la primera imagen acaba, y si la VR para hay que esperar otros 4 s", [q(601, 1, 1), q(602), q(605.9), q(606.1)] == [0, 0, 0, 1])
check("si el juego aun no tiene el visor, o la VR termino, nunca", [q(610, 0), q(700, 0)] == [0, 0]); d.bf_new(); check("Squadrons entra solo a los 2 s: no se nota nada", [q(0), q(2), q(2.1, 1, 1), q(900, 1, 1)] == [0] * 4)
m = M(); d.bf_new(); live = lambda s: q(s) or 0
m.one(live=0, a=True); o = m.one(live=1, a=True); check("la A con la que se eligio la portada no llega al juego hasta soltarla", o["b"] == 0 and o["fl"] != 0); m.one(live=1); o = m.one(live=1, a=True); check("y la siguiente A es la cruz", o["b"] == 0x4000, hex(o["b"]))
print("PRUEBAS CORRECTAS:", ok)
