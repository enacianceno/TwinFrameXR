# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.2: el plugin entero en la PS4 simulada y el receptor de la app, con la imagen comprimida (perfil Performance). Usa las definiciones de test_gpu.py; PARTE la pone ejecuta.py.
def de(prof, rank=0, **k): c = Gpu(rank=rank, **k); c.flags |= 4096 | prof << 13; return c
def mide(c, s): r = c.rx.d; n = r.r_n(2); t = c.now(); a = [r.r_n(0), c.out, len(c.lat)]; c.play(s); u = (c.now() - t) / 1e6; return (r.r_n(2) - n) / u, (c.out - a[1]) / u, mean(c.lat[a[2]:])
def igual(c, n):
    q = []
    for e in (0, 1):
        for z in (0, 1): im = c.etc(e, z); a = ref_(e, c.rc(e, z), im.shape[1], im.shape[0]); m = im.any(2) if z == 0 else np.ones(im.shape[:2], bool); q.append(round(psnr(im[m], a[m]), 1))
    check(f"{n}: cada punto en su sitio, en los dos ojos y las dos zonas", min(q) > 25, q); return q
if PARTE == "fijo":
    for rank in (6, 7, 8, 9):
        c = de(1, rank); c.play(4); f, p, l = mide(c, 1.5); g = c.g(); r = c.rx.d; check(f"nivel {rank} comprimido: 30 por segundo, ordenes de GPU correctas y a tiempo", r.r_n(7) == rank + 1 and g["malas"] == 0 and 28 <= f <= 31 and g["sin_permiso"] == 0 and g["edad_max"] < 24500 and r.r_n(4) == 0, (r.r_n(7), f, g)); igual(c, f"nivel {rank}")
elif PARTE == "auto":
    c = de(1); c.play(45); f, p, l = mide(c, 2); g = c.g(); check("en automatico acaba en 65 grados", c.rx.d.r_n(7) == 9 and g["malas"] == 0 and f > 28, (pasos(c), f, g)); igual(c, "automatico")
    n = c.rx.d.r_n(7); c.flags &= ~(4096 | 3 << 13); c.play(6); check("la app deja de pedirlo en marcha: vuelve al envio de siempre y sigue a 30", c.rx.d.r_n(7) == n and mide(c, 2)[0] > 28, pasos(c)); igual(c, "sin comprimir")
elif PARTE == "red":
    c = de(1, down=Red(loss=.01)); c.play(40); g = c.g(); f, p, l = mide(c, 3); check("con 1 % de perdidas: sigue a 30 y con la imagen bien", f > 27 and g["malas"] == 0, (f, g, pasos(c))); igual(c, "1 % de perdidas")
print("PARTE", PARTE, "correctas:", ok)
