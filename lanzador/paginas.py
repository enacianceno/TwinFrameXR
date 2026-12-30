# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Dibuja las pantallas de la TV y el icono. Todo es dibujo propio y texto: nada de Sony ni de los juegos.
import os, sys
from PIL import Image, ImageDraw, ImageFont
A = os.path.dirname(os.path.abspath(__file__)); F = "C:/Windows/Fonts/segoeui%s.ttf"; CY, VI, WH, GR, BG, DK = (0x22,0xe0,0xff), (0x9b,0x5c,0xff), (0xf2,0xf6,0xff), (0x9a,0xa6,0xbd), (0x0b,0x11,0x1d), (0x30,0x36,0x42)
def logo(g, x, y, s):
    L = round(26*s); R = 56*s; ax, ay = x-210*s, y+13*s; bx, by = x-60*s, ay+40*s; W, H = 270*s, 240*s; m = L/2
    r = lambda p, q, c: g.rounded_rectangle((p-m, q-m, p+W+m, q+H+m), R+m, outline=c, width=L)
    g.rounded_rectangle((bx, by, ax+W, ay+H), R*.4, fill=DK); r(ax, ay, CY); r(bx, by, VI)
    c = (ax+W-m-1, by-m-1, ax+W+m+1, by+m+1); g.rectangle((ax+W-m, by-m-2, ax+W+m, by+m+2), fill=CY)      # aqui pasa por delante el primero
def fnt(z, b=False): return ImageFont.truetype(F % ("b" if b else ""), z)
def pagina(t, d, col):
    k = 2; im = Image.new("RGB", (1920*k, 1080*k), BG); g = ImageDraw.Draw(im); logo(g, 960*k, 170*k, 1.0*k); n, x = "TwinFrame", "XR"; f = fnt(92*k, True); w = g.textlength(n+x, f); g.text((960*k-w/2, 510*k), n, WH, f); g.text((960*k-w/2+g.textlength(n, f), 510*k), x, VI, f)
    for s, y, z, c, b in ((t, 690, 64, col, True), (d, 790, 42, WH, False), ("by OneLunchMan  ·  Proyecto casero independiente", 1000, 28, GR, False)): f = fnt(z*k, b); g.text((960*k-g.textlength(s, f)/2, y*k), s, c, f)
    return im.resize((1920, 1080), Image.LANCZOS)
P = [("READY", "Listo", "Elige el juego desde TwinFrameXR en tu Quest", CY), ("OPENING", "Abriendo el juego…", "Ten encendido el DualShock 4", CY), ("REFUSED", "No se pudo abrir", "Ábrelo desde el menú de la PS4", (0xff,0xb3,0x6b)), ("NONET", "Sin conexión con la Quest", "Revisa la red de la PS4 y vuelve a abrir TwinFrameXR", (0xff,0xb3,0x6b))]
ims = [pagina(*p[1:]) for p in P]; todo = Image.new("RGB", (1920, 1080*len(ims))); [todo.paste(i, (0, 1080*n)) for n, i in enumerate(ims)]
pal = todo.quantize(16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
q = [i.quantize(palette=pal, dither=Image.Dither.NONE) for i in ims]; c = pal.getpalette()[:48]; c += [0]*(48-len(c)); out = ["// paginas.h: hecho por paginas.py. Tramos: cantidad y color.", "#pragma once", "#include <stdint.h>", "enum { " + ", ".join("PG_"+p[0] for p in P) + " };", "static const uint32_t pg_pal[16] = { " + ", ".join("0xff%02x%02x%02x" % tuple(c[i*3:i*3+3]) for i in range(16)) + " };"]
for n, i in enumerate(q):
    b = i.tobytes(); o = bytearray(); k = 0
    while k < len(b):
        e = k
        while e < len(b) and b[e] == b[k] and e-k < 65535: e += 1
        r = e-k; o += bytes([(r-1) << 4 | b[k]]) if r < 16 else bytes([0xf0 | b[k], r & 255, r >> 8]); k = e
    out.append("static const uint8_t pg_%d[%d] = { %s };" % (n, len(o), ",".join(map(str, o))))
out.append("static const uint8_t *const pg_data[%d] = { %s };" % (len(P), ", ".join("pg_%d" % i for i in range(len(P))))); open(os.path.join(A, "paginas.h"), "w", newline="\n").write("\n".join(out)+"\n")
ic = Image.new("RGB", (1024, 1024), BG); g = ImageDraw.Draw(ic); logo(g, 512, 170, 1.75); f = fnt(130, True); w = g.textlength("TwinFrameXR", f); g.text((512-w/2, 740), "TwinFrame", WH, f); g.text((512-w/2+g.textlength("TwinFrame", f), 740), "XR", VI, f); ic.resize((512, 512), Image.LANCZOS).save(os.path.join(A, "sce_sys", "icon0.png"))
if len(sys.argv) > 1: q[0].convert("RGB").save(os.path.join(sys.argv[1], "tv0.png")); q[2].convert("RGB").save(os.path.join(sys.argv[1], "tv2.png"))
