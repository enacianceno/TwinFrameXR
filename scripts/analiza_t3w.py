# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Analiza la cadena minima (T3w). Uso: python -I analiza_t3w.py medida_v126.bin [medida_NNN.csv de la Quest]
PS4: fluidez del juego sin leer y con cada nivel, tiempo de lectura. Quest: retraso cabeza -> imagen, perdidas, huecos."""
import csv, json, struct, sys
def pct(v, p): v = sorted(v); return round(v[min(len(v) - 1, int(p * len(v)))], 1) if v else None
def media(v): return sum(v) / len(v) if v else float("nan")
def ps4(b):
    m, ver, hdr, n, lost, pts, nb, t0, u0, t1, u1, first = struct.unpack_from("<8s6I5Q", b, 0)
    N = nb                                          # 18 tramos: T3w; 40: partida (v1.27)
    assert m == b"PSVRQMED" and ver == 3 and hdr == 512 and nb in (18, 40), "no es un archivo de T3w"
    assert len(b) == 512 + 16 * n, "archivo incompleto"
    load = b[200 + N:200 + 2 * N]; st = [x * 1000 for x in struct.unpack_from("<%dI" % (N + 1), b, 200 + 2 * N)]; hz = (t1 - t0) / (u1 - u0)
    ev = sorted(((t - t0) / hz + u0 - first, ka >> 24, ka & 0xffffff, x) for t, ka, x in struct.iter_unpack("<QII", b[512:]) if t); S = [t for t, k, a, x in ev if k == 1]; r = dict(sucesos_perdidos=lost, tramos=[], lectura={})
    for k in range(N):
        v = [(q - p) / 1000 for p, q in zip(S, S[1:]) if st[k] <= p and q < st[k + 1]]; c = [(a, x) for t, e, a, x in ev if e == 13 and st[k] <= t < st[k + 1]]
        r["tramos"].append(dict(tramo=k + 1, plan=load[k], nivel=max((a & 255 for a, x in c), default=0), fps=round(1000 / media(v), 1) if v else 0, ms=round(media(v), 2) if v else None, saltos_pct=round(100 * sum(x > 25 for x in v) / len(v), 1) if v else None, imagenes=len(c)))
    for l in (1, 2, 3):
        c = [(a, x) for t, e, a, x in ev if e == 13 and a & 255 == l]
        if c: r["lectura"][l] = dict(imagenes=len(c), mediana_ms=pct([x / 1000 for a, x in c], .5), p95_ms=pct([x / 1000 for a, x in c], .95), abandonadas=sum(a >> 8 for a, x in c))
    q = [t for t in r["tramos"] if t["ms"]]; z = [t["ms"] for t in q if t["plan"] == 0]
    if z: r["coste_ms_por_fotograma"] = {t["plan"] if t["plan"] != 9 else f"resto (nivel {t['nivel']})": None for t in q if t["plan"]}; [r["coste_ms_por_fotograma"].__setitem__(k, round(media([t["ms"] for t in q if (t["plan"] if t["plan"] != 9 else f"resto (nivel {t['nivel']})") == k]) - media(z), 2)) for k in r["coste_ms_por_fotograma"]]; r["ruido_ms_entre_los_dos_sin_leer"] = round(max(z) - min(z), 2)
    return r
def quest(f):
    R = list(csv.DictReader(f)); L = [float(x["retraso_ms"]) for x in R if float(x["retraso_ms"]) > 0]; T = [float(x["ms"]) for x in R]; D = [b - a for a, b in zip(T, T[1:])]; G = [float(x["giro_corregido_grados"]) for x in R]
    if not R: return dict(imagenes=0)
    p, g = int(R[-1]["perdidos_total"]), int(R[-1]["recibidos_total"])
    return dict(imagenes=len(R), retraso_ms=dict(mediana=pct(L, .5), p95=pct(L, .95), peor=pct(L, 1)), hueco_ms=dict(mediana=pct(D, .5), p95=pct(D, .95), mas_de_100=sum(100 < x < 3000 for x in D)), giro_corregido_p95=pct(G, .95), paquetes_perdidos_pct=round(100 * p / max(1, p + g), 2), incompletas=sum(int(x["paquetes"]) < int(x["esperados"]) for x in R))
if __name__ == "__main__":
    print(json.dumps(ps4(open(sys.argv[1], "rb").read()), indent=1, ensure_ascii=False)); len(sys.argv) > 2 and print(json.dumps(quest(open(sys.argv[2], encoding="utf-8")), indent=1, ensure_ascii=False))
