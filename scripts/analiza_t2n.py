# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Analiza medida_v125.bin (T2n). Uso: python -I analiza_t2n.py medida_v125.bin
Por escalon: que cuesta la carga al juego (con - sin), con su margen, y cuanto dura en la GPU."""
import json, math, struct, sys
KB = [0, 64, 1024, 729]; N = 24
def pct(v, p): v = sorted(v); return v[min(len(v) - 1, int(p * len(v)))] if v else float("nan")
def media(v): return sum(v) / len(v) if v else float("nan")
def lee(b):
    m, ver, hdr, n, lost, pts, nb, t0, u0, t1, u1, first = struct.unpack_from("<8s6I5Q", b, 0)
    assert m == b"PSVRQMED" and ver == 2 and hdr == 512 and nb == N, "no es un archivo de T2n"
    assert len(b) == 512 + 16 * n, "archivo incompleto: %d de %d" % (len(b), 512 + 16 * n)
    lev = b[200:200 + N]; load = b[224:224 + N]; st = struct.unpack_from("<%dI" % (N + 1), b, 248); hz = (t1 - t0) / (u1 - u0)
    ev = sorted(((t - t0) / hz + u0 - first, ka >> 24, ka & 0xffffff, x) for t, ka, x in struct.iter_unpack("<QII", b[512:]) if t)
    return dict(ev=ev, lost=lost, lev=lev, load=load, st=[x * 1000 for x in st])
def analiza(b):
    d = lee(b); ev, st = d["ev"], d["st"]; r = dict(perdidos=d["lost"], tramos=[], escalones=[])
    bl = lambda t: next((k for k in range(N) if st[k] <= t < st[k + 1]), -1)
    S = [t for t, k, a, x in ev if k == 1]; iv = {k: [] for k in range(N)}
    for p, q in zip(S, S[1:]):
        if bl(p) == bl(q) >= 0: iv[bl(q)].append((q - p) / 1000)
    # Reloj de la GPU: los inicios de orden (EV_JOBC) frente a la hora en que se enviaron (EV_JOB).
    job = [(t, a, x) for t, k, a, x in ev if k == 10]; clk = [(a << 32 | x) for t, k, a, x in ev if k == 12]; dur = [(t, a, x) for t, k, a, x in ev if k == 11]
    n = min(len(clk), len(job)); mhz = (clk[n - 1] - clk[0]) / (job[n - 1][0] - job[0][0]) if n > 1 else float("nan"); r["reloj_gpu_mhz"] = round(mhz, 3); r["ordenes_enviadas"] = len(job); r["ordenes_terminadas"] = len(dur)
    for k in range(N):
        v = iv[k]; r["tramos"].append(dict(n=k + 1, escalon=d["lev"][k], carga=bool(d["load"][k]), fotogramas=len(v), ms=round(media(v), 2), fps=round(1000 / media(v), 1) if v else 0, perdidos_pct=round(100 * sum(x > 24 for x in v) / len(v), 1) if v else 0,
                                           ordenes=sum(bl(t) == k for t, a, x in job)))
    for l in (1, 2, 3):
        c = [r["tramos"][k]["ms"] for k in range(N) if d["lev"][k] == l and d["load"][k] and r["tramos"][k]["ordenes"] > 20]; s = [r["tramos"][k]["ms"] for k in range(N) if d["lev"][k] == l and not d["load"][k] and iv[k]]
        g = [x / mhz for t, a, x in dur if a == l]; e = dict(escalon=l, KB=KB[l], ordenes=len(g), completo=len(c) == len(s) == 4)
        if g: e.update(gpu_us_mediana=round(pct(g, .5)), gpu_us_p95=round(pct(g, .95)), GB_s=round(KB[l] * 1024 / (pct(g, .5) * 1000), 2) if pct(g, .5) else None)
        if len(c) > 1 and len(s) > 1:
            var = lambda v: sum((x - media(v)) ** 2 for x in v) / (len(v) - 1)
            m = 2.45 * math.sqrt(var(c) / len(c) + var(s) / len(s)); q = media(c) - media(s)              # t de Student, 6 grados, 95 %
            e.update(coste_ms=round(q, 2), margen_ms=round(m, 2), fps_sin=round(1000 / media(s), 1), fps_con=round(1000 / media(c), 1), lectura="baja el ritmo" if q > m and q > .1 else "no se nota" if q + m < .5 else "sin conclusion")
        r["escalones"].append(e)
    return r
if __name__ == "__main__": print(json.dumps(analiza(open(sys.argv[1], "rb").read()), indent=1, ensure_ascii=False))
