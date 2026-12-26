# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Convierte los pares guardados por psvr_probe v1.23 en PNG y mide si la imagen gira con la cabeza. Solo lee los .raw.
Uso: python ojos_a_png.py <carpeta_salida> <ojos_par1.raw> [<ojos_par2.raw>]"""
import datetime, math, os, struct, sys
import numpy as np
from PIL import Image, ImageDraw
HDR = "<8sIIIIQQQ2Q16I8f7f7ff4f2f7I4Q"

def leer(ruta):
    d = open(ruta, "rb").read()
    v = struct.unpack_from(HDR, d, 0)
    if v[0] != b"PSVRQOJO" or v[1] != 1 or v[2] != 512: raise SystemExit(f"{ruta}: no es un par de imagenes")
    h = dict(par=v[3], fotograma=v[4], t=v[5], unix=v[6], bytes=v[7], dir=v[8:10], desc=(v[10:18], v[18:26]), uv=(v[26:30], v[30:34]), pose=v[34:41],
             cabeza=v[41:48], giro=v[48], fov=v[49:53], ojo=v[53:55], latencia=v[55], flip=v[56], intentos=v[57], retenido=v[58], pose_ok=v[59],
             cambios=v[60], hilos=v[61], t1=v[62], t2=v[63], siguiente=v[64], devuelta=v[65])
    n = h["bytes"]
    if len(d) != 512 + 2 * n + 32: raise SystemExit(f"{ruta}: incompleto, {len(d)} bytes")
    mg, suma, total, _ = struct.unpack("<8sQQQ", d[-32:])
    q = np.frombuffer(d, "<u8", 2 * n // 8, 512)
    s = 0; m = (1 << 64) - 1
    for w in q.tolist(): s = ((s << 1 | s >> 63) + w) & m
    if mg != b"FIN_OJOS" or total != 2 * n or s != suma: raise SystemExit(f"{ruta}: la suma no coincide; archivo danado")
    h["raw"] = [np.frombuffer(d, np.uint8, n, 512 + e * n) for e in (0, 1)]
    return h

def textura(t):
    return dict(ancho=(t[2] & 0x3fff) + 1, alto=(t[2] >> 14 & 0x3fff) + 1, paso=(t[4] >> 13 & 0x3fff) + 1, formato=t[1] >> 20 & 0x3f, numero=t[1] >> 26 & 0xf,
                mosaico=t[3] >> 20 & 0x1f, canales=[t[3] >> 3 * i & 7 for i in range(4)])

# Orden de los puntos en memoria. PS4 normal: 8 canales de memoria, 16 bancos, bloque de 8x8, celda grande de 128x64 para 32 bits.
# Hechos de interfaz del hardware; mismas reglas que describe shadPS4 (tiling.comp). Codigo propio.
def direcciones(w, h, paso, aspecto=2, pantalla=True):
    x, y = np.meshgrid(np.arange(w, dtype=np.uint32), np.arange(h, dtype=np.uint32))
    b = lambda v, i: v >> i & 1
    orden = (b(x, 0), b(x, 1), b(y, 0), b(x, 2), b(y, 1), b(y, 2)) if pantalla else (b(x, 0), b(y, 0), b(x, 1), b(y, 1), b(x, 2), b(y, 2))
    p = sum(o << i for i, o in enumerate(orden))
    cw, ch = 64 * aspecto, 128 // aspecto
    bloque = (y // ch) * (paso // cw) + x // cw
    canal = (b(x, 3) ^ b(y, 3) ^ b(x, 4)) | (b(x, 4) ^ b(y, 4)) << 1 | (b(x, 5) ^ b(y, 5)) << 2
    tx, ty = x // 64, y // 8
    banco = (b(tx, 0) ^ b(ty, 3)) | (b(tx, 1) ^ b(ty, 2) ^ b(ty, 3)) << 1 | (b(tx, 2) ^ b(ty, 1)) << 2 | (b(tx, 3) ^ b(ty, 0)) << 3
    return (p * 4 | canal << 8 | banco << 11).astype(np.int64) + (bloque.astype(np.int64) << 15)

def rugosidad(im):
    a = im[..., :3].astype(np.int32)
    return float(np.abs(np.diff(a, axis=0)).mean() + np.abs(np.diff(a, axis=1)).mean())

def imagen(h, e):
    """Imagen RGBA y como se ordeno. Se prueban todas las variantes y gana la mas continua: comprueba la regla con los datos."""
    k = textura(h["desc"][e]); raw = h["raw"][e]
    if k["formato"] != 10: raise SystemExit(f"formato {k['formato']}: solo se sabe convertir 8_8_8_8")
    pal = raw[:len(raw) // 4 * 4].view("<u4"); hechas = {}
    def pon(nombre, dirs):
        if dirs.max() // 4 < len(pal): hechas[nombre] = pal[dirs // 4].copy().view(np.uint8).reshape(k["alto"], k["ancho"], 4)
    for asp in (2, 1, 4):
        for pant in (True, False): pon(f"celda {64 * asp}x{128 // asp}, bloque {'pantalla' if pant else 'textura'}", direcciones(k["ancho"], k["alto"], k["paso"], asp, pant))
    yy, xx = np.mgrid[:k["alto"], :k["ancho"]]; pon("lineal", (yy * k["paso"] + xx) * 4)
    val = {n: rugosidad(i) for n, i in hechas.items()}; mejor = min(val, key=val.get)
    im = hechas[mejor]; sal = np.empty_like(im)
    for c in range(4): s = k["canales"][c]; sal[..., c] = im[..., s - 4] if s >= 4 else 255 * (s == 1)
    return sal, mejor, val, k

def rota(im1, uv, yaw):
    """Imagen 1 tal como se veria con la cabeza girada `yaw` grados mas (positivo = izquierda). NaN fuera."""
    alto, ancho = im1.shape; a = math.radians(yaw); c, s = math.cos(a), math.sin(a)
    u, v = np.meshgrid((np.arange(ancho) + .5) / ancho, (np.arange(alto) + .5) / alto)
    tx, ty = (u - uv[2]) / uv[0], (v - uv[3]) / uv[1]
    X, Z = tx * c - s, -tx * s - c                          # giro alrededor de y de la direccion (tx, ty, -1)
    with np.errstate(divide="ignore", invalid="ignore"): u1, v1 = uv[2] + uv[0] * (X / -Z), uv[3] + uv[1] * (ty / -Z)
    i, j = np.floor(u1 * ancho), np.floor(v1 * alto); ok = (Z < -.05) & (i >= 0) & (i < ancho) & (j >= 0) & (j < alto)
    r = np.full(im1.shape, np.nan); r[ok] = im1[j[ok].astype(int), i[ok].astype(int)]
    return r

def parecido(a, b):
    ok = ~np.isnan(a) & ~np.isnan(b)
    if ok.sum() < a.size * .15: return -1
    p, q = a[ok] - a[ok].mean(), b[ok] - b[ok].mean(); d = math.sqrt((p * p).sum() * (q * q).sum())
    return float((p * q).sum() / d) if d else 0

def detalle(im, r=9, f=4):
    """Imagen reducida, sin el marco negro (NaN) y sin los degradados suaves: ninguno de los dos gira con la cabeza y falsearian la medida."""
    g = im[..., :3].astype(float).mean(axis=2); h, w = g.shape[0] // f, g.shape[1] // f
    c = g[:h * f, :w * f].reshape(h, f, w, f); g = c.mean(axis=(1, 3)); ok = c.max(axis=(1, 3)) > 3
    def caja(a):
        s = np.pad(np.pad(a, r, mode="constant").cumsum(0).cumsum(1), ((1, 0), (1, 0))); k = 2 * r + 1
        return s[k:, k:] - s[:-k, k:] - s[k:, :-k] + s[:-k, :-k]
    n = caja(ok.astype(float)); lejos = n >= (2 * r + 1) ** 2 - .5        # lejos del marco
    return np.where(lejos, g - caja(np.where(ok, g, 0)) / np.maximum(n, 1), np.nan)

def mide_giro(im1, im2, uv):
    a, b = detalle(im1), detalle(im2)
    v = {g: parecido(rota(a, uv, g), b) for g in np.arange(-30, 30.01, .5)}
    g = max(v, key=v.get); return float(g), v[g], v[0.0]

def main(sal, rutas):
    os.makedirs(sal, exist_ok=True); pares = []
    for ruta in rutas:
        h = leer(ruta); hora = datetime.datetime.fromtimestamp(h["unix"] / 1e6).strftime("%d-%m-%Y %H:%M:%S.%f")[:-3] if h["unix"] else "?"
        ims = []
        for e in (0, 1):
            im, modo, val, k = imagen(h, e); ims.append(im); nom = "der" if e else "izq"
            Image.fromarray(im[..., :3]).save(os.path.join(sal, f"par{h['par']}_{nom}.png"))
            seg = sorted(val.values()); print(f"par {h['par']} {nom}: {k['ancho']}x{k['alto']} mosaico={k['mosaico']} orden=[{modo}] continuidad={val[modo]:.2f} la siguiente={seg[1]:.2f} canales={k['canales']}")
        w = ims[0].shape[1]; al = ims[0].shape[0]; hoja = Image.new("RGB", (2 * w + 20, al + 60), (30, 30, 30)); hoja.paste(Image.fromarray(ims[0][..., :3]), (0, 60)); hoja.paste(Image.fromarray(ims[1][..., :3]), (w + 20, 60))
        ImageDraw.Draw(hoja).text((10, 10), f"PAR {h['par']}  fotograma {h['fotograma']}  {hora}  giro {h['giro']:.1f} grados   IZQUIERDO | DERECHO", fill="white", font_size=28)
        hoja.save(os.path.join(sal, f"par{h['par']}_juntos.png"))
        f = [round(2 * math.degrees(math.asin(max(-1, min(1, h["pose"][4])))), 2), [round(x, 4) for x in h["pose"][:3]]]
        print(f"  hora={hora} fotograma={h['fotograma']} giro_pedido={h['giro']:.2f} giro_que_uso_el_juego={f[0]} posicion={f[1]} postura_ok={h['pose_ok']}")
        print(f"  tangentes fuera/dentro/arriba/abajo={[round(x, 5) for x in h['fov']]} uv_izq={[round(x, 4) for x in h['uv'][0]]} uv_der={[round(x, 4) for x in h['uv'][1]]}")
        print(f"  copia={(h['t2'] - h['t1']) / 1000:.2f} ms hilos={h['hilos']} intentos={h['intentos']} retenido={'SI' if h['retenido'] else 'NO'} etiqueta_retrasada={max(0, h['devuelta'] - h['siguiente']) / 1000 if h['siguiente'] else 0:.2f} ms cambios={h['cambios']}")
        pares.append((h, ims))
    res = []
    if len(pares) == 2:
        (h1, a), (h2, b) = pares; pedido = h2["giro"] - h1["giro"]
        for e in (0, 1):
            g, c, c0 = mide_giro(a[e], b[e], h1["uv"][e]); res.append(g)
            print(f"giro medido en la imagen, ojo {'der' if e else 'izq'}: {g:.1f} grados (pedido {pedido:.1f}); parecido {c:.3f}, sin girar {c0:.3f} -> {'LA IMAGEN SIGUE A LA CABEZA' if abs(g - pedido) <= 2 and c > .3 and c > c0 + .1 else 'NO DEMOSTRADO'}")
    return res

if __name__ == "__main__":
    if len(sys.argv) not in (3, 4): raise SystemExit(__doc__)
    main(sys.argv[1], sys.argv[2:])
