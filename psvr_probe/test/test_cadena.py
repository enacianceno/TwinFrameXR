# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Cadena minima (v1.26, T3w) de punta a punta en el PC: juego simulado con una escena inventada (pruebas/escena.py) -> lectura y compresion -> WiFi simulado -> receptor de la Quest -> giro de vuelta.
# Se ejecuta con las definiciones comunes de test_hooks.py delante: python pruebas/ejecuta.py cadena
import heapq, random, numpy as np, ctypes as C
import ojos_a_png as OP
TMP = os.environ["TMP"]; RXD = os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])), "rx.dll"); UVR = [0.4186244308948517, 0.3959229588508606, 0.5054596662521362, 0.5, 0.4186244308948517, 0.3959229588508606, 0.4945403039455414, 0.5]
RAW = [open(TMP + f"/ojo{e}.raw", "rb").read() for e in (0, 1)]; IW, IH = 1152, 1296; DIR = OP.direcciones(IW, IH, IW, 2, True)
SENDF = C.CFUNCTYPE(C.c_int32, C.c_void_p, C.c_uint32, C.c_uint32, C.c_uint32); IPQ = 10 | 0 << 8 | 0 << 16 | 50 << 24; PRT = 0x1234
def real(e): return np.frombuffer(RAW[e], "<u4")[DIR // 4].view(np.uint8).reshape(IH, IW, 4)[..., [2, 1, 0]]
def yaw_q(deg): a = math.radians(deg) / 2; return [0.0, math.sin(a), 0.0, math.cos(a)]
def ang(q): return math.degrees(2 * math.atan2(q[1], q[3]))
class Rx:
    n = 0
    def __init__(r):
        p = TMP + "/sim/rx_%d_%d.dll" % (os.getpid(), Rx.n); Rx.n += 1; import shutil; shutil.copy(RXD, p); r.d = d = C.CDLL(p); d.r_when.restype = U; d.r_q.restype = C.c_float; d.r_px.restype = C.c_void_p
        d.r_packet.argtypes = [C.c_char_p, C.c_int32, U]; d.r_head.argtypes = [C.c_char_p, C.c_uint32, U, C.c_void_p, C.c_uint32, C.c_uint32]
    def head(r, seq, t, q, fl=0, lat=0): b = C.create_string_buffer(80); r.d.r_head(b, seq, t, (C.c_float * 4)(*q), fl, lat); return b.raw
    def img(r, e, z=0): nx, ny = r.d.r_n(13 + 2 * z), r.d.r_n(14 + 2 * z); return np.frombuffer(C.string_at(r.d.r_px(e, z), 448 * 512 * 4), np.uint8).reshape(448, 512, 4)[:ny, :nx, :3]
class Red:                                             # WiFi: retraso, variacion, perdidas y desorden; en cada sentido
    def __init__(n, ms=4, jit=3, loss=0.0, burst=0.0, seed=1): n.a = (ms, jit, loss, burst); n.r = random.Random(seed); n.q = []; n.k = 0; n.off = 0; n.down = False
    def put(n, t, data):
        ms, jit, loss, burst = n.a; n.k += 1
        if n.off > 0: n.off -= 1; return
        if n.r.random() < burst: n.off = n.r.randint(5, 40); return
        if n.down or n.r.random() < loss: return
        heapq.heappush(n.q, (t + int(1000 * (ms + n.r.random() * jit)), n.k, data))
    def get(n, t):
        o = []
        while n.q and n.q[0][0] <= t: o.append(heapq.heappop(n.q)[2])
        return o
MLA = 0; ML_POSE = [True]; ML_N = [1]
def ml_call(c):                                        # Ace Combat 7: capas de 0xa8 bytes y parte comun
    global MLA
    if os.environ.get('TFXR_JUEGO') == 'squadrons': return c.d.h_call(430, c.m.p, c.m.pose, c.f, 0, 0, 0)      # Squadrons entrega una sola imagen
    MLA = c.d.i_game(0) + 6400 * 8; C.memset(MLA, 0, 4 * 0xa8 + 64); g = c.m.p
    for k in range(ML_N[0]):
        b = MLA + k * 0xa8; C.memmove(b, g, 16); C.memmove(b + 0x20, g + 16, 8); C.memmove(b + 0x28, g + 24, 32); U.from_address(b + 0x78).value = 0
        if k: C.memmove(b, C.string_at(g + 8, 8) * 2, 16)          # la segunda capa, otra cosa: no debe salir
        if ML_POSE[0]: C.memmove(b + 0x48, c.m.pose, 28)
    k = MLA + 4 * 0xa8; C.memmove(k, g + 56, 8); C.c_uint32.from_address(k + 8).value = 18000
    r = c.d.h_call(430, MLA, ML_N[0], k, getattr(c, 'flip', c.f), 0, 0); assert r == 0, hex(r)
class Chain:
    """Juego a 60 con dos juegos de imagenes; dibuja con la cabeza que pidio; la Quest muestra a 90."""
    def __init__(c, fila=60, extra=0.0, down=None, up=None, hilos=3, win=240, yaw=lambda s: 0.0, quest=True, gpu=12.0):
        c.s = s = cv(win); c.d = d = s.d; proto(d); trk(s); d.e_mem(0)
        for n, t in (("k_eye", U), ("k_real0", U)): getattr(d, n).restype = t
        d.k_feed.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, C.c_uint32]
        c.dn = down or Red(); c.up = up or Red(seed=2); c.out = 0; c.fila = fila; c.hilos = hilos; c.extra = extra; c.gpu = gpu; c.yaw = yaw; c.quest = quest; c.rx = Rx(); c.seq = 0; c.lat = []; c.latd = []; c.err = []; c.lv = []; c.t0 = d.d_now(); c.nq = c.nw = c.nv = 0; c.pend = None; c.f = 0; c.fr = []; c.flags = 0; c.shown = 0; c.after = 0; c.stall = 0; c.paint = True; c.given = []
        def send(p, n, ip, port): assert ip == IPQ and port == PRT; c.dn.put(d.d_now(), C.string_at(p, n)); c.out += 1; return n
        c.cb = SENDF(send); d.k_init(c.cb)
        if quest: c.step(200)
        s.mode(VR120); c.m = Gm(s, w=32, h=32, pitch=32); c.lab = c.m.lab[:2]; (C.c_float * 8).from_address(c.m.p + 24)[:] = UVR
        for i in range(4): C.memmove(d.k_eye(i), RAW[i & 1], len(RAW[0]))
        c.desc = [[ts_(d.k_eye(2 * i + e), IW, IH, IW, tile=10) for e in (0, 1)] for i in (0, 1)]
        for i in (0, 1):
            for e in (0, 1): c.desc[i][e][3] |= 0xf2e
        for l in c.lab: U.from_address(l).value = 0
        ev(s); c.v0 = d.d_now()
    def now(c): return c.d.d_now()
    def step(c, ms):                                   # avanza de 0,2 en 0,2 ms repartiendo a cada uno lo suyo
        d = c.d; end = c.now() + int(ms * 1000)
        while c.now() < end:
            t = c.now()
            for b in c.up.get(t): d.k_feed(b, len(b), IPQ, PRT)
            if c.quest and t >= c.nq:                  # la app: pide postura prevista y la envia, a 90
                c.nq = t + 11111; c.seq += 1; c.up.put(t, c.rx.head(c.seq, t, yaw_q(c.yaw((t - c.t0) / 1e6)), c.flags, int(c.lat[-1] * 1000) if c.lat else 0))
                if c.pend: k, q, lv = c.pend; c.pend = None; w = c.rx.d.r_when(k); c.lv.append(lv); c.fr.append(t); w and c.lat.append((t + 11111 - w) / 1000)
            for b in c.dn.get(t) + [None]:
                if (c.rx.d.r_packet(b, len(b), t) if b else c.rx.d.r_tick(U(t))): c.shown += 1; c.pend = (c.rx.d.r_n(6), [c.rx.d.r_q(i) for i in range(4)], c.rx.d.r_n(7)); c.err.append(abs(abs(sum(a * b for a, b in zip(c.pend[1], c.pose_of.get(c.rx.d.r_n(5), c.pend[1])))) - 1))
            if t >= c.nw:                              # 3 hilos de lectura: cada fila cuesta lo suyo
                busy = 0
                for _ in range(c.hilos):
                    if d.k_state() == 1: busy += d.k_work() == 0
                    else: d.k_work()
                c.nw = t + (c.fila if d.k_state() == 1 else 300)
            if t >= c.nv: c.nv = t + 5000; d.w_tick(); d.h_tick()
            c.s.adv(.0002 if d.k_state() != 1 else c.fila / 1e6 / math.ceil(c.fila / 200))
    pose_of = {}
    def frame(c):
        d = c.d; i = c.f & 1; L = c.lab[i]; t0 = c.now(); c.pose_of = {} if c.f == 0 else c.pose_of
        while U.from_address(L).value: c.step(.5); c.stall += 1; assert c.stall < 5000, "juego colgado"
        r, o = head(c.s); o = [fl(x) for x in o]; c.given.append((t0, ang(o[36:40]) if r == 0 else None)); c.step(c.gpu + (c.extra if d.k_level() else 0))
        for e in (0, 1): (C.c_uint32 * 8).from_address(c.m.t[e])[:] = c.desc[i][e]
        U.from_address(L).value = 1
        if r == 0: (C.c_float * 7).from_address(c.m.pose)[:] = o[32:35] + o[36:40]; c.pose_of[c.f + 1] = o[36:40]
        U.from_address(c.m.p + 56).value = L; c.step(.6); ml_call(c); c.f += 1
        c.step(max(.01, (16683 - (c.now() - c.v0) % 16683) / 1000))
    def play(c, sec):
        e = c.now() + sec * 1e6
        while c.now() < e: c.frame()
        return c
def psnr(a, b): m = ((a.astype(float) - b) ** 2).mean(); return 10 * math.log10(255 ** 2 / m) if m else 99
def mean(v): return sum(v) / len(v) if v else float("nan")
# === PARTE 0: geometria, mosaico, compresion e imagen de cada nivel
s = new(1); d = s.d; g = [d.k_at(x, y, IW) for x, y in ((0, 0), (5, 3), (129, 77), (1151, 1295), (640, 512), (333, 999))]; check("direccion de cada punto igual que la que ordeno las imagenes reales", g == [int(DIR[y, x]) for x, y in ((0, 0), (5, 3), (129, 77), (1151, 1295), (640, 512), (333, 999))], g)
rr = random.Random(3); check("y en 20 000 puntos al azar", all(d.k_at(x, y, IW) == DIR[y, x] for x, y in ((rr.randrange(IW), rr.randrange(IH)) for _ in range(20000))))
o3 = (C.c_uint32 * 3)(); f8 = (C.c_float * 8)(*UVR); d.k_geo.argtypes = [C.c_uint32] * 3 + [C.c_void_p, C.c_void_p]; geo = {}
for l in (1, 2, 3, 4, 5): assert d.k_geo(l, IW, IH, f8, o3); geo[l] = list(o3)
check("niveles: menos bloques que el maximo y ninguna fila mas ancha que la memoria de trabajo", all(v[0] < 24576 and v[1] <= 320 and v[2] <= 128 for v in geo.values()), geo)
print("bloques por nivel", geo, "Mbit/s a 30:", {l: round((v[0] * 8 + (v[0] + 159) // 160 * 154) * 8 * 30 / 1e6, 1) for l, v in geo.items()})
check("nivel o tamano imposible: se rechaza", not d.k_geo(0, IW, IH, f8, o3) and not d.k_geo(6, IW, IH, f8, o3) and not d.k_geo(1, 8, 8, f8, o3) and not d.k_geo(1, 5000, 1296, f8, o3))
R0 = Rx(); d.k_enc.restype = U; d.k_enc.argtypes = [C.c_char_p]; R0.d.r_dec.argtypes = [U, C.c_char_p]
def techo(im): return np.vstack([np.hstack([codec(im[y:y + 4, x:x + 4, :3].reshape(16, 3)).reshape(4, 4, 3) for x in range(0, im.shape[1], 4)]) for y in range(0, im.shape[0], 4)])
def codec(px): b = C.create_string_buffer(64); R0.d.r_dec(d.k_enc(px.astype(np.uint8).tobytes()), b); return np.frombuffer(b.raw, np.uint8).reshape(16, 4)[:, :3].astype(int)
e1 = max(np.abs(codec(np.tile(c, (16, 1))) - c).max() for c in np.random.default_rng(1).integers(0, 256, (300, 3))); check("color liso: error de 5 como mucho", e1 <= 5, e1)
ra = np.linspace(0, 255, 16)[:, None] * [1, .5, 0] + [0, 60, 255 * 0]; rb = ra.copy(); rb[:, 2] = 255 - ra[:, 0]; check("degradados, tambien con canales opuestos", np.abs(codec(ra) - ra).max() < 50 and np.abs(codec(rb) - rb).max() < 50, (np.abs(codec(ra) - ra).max(), np.abs(codec(rb) - rb).max()))
from PIL import Image
for l in (1, 2, 3, 4, 5):
    c = Chain(); c.play(.3); c.nv = 1 << 62
    for _ in range(12): c.d.k_setlevel(l); c.frame()
    ref = real(0).astype(float); im = c.rx.img(0); st = 4 if l == 3 else 8; box = ref[:im.shape[0] * st, :im.shape[1] * st].reshape(im.shape[0], st, im.shape[1], st, 3).mean((1, 3)); q = psnr(im, box)
    full = np.asarray(Image.fromarray(im).resize((IW, IH), Image.BILINEAR)).copy()
    if c.rx.d.r_n(7) in (2, 4, 5): k = c.rx.img(0, 1); cw, ch = (288, 320) if l == 4 else (384, 432); x0, y0 = (IW - cw) // 2 & ~7, (IH - ch) // 2 & ~7; full[y0:y0 + ch, x0:x0 + cw] = np.asarray(Image.fromarray(k).resize((cw, ch), Image.BILINEAR)); qz = [psnr(np.asarray(Image.fromarray(c.rx.img(e, 1)).resize((cw, ch), Image.BILINEAR)), real(e)[y0:y0 + ch, x0:x0 + cw]) for e in (0, 1)]; print("centro nivel", l, "dB", [round(x, 1) for x in qz]); top = [psnr(techo(real(e)[y0:y0 + ch, x0:x0 + cw]), real(e)[y0:y0 + ch, x0:x0 + cw]) for e in (0, 1)] if l >= 4 else [20, 20]; print("maximo del compresor", [round(x, 1) for x in top]); check("centro en su sitio y de cada ojo; en el 4 y el 5, tan bueno como permite el compresor", all(a > b - .1 for a, b in zip(qz, top)), (qz, top))
    Image.fromarray(full).save(TMP + f"/cad_nivel{l}.png"); mir = [psnr(c.rx.img(e), real(e)[:im.shape[0] * st, :im.shape[1] * st].reshape(im.shape[0], st, im.shape[1], st, 3).mean((1, 3))) for e in (0, 1)]
    check(f"nivel {l}: la imagen que llega a la Quest es la de la escena, cada ojo la suya", c.rx.d.r_n(7) == l and min(mir) > 22, (c.rx.d.r_n(7), mir))
# === PARTE 1: prueba completa de 184 s, WiFi normal
yaw = lambda s: 35 * math.sin(s * .9)
c = Chain(yaw=yaw, down=Red(loss=.003), up=Red(loss=.003, seed=5)).play(105); d = c.d; s = c.s; r = s.do("h_summary"); L = sorted(c.lat)
check("los niveles pasan por orden 1, 2, 3 y luego elige el mayor", [k for i, k in enumerate(c.lv) if i == 0 or k != c.lv[i - 1]][:4] == [1, 2, 3] and d.k_auto() == 3 and "CADENA elige nivel=3" in s.out, (sorted(set(c.lv)), d.k_auto()))
check("la postura que llega con cada imagen es la que uso el juego para dibujarla", max(c.err) < 1e-6 and len(c.err) > 1500, (max(c.err), len(c.err)))
gv = [g for t, g in c.given if g is not None]; check("el juego recibe el giro de la Quest", max(gv) > 34 and min(gv) < -34)
dif = [abs(g - yaw((t - c.t0) / 1e6 - .012)) for t, g in c.given[60:] if g is not None]; check("con menos de 1 grado de retraso de red", sorted(dif)[len(dif) // 2] < 1 and max(dif) < 3, (sorted(dif)[len(dif) // 2], max(dif)))
print("retraso cabeza -> imagen simulado, ms: mediana %.0f, p95 %.0f, peor %.0f" % (L[len(L) // 2], L[int(.95 * len(L))], L[-1])); check("retraso medido por la app: entre 40 y 120 ms", 40 < L[len(L) // 2] < 120 and L[-1] < 200, (L[0], L[len(L) // 2], L[-1]))
iv = [(b - a) / 1000 for a, b in zip(c.fr, c.fr[1:]) if b - a < 200000]; check("entre 24 y 31 imagenes por segundo con perdidas del 0,3 % (las incompletas no se ensenan)", 24 < 1000 / mean(iv) < 31, 1000 / mean(iv))
check("el juego no espera por nosotros y no se le envia ningun aviso", c.stall == 0 and d.w_wakes() == 0 and d.m_busy() == 0 and d.k_n(2) == 0, (c.stall, d.k_n(2)))
check("0,3 % de perdidas: contadas", .001 < c.rx.d.r_n(1) / c.rx.d.r_n(0) < .008, c.rx.d.r_n(1) / c.rx.d.r_n(0))
c.play(82); r = s.do("h_summary"); check("acaba sola a los 184 s, guarda la medida y deja de fingir", d.v_faking() == 0 and d.v_stopped() == 3 and "T3w=EXITO" in r and "MEDIDA GUARDADA" in s.out, r[-900:]); n = c.out; c.play(.5); check("y ya no sale ningun paquete", c.out == n)
import analiza_t3w as A3; d.e_file.restype = C.c_void_p; A = A3.ps4(C.string_at(d.e_file(0), d.e_size(0))); q = A["tramos"]
check("el analizador lee la medida: 60 por segundo, niveles y tiempos de lectura correctos", all(59 < x["fps"] < 61 for x in q) and [x["nivel"] for x in q[:6]] == [0, 1, 2, 3, 0, 3] and A["lectura"][3]["imagenes"] > 3000 and A["sucesos_perdidos"] == 0, A); print(A["coste_ms_por_fotograma"], A["lectura"])
# === PARTE 2: niveles segun fluidez, lectura lenta y red
c = Chain(extra=2.6, gpu=13.4).play(62); check("si los hilos quitan 2,6 ms al juego en todos los niveles, se queda en el 1", c.d.k_auto() == 1, c.d.k_auto())
c = Chain(fila=600).play(62); d = c.d; check("lectura lentisima: se abandona a los 26 ms, sin tocar la imagen siguiente, y elige un nivel que cabe", d.k_n(2) > 50 and d.k_auto() < 3 and c.stall == 0, (d.k_n(2), d.k_auto()))
# === PARTE 3: red
c = Chain().play(58); d = c.d; a0 = d.k_auto(); c.dn.a = (4, 3, .3, 0); c.play(8); check("la red empeora (30 % de perdidas): baja de nivel hasta el 1", a0 == 3 and d.k_auto() == 1 and d.k_down() == 2 and "BAJA por perdidas" in c.s.out, (a0, d.k_auto(), d.k_down()))
check("y sigue mostrando imagenes", c.shown > 500 and c.rx.d.r_n(3) > 50)
class Rafagas(Red):                                    # como el WiFi real (Quest, 25-12): nada durante hasta 20 ms y luego todo junto
    def put(n, t, data): n.k += 1; e = t // 20000 * 20000 + 22000; heapq.heappush(n.q, (e, n.k, data))
c = Chain(down=Rafagas()).play(20); R = [c.rx.d.r_n(i) for i in (2, 3, 1)]; check("WiFi a rafagas sin perdidas: ninguna imagen a medias", R[0] > 280 and c.rx.d.r_n(11) == c.rx.d.r_n(12) and R[1] == 0 and R[2] == 0, R)
# === PARTE 3b: nunca bloques de otra imagen, y paquetes bien contados
c = Chain(); keep = []; f0 = c.dn.put; c.dn.put = lambda t, b: (keep.append(b), f0(t, b)); c.play(.3); c.nv = 1 << 62
for _ in range(14): c.d.k_setlevel(5); c.frame()
P = [b for b in keep if b[20] == 5]; fr = struct.unpack_from("<I", P[-1], 4)[0]; P = [b for b in P if struct.unpack_from("<I", b, 4)[0] == fr]; N = struct.unpack_from("<H", P[0], 18)[0]
if len(P) < N: fr = fr - 2; P = [b for b in keep if b[20] == 5 and struct.unpack_from("<I", b, 4)[0] == fr]
check("una imagen del nivel 5 entera para la prueba", len(P) == N and N > 100, (len(P), N))
OFS = [i for i in range(0, 112, 4)]; SENT = 96
def pk(i, frame, sent, col): b = bytearray(P[i]); struct.pack_into("<I", b, 4, frame); struct.pack_into("<I", b, SENT, sent); n = (len(b) - 112) // 8; b[112:] = struct.pack("<HHI", col, col, 0) * n; return bytes(b)
RED, BLUE = 31 << 11, 31
def rojo(r): return sum(int(((r.img(e, z)[..., 0] > 128)).sum()) for e in (0, 1) for z in (0, 1))
def azul(r): return sum(int(((r.img(e, z)[..., 2] > 128)).sum()) for e in (0, 1) for z in (0, 1))
def feed(r, frame, base, col, t, skip=()): return sum(r.d.r_packet(b, len(b), t + i * 100) for i in range(N) if i not in skip for b in [pk(i, frame, base + i, col)])
n0 = struct.unpack_from("<I", P[0], SENT)[0]; r = Rx(); a = feed(r, 1000, n0, RED, 0); full = rojo(r); check("imagen completa: sale una vez", a == 1 and azul(r) == 0 and full > 300000, (a, full))
a = feed(r, 1002, n0 + N, BLUE, 33000, {3, N - 5}) + r.d.r_tick(60000); check("faltan 2 paquetes: se conserva la ultima completa", a == 0 and rojo(r) == full and r.d.r_n(5) == 1000)
a = feed(r, 1004, n0 + 2 * N, BLUE, 80000, {3, N - 5, N - 6}) + r.d.r_tick(120000); check("si pasan mas de 70 ms: sale la nueva, y lo que falta es de ella misma, sin un solo punto de la vieja", a == 1 and rojo(r) == 0 and azul(r) == full and r.d.r_n(21) == 480, (a, rojo(r), azul(r), full, r.d.r_n(21)))
b = [pk(i, 1004, n0 + 2 * N + i, BLUE) for i in (3, N - 5, N - 6)]; a = sum(r.d.r_packet(x, len(x), 125000) for x in b); check("si llega el resto, sale entera", a == 1 and r.d.r_n(11) == N and r.d.r_n(21) == 0, a)
a = feed(r, 1006, n0 + 3 * N, RED, 300000, set(range(0, 12))) + r.d.r_tick(400000); check("si falta mas de un cuarto de la vista completa, no se ensena", a == 0 and rojo(r) == 0 and r.d.r_n(20) >= 1, (a, r.d.r_n(20)))
# la misma imagen real con huecos: el relleno se parece a la original
r = Rx(); r.d.r_packet(P[0], len(P[0]), 0); [r.d.r_packet(b, len(b), 100000) for i, b in enumerate(P) if i not in (0, 4, 40, 60)]; a = r.d.r_tick(200000); r2 = Rx(); [r2.d.r_packet(b, len(b), 0) for b in P]; q = [psnr(r.img(e, z), r2.img(e, z).astype(float)) for e in (0, 1) for z in (0, 1)]; check("relleno con la imagen real: parecido a la completa (mas de 24 dB)", a == 1 and min(q) > 24, (a, q)); print("relleno, dB", [round(x, 1) for x in q])
# contadores
def cuenta(orden): r = Rx(); [r.d.r_packet(b, len(b), 0) for n in orden for b in [pk(n % N, 1000 + 2 * (n // N), 5000 + n, RED)]]; return [r.d.r_n(i) for i in (0, 1, 17, 18)]
T = N * 12; rr = random.Random(4); des = sorted(range(T), key=lambda n: n + rr.random() * 40); q = set(rr.sample(range(1, T - 300), 25)); m = cuenta([n for n in range(T) if n not in q])
check("perdidos: 25 de verdad, 25 contados", m == [T - 25, 25, 0, 0], m); check("en desorden: nada perdido ni repetido", cuenta(des) == [T, 0, 0, 0], cuenta(des)); m = cuenta([n for n in range(T) for _ in range(1 + (n % 10 == 0))]); check("repetidos: se cuentan aparte y no tapan perdidas", m == [T, 0, len(range(0, T, 10)), 0], m)
m = cuenta([n for n in range(T) if n != 50] + [50]); check("llega muy tarde: sigue contado como perdido, y aparte", m == [T, 1, 0, 1] or m == [T - 1, 1, 0, 1], m); m = cuenta(list(range(400)) + list(range(1100, T))); check("silencio largo: se cuentan los 700", m[1] == 700, m)
r = Rx(); L = []
for n in range(3000):
    if rr.random() > .1: b = pk(n % N, 1000 + 2 * (n // N), 5000 + n, RED); r.d.r_packet(b, len(b), 0); L.append(r.d.r_n(1))
check("la cuenta de perdidos nunca baja (en T4b bajaba y engano a la PS4)", all(b >= a for a, b in zip(L, L[1:])) and L[-1] > 200); b = pk(0, 3, 1, RED); r.d.r_packet(b, len(b), 0); check("si la PS4 empieza de nuevo, no se inventan perdidas", r.d.r_n(1) == L[-1])
# === PARTE 4: senal perdida, salida y seguridad
c = Chain(yaw=lambda s: 30.0).play(1); d = c.d; g0 = c.given[-1][1]; c.up.down = True; t = c.now(); n0 = c.out; c.play(1.2); G = [(x - t, g) for x, g in c.given if x > t]; st = [abs(b[1] - a[1]) for a, b in zip(G, G[1:])]
check("senal perdida: la cabeza vuelve al frente en 1 s, sin saltos", abs(g0 - 30) < .01 and abs(G[-1][1]) < .01 and max(st) < 2.5 and min(x for x, g in G if abs(g) < .1) < 1.2e6, (g0, G[-1], max(st)))
check("sin senal no se envia nada", d.k_alive() == 0); n1 = c.out; c.play(.3); check("nada de nada", c.out == n1); c.up.down = False; k = len(c.given); c.play(1); st = [abs(b[1] - a[1]) for a, b in zip(c.given[k:], c.given[k + 1:])]
check("vuelve la senal: retoma el giro sin salto y la imagen", abs(c.given[-1][1] - 30) < .01 and max(st) < 6 and c.out > n1 and d.k_n(6) == 1 and d.k_n(7) == 2, (c.given[-1], max(st), d.k_n(6), d.k_n(7)))
c.flags = 1; c.play(.5); check("salir desde la Quest: deja de fingir enseguida", c.d.v_faking() == 0 and c.d.k_stop() == 5 and "SALIDA pedida desde la Quest" in c.s.out)
c = Chain(yaw=lambda s: 0).play(3); c.up.down = True; c.play(28); a = c.d.v_faking(); c.play(4); check("30 s sin la Quest: sale de la VR", a == 1 and c.d.v_faking() == 0 and c.d.k_stop() == 6, (a, c.d.k_stop()))
c = Chain(); d = c.d; c.quest = False; c.step(400); q = c.rx.head(9, 0, yaw_q(10)); n = d.k_n(5); d.k_feed(q, 80, 8 | 8 << 8 | 8 << 16 | 8 << 24, PRT); d.k_feed(q[:79], 79, IPQ, PRT); d.k_feed(b"X" + q[1:], 80, IPQ, PRT); d.k_feed(q[:8] + b"\0" * 8 + q[16:], 80, IPQ, PRT); d.k_feed(q[:24] + struct.pack("<4f", 9, 0, 0, 1) + q[40:], 80, IPQ, PRT); d.k_feed(q[:24] + struct.pack("<4f", float("nan"), 0, 0, 1) + q[40:], 80, IPQ, PRT)
check("rechaza: direccion de Internet, corto, otra marca, otra clave, giro imposible y NaN", d.k_n(5) - n == 6 and d.k_alive() == 0, d.k_n(5) - n)
n = d.k_n(5); d.k_feed(c.rx.head(90, 0, yaw_q(10)), 80, IPQ, PRT); d.k_feed(c.rx.head(91, 0, yaw_q(50)), 80, IPQ + (1 << 24), PRT); check("con una Quest conectada no acepta a otra", d.k_n(5) - n == 1 and d.k_alive() == 1); a = d.k_n(4); d.k_feed(c.rx.head(89, 0, yaw_q(50)), 80, IPQ, PRT); check("un paquete viejo no hace retroceder la cabeza", d.k_n(4) == a)
c = Chain(); c.play(3); d = c.d; d.k_noread(1); n = d.k_n(3); d.o_val(0); r = d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; w = c.out; [d.k_work() for _ in range(50)]; check("al salir el juego de la VR nadie vuelve a leer sus imagenes", r == 0 and d.m_go() == 0 and c.out == w and d.m_busy() == 0)
c = Chain(); c.play(1); d = c.d; [x.__setitem__(3, x[3] & ~(31 << 20) | 13 << 20) for y in c.desc for x in y]; n = d.k_n(3); w = c.out; c.play(.5); check("otra organizacion de memoria: no se lee", d.k_n(3) > n and c.out - w < 60)
s = new(1); d = s.d; d.e_mem(0); d.k_init(SENDF(lambda *a: 0)); o = secs(s, 200); check("sin senal de la Quest no se empieza a fingir ni se gasta el intento", d.v_faking() == 0 and d.p_prepn() == 0 and "esperando la senal de la Quest" in o, o[-600:])
# receptor: basura
r_ = Rx(); rr = random.Random(5); c = Chain(); keep = []; f0 = c.dn.put; c.dn.put = lambda t, b: (keep.append(b), f0(t, b)); c.play(1.5); bad0 = 0
for k in range(20000):
    b = bytearray(rr.choice(keep)); [b.__setitem__(rr.randrange(len(b)), rr.randrange(256)) for _ in range(rr.randint(1, 6))]; b = bytes(b[:rr.choice((len(b), len(b), rr.randrange(len(b))))]); r_.d.r_packet(b, len(b), k)
r2 = Rx(); b = keep[0]; check("paquete cortado o alargado: rechazado sin leer fuera", [r2.d.r_packet(b[:n], n, 0) for n in (0, 111, 112, len(b) - 8)] == [0] * 4 and r2.d.r_packet(b + b"\0" * 8, len(b) + 8, 0) == 0 and r2.d.r_n(4) == 5)
check("20 000 paquetes danados: el receptor no se rompe", r_.d.r_n(4) > 1000)
# hilos de verdad
c = Chain(); d = c.d; stop = C.c_int(0); d.k_loop.argtypes = [C.c_void_p]; k0 = d.k_work; th = [threading.Thread(target=lambda: d.k_loop(C.byref(stop))) for _ in range(3)]; c.hilos = 0; lk = threading.Lock(); out = []
cb = SENDF(lambda p, n, ip, port: out.append(C.string_at(p, n)) or n); d.k_init(cb); [x.start() for x in th]; T = time.time(); c.play(4); stop.value = 1; [x.join() for x in th]; r_ = Rx(); fr = sum(r_.d.r_packet(b, len(b), 0) for b in out)
check("3 hilos de verdad leyendo a la vez: todas las imagenes completas y correctas", fr > 8 and r_.d.r_n(3) == 0 and r_.d.r_n(1) == 0 and psnr(r_.img(1), real(1)[:1296, :].reshape(162, 8, 144, 8, 3).mean((1, 3))) > 22, (fr, r_.d.r_n(3), r_.d.r_n(1)))

# red de verdad: UDP por la propia maquina, ida y vuelta
import socket
A_ = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); B_ = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); A_.bind(("127.0.0.1", 0)); B_.bind(("127.0.0.1", 0)); [(x.setblocking(False), x.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)) for x in (A_, B_)]
class Udp:
    def __init__(n, a, b): n.a, n.b, n.down = a, b, False
    def put(n, t, data): n.a.sendto(data, n.b.getsockname())
    def get(n, t):
        o = []
        while 1:
            try: o.append(n.b.recv(2048))
            except BlockingIOError: return o
c = Chain(yaw=lambda s: 20 * math.sin(s), down=Udp(A_, B_), up=Udp(B_, A_)).play(3.8); check("por UDP real en el PC: imagenes completas y giro correcto", c.shown > 95 and c.rx.d.r_n(1) == 0 and c.rx.d.r_n(3) == 0 and max(c.err) < 1e-6, (c.shown, c.rx.d.r_n(1), c.rx.d.r_n(3)))
