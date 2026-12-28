# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Mano izquierda de Farpoint (fp-0.11), con un personaje simulado. Uso: python test_mano_izq.py fp04.dll [partes]"""
import math, random
from fp_juego import *
import fp_juego
F3 = C.c_float; ROT = C.CFUNCTYPE(None, C.POINTER(F3), C.POINTER(F3)); K = C.WinDLL("kernel32"); K.VirtualAlloc.restype = U; K.VirtualAlloc.argtypes = [U, C.c_size_t, C.c_uint32, C.c_uint32]
R = math.radians
def mul(a, b): return (a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1], a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0], a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3], a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2])
def inv(q): return (-q[0], -q[1], -q[2], q[3])
def rot(q, v): return mul(mul(q, (*v, 0)), inv(q))[:3]
def eje(x, y, z, g): s = math.sin(R(g) / 2); return (x * s, y * s, z * s, math.cos(R(g) / 2))
def ma(a, b): return [x + y for x, y in zip(a, b)]
def me(a, b): return [x - y for x, y in zip(a, b)]
def largo(v): return math.sqrt(sum(x * x for x in v))
def ang(a, b): return math.degrees(2 * math.acos(min(1, abs(sum(x * y for x, y in zip(a, b))))))
def rq(p, y, r):      # cabeceo, giro, vuelco del juego -> giro (formula publica de Unreal: FRotator::Quaternion)
    p, y, r = R(p) / 2, R(y) / 2, R(r) / 2; sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    return (cr*sp*sy - sr*cp*cy, -cr*sp*cy - sr*cp*sy, cr*cp*sy - sr*sp*cy, cr*cp*cy + sr*sp*sy)
def qr(q):            # y al reves (FQuat::Rotator)
    x, y, z, w = q; s = z*x - w*y; yy, yx = 2*(w*z + x*y), 1 - 2*(y*y + z*z)
    if s < -.4999995: return (-90, math.degrees(math.atan2(yy, yx)), math.degrees(-math.atan2(yy, yx) - 2*math.atan2(x, w)))
    if s > .4999995: return (90, math.degrees(math.atan2(yy, yx)), math.degrees(math.atan2(yy, yx) - 2*math.atan2(x, w)))
    return (math.degrees(math.asin(2*s)), math.degrees(math.atan2(yy, yx)), math.degrees(math.atan2(-2*(w*x + y*z), 1 - 2*(x*x + y*y))))
ue = lambda p: (-100 * p[2], 100 * p[0], 100 * p[1]); uq = lambda q: (q[2], -q[0], -q[1], q[3])      # Quest -> juego
E = 0
for _ in range(500):
    r = random.Random(_); g = (r.uniform(-85, 85), r.uniform(-179, 179), r.uniform(-179, 179)); E = max(E, ang(rq(*g), rq(*qr(rq(*g)))))
assert E < .1, E
T = 0x5000000; OBJ = 0x4c00000
class Mundo(Juego):
    def __init__(s, bad=0, mark=ord('B'), nosave=0, cfg=None, **k):
        super().__init__(**k); d = s.d; s.b = K.VirtualAlloc(0, T, 0x3000, 0x40); assert s.b
        d.y_init.argtypes = [U, U, ROT, ROT, C.c_int]; d.y_run.argtypes = [U, F3]; d.y_order.argtypes = [C.c_int, U]; d.y_ask.argtypes = [U]; d.y_dist.argtypes = [U, F3, F3, C.c_int]; d.y_dist.restype = F3; d.y_wrist.argtypes = [U, C.c_int]; d.y_wrist.restype = d.y_gun.restype = d.y_acts.restype = C.POINTER(F3); d.y_arms.restype = C.POINTER(F3); d.y_out.restype = C.POINTER(F3); d.y_delta.restype = F3; d.y_vals.restype = C.POINTER(C.c_int32)
        def tq(i, o): v = rq(i[0], i[1], i[2]); [o.__setitem__(j, v[j]) for j in range(4)]
        def tr(i, o): v = qr(i[:4]); [o.__setitem__(j, v[j]) for j in range(3)]
        s.f = ROT(tq), ROT(tr); vt = d.y_init(s.b, T, *s.f, bad); d.y_mark(mark, nosave); d.s_mark(1, ord('B'), 0); d.s_start(); cfg and d.y_cfg(cfg)
        o = s.b + OBJ; s.eng, s.gi, s.lp, s.lu, s.pc, s.ch = o, o + 0x1000, o + 0x2000, o + 0x2100, o + 0x3000, o + 0x4000; s.mesh, s.gun, s.gvt, s.mvt, s.hand, s.mc, s.root, s.body = (o + 0x8000 + i * 0x800 for i in range(8)); s.guns = o + 0x2200
        s.P(s.b + 0x4b4b168, s.eng); s.P(s.eng + 0xc70, s.gi); s.P(s.gi + 0x38, s.lp); s.P(s.lp, s.lu); s.P(s.lu + 0x30, s.pc); s.P(s.pc + 0x3b0, s.ch); s.P(s.ch, s.b + vt + 16); s.P(s.ch + 0x3d0, s.pc)
        s.P(s.ch + 0x810, s.hand); s.P(s.ch + 0x940, s.mc); s.P(s.ch + 0x3f8, s.body); s.P(s.mc + 0xf0, s.root); s.P(s.ch + 0xb98, s.guns); s.P(s.guns, s.gun); s.i32(s.ch + 0xba0, 1); s.P(s.gun, s.gvt); s.P(s.gvt + 0x608, s.b + 0x2000); s.P(s.mesh, s.mvt); s.P(s.mvt + 0x3b8, s.b + 0x2100); s.P(s.hand, s.mvt); s.P(s.body, s.mvt); s.P(s.ch + 0xa20, 0x7e); s.P(s.ch + 0xa10, 0x7c)
        s.P(o + 0x6000, s.mesh); s.P(s.hand + 0xf0, s.mesh); s.P(s.hand + 0x158, 0x55)
        s.yaw, s.org = 25., (12., -7., 30.); s.grip = (30., 2., 4.); s.act = (0, 40., 0), (5000., -800., 120.); s.nh = 0; s.rt = 0
        s.ventana(); s.visor(); s.vista(); d.v_trkerr(0); s.c(409, 1, 0x31); d.v_trkerr(0x81260803)
        s.Rq, s.Rp, s.Lq, s.Lp = (0, 0, 0, 1), (.15, -.25, -.3), (0, 0, 0, 1), (-.3, -.4, -.2); s.Lon = 1; s.Ron = 1; s.usa = True
    def P(s, a, v): C.c_uint64.from_address(a).value = v
    def g(s, a): return C.c_uint64.from_address(a).value
    def i32(s, a, v): C.c_int32.from_address(a).value = v
    def fl_(s, a, v): (F3 * len(v)).from_address(a)[:] = v
    def mano(s, q, rel, on): s.nh += 1; b = struct.pack("<IIQQ7fI", 0x31435150, s.nh, KEY, s.d.d_now(), *q, *rel, on); s.d.k_feed(b, 56, IP, PRT)
    def toca(s): s.rt += 1; b = struct.pack("<IIQQI4BBBHHH", 0x314d5150, s.rt, KEY, s.d.d_now(), 0x4000, *(128,) * 4, getattr(s, 'l2', 0), getattr(s, 'r2', 0), 1, 0, 0); s.d.k_feed(b + bytes(40 - len(b)), 40, IP, PRT)
    def imagen(s, n=1):      # n imagenes: la Quest manda, el juego pregunta por el arma, mueve su mando y hace su imagen
        for _ in range(n):
            s.d.h_advance(16683); s.usa and s.toca(); s.mano(s.Rq, s.Rp, s.Ron); s.Lon is not None and s.mano(s.Lq, s.Lp, 2 | s.Lon); s.pulso(); s.d.w_tick(); s.d.s_tick()
            r, o = s.pregunta(0x31); f = s.r(o, "40f"); s.a = f[32:35], f[36:40]; s.h = getattr(s, "h", 0); b = eje(0, 0, 1, s.yaw)
            rel = ma(rot(b, ue(s.a[0])), s.org); q = mul(b, uq(s.a[1])); s.fl_(s.mc + 0x1e0, rel); s.fl_(s.mc + 0x1ec, qr(q)); A = rq(*s.act[0]); wq = mul(A, q); wp = ma(rot(A, rel), s.act[1])
            s.fl_(s.mc + 0x190, wq); s.fl_(s.mc + 0x1a0, wp); s.fl_(s.b + OBJ + 0x6100, ma(rot(wq, s.grip), wp)); s.d.y_run(s.ch, .0167)
    par = property(lambda s: {s.mesh: "arma", s.root: "suelta", s.body: "cuerpo"}.get(s.g(s.hand + 0xf0), "?")); put = property(lambda s: s.d.y_out()[:6]); nota = lambda s: s.out[-2500:]
    def ch2_(s): o = s.ch + 0x20000; s.P(o + 0x810, o + 0x1000); return o
    def agarre(s, extra=(0, 0, 0)):      # sitio del mando izquierdo con el que la mano cae justo en el agarre del arma, mas un desvio en metros
        c = s.d.y_vals(); of = (c[4] / 100, c[5] / 100, -c[3] / 100); gr = (s.grip[1] / 100, s.grip[2] / 100, -s.grip[0] / 100); return me(ma(ma(s.Rp, rot(s.Rq, gr)), extra), rot(s.Lq, of))
    def debe(s):      # donde tiene que estar la mano suelta, calculado aparte
        b = eje(0, 0, 1, s.yaw); c = s.d.y_vals(); lp = ma(s.cab, s.Lp); q = mul(b, uq(s.Lq)); return ma(ma(rot(b, ue(lp)), s.org), rot(q, c[3:6])), mul(q, rq(*c[6:9]))
    cab = property(lambda s: me(s.a[0], s.Rp))
    def bien(s, cm=.6, gr=.6): p, q = s.debe(); u = s.put; return largo(me(p, u[:3])) < cm and ang(q, rq(*u[3:])) < gr
parte = sys.argv[2] if len(sys.argv) > 2 else "1234567"      # tres partes independientes, para poder pasarlas a la vez
class Cuerpo:      # la animacion del juego: las mismas cuentas de PlayerMaleAnimBP (52/48 cm, .1/.2, 4 por segundo)
    def __init__(s, m, pos=0x2a40, roto=False, esc=1., clav=25.):
        s.m = m; m.d.y_anim.argtypes = [U]; s.o = m.b + OBJ + 0x100000; s.a = a = s.o + pos; F = lambda o, *v: m.fl_(a + o, v); s.F = F; u = (0, 0, 0, 1)
        C.memset(s.o, 0, 0x10000); F(0x318, clav); F(0x2d0, 10, -10, -50); F(0x32c, 4); F(0x3a0, 52, 47 if roto else 48); F(0x3b0, 162, 125, 96, 0, 0, 104.9285); F(0x3d4, .1, .2, 0, 0, 48.6604, 0, 0, 28.479); F(0x498, 6, 0, -6); s.by(0x330, 1); s.by(0x331, 1)
        s.sh = (eje(1, 0, 0, 20), (8., -14., 3.), 1.); s.ch = [eje(0, 0, 1, 10), (2., 0., 128.), 1. * esc]; s.am = eje(0, 0, 1, -3), (1., 0., 2.), esc; s.cl = clav; s.on = False; s.bl = 0.; s.esc = 0; s.ver = []; m.d.y_anim(s.o)
        s.T(0x370, s.sh); s.T(0x1b0, s.am); s.T(0x210, s.ch)
    def by(s, o, v): C.c_uint8.from_address(s.a + o).value = v
    def f(s, o): return F3.from_address(s.a + o).value
    def T(s, o, t): s.F(o, *t[0], *t[1], 0, *[t[2]] * 3, 0)
    ap = staticmethod(lambda t, v: ma(rot(t[0], [t[2] * x for x in v]), t[1]))
    def paso(s, c2a, dt=.0167):      # una imagen: el juego guarda los mandos, pregunta la muneca y decide
        m = s.m; s.T(0x60, c2a); w = list(m.d.y_wrist(m.ch, 0)[:12]); q, p = w[:4], w[4:7]; aq = eje(0, 0, 1, s.cl); H = s.ap(s.ch, rot(aq, s.sh[1])); W = s.ap(s.am, s.ap(c2a, p)); k = s.sh[2] * s.ch[2]
        s.l = largo(me(W, H)) / k; G = rot(mul(s.am[0], c2a[0]), (0, 1, 0)); H2 = s.ap(s.ch, s.sh[1]); D = me(W, H2); s.dot = sum(x * y for x, y in zip(G, D)) / (largo(D) or 1); s.W, s.H = W, H
        if s.l > s.f(0x3a0) or s.dot < s.f(0x3d4): s.on = False
        elif s.l < s.f(0x3a4) and s.dot > s.f(0x3d8): s.on = True
        s.bl = min(1, max(0, s.bl + (4 * dt if s.on else -4 * dt))); s.by(0x332, s.on); s.F(0x334, s.bl); m.d.y_order(0 if s.bl >= 1 and not s.nada else 1, m.ch); return s
    nada = False
    def lejos(s, w): c = s.c2a; return s.paso(c)
    def poner(s, W, sinm=True):      # deja la mano de verdad en W (ejes del cuerpo): coloca los mandos para que salga asi
        m = s.m; g = m.d.y_acts(); c = (0, 0, 0, 1); m.d.y_gun()[:4] = c; p = list(m.d.y_wrist(m.ch, 0)[:12])[4:7]; A = rot(inv(s.am[0]), [x / s.am[2] for x in me(W, s.am[1])]); return (c, me(A, p), 1.)
if "4" in parte:
    def mundo(**k): s = Mundo(); s.imagen(40); return s, Cuerpo(s, **k)
    s, c = mundo(); d = s.d; d.y_anim(0)
    # la muneca tal como sale sin la animacion, para saber donde esta la mano de verdad
    u = (0, 0, 0, 1); P0 = list(d.y_wrist(s.ch, 0)[:12])[4:7]; d.y_anim(c.o)
    def c2a(W): A = rot(inv(c.am[0]), [x / c.am[2] for x in me(W, c.am[1])]); return (u, me(A, P0), 1.)
    H = c.ap(c.ch, rot(eje(0, 0, 1, c.cl), c.sh[1])); hacia = lambda v, n: ma(H, [n * c.sh[2] * c.ch[2] * x / largo(v) for x in v])
    [c.paso(c2a(hacia((1, 1, 0), 40))) for _ in range(20)]
    check("la animacion se reconoce y, dentro de la zona, la muneca no se cambia", d.y_v(20) == 1 and d.y_v(21) == 0 and c.on and c.bl == 1 and largo(me(c.W, hacia((1, 1, 0), 40))) < .01, (d.y_v(20), d.y_v(21), c.on, c.bl, s.nota()))
    check("  solo cambian la regla del lado y la vuelta; los 52 cm no", (c.f(0x3a0), c.f(0x3a4), c.f(0x3d4), c.f(0x3d8)) == (52, 1000, -2, -2))
    E = 0; M = 0; r = random.Random(3)
    for i in range(400):
        v = [r.uniform(-1, 1) for _ in range(3)]; n = r.uniform(5, 140); c.paso(c2a(hacia(v, n))); E += not (c.on and c.bl == 1 and s.par == "suelta"); M = max(M, abs(c.l - min(n, 51)), ang((*[x / largo(v) for x in v], 0), (*[x / largo(me(c.W, c.H)) for x in me(c.W, c.H)], 0)) / 10 if n > 6 else 0)
    check("400 sitios al azar, hasta 140 cm y a cualquier lado: el brazo nunca se esconde", E == 0, E); check("  apunta hacia la mano: hasta 51 cm llega justo, y mas lejos queda estirado", M < .05, M); check("  la mano sigue suelta y en su sitio", s.bien(1.) and s.par == "suelta")
    for i in range(300): c.ch[1] = (2. + 6 * math.sin(i / 9), 5 * math.sin(i / 7), 128 + 4 * math.sin(i / 5)); H = c.ap(c.ch, rot(eje(0, 0, 1, c.cl), c.sh[1])); w = d.y_v(24); c.T(0x210, (c.ch[0], (2. + 6 * math.sin((i - 1) / 9), 5 * math.sin((i - 1) / 7), 128 + 4 * math.sin((i - 1) / 5)), 1.)); c.paso(c2a(hacia((1, -1, .3), 80))); E += c.bl < .8
    check("con el cuerpo moviendose (el dato va una imagen por detras), el brazo no llega a esconderse", E == 0, (E, d.y_v(24)))
    c.ch[1] = (2., 0., 128.); c.T(0x210, c.ch); H = c.ap(c.ch, rot(eje(0, 0, 1, c.cl), c.sh[1]))
    s.Lp = s.agarre(); s.imagen(3); assert s.par == "arma"; P0 = list(d.y_acts()[4:7]); E = 0
    for i in range(200): v = [r.uniform(-1, 1) for _ in range(3)]; c.paso(c2a(hacia(v, r.uniform(5, 120)))); s.imagen(); E += s.par != "arma"
    check("agarrada, llevar la pistola lejos o a la izquierda ya no quita la mano del arma", E == 0, E)
    c.bl = .95; c.on = False; c.by(0x332, 0); n = d.y_v(23); d.y_order(1, s.ch); c.F(0x334, .95); d.y_order(1, s.ch); check("  si el brazo falla una imagen, la mano no se suelta", s.par == "arma" and d.y_v(23) > n, (s.par, d.y_v(23)))
    c.by(0x4bd, 1); d.y_order(1, s.ch); check("  en una cinematica que quita la mano, se le hace caso", s.par == "cuerpo", s.par); c.by(0x4bd, 0); s.imagen(3); c.nada = False
    d.y_order(0, s.ch); c.F(0x334, .3); d.y_order(1, s.ch); check("  y si el juego baja el brazo de verdad, tambien", s.par == "cuerpo", s.par)
    s.usa = False; s.imagen(1); s.d.h_ds and None if hasattr(s.d, "h_ds") else None; s.Lon = 0; s.imagen(60); c.paso(c2a(hacia((1, 1, 0), 40))); check("sin el mando izquierdo vuelven los valores del juego", [round(c.f(o), 4) for o in (0x3a0, 0x3a4, 0x3d4, 0x3d8)] == [52, 48, .1, .2], [c.f(o) for o in (0x3a0, 0x3a4, 0x3d4, 0x3d8)])
    for i in range(20): c.paso(c2a(hacia((1, 1, 0), 40)))
    c.paso(c2a(hacia((1, 1, 0), 60))); check("  y con ellos, el brazo se esconde como siempre", not c.on)
    for k, t in (({"roto": True}, "un valor de fabrica distinto"), ({"pos": 0x9400}, "fuera de donde se busca")):
        s, c = mundo(**k); d = s.d; v = [C.c_uint32.from_address(c.a + o).value for o in range(0x2d0, 0x4c8, 4)]; [d.y_wrist(s.ch, 0) for _ in range(5)]; check("animacion distinta (%s): no se toca nada" % t, d.y_v(20) == 0 and d.y_v(21) == 0 and v == [C.c_uint32.from_address(c.a + o).value for o in range(0x2d0, 0x4c8, 4)])
    s, c = mundo(esc=1.); d = s.d; d.y_wrist(s.ch, 0); c.o2 = c.o; C.memmove(c.o + 0x20000, c.o, 0x10000); d.y_anim(c.o + 0x20000); F3.from_address(c.a + 0x20000 + 0x3a4).value = 48; F3.from_address(c.a + 0x20000 + 0x3d4).value = .1; F3.from_address(c.a + 0x20000 + 0x3d8).value = .2; d.y_wrist(s.ch, 0); check("una animacion nueva (nivel nuevo) se encuentra otra vez", d.y_v(20) == 2, d.y_v(20))
    d.y_anim(0); d.y_wrist(s.ch, 0); check("sin animacion en la pregunta, nada se rompe", d.y_c(7) == 0, d.y_c(7))
if "5" in parte:      # el codo (fp-0.10). El juego gira el punto de fabrica con el giro del mando derecho; aqui se hace lo mismo aparte y se mira adonde acaba doblando
    s = Mundo(); d = s.d; s.imagen(40); c = Cuerpo(s); d.y_at.argtypes = [F3, F3]; d.y_at.restype = d.y_curve.restype = F3; d.y_curve.argtypes = [F3]
    check("arcotangente propia: menos de 0,01 grados", max(abs(d.y_at(math.sin(R(i / 7)) * m, math.cos(R(i / 7)) * m) - i / 7) for i in range(-1259, 1260) for m in (.01, 1, 300)) < .01)
    KY = [(-144.476135, 9.0846405, -.01524), (.0462189, 19.8550262, .1187066), (89.9914246, 47.1575317, .4368303), (175.1670837, 150., 0.)]
    def curva(x):
        if x <= -144.576141 or x >= KY[3][0]: return 150.
        if x < KY[0][0]: return 150. + (x + 144.576141) / (KY[0][0] + 144.576141) * (KY[0][1] - 150.)
        a, b = next((a, b) for a, b in zip(KY, KY[1:]) if x < b[0]); h = b[0] - a[0]; t = (x - a[0]) / h; return (2*t**3 - 3*t*t + 1) * a[1] + (t**3 - 2*t*t + t) * h * a[2] + (-2*t**3 + 3*t*t) * b[1] + (t**3 - t*t) * h * b[2]
    check("la curva del juego, de -180 a 180", max(abs(d.y_curve(i / 4) - curva(i / 4)) for i in range(-720, 721)) < .02)
    def dobla(q):      # angulo que le sale al juego para el codo izquierdo con este mando, visto desde el cuerpo
        r = mul(inv(c.ch[0]), q); z = rot(r, (1, 0, 0))[2]; k = z * z; return curva(qr(r)[2]) * (1 - k) + (5 - 5 * z) * k
    giro = lambda v, g: rot(eje(1, 0, 0, g), v); H = rq(0, 25, -25); N = (10, -10, -50); hq = lambda: (F3 * 4).from_address(s.hand + 0x190); polo = lambda: [c.f(0x2d0 + 4 * i) for i in range(3)]
    def pone(der, izq, n=1, dt=16683):      # der, izq: giros de los mandos vistos desde el cuerpo
        for _ in range(n): d.h_advance(dt); ca = mul(inv(c.am[0]), der); hq()[:] = mul(mul(inv(der), izq), H); c.paso((ca, (10., 20., 0.), 1.))
        return giro(polo(), -dobla(der))      # adonde dobla el codo de verdad
    [d.y_acts().__setitem__(i, v) for i, v in enumerate((0, 0, 0, 1, 0, 0, 0, 1))]; [d.y_gun().__setitem__(i, v) for i, v in enumerate((0, 0, 0, 1))]; s.fl_(s.b + OBJ + 0x6100, (0., 0., 0.)); r = random.Random(8); E = 0; casos = 0
    for i in range(200):
        der, izq = rq(r.uniform(-50, 50), r.uniform(-90, 90), r.uniform(-120, 120)), rq(r.uniform(-50, 50), r.uniform(-90, 90), r.uniform(-140, 170)); v = pone(der, izq, 30, 100000); E = max(E, largo(me(v, giro(N, -dobla(izq)))))
    check("200 posturas al azar: el codo izquierdo dobla segun el mando izquierdo, no el derecho", E < .1 and d.y_v(25) >= 6000, (E, d.y_v(25)))
    a = pone(rq(0, 0, 0), rq(0, 0, 0), 30, 100000); b = pone(rq(0, 0, 0), rq(0, 0, 90), 30, 100000); check("  girar la muneca izquierda levanta el codo", b[2] - a[2] > 5 and b[1] < a[1] - 10, (a, b))
    E = 0; z = rq(0, 0, 40); f0 = pone(z, z, 30, 100000)
    for i in range(120): E = max(E, largo(me(pone(rq(0, 0, 100 * math.sin(i / 6)), z), f0)))
    check("  mover deprisa la derecha no mueve el codo izquierdo", E < .1, E)
    E = 0; ant = pone(z, rq(0, 0, 170), 30, 100000)
    for i in range(60): v = pone(z, rq(0, 0, 170 + i)); E = max(E, largo(me(v, ant))); ant = v
    check("  dar la vuelta a la muneca no da un tiron", E < 45, E)
    check("la animacion se sigue reconociendo con el punto cambiado", d.y_v(20) == 1 and polo()[1:] != [-10, -50], d.y_v(20))
    z, w = rq(0, 0, 0), rq(0, 0, 80); ant = pone(z, w, 30, 100000); s.Lp = s.agarre(); s.imagen(3); E = 0; ok = s.par == "arma"
    for i in range(60): v = pone(z, w); E = max(E, largo(me(v, ant))); ant = v
    check("al agarrar el arma, el codo pasa sin salto a lo que diga el juego", ok and E < 14 and polo() == [10, -10, -50], (ok, E, polo()))
    s.Lp = (-.4, -.5, -.1); s.imagen(3); E = 0
    for i in range(60): v = pone(z, w); E = max(E, largo(me(v, ant))); ant = v
    check("  y al soltarla vuelve al suyo, tambien sin salto", E < 14 and largo(me(v, giro(N, -dobla(w)))) < .2, E)
    s.Ron = 0; s.imagen(3); pone(z, w, 60); check("con el DualShock, el punto queda exactamente como el de fabrica", polo() == [10, -10, -50], polo()); s.Ron = 1; s.imagen(40)
    nan = float("nan"); hq()[:] = (nan,) * 4; d.h_advance(16683); c.paso(((0, 0, 0, 1), (10., 20., 0.), 1.)); check("un dato imposible no llega al juego", all(x == x for x in polo()) and abs(polo()[1] ** 2 + polo()[2] ** 2 - 2600) < 3 and polo()[0] == 10, polo())
    d.h_summary(); check("queda en el resumen", "codo_propio=" in s.out and "codo_corregido_grados=" in s.out); check("ninguna llamada con datos raros", d.y_c(7) == 0, d.y_c(7))
if "1" in parte:
    s = Mundo(); d = s.d; s.imagen(40)
    check("el personaje se encuentra y su funcion de siempre corre en cada imagen, con su tiempo", d.y_v(0) == 1 and d.y_c(0) == 40 and abs(d.y_delta() - .0167) < 1e-6, (d.y_v(0), d.y_c(0), s.nota()))
    check("con el mando izquierdo lejos, la mano se suelta del arma", s.par == "suelta" and d.y_v(2) == 1, (s.par, s.nota()))
    check("  y esta donde el mando izquierdo", s.bien(), (s.debe(), s.put, qr(s.debe()[1]), s.nota()))
    E = 0
    for i in range(120):
        r = random.Random(i // 6); s.Lq = eje(*[x / 1.0 for x in ((1, 0, 0), (0, 1, 0), (0, 0, 1))[i // 6 % 3]], r.uniform(-80, 80)); s.Lp = (r.uniform(-.6, -.2), r.uniform(-.6, .1), r.uniform(-.4, .1)); s.imagen(); E += not s.bien(1.)
    check("la sigue al moverla y girarla", E == 0 and d.y_v(2) == 1, E)
    s.Rq = eje(0, 1, 0, 35); s.Rp = (.3, -.1, -.4); s.imagen(3); check("mover el arma no arrastra la mano suelta", s.bien(1.5) and s.par == "suelta", (s.debe(), s.put))
    s.q = eje(0, 1, 0, 60); s.imagen(5); check("girar la cabeza tampoco", s.bien(1.), (s.debe(), s.put)); s.q = (0, 0, 0, 1); s.Rq = (0, 0, 0, 1); s.Rp = (.15, -.25, -.3); s.Lq = (0, 0, 0, 1)
    s.imagen(60); s.Lp = s.agarre((0, .13, 0)); s.imagen(5); check("a 13 cm del agarre sigue suelta: la zona es pequena", s.par == "suelta" and d.y_v(4) == 0, s.par)
    a0 = s.a[1]; s.Lp = s.agarre((0, .08, 0)); s.imagen(2); check("a 8 cm agarra el arma", s.par == "arma" and d.y_v(4) == 1, s.par); check("  y el arma no da ningun salto al agarrar", ang(a0, s.a[1]) < .1, ang(a0, s.a[1]))
    s.Lp = s.agarre((0, .12, 0)); s.imagen(3); g = ang(a0, s.a[1]); v = rot(s.a[1], (0, 0, -1)); check("con las dos manos, la izquierda dirige: subirla levanta el arma", s.par == "arma" and 4 < g < 12 and v[1] > .05, (g, v))
    s.Lp = s.agarre((0, .14, 0)); s.imagen(3); check("entre 10 y 15 cm no se suelta sola", s.par == "arma")
    s.Lp = s.agarre((0, .17, 0)); s.imagen(1); g1 = ang(a0, s.a[1]); s.imagen(20); check("a mas de 15 cm se suelta, y el arma vuelve poco a poco a la mano derecha", s.par == "suelta" and g1 > 3 and ang(a0, s.a[1]) < .05 and d.y_v(5) == 1, (s.par, g1, ang(a0, s.a[1])))
    n = d.y_v(4); sal = 0; r = random.Random(4)
    for i in range(200): s.Lp = s.agarre((0, .125 + r.uniform(-.015, .015), 0)); s.imagen(); sal += s.par != "suelta"
    check("temblando en el borde no agarra y suelta sin parar", sal == 0 and d.y_v(4) == n)
    s.Lp = s.agarre(); s.imagen(2); s.Lon = 0; s.imagen(20); a = s.par; s.imagen(30); check("si la Quest pierde de vista el mando izquierdo un momento, sigue agarrada; y despues tambien", a == s.par == "arma")
    s.Lon = 1; s.Lp = (-.4, -.5, -.1); s.imagen(5); a = s.par; s.Lon = 0; s.imagen(10); b = s.par; s.imagen(40); check("suelta y sin verse: aguanta medio segundo y vuelve al arma, como siempre", (a, b, s.par) == ("suelta", "suelta", "arma"), (a, b, s.par))
    s.Lon = 1; s.imagen(5); s.Ron = 0; s.imagen(3); check("sin el mando derecho: todo como con el DualShock", s.par == "arma"); s.Ron = 1; s.imagen(5); check("  y vuelve", s.par == "suelta")
    s.i32(s.ch + 0xba0, 0); s.imagen(5); a = s.par, s.bien(1.); s.Ron = 0; s.imagen(3); check("sin arma: la mano sigue suelta, y al dejarla va al cuerpo", a == ("suelta", True) and s.par == "cuerpo", (a, s.par)); s.i32(s.ch + 0xba0, 1); s.Ron = 1
    s.grip = (12., -5., 0.); s.P(s.hand + 0xf0, s.mesh); s.P(s.hand + 0x158, 0x55); s.imagen(60); s.Lp = s.agarre((0, .02, 0)); s.imagen(3); check("otra arma, con el agarre en otro sitio: agarra alli", s.par == "arma", (s.par, s.nota())); s.Lp = (-.4, -.5, -.1); s.imagen(3)
    s.yaw = -120.; s.org = (300., 40., 0.); s.imagen(14); check("si el juego recentra la vista, la mano vuelve a su sitio en seguida", s.bien(1.), (s.debe(), s.put))
    s.act = (0, -100., 0), (9000., 4000., -300.); s.imagen(3); check("andar y girar con el joystick no la mueve de su sitio", s.bien(1.))
    v = s.g(s.ch); n = d.y_c(0); s.ch2 = s.ch; s.P(s.pc + 0x3b0, 0); s.imagen(40); check("sin personaje (carga, muerte): no se toca nada y la mano se recoge", d.y_v(0) == 0 and s.par == "arma"); s.P(s.ch, s.b + 0x44c7590); s.P(s.pc + 0x3b0, s.ch); s.imagen(40); check("personaje nuevo: se encuentra otra vez", d.y_v(0) == 1 and s.par == "suelta" and s.g(s.ch) == v)
    s.fl |= 1; [s.imagen() for _ in range(80)]; check("al salir de la VR la mano queda como la tenia el juego", d.v_faking() == 0 and s.par == "arma", (d.v_faking(), s.par)); check("ninguna llamada con datos raros", d.y_c(7) == 0, d.y_c(7))
    s.seg(8); check("el seguro propio: en marcha mientras hay VR y bien al acabar", chr(d.y_got()) == "B")
if "2" in parte:
    s = Mundo(); s.imagen(40); check("  en plena VR la marca es C", chr(s.d.y_got()) == "C")
    for m in "CF": s = Mundo(mark=ord(m)); s.imagen(40); check("si la vez anterior se corto con esto (%s), esta vez no se usa" % m, s.d.y_v(0) == 0 and s.par == "arma" and chr(s.d.y_got()) == "F" and s.g(s.ch) == s.b + 0x44c7590 and s.a[1] == (0, 0, 0, 1), s.nota())
    s = Mundo(nosave=1); s.imagen(40); check("si no se puede escribir la marca, no se usa", s.d.y_v(0) == 0)
    for b in (1, 4, 8, 99): s = Mundo(bad=b); s.imagen(40); check("programa distinto (%d): no se toca nada" % b, s.d.y_v(0) == 0 and s.d.y_c(3) == 0 and s.g(s.ch) == s.b + 0x44c7590 and "MANO IZQ no se usa" in s.out, s.nota())
if "3" in parte:
    s = Mundo(cfg=b"0"); s.imagen(40); check("manoizq=0 la apaga", s.d.y_v(0) == 0 and s.par == "arma")
    s = Mundo(cfg=b"1,5,8,-20,0,0,10,20,30"); s.imagen(40); check("los ajustes se leen", s.d.y_vals()[:9] == [1, 5, 8, -20, 0, 0, 10, 20, 30] and s.bien(1.), s.d.y_vals()[:9]); s.Lp = s.agarre((0, .07, 0)); s.imagen(2); a = s.par; s.Lp = s.agarre((0, .04, 0)); s.imagen(2); check("  y cambian la zona", (a, s.par) == ("suelta", "arma"), (a, s.par))
    s = Mundo(cfg=b"1,99,2,x"); check("ajustes sin sentido: los de siempre", s.d.y_vals()[:4] == [1, 10, 15, -10], s.d.y_vals()[:4])
    s = Mundo(); s.Lon = None; s.imagen(40); check("con la app anterior (sin mano izquierda): como hasta ahora", s.par == "arma" and s.d.y_v(2) == 0)
    s = Mundo(); d = s.d; d.y_fights(2); s.imagen(400); check("el juego ordena agarrar en cada imagen (como en FP_04): la orden no tiene efecto y la mano sigue suelta y en su sitio", s.par == "suelta" and s.bien() and d.y_v(6) > 360 and d.y_v(8) <= 1 and d.y_v(2) == 1 and d.y_v(10) == 9, [d.y_v(i) for i in range(11)])
    s.Lp = s.agarre(); s.imagen(3); check("  y al acercarla agarra", s.par == "arma"); s.Lp = (-.4, -.5, -.1); s.imagen(3); check("  y se vuelve a soltar", s.par == "suelta" and d.y_v(2) == 2)
    d.y_fights(3); s.imagen(50); check("  lo mismo si ordena soltarla al cuerpo", s.par == "suelta" and s.bien()); d.y_fights(0); s.Ron = 0; s.imagen(3); d.y_order(1, s.ch); a = s.par; d.y_order(0, s.ch); check("con el DualShock, las ordenes del juego funcionan como siempre", (a, s.par) == ("cuerpo", "arma"), (a, s.par)); check("  y no se estropea su pila", d.y_c(7) == 0, d.y_c(7))
    s = Mundo(); d = s.d; d.y_fights(1); s.imagen(700); check("si la recoge por otro camino, se recoloca siempre, sin rendirse", s.par == "suelta" and s.bien() and d.y_v(8) > 640 and d.y_v(2) == 1, [d.y_v(i) for i in range(11)])
    s = Mundo(bad=50); d = s.d; s.imagen(40); check("si las ordenes no son como se esperaba, no se tocan y lo demas funciona", d.y_v(10) == 4 and s.par == "suelta" and s.bien() and d.y_ask(s.ch) == 1)
    s = Mundo(); d = s.d; [d.y_arms().__setitem__(i, v) for i, v in enumerate((10., 20., 30., 13., 20., 34., 0., 0., 0., 0., 0., 30.))]; s.imagen(40); check("suelta: a la pregunta del juego se contesta que no, y el brazo la sigue", s.par == "suelta" and d.y_ask(s.ch) == 0 and d.y_v(12) == 1)
    check("  otro personaje: su respuesta de siempre", d.y_ask(s.ch2_()) == 1);
    E = 0; pon = lambda a, v: [a.__setitem__(i, x) for i, x in enumerate(v)]
    for i in range(200):      # el arma y la mano en cualquier sitio y giro, y el arma de cualquier tamano
        r = random.Random(i); al = lambda: rq(r.uniform(-85, 85), r.uniform(-179, 179), r.uniform(-179, 179)); aq, ap, k = al(), [r.uniform(-3000, 3000) for _ in "xyz"], r.uniform(.5, 2); gq, gp = al(), [r.uniform(-60, 60) for _ in "xyz"]
        pon(d.y_acts(), (*gq, *gp, k)); pon(d.y_gun(), mul(aq, gq)); s.fl_(s.b + OBJ + 0x6100, ma(rot(aq, [k * x for x in gp]), ap)); hq, hp = al(), ma(ap, [r.uniform(-150, 150) for _ in "xyz"])
        s.fl_(s.hand + 0x190, hq); s.fl_(s.hand + 0x1a0, hp); w = d.y_wrist(s.ch, 0)[:12]; E = max(E, largo(me(ma(rot(aq, [k * x for x in w[4:7]]), ap), hp)), ang(mul(aq, w[:4]), hq) / 2, *[abs(x - 1) for x in w[8:11]])
    check("  se le da la muneca de la mano, no la del arma: menos de 2 mm y 0,1 grados en 200 casos", E < .2 and d.y_v(15) == 200, (E, d.y_v(15)))
    s.fl_(s.hand + 0x190, mul(aq, gq)); s.fl_(s.hand + 0x1a0, ma(rot(aq, [k * x for x in gp]), ap)); w = d.y_wrist(s.ch, 0)[:12]; check("  con la mano justo en el agarre, sale lo mismo que da el juego: sin salto al agarrar", largo(me(w[4:7], gp)) < .02 and ang(w[:4], gq) < .1, w)
    a = d.y_wrist(s.ch, 1)[0]; check("  el giro de la muneca se calcula como en el arma, y la mano sigue suelta", a == 1 and s.par == "suelta" and s.g(s.hand + 0x158) == 0 and d.y_v(16) == 1, (a, s.par))
    pon(d.y_acts(), (0, 0, 0, 1, 0, 0, 0, 1)); pon(d.y_gun(), (0, 0, 0, 1)); s.imagen(3)
    s.Lp = s.agarre(); s.imagen(3); n = d.y_v(15), d.y_v(16); d.y_wrist(s.ch, 0); a = d.y_wrist(s.ch, 1)[0]; check("  agarrada: lo que diga el juego", (d.y_v(15), d.y_v(16)) == n and a == 1 and s.par == "arma" and d.y_ask(s.ch) == 0 and d.y_v(12) == 1); s.Ron = 0; s.imagen(3); d.y_order(1, s.ch); a = d.y_wrist(s.ch, 1)[0]; check("  con el DualShock tambien: suelta es suelta", a == 2 and d.y_ask(s.ch) == 1 and d.y_v(12) == 1)
    s.Ron = 1; s.Lp = (-.4, -.5, -.1); s.imagen(200); d.h_summary(); check("el registro mide la separacion del brazo, y no escribe desde el juego", "brazo, con la mano suelta:" in s.out and "distancia_y_largos_cm 5.00,30.00,41.53" in s.out and d.y_v(14) == 0, s.out[-1500:]); check("  sin datos raros", d.y_c(7) == 0, d.y_c(7))
    s = Mundo(cfg=b"1,10,15,-10,-3,1,0,25,-25,0"); d = s.d; s.imagen(40); check("brazo=0: como en la 0.5", s.par == "suelta" and s.bien() and d.y_ask(s.ch) == 1 and d.y_wrist(s.ch, 1)[0] == 2 and d.y_wrist(s.ch, 0)[4] == 0 and d.y_v(12) == d.y_v(15) == d.y_v(16) == 0)
    check("  y el limite del hombro tambien", abs(d.y_dist(s.ch, 80, 60, 0) - 80) < .01)
    s = Mundo(); d = s.d; s.imagen(40); q = lambda v, k=0: round(d.y_dist(s.ch, v, 60, k), 2); check("mano suelta y arma lejos del hombro: no pasa del limite, y el brazo se queda", (q(40), q(53), q(61), q(200), q(200, 1)) == (40, 53, 54, 54, 60) and d.y_v(18) == 2, (q(40), q(53), q(61)))
    s.Lp = s.agarre(); s.imagen(3); check("  agarrando, igual", s.par == "arma" and q(80) == 54); s.Ron = 0; s.imagen(3); check("  con el DualShock, lo que diga el juego", q(80) == 80); s.Ron = 1; s.Lp = (-.4, -.5, -.1); s.imagen(5); check("  un limite sin sentido no se usa", d.y_dist(s.ch, 80, 0, 0) == 80 and round(d.y_dist(s.ch2_(), 80, 60, 0)) == 80)
    s.Lon = 0; s.imagen(60); check("  si la Quest deja de ver el mando izquierdo, lo que diga el juego", q(80) == 80 and d.y_c(7) == 0, (q(80), d.y_c(7)))
    s = Mundo(); d = s.d; s.imagen(60); s.l2 = 255; s.imagen(5); check("gatillo apretado lejos del arma: la mano sigue suelta", s.par == "suelta" and d.y_v(19) == 0)
    s.l2 = 0; s.Lp = s.agarre(); s.imagen(3); s.l2 = 255; s.imagen(3); a0 = s.a[1]; paso = 0; ant = a0
    for i in range(60): s.Lp = s.agarre((0, .006 * i, -.004 * i)); s.imagen(); paso = max(paso, ang(ant, s.a[1])); ant = s.a[1]
    check("con el gatillo apretado, alejar la mano 40 cm no la suelta, y el arma la sigue sin saltos", s.par == "arma" and d.y_v(19) == 1 and paso < 3 and ang(a0, s.a[1]) > 10, (s.par, paso, ang(a0, s.a[1])))
    for lp in ((-.5, -.3, .3), (.5, .2, .1), (.15, -.25, -.3), (-.3, -.6, 0)): s.Lp = lp; ant = s.a[1]; s.imagen(20)
    check("  ni ponerla detras o al otro lado: el arma se queda como estaba", s.par == "arma" and all(abs(x) <= 1 for x in s.a[1]))
    s.Lp = s.agarre((0, .1, 0)); ant = s.a[1]; paso = 0
    for i in range(40): s.imagen(); paso = max(paso, ang(ant, s.a[1])); ant = s.a[1]
    check("  y al volver, el arma vuelve poco a poco", s.par == "arma" and paso < 20 and rot(s.a[1], (0, 0, -1))[1] > .1, (paso, rot(s.a[1], (0, 0, -1))))
    s.Lon = 0; s.imagen(60); s.Lon = 1; s.Lp = s.agarre((0, .25, 0)); s.imagen(5); check("  si la Quest pierde el mando un momento, sigue sujeta", s.par == "arma" and d.y_v(19) == 1, (s.par, d.y_v(19)))
    s.l2 = 90; s.imagen(3); a = s.par; s.l2 = 30; s.imagen(3); check("al soltar el gatillo lejos, la mano se suelta", (a, s.par) == ("arma", "suelta"), (a, s.par))
    s.Lp = s.agarre((0, .12, 0)); s.imagen(3); a = s.par; s.l2 = 255; s.imagen(3); check("a 12 cm no agarra sola, pero con el gatillo si", (a, s.par) == ("suelta", "arma"), (a, s.par)); s.Lp = s.agarre(); s.imagen(3); s.l2 = 0; s.imagen(3); check("  y al soltarlo cerca del arma sigue agarrada", s.par == "arma")
    s.l2 = 255; s.imagen(3); s.Lp = (-.4, -.5, -.1); s.imagen(3); s.usa = False; s.imagen(40); check("si la app deja de mandar botones, no se queda sujeta", s.par != "arma" and d.y_c(7) == 0, (s.par, d.y_c(7)))
    s = Mundo(); d = s.d; s.imagen(40); s.i32(s.ch + 0xba0, 0); s.imagen(3); d.y_wrist(s.ch, 0); d.y_wrist(s.ch, 1); check("sin arma no se toca nada del brazo", s.par == "suelta" and d.y_v(15) == d.y_v(16) == 0)
    s.d.h_summary(); check("queda en el resumen", "MANO IZQ: puesta=" in s.out and "ordenes_puestas=" in s.out)
if "6" in parte:      # la derecha en la capsula (fp-0.11)
    def capsula(**k):      # un personaje con mano derecha y con la raiz de la pistola
        s = Mundo(**k); d = s.d; o = s.b + OBJ; d.y_rout.restype = C.POINTER(F3); d.y_rwr.restype = C.POINTER(F3); d.y_rorder.argtypes = [C.c_int, U]; s.rh, s.gr, s.sop, s.gr2 = o + 0x24000, o + 0x25000, o + 0x26000, o + 0x27000
        s.P(s.ch + 0x818, s.rh); s.P(s.gun + 0x168, s.gr); s.P(s.gr + 0xf0, s.mc); s.P(s.rh + 0xf0, s.mesh); s.P(s.rh, s.mvt); s.P(s.mesh, s.mvt); return s
    v = lambda s, i: s.d.y_r_(i); don = lambda s: {s.mesh: "arma", s.mc: "mando", s.body: "cuerpo"}.get(s.g(s.rh + 0xf0), "?"); by = lambda s, x: setattr(C.c_uint8.from_address(s.ch + 0xa71), "value", x)
    GQ, GP, HQ, HP = rq(20, 140, -35), (300., -120., 95.), rq(-10, 60, 15), None; REL = (4., -1.5, -6.); HP = ma(rot(GQ, REL), GP)
    def cuelga(s): s.P(s.gr + 0xf0, s.sop); s.fl_(s.gr + 0x190, (*GQ, *GP)); s.fl_(s.b + OBJ + 0x6200, (*mul(GQ, HQ), *HP)); by(s, 1); s.d.y_rorder(1, s.ch)
    s = capsula(); d = s.d; s.imagen(60); n = [v(s, i) for i in (0, 1, 2, 3)]; check("jugando normal, la derecha no se toca", n == [0, 0, 0, 0] and don(s) == "arma" and s.par != "?", (n, don(s))); check("  y la izquierda agarra como siempre", v(s, 11) == 1)
    s.Lp = s.agarre(); s.imagen(5); a = s.par; cuelga(s); s.imagen(5); check("al colgarse la pistola se espera un momento", (a, don(s)) == ("arma", "cuerpo"), (a, don(s)))
    s.imagen(20); u = list(d.y_rout()[:6]); check("despues, la derecha queda sujeta al mando derecho", don(s) == "mando" and v(s, 3) == 1 and v(s, 10) == 1, (don(s), s.nota()))
    W = d.y_rwr(); vis = lambda s, w: ang(mul(HQ, (0., 1., 0., 0.)), mul(rq(*s.d.y_rout()[3:6]), w)); check("  la muneca queda como con esa pistola, aunque la animacion suelta venga del reves (FP_14)", largo(me(u[:3], REL)) < .01 and vis(s, (0., 0., 1., 0.)) < .05 and ang(HQ, rq(*u[3:])) > 179, (u, REL, vis(s, (0., 0., 1., 0.))))
    W[1], W[2] = 1., 0.; s.imagen(2); a = vis(s, (0., 1., 0., 0.)); W[1], W[2] = float("nan"), 0.; s.imagen(2); b = vis(s, (0., 0., 1., 0.)); W[1], W[2] = 0., 1.; s.imagen(2); check("  si la animacion viene del derecho no se gira; si no se puede medir, si", a < .05 and b < .05 and vis(s, (0., 0., 1., 0.)) < .05, (a, b)); d.h_summary(); check("  y queda anotado", "animacion del reves" in s.out and "animacion del derecho" in s.out)
    check("  y la izquierda no puede agarrar una pistola que cuelga", s.par == "suelta" and v(s, 11) == 0 and v(s, 12) == 1, (s.par, v(s, 11), v(s, 12)))
    s.l2 = 255; s.imagen(5); check("  ni con el gatillo", s.par == "suelta"); s.l2 = 0
    n = v(s, 6); [(s.d.y_rorder(1, s.ch), s.imagen()) for _ in range(300)]; check("el juego ordena soltarla en cada imagen: sigue en el mando", don(s) == "mando" and v(s, 6) == n + 300 and v(s, 7) == 0, (don(s), v(s, 6), v(s, 7)))
    s.P(s.gr + 0xf0, 0); by(s, 0); d.y_rorder(0, s.ch); s.imagen(40); check("se abre la capsula y la pistola viene volando: la mano la espera en el mando", don(s) == "mando", (don(s), s.nota()))
    s.P(s.gr + 0xf0, s.mc); s.imagen(1); check("al llegar, la mano tiene la pistola", don(s) == "arma" and v(s, 9) == 0 and v(s, 5) == 1 and v(s, 10) == 0, (don(s), v(s, 5))); s.Lp = s.agarre(); s.imagen(5); check("  y la izquierda la puede agarrar otra vez", s.par == "arma" and v(s, 11) == 1, (s.par, v(s, 11)))
    d.y_rorder(1, s.ch); a = don(s); d.y_rorder(0, s.ch); check("  las ordenes del juego vuelven a valer", (a, don(s)) == ("cuerpo", "arma"), (a, don(s)))
    cuelga(s); s.imagen(30); check("en otra capsula funciona otra vez", don(s) == "mando" and v(s, 3) == 2, v(s, 3)); s.Ron = 0; s.imagen(80); check("sin el mando derecho (se juega con el DualShock), queda como la tenia el juego", don(s) == "cuerpo", (don(s), s.nota()))
    s.Ron = 1; s.imagen(40); check("  y al volver el mando, tras un corte (FP_14), se suelta otra vez", don(s) == "mando" and v(s, 3) == 3 and v(s, 8) == 0, (don(s), v(s, 3)))
    s = capsula(); d = s.d; s.imagen(40); cuelga(s); s.imagen(30); s.P(s.gr + 0xf0, 0); by(s, 0); s.imagen(150); a = don(s); s.imagen(60); check("si la pistola no llega en 3 segundos, se devuelve al juego", (a, don(s)) == ("mando", "arma"), (a, don(s)))
    s = capsula(); d = s.d; s.imagen(40); cuelga(s); s.imagen(30); s.P(s.rh + 0xf0, s.body); s.imagen(1); check("si algo se la lleva, vuelve al mando", don(s) == "mando" and v(s, 7) == 1)
    s.fl |= 1; s.imagen(80); check("al salir de la VR queda como la tenia el juego", don(s) == "cuerpo", don(s))
    s = capsula(); d = s.d; s.imagen(40); d.y_rfail(1); cuelga(s); s.imagen(200); check("si el juego no la pone en la pistola, no se toca y no se insiste", don(s) == "cuerpo" and v(s, 8) == 1 and v(s, 2) == 0, (don(s), v(s, 8)))
    for t, f in (("la raiz del arma con numeros raros", lambda s: s.fl_(s.gr + 0x190, (float("nan"),) * 7)), ("la mano a mas de 60 cm del arma", lambda s: s.fl_(s.b + OBJ + 0x6210, (900., 0., 0.)))):
        s = capsula(); s.imagen(40); cuelga(s); f(s); s.imagen(60); check("%s: no se usa" % t, don(s) == "cuerpo" and v(s, 8) == 1 and s.d.y_c(7) == 0, (don(s), v(s, 8)))
    s = capsula(); s.imagen(40); by(s, 1); s.imagen(60); a = don(s); by(s, 0); s.P(s.gr + 0xf0, s.sop); s.imagen(60); b = don(s); by(s, 1); s.P(s.gr + 0xf0, s.body); s.imagen(60); check("solo con las dos senales: sin armas en la mano, colgada sin la senal, o en el cuerpo, no", (a, b, don(s), v(s, 3)) == ("arma", "arma", "arma", 0), (a, b, don(s), v(s, 3)))
    s = capsula(cfg=b"1,10,15,-10,-3,1,0,25,-25,1,0"); s.imagen(40); cuelga(s); s.imagen(60); check("se puede apagar por separado", don(s) == "cuerpo" and v(s, 3) == 0)
    s = capsula(); d = s.d; s.imagen(40); cuelga(s); s.imagen(30); c2 = s.b + OBJ + 0x30000; C.memmove(c2, s.ch, 0x1000); s.P(c2, s.g(s.b + OBJ + 0x4000)); d.y_run(c2, .0167); check("personaje nuevo a mitad de la capsula: se empieza de cero", v(s, 9) == 0 and d.y_c(7) == 0, (v(s, 9), d.y_c(7)))
    d.h_summary(); check("queda en el resumen", "derecha_suelta=1" in s.out and "derecha_fallos=0" in s.out); check("ninguna llamada con datos raros", d.y_c(7) == 0, d.y_c(7))
if "7" in parte:      # el registro del gatillo derecho y del rayo (fp-0.12)
    s = Mundo(); d = s.d; s.P(s.ch + 0x818, s.b + OBJ + 0x24000); s.imagen(40); cu = lambda t: s.out.count(t); s.i32(s.gun + 0x5a8, 1); s.imagen(3); d.h_summary(); check("el rayo encendido queda anotado", cu("menu: cambia el rayo; rayo,veces_quest,veces_dualshock 1.00,0.00,0.00") == 1, s.nota())
    s.r2 = 255; s.imagen(30); s.r2 = 90; s.imagen(5); d.h_summary(); check("apretar R2 en la Quest: una sola linea", cu("menu: R2 en la Quest;") == 1 and "dualshock 1.00,1.00,0.00" in s.out, s.nota()); s.r2 = 0; s.imagen(3); s.r2 = 200; s.imagen(3); s.i32(s.gun + 0x5a8, 0); s.imagen(3); d.h_summary(); check("  la segunda, otra; y el rayo apagado", cu("menu: R2 en la Quest;") == 2 and "dualshock 0.00,2.00,0.00" in s.out, s.nota())
    t = Mundo(); t.P(t.hand + 0xf0, t.body); t.P(t.hand + 0x158, 0x99); t.fl_(t.hand + 0x190, (0., 0., 0., 1., 20., -30., 10.)); t.imagen(40); a = list(t.d.y_wrist(t.ch, 0)[:12]); b = t.d.y_v(15); check("si empieza con la mano en el cuerpo (FP_13), el brazo la sigue desde el principio", t.par == "suelta" and t.bien() and b > 0 and largo(me(a[4:7], list(t.d.y_acts()[4:7]))) > 1, (t.par, b, a, t.nota()))
    n = t.d.y_v(16); t.d.y_wrist(t.ch, 1); check("  tambien el giro de la muneca", t.d.y_v(16) == n + 1); t.Lp = t.agarre(); t.imagen(5); check("  y agarra en el sitio bueno", t.par == "arma" and t.d.y_c(7) == 0, (t.par, t.d.y_c(7)))
    for i in range(200): s.i32(s.gun + 0x5a8, i % 2 + 1); s.imagen()
    d.h_summary(); check("como mucho 80 lineas", cu("menu: ") <= 80, cu("menu: ")); check("no se cambia nada del arma", C.c_int32.from_address(s.gun + 0x5a8).value == 2 and d.y_c(7) == 0)
print("TODO CORRECTO:", fp_juego.ok)
