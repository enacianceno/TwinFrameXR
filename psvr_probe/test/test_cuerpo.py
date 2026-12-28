# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.38: desplazamiento de la cabeza en la app (giro.h, Body). Uso: python test_cuerpo.py sp.dll
import ctypes as C, math, sys, random
d = C.CDLL(sys.argv[1]); F = C.c_float; V3 = F * 3; Q4 = F * 4; ok = 0; d.b_step.argtypes = [C.c_void_p, C.c_void_p, C.c_int, C.c_int, F, F, C.c_void_p]
def check(n, c, x=""):
    global ok
    if not c: print("FALLO", n, x); sys.exit(1)
    ok += 1; print("bien ", n)
yq = lambda g: Q4(0, math.sin(math.radians(g) / 2), 0, math.cos(math.radians(g) / 2)); R0 = yq(0)
def st(w, ref=R0, ok_=1, on=1, dt=13.9, lead=0): o = V3(); r = d.b_step(ref, V3(*w), ok_, on, dt, lead, o); return r, list(o)
def calma(w, n=80, **k):
    for _ in range(n): r = st(w, **k)
    return r
cer = lambda a, b, e=1e-4: all(abs(x - y) < e for x, y in zip(a, b))
d.b_new(); r = st((1, 1.6, -2)); check("el primer sitio es el centro", cer(r[1], (0, 0, 0)))
r = calma((1.1, 1.55, -2.2)); check("de frente: derecha, abajo y adelante", r[0] and cer(r[1], (.1, -.05, -.2)), r)
d.b_new(); st((0, 0, 0), yq(90)); r = calma((-.2, 0, 0), ref=yq(90)); check("con la vista centrada a 90 grados, avanzar hacia ese lado es avanzar", cer(r[1], (0, 0, -.2)), r)
r = calma((0, 0, -.1), ref=yq(90)); check("y moverse a su derecha es ir a la derecha", cer(r[1], (.1, 0, 0)), r)
r = calma((0, .1, 0), ref=yq(90)); check("la altura no depende del lado", cer(r[1], (0, .1, 0)), r)
d.b_again(); r = st((5, 5, 5)); check("al centrar otra vez, ese sitio pasa a ser cero", cer(r[1], (0, 0, 0)), r)
d.b_new(); st((0, 0, 0)); calma((0, 0, 0)); w = lambda t: (.1 * math.sin(t * math.pi), 0, 0); A = B_ = 0; t = 0
for i in range(400):
    t += .0139; r = st(w(t), lead=100)[1][0]
    if i > 10: A = max(A, abs(r - w(t + .1)[0])); B_ = max(B_, abs(w(t)[0] - w(t + .1)[0]))
check("el adelanto reduce el retraso del movimiento a menos de la mitad", A < B_ * .5, (A, B_)); print("   error mayor sin adelanto %.1f mm, con adelanto %.1f mm" % (B_ * 1000, A * 1000))
rr = random.Random(1); d.b_new(); st((0, 0, 0)); calma((0, 0, 0)); v = [st([rr.gauss(0, .0003) for _ in range(3)], lead=110)[1][0] for _ in range(500)]; check("con la cabeza quieta el temblor del sensor (0,3 mm) no crece a mas de 2 mm", max(map(abs, v)) < .002, max(map(abs, v)))
x = 0; d.b_new(); st((0, 0, 0)); calma((0, 0, 0)); m = 0
for i in range(20): x += .05; m = max(m, st((x, 0, 0), lead=130)[1][0] - x)
check("un tiron brusco se adelanta 8 cm como mucho", 0 < m <= .0801, m)
calma((.1, 0, 0)); r = [st((9, 9, 9), ok_=0) for _ in range(50)][-1]; check("sin seguimiento: se queda donde estaba", r[0] and cer(r[1], (.1, 0, 0)), r)
v = [st((.1, 0, 0), on=0) for _ in range(60)]; p = [a[1][0] for a in v]; check("al apagarlo vuelve al centro en medio segundo, sin golpe, y deja de enviarse", not v[-1][0] and p[-1] == 0 and max(abs(b - a) for a, b in zip([.1] + p, p)) < .006 and v[20][0], (p[:3], p[-1]))
v = [st((.1, 0, 0)) for _ in range(60)]; p = [a[1][0] for a in v]; check("y al encenderlo tambien entra poco a poco", cer([p[-1]], [.1]) and max(abs(b - a) for a, b in zip([0] + p, p)) < .006, p[:4])
print("PARTE CORRECTA:", ok)
