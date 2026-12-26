# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Analiza medida_v124.bin (T2m). Uso: python -I analiza_t2m.py medida_v124.bin
Dice que baja el ritmo (cabeza, registro u orden), cuando acaba y cuando se repinta cada imagen y cuanta GPU queda libre."""
import json, struct, sys
VB = 1e6 / 59.94
KN = ["Submit", "SubmitWorkload", "SubmitFlip", "SubmitFlipWorkload", "SubmitDone", "FlipDone", "FlipDoneWorkload", "DingDong", "DingDongWorkload", "MapQueue", "MapQueuePrio", "UnmapQueue",
      "SdmaOpen", "SdmaLinear", "SdmaTiled", "SdmaWindow", "SdmaFlush"]
def pct(v, p): v = sorted(v); return v[min(len(v) - 1, int(p * len(v)))] if v else float("nan")
def med(v): return pct(v, .5)
def lee(b):
    m, ver, hdr, n, lost, pts, nb, t0, u0, t1, u1, first = struct.unpack_from("<8s6I5Q", b, 0)
    assert m == b"PSVRQMED" and ver == 1 and hdr == 512, "no es un archivo de medida"
    assert len(b) == 512 + 16 * n, "archivo incompleto: %d de %d" % (len(b), 512 + 16 * n)
    o = 72; lab = struct.unpack_from("<4Q", b, o); img = struct.unpack_from("<8Q", b, o + 32); o += 96 + 32
    tur = b[o:o + 8]; full = b[o + 8:o + 16]; st = struct.unpack_from("<9I", b, o + 16); hz = (t1 - t0) / (u1 - u0)
    ev = sorted(((t - t0) / hz + u0 - first, ka >> 24, ka & 0xffffff, x) for t, ka, x in struct.iter_unpack("<QII", b[512:]) if t)
    return dict(ev=ev, lost=lost, lab=lab, img=img, tur=tur, full=full, st=[x * 1000 for x in st], mhz=hz)
def analiza(b):
    d = lee(b); ev = d["ev"]; st = d["st"]; r = dict(perdidos=d["lost"], mhz=round(d["mhz"], 1), tramos=[])
    bl = lambda t: next((k for k in range(8) if st[k] <= t < st[k] + 4e6), -1)
    S = [(t, a, x) for t, k, a, x in ev if k == 1]; iv = {k: [] for k in range(8)}
    for p, q in zip(S, S[1:]):
        k = bl(q[0])
        if k >= 0 and bl(p[0]) == k: iv[k].append(q[0] - p[0])
    for k in range(8):
        v = iv[k]; r["tramos"].append(dict(n=k + 1, cabeza="girada" if d["tur"][k] else "frente", registro="completo" if d["full"][k] else "minimo", fotogramas=len(v), fps=round(1e6 * len(v) / sum(v), 1) if v else 0,
                                 peor_ms=round(max(v) / 1000, 1) if v else 0, lentos=sum(x > 20000 for x in v)))
    f = [1e3 * 1e3 / x["fps"] / 1e3 if x["fps"] else float("nan") for x in r["tramos"]]                       # ms por fotograma
    g = lambda c: sum(f[k] for k in range(8) if c(k)) / 4
    T, F = d["tur"], d["full"]
    r["efecto_ms"] = dict(frente_menos_girada=round(g(lambda k: not T[k]) - g(lambda k: T[k]), 2), completo_menos_minimo=round(g(lambda k: F[k]) - g(lambda k: not F[k]), 2),
                          primera_mitad_menos_segunda=round(sum(f[:4]) / 4 - sum(f[4:]) / 4, 2), entre_repeticiones=round(max(abs(f[k] - f[7 - k]) for k in range(4)), 2))
    e = r["efecto_ms"]; c = [(abs(e["frente_menos_girada"]), "la vista de frente" if e["frente_menos_girada"] > 0 else "la vista girada"), (abs(e["completo_menos_minimo"]), "nuestro registro completo" if e["completo_menos_minimo"] > 0 else "el registro minimo (inesperado)"),
                             (abs(e["primera_mitad_menos_segunda"]), "el calentamiento o la carga del principio" if e["primera_mitad_menos_segunda"] > 0 else "un empeoramiento con el tiempo")]
    big = [t for v, t in sorted(c, reverse=True) if v >= .5]
    r["causa"] = " y ".join(big) if big else "ninguna diferencia de medio milisegundo o mas entre tramos"
    # Solo tramos con registro completo: ahi se vigilan etiquetas, imagenes y envios.
    rise, after, late, done0, busy, idle, calls = [], [], [], 0, {0: [], 1: []}, {0: [], 1: []}, {}
    lv, up, grp, cur, prevD, released = {}, {}, [], None, None, {}
    order = []; n1 = 0; buf = {}; tarde = {}; vistas_tarde = {0: 0, 1: 0}
    for t, k, a, x in ev:
        b_ = bl(t); full = b_ >= 0 and F[b_]
        if k == 6 or not full:
            if not full: cur = prevD = None; grp = []; up = {}; buf = {}; released = {}
            if k == 6 and full: late.append(x)
            continue
        if k == 2:
            calls[KN[a]] = calls.get(KN[a], 0) + 1
            if a in (0, 1, 2, 3): cur = [cur[0] if cur else t, t]
            if a in (2, 3, 4, 5, 6) and cur: grp.append(tuple(cur)); cur = None
        elif k == 3:
            if x: up[a] = t; g_ = [q for q in grp + ([tuple(cur)] if cur else []) if q[1] < t]
            else: up.pop(a, None); g_ = []
            if x and tarde.pop(a, None): g_ = []; vistas_tarde[d["tur"][b_]] += 1   # ya estaba puesta al entregar: la hora vista no vale
            if g_ and prevD is not None:
                z = t - max(g_[-1][0], prevD); busy[d["tur"][b_]].append(z)
            if x: prevD = t; order.append("L")
        elif k == 4:
            for l, im in buf.items():
                if a in im and l in up: after.append(t - up[l])                       # se pinta con la etiqueta puesta
                if a in im and l in released: rise.append(t - released.pop(l))        # primer pintado tras devolverla
        elif k == 1:
            n1 += 1; l = x & 255; buf[l] = (x >> 8 & 255, x >> 16 & 255); done0 += x >> 24
            if l not in up and x >> 24: tarde[l] = 1
            if l in up: idle[d["tur"][b_]].append(t - up[l])
        elif k == 7: released[a] = t; up.pop(a, None)
    per = {h: med([v for k in range(8) if F[k] and T[k] == h for v in iv[k]]) for h in (0, 1)}
    r["fin_del_dibujo"] = dict(entregas=n1, ya_terminadas_al_entregar=done0, etiqueta_antes_de_entregar_ms={n: round(med(idle[h]) / 1000, 2) for h, n in ((0, "frente"), (1, "girada"))},
                               pintados_con_etiqueta_puesta=len(after), ultimo_pintado_tras_etiqueta_ms=round(pct(after, .99) / 1000, 2) if after else 0, repintado_tras_devolver_ms=round(pct(rise, .02) / 1000, 2) if rise else None)
    r["gpu"] = {n: dict(fotogramas=len(busy[h]), ocupada_como_mucho_ms=round(med(busy[h]) / 1000, 2), ocupada_p95_ms=round(pct(busy[h], .95) / 1000, 2), periodo_ms=round(per[h] / 1000, 2), sin_hora_de_fin=vistas_tarde[h], refrescos_perdidos_pct=round(100 * sum(v > 24000 for k in range(8) if F[k] and T[k] == h for v in iv[k]) / max(1, sum(len(iv[k]) for k in range(8) if F[k] and T[k] == h)), 1),
                        libre_a_60_ms=round((VB - med(busy[h])) / 1000, 2), libre_a_60_p95_ms=round((VB - pct(busy[h], .95)) / 1000, 2)) for h, n in ((0, "frente"), (1, "girada"))}
    nf = max(1, n1); r["envios_por_fotograma"] = {k: round(v / nf, 2) for k, v in sorted(calls.items())}; r["vigilancia_tarde"] = dict(veces=len(late), peor_ms=round(max(late) / 1000, 1) if late else 0)
    return r
if __name__ == "__main__":
    print(json.dumps(analiza(open(sys.argv[1], "rb").read()), indent=1, ensure_ascii=False))
