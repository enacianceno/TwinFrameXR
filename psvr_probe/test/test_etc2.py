# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Codificador ETC2 de etc2gpu.h contra un decodificador escrito aparte, en numpy, segun la especificacion. Uso: python test_etc2.py etc2.dll"""
import ctypes as C, os, sys
import numpy as np
import escena
D = C.CDLL(os.path.abspath(sys.argv[1])); ok = 0; mal = 0
def check(n, c, x=""):
    global ok, mal
    if c: ok += 1; print("bien ", n)
    else: mal += 1; print("FALLO", n, x)
def enc(im): h, w = im.shape[:2]; o = np.zeros((h // 4 * (w // 4), 2), "<u4"); D.enc(np.ascontiguousarray(im, np.uint8).ctypes.data_as(C.c_void_p), w, h, o.ctypes.data_as(C.c_void_p)); return o
T = np.array([[2, 8], [5, 17], [9, 29], [13, 42], [18, 60], [24, 80], [33, 106], [47, 183]])
def dec(o, w, h):
    B = o.view(np.uint8).reshape(-1, 8).astype(int); n = len(B); a = B[:, :3] >> 3; s = B[:, :3] & 7; s = np.where(s > 3, s - 8, s); e = a + s; dif = (B[:, 3] & 2) > 0; fuera = (e < 0) | (e > 31)
    th = dif & (fuera[:, 0] | fuera[:, 1]); pla = dif & ~th & fuera[:, 2]
    b0 = np.where(dif[:, None], a << 3 | a >> 2, (B[:, :3] >> 4) * 17); b1 = np.where(dif[:, None], e << 3 | e >> 2, (B[:, :3] & 15) * 17); fl = B[:, 3] & 1; t = np.stack([B[:, 3] >> 5, B[:, 3] >> 2 & 7], 1); ms = B[:, 4] << 8 | B[:, 5]; ls = B[:, 6] << 8 | B[:, 7]
    v = np.zeros((n, 4, 4, 3), int); six = lambda x: x << 2 | x >> 4; sev = lambda x: x << 1 | x >> 6
    O = np.stack([six(B[:, 0] >> 1 & 63), sev((B[:, 0] & 1) << 6 | B[:, 1] >> 1 & 63), six((B[:, 1] & 1) << 5 | (B[:, 2] >> 3 & 3) << 3 | (B[:, 2] & 3) << 1 | B[:, 3] >> 7)], 1)
    H = np.stack([six((B[:, 3] >> 2 & 31) << 1 | B[:, 3] & 1), sev(B[:, 4] >> 1), six((B[:, 4] & 1) << 5 | B[:, 5] >> 3)], 1); V = np.stack([six((B[:, 5] & 7) << 3 | B[:, 6] >> 5), sev((B[:, 6] & 31) << 2 | B[:, 7] >> 6), six(B[:, 7] & 63)], 1)
    for x in range(4):
        for y in range(4):
            i = x * 4 + y; k = np.where(fl == 1, y >> 1, x >> 1); m = T[t[np.arange(n), k], ls >> i & 1] * np.where(ms >> i & 1, -1, 1); q = np.where(k[:, None] == 1, b1, b0) + m[:, None]
            v[:, y, x] = np.clip(np.where(pla[:, None], (x * (H - O) + y * (V - O) + 4 * O + 2) >> 2, q), 0, 255)
    return v.reshape(h // 4, w // 4, 4, 4, 3).swapaxes(1, 2).reshape(h, w, 3), (int((~dif).sum()), int((dif & ~th & ~pla).sum()), int(pla.sum()), int(th.sum()))
def psnr(a, b): m = ((a.astype(float) - b) ** 2).mean(); return 99 if m == 0 else 10 * np.log10(65025 / m)
for f, im in escena.varias():
    o = enc(im); g, m = dec(o, im.shape[1], im.shape[0]); p = psnr(g, im); check(f"{f}: {p:.1f} dB, bloques ind/dif/planar {m[:3]}", p > 33 and m[3] == 0, (p, m))
R = np.random.default_rng(1)
for n, im in (("negro", np.zeros((64, 64, 3))), ("blanco", np.full((64, 64, 3), 255)), ("rojo", np.tile([255, 0, 0], (64, 64, 1)))): p = psnr(dec(enc(im), 64, 64)[0], im); check(f"color liso {n}: {p:.0f} dB", p > 38, p)
y, x = np.mgrid[:256, :256]; im = np.stack([x, y, (x + y) // 2], 2); g, m = dec(enc(im), 256, 256); check(f"degradado: {psnr(g, im):.1f} dB, casi todo planar", psnr(g, im) > 45 and m[2] > 3000, (psnr(g, im), m))
im = R.integers(0, 256, (1024, 1024, 3)); g, m = dec(enc(im), 1024, 1024); check("65 536 bloques de ruido: ningun modo no previsto", m[3] == 0 and psnr(g, im) > 10, (m, psnr(g, im)))
im = (R.integers(0, 2, (512, 512, 3)) * 255); g, m = dec(enc(im), 512, 512); check("extremos 0 y 255: ningun modo no previsto", m[3] == 0, m)
print("PRUEBAS CORRECTAS:" if not mal else "CON FALLOS:", ok, mal)
