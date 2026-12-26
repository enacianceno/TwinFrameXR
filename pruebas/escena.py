# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Imagenes inventadas para las pruebas: una escena geometrica por ojo, generada con formulas. No contiene nada de ningun juego.
ojo(e): 1152x1296 RGB. crudo(e): los mismos puntos en el orden de memoria de la PS4 (B, G, R, A)."""
import functools, os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts"))
W, H = 1152, 1296
UV = ((.4186244, .3959230, .5054597, .5), (.4186244, .3959230, .4945403, .5))      # escala y centro de cada ojo

@functools.lru_cache(None)
def _ojo(e):
    kx, ky, cx, cy = UV[e]; u, v = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H) + .5) / H); x, y = (u - cx) / kx, (cy - v) / ky
    az = np.degrees(np.arctan(x)) + (1.5 if e else -1.5); el = np.degrees(np.arctan2(y, np.hypot(1, x)))       # algo de separacion entre ojos
    im = np.stack([70 + 1.1 * el, 90 + .9 * el, 125 + 1.2 * el], 2)                                              # cielo
    suelo = el < -8; p = 6 / np.maximum(np.tan(np.radians(np.maximum(-el, 1))), .05); q = p * np.tan(np.radians(az))
    losa = (np.floor(p / 6) + np.floor(q / 6)) % 2 == 0; im[suelo] = np.where(losa[suelo][:, None], [96, 92, 86], [70, 68, 66])
    for a, b, r, c in ((-18, 6, 7, (210, 120, 60)), (3, 2, 9, (70, 170, 190)), (22, 9, 6, (190, 190, 90)), (-34, -4, 6, (150, 90, 180))):   # esferas
        d2 = ((az - a) ** 2 + (el - b) ** 2) / r ** 2; m = d2 < 1; luz = .35 + .65 * np.sqrt(np.maximum(1 - d2, 0)); im[m] = (np.array(c)[None, :] * luz[m][:, None])
    marca = (np.abs(az) < 12) & (np.abs(el + 15) < 3); im[marca] = np.where((np.floor(az[marca]) % 2 == 0)[:, None], [200, 205, 210], [60, 70, 90])      # rayas finas en el centro
    im[((u - cx) * W) ** 2 + ((v - cy) * H) ** 2 > (H / 2 - 12) ** 2] = 0                                      # fuera del circulo, negro
    im = im.clip(0, 255).astype(np.uint8); im.setflags(write=False); return im

def ojo(e): return _ojo(e).copy()

def crudo(e):
    import ojos_a_png as o
    d = o.direcciones(W, H, W, 2, True); m = np.zeros(W * 1344, "<u4"); a = np.full((H, W, 4), 255, np.uint8); a[..., :3] = _ojo(e)[..., ::-1]
    m[d // 4] = a.view("<u4")[..., 0]; return m.tobytes()

def varias():
    """Tamanos multiplos de 4 para los compresores ETC2: (nombre, imagen)."""
    from PIL import Image
    r = []
    for w in (960, 1152):
        for e in (0, 1): im = Image.fromarray(ojo(e)); r.append((f"escena{e}_{w}", np.asarray(im.resize((w, w * H // W), Image.LANCZOS) if w != W else im)))
    return r
