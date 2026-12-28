# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.41: malla al acercarse al borde (area.h). Uso: python test_area.py sp.dll [carpeta para los dibujos]
import ctypes as C, math, sys, numpy as np
d = C.CDLL(sys.argv[1]); ok = 0; d.w_size.argtypes = d.w_center.argtypes = [C.c_float] * 2; d.w_step.argtypes = [C.c_void_p, C.c_int, C.c_int, C.c_float, C.c_void_p]
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, t); sys.exit(1)
    ok += 1; print("bien ", n)
def st(head, r=None, l=None, on=1, sec=1.0, w=None):
    p = (C.c_float * 9)(*head, *(r or (0, 0, 0)), *(l or (0, 0, 0))); o = (C.c_float * 55)(); n = 0
    for _ in range(max(1, int(sec * 72))): n = d.w_step(p, (1 if w is None else w) | (2 if r else 0) | (4 if l else 0), on, 1 / 72, o)
    assert n <= 5; return [dict(q=o[i*11:i*11+4], p=o[i*11+4:i*11+7], w=o[i*11+7], h=o[i*11+8], lvl=int(o[i*11+9]), ring=bool(o[i*11+10])) for i in range(n)]
def nor(q): x, y, z, w = q; return (2*(x*z+w*y), 2*(y*z-w*x), 1-2*(x*x+y*y))
cer = lambda a, b, e=1e-3: all(abs(x - y) < e for x, y in zip(a, b))
def sala(a=3, b=2): d.w_new(); d.w_size(a, b)
sala(); check("habitacion: en el centro no se ve nada", st((0, 1.6, 0)) == [])
check("a 60 cm de la pared, tampoco", st((.9, 1.6, 0)) == [])
a = st((1.2, 1.6, .3)); check("a 30 cm: solo esa pared, a media fuerza y mirando hacia dentro", len(a) == 1 and 1 <= a[0]["lvl"] <= 3 and cer(a[0]["p"], (1.5, 1.25, .25)) and cer(nor(a[0]["q"]), (-1, 0, 0)), a)
a = st((1.45, 1.6, 0)); check("pegado: entera", a[0]["lvl"] == 4, a)
a = st((1.8, 1.6, 0)); check("fuera del area: sigue entera y se ve tambien desde fuera", a[0]["lvl"] == 4 and cer(nor(a[0]["q"]), (1, 0, 0)), a)
sala(); a = st((-1.3, 1.6, -.8)); check("en una esquina: dos paredes", len(a) == 2 and {tuple(round(x) for x in nor(k["q"])) for k in a} == {(1, 0, 0), (0, 0, 1)}, a)
sala(); a = st((.9, 1.6, 0), r=(1.4, 1.3, .1)); check("la mano se acerca: avisa antes que la cabeza", len(a) == 1, a)
sala(); check("mando dejado en una mesa, lejos: no avisa", st((0, 1.6, 0), r=(1.45, .8, 0)) == [])
sala(); a = st((1.4, 1.6, 0), sec=.03); b = st((1.4, 1.6, 0), sec=.5); check("aparece poco a poco", (not a or a[0]["lvl"] < b[0]["lvl"]) and b[0]["lvl"] >= 3, (a, b)); check("y al alejarse se va", st((0, 1.6, 0)) == [])
sala(); check("apagada en el menu: nada", st((1.45, 1.6, 0), on=0) == []); check("sin seguimiento de la cabeza: nada", st((1.45, 1.6, 0), w=0) == []); check("un sitio que no es un numero: nada", st((float("nan"), 1.6, 0)) == [])
P = [st((1.3, 1.6, z / 100), sec=.02)[0]["p"][2] for z in range(-60, 61)] if st((1.3, 1.6, -.6)) else []; check("al andar junto a la pared las lineas no se deslizan: pasos de 25 cm justos", all(abs(x / .25 - round(x / .25)) < 1e-4 for x in P) and len(set(P)) > 3, P[:5])
for nom, s in (("sin rectangulo", (0, 0)), ("rectangulo pequeno de estar sentado", (1.2, 1.2)), ("medida absurda", (500, 500))):
    d.w_new(); d.w_size(*s); d.w_center(.5, -.4); check(f"{nom}: circulo; en el centro nada", st((.5, 1.2, -.4)) == [])
    check(f"{nom}: inclinarse 40 cm no avisa", st((.5, 1.2, -.8)) == []); a = st((.5, 1.2, -1.2)); check(f"{nom}: a 80 cm salen malla y circulo en el suelo", len(a) == 2 and not a[0]["ring"] and a[1]["ring"] and cer(a[0]["p"], (.5, 1.25, -1.4)) and cer(nor(a[0]["q"]), (0, 0, 1)) and cer(a[1]["p"], (.5, .01, -.4)) and cer(nor(a[1]["q"]), (0, 1, 0)), a)
d.w_new(); d.w_size(0, 0); check("sentado, alargar el brazo 70 cm no avisa", st((0, 1.2, 0), r=(.1, 1, -.7)) == []); check("alargarlo 90 cm si", len(st((0, 1.2, 0), r=(0, 1.1, -.9))) == 2)
d.w_size(3, 3); check("pasar de circulo a habitacion limpia lo que hubiera", st((0, 1.6, 0), sec=.02) == [])
im = []
for ring in (0, 1):
    for l in (1, 4): b = (C.c_uint8 * (512 * 512 * 4))(); d.w_paint(b, 512, l, ring); im.append(np.frombuffer(b, np.uint8).reshape(512, 512, 4).copy())
al = [i[..., 3] for i in im]; check("dibujo: lineas y huecos, mas fuerte cuanto mas cerca", al[1].max() > 200 and 40 < al[0].max() < 70 and (al[1] == 0).mean() > .6 and al[1][0].max() <= 2 and al[1][-1].max() <= 2 and al[1][:, 0].max() <= 2, [x.max() for x in al]); check("circulo: solo el aro", al[3][256, 256] == 0 and al[3].max() > 200 and (al[3] > 0).mean() < .12, (al[3] > 0).mean())
if len(sys.argv) > 2:
    from PIL import Image; f = lambda i: Image.alpha_composite(Image.new("RGBA", (512, 512), (40, 44, 52, 255)), Image.fromarray(i, "RGBA")); s = Image.new("RGB", (1536, 512))
    for k, i in enumerate((im[0], im[1], im[3])): s.paste(f(i).convert("RGB"), (k * 512, 0))
    s.save(sys.argv[2] + "/malla.png")
print("PRUEBAS CORRECTAS:", ok)
