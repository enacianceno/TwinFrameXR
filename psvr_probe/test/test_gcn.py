# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""El codigo de la GPU contra el codificador de la CPU, bloque a bloque. Uso: python test_gcn.py etc2.dll etc2_gcn.s"""
import sys, os, time, ctypes as C, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from gcn_emu import run
D = C.CDLL(os.path.abspath(sys.argv[1])); mal = ok = 0; OUT = 0x7_1234_5600
def check(n, c, x=""):
    global ok, mal
    if c: ok += 1; print("bien ", n)
    else: mal += 1; print("FALLO", n, x)
def cpu(im): h, w = im.shape[:2]; o = np.zeros((h // 4 * (w // 4), 2), "<u4"); D.enc(np.ascontiguousarray(im, np.uint8).ctypes.data_as(C.c_void_p), w, h, o.ctypes.data_as(C.c_void_p)); return o
def gpu(im, w, h, base=0):
    H, W = im.shape[:2]; T = im.astype(np.float32) / np.float32(255); gw, gh = (w // 4 + 7) // 8, (h // 4 + 7) // 8; n = gw * gh * 64; i = np.arange(n); out = np.zeros((h // 4 * (w // 4) + base, 2), "<u4"); hit = np.zeros(len(out), int)
    def tex(s, t):
        x, y = s.astype(float) * W - .5, t.astype(float) * H - .5; x0, y0 = np.floor(x), np.floor(y); fx, fy = np.round((x - x0) * 256) / 256, np.round((y - y0) * 256) / 256; g = lambda a, b: T[np.clip(b, 0, H - 1).astype(int), np.clip(a, 0, W - 1).astype(int)]      # 8 bits de fraccion, como la GPU
        fx, fy = fx[:, None], fy[:, None]; return (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy
    def store(ad, a, b, m): k = ((ad[m].astype(np.int64) - OUT) // 8); assert ((ad[m].astype(np.int64) - OUT) % 8 == 0).all() and k.min() >= 0 and k.max() < len(out), "escribe fuera"; out[k, 0] = a[m]; out[k, 1] = b[m]; np.add.at(hit, k, 1)
    sg = [0] * 12 + [OUT & 0xffffffff, OUT >> 32, w | h << 16, base]; c = run(sys.argv[2], sg, i // 64 % gw, i // 64 // gw, i % 8, i // 8 % 8, tex, store); return out, hit, c
import escena
for f, im in escena.varias()[1:]:
    im = im[:im.shape[0] // 4 * 4, :im.shape[1] // 4 * 4]; t = time.time(); g, hit, c = gpu(im, im.shape[1], im.shape[0]); r = cpu(im); check(f"{f} {im.shape[1]}x{im.shape[0]}: {len(r)} bloques, iguales {(g == r).all(1).mean() * 100:.3f} %", (g == r).all() and (hit == 1).all(), (int((g != r).any(1).sum()), hit.min(), hit.max()))
print("instrucciones por hilo:", sum(c.values()), "%.1f s" % (time.time() - t))
R = np.random.default_rng(2); im = R.integers(0, 256, (256, 256, 3)); im[:64] = 0; im[64:128] = 255; im[128:160] = np.arange(256)[None, :, None]; g, hit, _ = gpu(im, 256, 256, 777); check("ruido, negro, blanco y degradado; con otro origen de salida", (g[777:] == cpu(im)).all() and (hit[:777] == 0).all())
im = R.integers(0, 256, (108, 100, 3)); g, hit, _ = gpu(im, 100, 108); check("tamano que no llena los grupos: ni de mas ni fuera", (g == cpu(im)).all() and (hit == 1).all())
print("RESULTADO:", ok, "bien", mal, "mal"); sys.exit(mal)
