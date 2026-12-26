# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""La laptop hace de PS4 para probar la app de la Quest por WiFi sin tocar la consola.
Suena un acorde suave y un pitido por segundo si la app pide sonido; de los segundos 20 a 30 de cada minuto imita una carga (pantalla plana).
Uso: python ps4_imitada.py [segundos] [nivel 1-5] [retraso_ms]     (--prueba: comprobacion en el propio PC, sin Quest)
Antes, una vez: python pruebas/ejecuta.py simulador   (compila lo que necesita)
Solo contesta a direcciones de la red local que envien la marca correcta. Se cierra solo."""
import ctypes as C, math, os, socket, struct, sys, time, numpy as np
from PIL import Image
AQUI = os.path.dirname(os.path.abspath(__file__)); T = os.environ.get("TFXR_DLL", os.path.join(AQUI, "..", "build", "pruebas")); sys.path.insert(0, os.path.join(AQUI, "..", "pruebas")); W, H, N = 1152, 1296, 768; KEY = 0x5133535032353132
UV = [0.4186244308948517, 0.3959229588508606, 0.5054596662521362, 0.5, 0.4186244308948517, 0.3959229588508606, 0.4945403039455414, 0.5]
import escena
def cubos():                                           # la escena inventada delante; alrededor, rejilla cada 15 grados
    out = []; s = (np.arange(N) + .5) / N * 2 - 1
    for e in (0, 1):
        im = escena.ojo(e); k = UV[e * 4:]
        for f in range(6):
            m = f // 2; d = np.zeros((N, N, 3)); d[..., m] = -1 if f & 1 else 1; d[..., (m + 1) % 3] = s[None, :]; d[..., (m + 2) % 3] = s[:, None]; x, y, z = d[..., 0], d[..., 1], d[..., 2]
            lon = np.degrees(np.arctan2(x, -z)); lat = np.degrees(np.arctan2(y, np.hypot(x, z))); g = np.minimum(np.abs((lon + 7.5) % 15 - 7.5) * np.cos(np.radians(lat)), np.abs((lat + 7.5) % 15 - 7.5)) < .35
            c = np.where(g[..., None], np.where(x[..., None] > 0, [90, 160, 90], [90, 120, 190]), [18, 20, 26]).astype(np.uint8); fr = z < -.05; zz = np.where(fr, -z, 1)
            u = np.where(fr, x / zz * k[0] + k[2], -1); v = np.where(fr, -y / zz * k[1] + k[3], -1); ok = ((u - k[2]) * W) ** 2 + ((v - k[3]) * H) ** 2 < (H / 2 - 12) ** 2; ok &= (u >= 0) & (u < 1) & (v >= 0) & (v < 1)
            c[ok] = im[(v[ok] * H).astype(int), (u[ok] * W).astype(int)]; out.append(c)
    return np.ascontiguousarray(np.stack(out))
class Ps4:
    def __init__(p, cub, nivel):
        p.d = C.CDLL(os.path.join(T, "tx.dll")); p.c = cub; p.n = nivel; p.b = C.create_string_buffer(2048); p.uv = (C.c_float * 8)(*UV)
        p.d.t_draw.argtypes = [C.c_void_p, C.c_uint32, C.c_uint32, C.c_uint32, C.c_uint32, C.c_void_p, C.c_void_p, C.c_uint32, C.c_uint32]
    def draw(p, q, frame, seq): return p.d.t_draw(p.c.ctypes.data, N, p.n, W, H, p.uv, (C.c_float * 4)(*q), frame, seq)
    def pkt(p, i, r=18000, a=20000): n = p.d.t_packet(i, p.b, r, a); return p.b.raw[:n]
def plana():                                           # pantalla de carga inventada: sin nada del juego
    from PIL import ImageDraw; im = Image.new("RGB", (480, 270), (14, 18, 30)); g = ImageDraw.Draw(im)
    for x in range(0, 480, 40): g.line((x, 0, x, 270), fill=(28, 36, 58))
    g.rectangle((6, 6, 473, 263), outline=(120, 160, 220)); g.text((170, 110), "CARGA DE PRUEBA", fill=(235, 240, 250)); g.rectangle((120, 150, 360, 162), outline=(200, 210, 230)); g.rectangle((122, 152, 270, 160), fill=(90, 170, 240)); return np.ascontiguousarray(np.asarray(im))
def sonido(pos):                                       # 256 muestras estereo
    p = np.arange(pos, pos + 256); t = p / 48000; x = sum(np.sin(2 * np.pi * f * t) for f in (220, 277, 330)) * 900; q = p % 48000; x += np.where(q < 2400, 6000 * np.sin(2 * np.pi * 880 * t) * np.sin(np.pi * np.minimum(q, 2400) / 2400), 0)
    return np.stack([x, x], 1).astype("<i2").tobytes()
def cabeza(b):
    if len(b) != 80: return None
    m, seq, key, t = struct.unpack_from("<IIQQ", b); q = struct.unpack_from("<4f", b, 24); x = struct.unpack_from("<6I", b, 40)
    return (seq, q, x) if m == 0x31485150 and key == KEY and .98 < sum(v * v for v in q) < 1.02 else None
def privada(a): p = [int(x) for x in a.split(".")]; return p[0] in (10, 127) or p[:2] == [192, 168] or (p[0] == 172 and 16 <= p[1] < 32)
def sirve(seg, nivel, retraso, puerto=9777, host="0.0.0.0", para=lambda: False, di=print):
    ps = Ps4(cubos(), nivel); s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind((host, puerto)); s.setblocking(False); s.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 1 << 20)
    quien = cab = None; ult = fuera = 0; fr = 0; cola = []; t0 = time.perf_counter(); sig = t0; rep = t0; nh = env = 0; car = plana(); son = 0; st = t0; ns = 0; di("esperando a la Quest en el puerto", puerto, flush=True)
    while (t := time.perf_counter()) - t0 < seg and not para():
        while True:
            try: b, a = s.recvfrom(256)
            except (BlockingIOError, ConnectionResetError): break
            h = cabeza(b)
            if h and privada(a[0]) and (quien in (None, a) or t - ult > .3):
                if quien != a: di("Quest conectada", flush=True)
                quien = a; cab = h; ult = t; nh += 1; fl = h[2][0]; lv = fl >> 4 & 7
                if lv and lv != ps.n: ps.n = lv; di(f"{t - t0:5.0f} s  BOTON: nivel {lv}", flush=True)
                if fl & 1 and t > fuera: fuera = t + 5; cola.clear(); di(f"{t - t0:5.0f} s  BOTON: SALIDA pedida; 5 s sin imagen", flush=True)
        if not (quien and cab[2][0] & 2 and t - ult < 2): st = t
        while t - st >= 256 / 48000:                   # cada trozo y su copia 16 ms despues, como el plugin
            for k in (son, son - 768):
                if k >= 0:
                    ns += 1
                    try: s.sendto(struct.pack("<IIQQHHI", 0x31415150, k, KEY, int((st + (k - son) / 48000) * 1e6), 256, 0, ns) + sonido(k), quien)
                    except BlockingIOError: pass
            son += 256; st += 256 / 48000
        carga = 20 <= (t - t0) % 60 < 30
        if quien and t > fuera and t - ult < .3 and t >= sig: sig = max(sig + (1 / 15 if carga else 1 / 30), t); fr += 2; cola.append((t + retraso / 1000, None if carga else cab, fr, t))
        if cola and t >= cola[0][0]:
            _, h, f, ti = cola.pop(0)
            try:
                for i in range(ps.draw(h[1], f, h[0]) if h else ps.d.t_flat(car.ctypes.data_as(C.c_void_p), f)): b = bytearray(ps.pkt(i)); struct.pack_into('<Q', b, 100, int(ti * 1e6)); s.sendto(b, quien); env += 1
            except BlockingIOError: di(f"{t - t0:5.0f} s  WIFI DE LA LAPTOP ATASCADO: imagen descartada", flush=True)
        if t - rep > 5 and quien: x = cab[2]; di(f"{t - t0:5.0f} s  cabezas/s {nh / (t - rep):.0f}  imagenes vistas {x[4]}  paquetes recibidos {x[2]} perdidos {x[3]}  retraso medido {x[5] / 1000:.0f} ms", flush=True); rep = t; nh = 0
        time.sleep(.0005)
    s.close(); return env
if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if x != "--prueba"]
    if "--prueba" not in sys.argv: sirve(float(a[0]) if a else 300, int(a[1]) if len(a) > 1 else 3, float(a[2]) if len(a) > 2 else 35); sys.exit()
    # comprobacion: el receptor de la app, con giro conocido, debe ver el mundo quieto
    rx = C.CDLL(os.path.join(T, "rx.dll")); rx.r_px.restype = C.c_void_p; rx.r_when.restype = C.c_uint64; rx.r_q.restype = C.c_float
    rx.r_packet.argtypes = [C.c_char_p, C.c_int32, C.c_uint64]; rx.r_head.argtypes = [C.c_char_p, C.c_uint32, C.c_uint64, C.c_void_p, C.c_uint32, C.c_uint32]
    import subprocess; h = subprocess.Popen([sys.executable, "-c", f"import sys; sys.path.insert(0, {AQUI!r}); import ps4_imitada as p; p.sirve(22, 3, 35, 9779, '127.0.0.1')"]); time.sleep(9)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("127.0.0.1", 0)); s.setblocking(False); s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20); seq = vis = 0; lat = []; e = []; t0 = time.perf_counter(); sig = t0
    while (t := time.perf_counter()) - t0 < 8:
        us = int(t * 1e6)
        if t >= sig: sig += 1 / 90; seq += 1; y = math.radians(40 * math.sin(t)) / 2; b = C.create_string_buffer(80); rx.r_head(b, seq, us, (C.c_float * 4)(0, math.sin(y), 0, math.cos(y)), 0, 0); s.sendto(b.raw, ("127.0.0.1", 9779))
        try:
            b = s.recv(2048)
            if rx.r_packet(b, len(b), us): vis += 1; w = rx.r_when(rx.r_n(6)); lat.append((us - w) / 1000); q = [rx.r_q(i) for i in range(4)]
        except (BlockingIOError, ConnectionResetError): time.sleep(.0003)
    h.kill(); h.wait(); lat.sort(); im = [np.frombuffer(C.string_at(rx.r_px(o, 0), 448 * 512 * 4), np.uint8).reshape(448, 512, 4)[:324, :288, :3] for o in (0, 1)]
    Image.fromarray(np.hstack(im)).save(os.path.join(T, "prueba.png")); print("imagenes", vis, "perdidos", rx.r_n(1), "retraso ms mediana %.0f peor %.0f" % (lat[len(lat) // 2], lat[-1]), "giro final %.1f" % math.degrees(2 * math.atan2(q[1], q[3]))); print("CORRECTO" if vis > 220 and rx.r_n(1) == 0 else "FALLO")
