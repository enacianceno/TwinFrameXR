# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.38: desplazamiento de la cabeza, de la Quest al juego. Mismo banco que test_partida.py.
import struct
DONDE = [None]; _head = Rx.head
def con_pos(b, p): b = bytearray(b); struct.pack_into("<I", b, 40, struct.unpack_from("<I", b, 40)[0] | 1024); struct.pack_into("<3f", b, 68, *p); return bytes(b)
def _h(r, seq, t, q, fl=0, lat=0): b = _head(r, seq, t, q, fl, lat); return con_pos(b, DONDE[0](t)) if DONDE[0] else b
Rx.head = _h
s0 = new(1); d = s0.d; F = C.c_float; d.k_soft.restype = F; d.k_soft.argtypes = [F] * 3; so = lambda x, a=.35, b=.35: d.k_soft(x, a, b); v = [so(x / 1000) for x in range(-3000, 3001)]
check("limite suave: hasta el 60 % sale igual, nunca pasa del tope, siempre crece y sin escalones", all(abs(so(x / 100) - x / 100) < 1e-6 for x in range(-20, 21)) and max(map(abs, v)) < .35 and all(0 <= b - a <= .00101 for a, b in zip(v, v[1:])))
check("arriba y abajo tienen su propio tope", so(9, .35, .2) < .2 and -.35 < so(-9, .35, .2) < -.33)
def quieto(p, sec=.6, **k):
    DONDE[0] = p if p is None or callable(p) else (lambda t: p); c = Chain(**k); c.play(sec); r, b = head(c.s); DONDE[0] = None; return c, [fl(x) for x in b]
cer = lambda a, b, e=1e-4: all(abs(x - y) < e for x, y in zip(a, b))
c, o = quieto(None); check("app anterior, sin desplazamiento: igual que siempre", cer(o[32:35], (0, 0, 1.5)) and cer(o[48:51], (-.0315, 0, 1.5)) and c.shown > 5, o[32:52])
c, o = quieto((.10, -.05, -.12)); check("diez centimetros a la derecha, cinco abajo y doce adelante llegan al juego: visor, dos ojos y cabeza", cer(o[32:35], (.10, -.05, 1.38)) and cer(o[48:51], (.0685, -.05, 1.38)) and cer(o[64:67], (.1315, -.05, 1.38)) and cer(o[80:83], (.10, -.05, 1.38)), (o[32:35], o[48:51], o[64:67], o[80:83]))
check("el giro no cambia y la imagen sigue llegando", cer(o[36:40], (0, 0, 0, 1)) and c.shown > 5, (o[36:40], c.shown))
c, o = quieto((.1, 0, -.1), yaw=lambda s: 60.0); x = [o[64 + i] - o[48 + i] for i in range(3)]; check("mirando a un lado: el desplazamiento no gira con la cabeza y los ojos siguen a 63 mm", cer(o[32:35], (.1, 0, 1.4)) and abs(math.sqrt(sum(a * a for a in x)) - .063) < 1e-4, (o[32:35], x))
c, o = quieto((3.0, 3.0, -3.0)); check("andar tres metros: se queda dentro del tope", .33 < o[32] < .35 and .18 < o[33] < .20 and 1.10 < o[34] < 1.12, o[32:35])
for nom, p in (("no es un numero", (float("nan"), 0, 0)), ("infinito", (0, float("inf"), 0)), ("absurdo", (0, 0, -500.0))):
    c, o = quieto(p); check(f"desplazamiento que {nom}: se ignora y el giro sigue", cer(o[32:35], (0, 0, 1.5)) and c.shown > 5, o[32:35])
# movimiento continuo: lo que ve el juego va detras de lo enviado, sin escalones raros
c, o = quieto(lambda t: (.1 * math.sin(t / 1e6 * 2 * math.pi * .5), 0, 0), sec=.5); X = []
DONDE[0] = lambda t: (.1 * math.sin(t / 1e6 * 2 * math.pi * .5), 0, 0)
for _ in range(120): c.frame(); r, b = head(c.s); X.append((c.now(), fl(b[32])))
e = max(abs(x - .1 * math.sin((t - 12000) / 1e6 * 2 * math.pi * .5)) for t, x in X); check("balanceo de 10 cm: llega entero, con menos de 1 cm de error y sin saltos", max(x for _, x in X) > .095 and e < .01 and max(abs(b[1] - a[1]) for a, b in zip(X, X[1:])) < .012, (e, max(abs(b[1] - a[1]) for a, b in zip(X, X[1:]))))
# corte de la red: se queda donde estaba, y a los 2 s vuelve al centro poco a poco
DONDE[0] = lambda t: (.15, 0, 0); c.play(.4); c.up.down = True; c.step(1500); r, b = head(c.s); a = fl(b[32]); V = []
for _ in range(80): c.step(20); r, b = head(c.s); V.append(fl(b[32]))
check("sin red: espera quieta y despues vuelve sola al centro, sin golpe", abs(a - .15) < 1e-3 and abs(V[-1]) < 1e-4 and max(abs(y - x) for x, y in zip(V, V[1:])) < .012, (a, V[-1], max(abs(y - x) for x, y in zip(V, V[1:]))))
c.up.down = False; V = [0]
for _ in range(40): c.step(20); r, b = head(c.s); V.append(fl(b[32]))
check("al volver la red, tambien poco a poco", abs(V[-1] - .15) < 1e-3 and max(abs(y - x) for x, y in zip(V, V[1:])) < .03, (V[-1], max(abs(y - x) for x, y in zip(V, V[1:]))))
DONDE[0] = None; c.s.d.w_report() if hasattr(c.s.d, "w_report") else None
