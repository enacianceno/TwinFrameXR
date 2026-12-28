# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""El programa de la GPU con dos capas contra la cuenta de referencia y el compresor de la CPU. Uso: python test_gcnui.py etc2.dll etc2ui_gcn.s"""
import sys, os, ctypes as C, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from gcn_emu import run
D = C.CDLL(os.path.abspath(sys.argv[1])); mal = ok = 0; OUT = 0x7_1234_5600; F = np.float32
def check(n, c, x=""):
    global ok, mal
    if c: ok += 1; print("bien ", n)
    else: mal += 1; print("FALLO", n, x)
def cpu(im): h, w = im.shape[:2]; o = np.zeros((h // 4 * (w // 4), 2), "<u4"); D.enc(np.ascontiguousarray(im, np.uint8).ctypes.data_as(C.c_void_p), w, h, o.ctypes.data_as(C.c_void_p)); return o
def bil(T, s, t):
    H, W = T.shape[:2]; x, y = s.astype(float) * W - .5, t.astype(float) * H - .5; x0, y0 = np.floor(x), np.floor(y); fx, fy = np.round((x - x0) * 256) / 256, np.round((y - y0) * 256) / 256
    g = lambda a, b: T[np.clip(b, 0, H - 1).astype(int), np.clip(a, 0, W - 1).astype(int)]; fx, fy = fx[:, None], fy[:, None]; return ((g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy).astype(F)
def prueba(n, sc, ui, w, h, ua, ub, modo, gx0=0, gy0=0, va=0., vb=1., sa=0., sb=1., parte=0, gw=None, gh=None):
    S, U = sc.astype(F) / F(255), ui.astype(F) / F(255); F3 = 0x90E00f2e; A1, A2 = (0x11, 0x71), (0x44, 0x72); T1 = [A1[0], 0x00a00000 | A1[1], 0x222, F3, 0x33 << 13]; T2 = [A2[0], 0x00a00000 | A2[1], 0x555, F3, 0x3fff << 13]; bad = []
    def tex(s, t, d, p):
        if p != [0x92, 0, 0x500000, 0] or d[5:] != [0, 0, 0]: bad.append((d, p))
        if d[:5] == T1: return np.concatenate([bil(S, s, t), np.zeros((len(s), 1), F)], 1)
        if d[:5] == T2: return bil(U, s, t)
        bad.append(d); return np.zeros((len(s), 4), F)
    W4, H4 = w // 4, h // 4; gw = gw or (W4 + 7) // 8 - gx0; gh = gh or (H4 + 7) // 8 - gy0; out = np.zeros((H4 * W4, 2), "<u4"); hit = np.zeros(len(out), int)
    def store(ad, a, b, m): k = (ad[m].astype(np.int64) - OUT) // 8; assert k.min() >= 0 and k.max() < len(out), "escribe fuera"; out[k, 0] = a[m]; out[k, 1] = b[m]; np.add.at(hit, k, 1)
    fb = lambda v: int(np.array([v], F).view(np.uint32)[0]); i = np.arange(gw * gh * 64)
    run(sys.argv[2], [A1[0], T1[2], F3, 0x33 | 0x3fff << 14 | modo << 28, OUT & 0xffffffff, OUT >> 32, A1[1] | A2[1] << 8 | parte << 16, W4 | H4 << 10 | gx0 << 20 | gy0 << 26, A2[0], T2[2]] + [fb(v) for v in (ua, ub, va, vb, sa, sb)], gx0 + i // 64 % gw, gy0 + i // 64 // gw, i % 8, i // 8 % 8, tex, store, True)
    y, x = np.mgrid[0:h, 0:w]; s = ((x.ravel() + F(.5)) * (F(1) / F(w))).astype(F); t = ((y.ravel() + F(.5)) * (F(1) / F(h))).astype(F); p, q = (F(ua) + F(ub) * s).astype(F), (F(va) + F(vb) * t).astype(F)
    a, b = bil(S, (F(sa) + F(sb) * s).astype(F), t).astype(float), bil(U, p, q).astype(float); b = b * ((p >= (.5 if parte == 2 else 0)) & (p <= (.5 if parte == 1 else 1)) & (q >= 0) & (q <= 1) & (modo != 3))[:, None]; al = b[:, 3:]
    m = b[:, :3] * (al if modo == 1 else 1) + a * (1 if modo == 2 else 1 - al); im = np.floor(np.minimum(m, 1) * 255 + .5).astype(np.uint8).reshape(h, w, 3); r = cpu(im).reshape(H4, W4, 2)[gy0 * 8:gy0 * 8 + gh * 8, gx0 * 8:gx0 * 8 + gw * 8]
    k = (np.arange(r.shape[0])[:, None] * W4 + np.arange(r.shape[1])[None]).ravel(); o = out[k]; r = r.reshape(-1, 2); solo = np.zeros(len(out), bool); solo[k] = True
    same = (o == r).all(1).mean(); check(f"{n}: {same:.2%} de bloques identicos, cada uno escrito una vez, descriptores correctos", same > .97 and (hit[k] == 1).all() and not hit[~solo].any() and not bad, (same, bad[:2])); return o, r
R = np.random.default_rng(4); W, H = 160, 128; yy, xx = np.mgrid[0:H, 0:W]; sc = np.stack([xx * 255 // W, yy * 255 // H, (xx + yy) % 256], 2)
ui = np.zeros((H, W, 4), int); ui[30:60, 40:120] = (200, 180, 40, 255); ui[70:90, 20:140] = (60, 60, 60, 128)
for m in (0, 1, 2): prueba(f"modo {m}", sc, ui, W * 4 // 5, H * 4 // 5 // 4 * 4, 0., 1., m)
sin = prueba("modo 3: sin segunda capa", sc, R.integers(0, 256, (H, W, 4)), W, H, 0., 1., 3); check("modo 3: solo la escena", (sin[1] == cpu(sc.astype(np.uint8))).all())
prueba("solo el centro: grupo 1,1 de 3x2", sc, ui, W, H, 0., 1., 0, 1, 1, gw=3, gh=2)
dos = np.concatenate([sc, 255 - sc], 1); du = np.concatenate([ui, ui[::-1]], 1)
for e in (0, 1): prueba(f"mision, ojo {e}: escena y capa lado a lado", dos, du, W, H, .5 * e, .5, 0, sa=.5 * e, sb=.5, parte=e + 1)
for e in (0, 1): prueba(f"ojo {e}: capa que se sale de su mitad", dos, R.integers(0, 256, (H, 2 * W, 4)), W, H, .5 * e - .1, .7, 0, sa=.5 * e, sb=.5, parte=e + 1)
prueba("letras al 75 %: fuera no hay nada", sc, R.integers(0, 256, (H, W, 4)), W, H, .5 - .5 / .75, 1 / .75, 0, va=.5 - .5 / .75, vb=1 / .75)
prueba("escena mas grande que la salida", R.integers(0, 256, (H * 2 - 14, W * 2 - 22, 3)), ui, W, H, 0., 1., 0); prueba("escena mas pequena", sc[::2, ::2], ui, W, H, 0., 1., 0)
vac = prueba("segunda capa vacia", sc, ui * 0, W, H, 0., 1., 0); check("vacia: igual que sin ella", (vac[0] == cpu(sc.astype(np.uint8))).all())
prueba("ruido", R.integers(0, 256, (H, W, 3)), R.integers(0, 256, (H, W, 4)), W, H, 0., 1., 1)
print("RESULTADO:", ok, "bien", mal, "mal"); sys.exit(mal)
