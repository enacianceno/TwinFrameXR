# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Prueba de ojos_a_png.py con una escena inventada de 1152x1296 por ojo. Uso: python test_png.py [par de la simulacion .raw]"""
import math, os, struct, sys, tempfile
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "scripts"))
import ojos_a_png as o
ok = 0
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, t); sys.exit(1)
    ok += 1; print("bien ", n)
W, H = 1152, 1296
# Segunda version de la regla, punto a punto y escrita aparte, para no comprobar la formula consigo misma.
def lento(x, y, paso):
    bit = lambda v, i: v >> i & 1
    p = bit(x, 0) + 2 * bit(x, 1) + 4 * bit(y, 0) + 8 * bit(x, 2) + 16 * bit(y, 1) + 32 * bit(y, 2)
    tot = (y // 64 * (paso // 128) + x // 128) * 256 + p * 4; mx, my = x // 8, y // 8; bx, by = mx // 8, my
    pipe = (bit(mx, 0) ^ bit(my, 0) ^ bit(mx, 1)) + 2 * (bit(mx, 1) ^ bit(my, 1)) + 4 * (bit(mx, 2) ^ bit(my, 2))
    bank = (bit(bx, 0) ^ bit(by, 3)) + 2 * (bit(bx, 1) ^ bit(by, 2) ^ bit(by, 3)) + 4 * (bit(bx, 2) ^ bit(by, 1)) + 8 * (bit(bx, 3) ^ bit(by, 0))
    return tot % 256 + 256 * pipe + 2048 * bank + (tot // 256) * 32768
D = o.direcciones(W, H, W); rng = np.random.default_rng(1)
check("la regla rapida coincide con la lenta en 20000 puntos", all(D[y, x] == lento(int(x), int(y), W) for x, y in zip(rng.integers(0, W, 20000), rng.integers(0, H, 20000))))
A = o.direcciones(W, 1344, W); check("cada punto tiene su sitio: 1152x1344 llena la memoria justa, sin repetir", len(np.unique(A)) == A.size and A.min() == 0 and A.max() == W * 1344 * 4 - 4)
check("y cabe en los 6 MB que separan las texturas en T2k", A.max() < 0x600000)
UV = ((.4186, .3959, .5055, .5), (.4186, .3959, .4945, .5))
def escena(e, yaw):                                    # colores segun la direccion en que se mira
    a = math.radians(yaw); u, v = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H) + .5) / H); tx, ty = (u - UV[e][2]) / UV[e][0], (v - UV[e][3]) / UV[e][1]
    X, Z = tx * math.cos(a) - math.sin(a), -tx * math.sin(a) - math.cos(a); az, el = np.arctan2(X, -Z), np.arctan2(ty, np.hypot(X, Z))
    f = lambda k: (127 + 60 * np.sin(az * (5 + k) + k) * np.cos(el * (4 + k)) + 50 * np.sin(az * 17 + el * 11 * (k + 1)) + 15 * np.sin(40 * az * el + e)).clip(0, 255)
    return np.stack([f(0), f(1), f(2), np.full(u.shape, 255)], 2).astype(np.uint8)
def marco(e, yaw):                                     # como T2l: marco negro fijo, degradado fijo y fuerte, detalle pequeno
    u, v = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H) + .5) / H); s = escena(e, yaw).astype(float); s[..., :3] = (230 * (1 - v) ** 2)[..., None] + (s[..., :3] - 127) * .12 + 25
    s[(u - .5) ** 2 + (v - .5) ** 2 > .24] = 0; s[..., 3] = 255
    return s.clip(0, 255).astype(np.uint8)
def guarda(ruta, par, yaw, bgr=True, roto=False, ve=None):
    n = W * 1408 * 4; cuerpo = b""; d = [0, 10 << 20, (W - 1) | (H - 1) << 14, 0x94a00f2e if bgr else 0x94a00fac, (W - 1) << 13, 0, 0, 0]
    for e in (0, 1):
        im = escena(e, yaw if ve is None else ve); im = im[..., [2, 1, 0, 3]] if bgr else im; m = np.random.default_rng(e).integers(0, 1 << 32, n // 4, dtype=np.uint32); m[D // 4] = im.copy().view("<u4")[..., 0]; cuerpo += m.tobytes()
    s = 0
    for q in np.frombuffer(cuerpo, "<u8").tolist(): s = ((s << 1 | s >> 63) + q) & (1 << 64) - 1
    a = math.radians(yaw) / 2; pose = (0, 0, 1.5, 0, math.sin(a), 0, math.cos(a))
    h = struct.pack(o.HDR, b"PSVRQOJO", 1, 512, par, 500, 10**6, 1766700000 * 10**6, n, 0x1184400000, 0x1185000000, *d, *d, *UV[0], *UV[1], *pose, *pose, yaw, 1.20743, 1.181346, 1.262872, 1.262872, -.0315, .0315, 3000, 7, 1, 0, 1, 0, 3, 10, 9000, 16000, 16500)
    if roto: cuerpo = cuerpo[:777] + b"\x01" + cuerpo[778:]
    open(ruta, "wb").write(h.ljust(512, b"\0") + cuerpo + struct.pack("<8sQQQ", b"FIN_OJOS", s, 2 * n, 0))
T = tempfile.mkdtemp(); p = lambda n: os.path.join(T, n)
guarda(p("1.raw"), 1, 0); guarda(p("2.raw"), 2, -20); guarda(p("q.raw"), 2, -20, ve=0)
h = o.leer(p("1.raw")); im, modo, val, k = o.imagen(h, 0)
check("la imagen reconstruida es identica a la original, punto por punto y con sus colores", np.array_equal(im, escena(0, 0)) and modo == "celda 128x64, bloque pantalla", modo)
check("y las otras formas de ordenarla se ven peor con claridad", sorted(val.values())[1] > 1.2 * val[modo], val)
g = o.main(p("a"), [p("1.raw"), p("2.raw")]); check("si la imagen gira 20 grados a la derecha, se mide", all(abs(x + 20) <= 1 for x in g), g)
g = o.main(p("b"), [p("1.raw"), p("q.raw")]); check("si la cabeza gira pero la imagen no, mide 0", all(abs(x) <= 1 for x in g), g)
for pide in (-20, 0, 7.5): g = o.mide_giro(marco(0, 0), marco(0, pide), UV[0]); check(f"con marco negro y degradado fijos tambien se mide: {pide}", abs(g[0] - pide) <= 1, g)
check("salen los 6 PNG", sorted(os.listdir(p("a"))) == ["par1_der.png", "par1_izq.png", "par1_juntos.png", "par2_der.png", "par2_izq.png", "par2_juntos.png"])
guarda(p("r.raw"), 1, 0, roto=True)
try: o.leer(p("r.raw")); m = ""
except SystemExit as x: m = str(x)
check("un archivo con un byte cambiado se rechaza", "suma no coincide" in m, m)
if len(sys.argv) > 1: h = o.leer(sys.argv[1]); check("lee el archivo que escribe el plugin en la simulacion", h["par"] == 1 and h["pose_ok"] == 1 and abs(h["fov"][0] - 1.20743) < 1e-5 and h["t2"] >= h["t1"] >= h["t"], h)
print("PRUEBAS CORRECTAS:", ok)
