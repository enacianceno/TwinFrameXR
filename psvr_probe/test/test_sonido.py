# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Sonido en el PC. Uso: python test_sonido.py sp.dll [parte 0-6]   (receptor de la Quest y recentrado)
import ctypes as C, math, random, struct, sys, heapq, numpy as np
d = C.CDLL(sys.argv[1]); d.p_put.argtypes = [C.c_char_p, C.c_int32, C.c_int64]; d.p_image.argtypes = [C.c_uint64, C.c_int64]; d.p_get.argtypes = [C.c_void_p, C.c_int, C.c_int64]; d.p_v.restype = C.c_double; ok = 0
for f in (d.c_here,): f.argtypes = [C.c_void_p]
d.c_send.argtypes = [C.c_uint, C.c_void_p, C.c_void_p]; d.c_got.argtypes = [C.c_uint, C.c_int, C.c_void_p, C.c_void_p]
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, t); sys.exit(1)
    ok += 1; print("bien ", n)
F = 440.0
def tono(p): x = (12000 * np.sin(2 * np.pi * F * p / 48000)).astype(np.int16); return np.stack([x, x // 2], 1).tobytes()
def corre(seg=20, loss=0.0, dos=True, ms=4, jit=4, ppm=0, vid=75000, burst=None, corte=None, salto=None, seed=1, blk=256, atraso=None):
    """PS4 con su reloj (ppm de diferencia) -> red -> Quest. Devuelve lo que suena y el desfase con la imagen."""
    d.p_new(); r = random.Random(seed); q = []; k = 0; pos = 0; t0 = 5_000_000; off = 123_456_789; out = []; dl = []; nxt = t0; ni = t0; na = t0 + 3000; t = t0; base = 0
    while t < t0 + seg * 1e6:
        if t >= nxt:                                   # el juego entrega un bloque; sale cada trozo y su copia 3 trozos despues
            if atraso and (nxt - t0) / 1e6 >= atraso[0]: nxt += atraso[1] * 1000; atraso = None
            for _ in range(blk // 256):
                if salto and pos == salto[0]: base = salto[1]
                for c in ((pos, pos - 768) if dos else (pos,)):
                    if c < 0: continue
                    x = (t - t0) / 1e6; dead = (burst and x % burst[0] < burst[1]) or (corte and corte[0] < x < corte[1]) or r.random() < loss; k += 1
                    if not dead: heapq.heappush(q, (t + int(1000 * (ms + r.random() * jit)), k, struct.pack("<IIQQHHI", 0x31415150, (c + base) & 0xffffffff, 0x5133535032353337, off + int((nxt - t0 - (pos - c) * 1e6 / 48000)), 256, 0, k) + tono(np.arange(c, c + 256))))
                pos += 256
            nxt += blk * 1e6 / 48000 * (1 + ppm / 1e6)
        while q and q[0][0] <= t: b = heapq.heappop(q)[2]; assert d.p_put(b, len(b), t)
        if t >= ni: ni += 33333; d.p_image(int(off + ni - 33333 - t0), int(ni - 33333 + vid + r.random() * 4000 - 2000))
        if t >= na:
            o = np.zeros((192, 2), np.float32); at = na + 12000; d.p_get(o.ctypes.data, 192, int(at)); out.append(o); na += 4000
            dl.append((at - t0) - d.p_v(0) * (1e6 / 48000) * (1 + ppm / 1e6))          # hora a la que suena menos hora en que el juego lo entrego
        t += 500
    return np.concatenate(out), dl
def clic(o): x = o[:, 0]; return float(np.abs(np.diff(x, 2)).max())     # un chasquido es un quiebro brusco; el tono solo da 0,0012
def suena(o, a=1): return float((np.abs(o[int(a * 48000):, 0]).reshape(-1, 48 * 4).max(1) > .3).mean())
P = int(sys.argv[2]) if len(sys.argv) > 2 else -1
if P in (-1, 0):
    o, dl = corre(); n = d.p_v(3); check("sin perdidas: suena siempre, limpio", suena(o) == 1 and clic(o) < .003 and n <= 2, (suena(o), clic(o), n))
    check("va con la imagen (75 ms), a menos de 6 ms", all(abs(x - 75000) < 6000 for x in dl[1250:]), (min(dl[1250:]), max(dl[1250:])))
    s = o[-96000:, 0]; w = np.abs(np.fft.rfft(s * np.hanning(len(s)))); f = w.argmax() / 2; a = w.copy(); a[int(f * 2) - 8:int(f * 2) + 9] = 0; check("el tono sale en su sitio y sin ruido (-60 dB)", abs(f - F) < 1 and 10 * math.log10((a ** 2).sum() / (w ** 2).sum()) < -60, (f, 10 * math.log10((a ** 2).sum() / (w ** 2).sum())))
    check("los dos lados no se mezclan", abs(np.abs(o[48000:, 1]).max() / np.abs(o[48000:, 0]).max() - .5) < .01)
    o, dl = corre(loss=.01); check("1 % de perdidas: la copia las tapa", suena(o) > .999 and clic(o) < .003, (suena(o), clic(o)))
    o, dl = corre(loss=.01, dos=False); check("(sin la copia habria huecos, pero sin chasquidos)", suena(o) < .999 and clic(o) < .02, (suena(o), clic(o)))
if P in (-1, 1):
    o, dl = corre(burst=(4, .06), seg=24); check("silencios de red de 60 ms: se apaga y vuelve suave", clic(o) < .02 and suena(o) > .97, (suena(o), clic(o)))
    o, dl = corre(corte=(6, 9), seg=16); check("corte de 3 s: calla, no repite, y vuelve cuadrado con la imagen", clic(o) < .02 and np.abs(o[int(6.5 * 48000):int(8.9 * 48000)]).max() == 0 and suena(o, 10) == 1 and abs(dl[-1] - 75000) < 6000, (clic(o), suena(o, 10), dl[-1]))
if P in (-1, 2):
    for ppm in (200,):
        o, dl = corre(seg=60, ppm=ppm); check(f"relojes que difieren {ppm} ppm un minuto: sin saltos ni deriva", d.p_v(4) <= 1 and suena(o) == 1 and clic(o) < .003 and abs(dl[-1] - 75000) < 6000, (d.p_v(4), suena(o), dl[-1]))
if P in (-1, 3):
    for ppm in (-200,):
        o, dl = corre(seg=60, ppm=ppm); check(f"relojes que difieren {ppm} ppm un minuto: sin saltos ni deriva", d.p_v(4) <= 1 and suena(o) == 1 and clic(o) < .003 and abs(dl[-1] - 75000) < 6000, (d.p_v(4), suena(o), dl[-1]))
if P in (-1, 4):
    o, dl = corre(vid=5000); check("si la imagen llega antes que lo que la red permite, manda la red: 25-45 ms", 25000 < dl[-1] < 45000 and suena(o) == 1, dl[-1])
    o, dl = corre(jit=30, seg=40); check("red muy irregular (30 ms): suena siempre", suena(o, 3) > .999 and clic(o) < .02, (suena(o, 3), clic(o), d.p_v(6)))
if P in (-1, 5):
    o, dl = corre(salto=(48000 * 5 // 256 * 256, 3_000_064), seg=14); check("la PS4 empieza de nuevo: silencio corto y sigue", d.p_v(7) == 2 and suena(o, 7) == 1, (d.p_v(7), suena(o, 7)))
    o, dl = corre(blk=1024); check("juego que entrega de 1024 en 1024", suena(o, 2) == 1 and clic(o) < .003, (suena(o, 2), clic(o), d.p_v(2)))
    b = struct.pack("<IIQQHHI", 0x31415150, 5, 1, 0, 256, 0, 0) + bytes(1024); n = d.p_v(8); check("paquete ajeno o torcido: fuera", d.p_put(b, len(b), 1) == 1 and d.p_v(8) == n + 1 and d.p_put(b"PQF1" + bytes(200), 204, 1) == 0)
    # recentrado
    Q4 = C.c_float * 4
    def yp(y, p): a, b = math.radians(y) / 2, math.radians(p) / 2; return Q4(math.cos(a) * math.sin(b), math.sin(a) * math.cos(b), -math.sin(a) * math.sin(b), math.cos(a) * math.cos(b))
    def dif(a, b): return math.degrees(2 * math.acos(min(1, abs(sum(x * y for x, y in zip(a, b))))))
    d.p_new(); g = Q4(); w = Q4(); d.c_send(1, yp(70, 10), g); check("sin centrar, el giro sale tal cual", dif(g, yp(70, 10)) < .1)
    d.c_here(yp(70, 10)); d.c_send(2, yp(70, 10), g); check("al centrar mirando a 70 grados, ese lado es el frente y la inclinacion no cambia", dif(g, yp(0, 10)) < .1, dif(g, yp(0, 10)))
    d.c_got(1, 1, yp(70, 10), w); a = dif(w, yp(70, 10)); d.c_got(2, 1, g, w); check("la imagen pedida antes y la de despues se colocan donde se miraba", a < .1 and dif(w, yp(70, 10)) < .1, (a, dif(w, yp(70, 10))))
    d.c_zero(); d.c_send(3, yp(-30, 5), g); check("el boton de la Quest vuelve al frente propio", dif(g, yp(-30, 5)) < .1)
if P in (-1, 6):
    # El juego deja de dar sonido unos ms y sigue despues, atrasado (visto en Farpoint: 55, 210 y 255 ms). Antes la app pasaba de 1 a 8 s entrando y saliendo.
    for h, k in ((55, {}), (90, {}), (150, {}), (210, dict(jit=15)), (255, dict(loss=.02)), (70, dict(blk=1024))):
        o, dl = corre(seg=14, vid=73000, atraso=(6, h), seed=3, **k); x = np.abs(o[6 * 48000:, 0]); x = x[:len(x) // 120 * 120].reshape(-1, 120).max(1); m = np.where(x < .33)[0]; s = (len(m) if 'loss' in k else m[-1] - m[0] + 1) / 400 if len(m) else 0      # con perdidas hay ademas huecos sueltos de 8 ms: se suma el silencio
        check(f"el juego se para {h} ms {k or ''}: un solo silencio, como mucho 120 ms mas largo, y sigue con la imagen", s < h / 1000 + .12 and clic(o) < .02 and abs(dl[-1] - h * 1000 - 73000) < 6000, (s, clic(o), dl[-1] - h * 1000))
print("PARTE CORRECTA:", ok)
