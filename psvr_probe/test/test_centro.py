# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.50: el frente unico (giro.h, Front), la vuelta atras con el boton Meta (Safe::move) y el aviso del menu. Uso: python test_centro.py sp.dll
import ctypes as C, math, sys
d = C.CDLL(sys.argv[1]); F = C.c_float; Q4 = F * 4; V3 = F * 3; U = C.c_uint64; ok = 0
d.b_step.argtypes = [C.c_void_p, C.c_void_p, C.c_int, C.c_int, F, F, C.c_void_p]; d.f_hold.argtypes = [C.c_int, U]; d.z_mark.argtypes = [U, C.c_int]; d.z_step.argtypes = [C.c_void_p, C.c_int, C.c_int, U]
def check(n, c, x=""):
    global ok
    if not c: print("FALLO", n, x); sys.exit(1)
    ok += 1; print("bien ", n)
def mul(a, b): return [a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1], a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0], a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3], a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]]
inv = lambda q: [-q[0], -q[1], -q[2], q[3]]
def yp(y, p=0): a, b = math.radians(y) / 2, math.radians(p) / 2; return mul([0, math.sin(a), 0, math.cos(a)], [math.sin(b), 0, 0, math.cos(b)])
rot = lambda q, v: mul(mul(q, [*v, 0]), inv(q))[:3]
yaw = lambda q: math.degrees(math.atan2(2 * (q[3]*q[1] + q[0]*q[2]), 1 - 2 * (q[0]**2 + q[1]**2)))
def nuevo(): d.p_new(); d.b_new(); d.z_new(); d.f_new()
def envia(q, seq=1): g = Q4(); d.c_send(seq, Q4(*q), g); return list(g)
def estado(): o = (F * 8)(); d.z_get(o); return list(o)
def pon(p): d.b_step(Q4(*estado()[:4]), V3(*p), 1, 1, 13.9, 0, V3())
# --- el frente
nuevo(); check("al abrir la app mirando a 70 grados, ese es el frente", d.f_first(Q4(*yp(70, 15))) and abs(yaw(estado()[:4]) - 70) < .01)
check("solo se fija una vez: mirar a otro lado despues no lo cambia", not d.f_first(Q4(*yp(-100))) and abs(yaw(estado()[:4]) - 70) < .01)
class Juego:      # el peor caso: un juego que toma como frente el lado al que ve mirar a la cabeza cuando arranca o carga
    def __init__(s): s.f = 0
    def arranca(s, g): s.f = yaw(g)
def ve(t, vr, mira): return envia(estado()[:4] if d.f_hold(vr, int(t * 1e6)) else yp(mira))
for mira in (0, 45, -90, 180):
    nuevo(); d.f_first(Q4(*yp(70))); j = Juego(); t = 1.
    for _ in range(300): t += .0139; g = ve(t, 0, mira)
    j.arranca(g); check(f"el juego arranca mientras se mira a {mira}: su frente es el de la app", abs(j.f) < .01, j.f)
    for _ in range(20): t += .0139; g = ve(t, 1, mira)
    j.arranca(g); check("  y si lo toma con las primeras imagenes, tambien", abs(j.f) < .01, j.f)
    for _ in range(40): t += .0139; g = ve(t, 1, mira)
    e = (yaw(g) - (mira - 70) + 180) % 360 - 180; check("  y enseguida ve la cabeza donde esta de verdad", abs(e) < .01, (yaw(g), mira))
for _ in range(50): t += .0139; g = ve(t, 0, 30)
check("un fundido a negro de menos de un segundo no toca la cabeza", abs(yaw(g) + 40) < .01, yaw(g)); g = ve(t + .02, 1, 30); check("  ni al volver la imagen", abs(yaw(g) + 40) < .01)
t += 1
for _ in range(100): t += .0139; g = ve(t, 0, 30)
check("una carga larga si: la escena empieza al frente", abs(yaw(g)) < .01)
o = Q4(); d.c_got(1, 1, Q4(*g), o); check("la imagen pedida al frente se coloca en el frente, no donde se mira", abs(yaw(o) - 70) < .01, yaw(o))
# --- boton Meta: el sitio de antes, visto desde el frente nuevo de la Quest, es el mismo punto de la sala
for q, p in ((yp(55), (.3, .02, -.4)), (yp(-130), (-1.2, .1, .8)), (yp(0), (0, 0, 0))):
    nuevo(); d.c_here(Q4(*yp(20))); pon((.1, 1.2, -.2)); a = estado(); d.z_mark(10_000_000, 0); d.z_move(Q4(*q), V3(*p)); d.c_zero(); d.b_again(); pon((0, 0, 0))
    r = d.z_step(V3(0, 0, 0), 1, 1, 11_000_000); b = estado(); sala = [x + y for x, y in zip(rot(q, b[4:7]), p)]
    check(f"negro al centrar con Meta ({yaw(q):.0f} grados): vuelve al mismo sitio y direccion de la sala", r == 1 and max(abs(x - y) for x, y in zip(sala, a[4:7])) < 1e-4 and abs((yaw(b[:4]) + yaw(q) - 20 + 180) % 360 - 180) < .01, (sala, a, b))
nuevo(); pon((0, 0, 0)); d.z_mark(10_000_000, 0); d.z_move(Q4(*yp(50)), V3(.2, 0, 0)); d.c_zero(); d.z_step(V3(0, 0, 0), 1, 0, 16_000_000); r = d.z_step(V3(0, 0, 0), 1, 1, 17_000_000); check("si la imagen sigue bien, se queda el centro nuevo", r == 0 and abs(yaw(estado()[:4])) < .01)
# --- menu
d.n_new(); U_, D_, A_ = 1, 2, 16; v = lambda: d.n_v(0); d.n_step(D_); check("menu: hacia abajo salta el aviso de centrar", v() == 2); d.n_step(U_); check("  y hacia arriba tambien", v() == 0)
s = []; d.n_new()
for _ in range(14): s.append(v()); d.n_step(D_)
check("  todas las demas opciones siguen ahi y en su orden", list(dict.fromkeys(s)) == [0, 2, 3, 4, 5, 6, 7, 8, 9, 10], s)
print("CENTRO CORRECTO:", ok)
