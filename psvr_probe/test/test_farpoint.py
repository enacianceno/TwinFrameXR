# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Farpoint (fp-0.2), con un juego y una Quest simulados. Uso: python test_farpoint.py fp02.dll"""
import ctypes as C, math, os, re, shutil, struct, sys, tempfile
U = C.c_uint64; L_ = C.CFUNCTYPE(C.c_int32, C.POINTER(C.c_int32), C.c_size_t, C.POINTER(C.c_size_t)); I_ = C.CFUNCTYPE(C.c_int32, C.c_int32, C.c_void_p)
NOW = C.CFUNCTYPE(U); EMIT = C.CFUNCTYPE(None, C.c_void_p, C.c_size_t); CB = C.CFUNCTYPE(None)
class Api(C.Structure): _fields_ = [("lp", L_), ("ip", I_), ("li", L_), ("ii", I_), ("now", NOW), ("emit", EMIT)]
ok = 0; SENDF = C.CFUNCTYPE(C.c_int32, C.c_void_p, C.c_uint32, C.c_uint32, C.c_uint32); IP = 192 | 168 << 8 | 68 << 16 | 50 << 24; PRT = 0x1234; KEY = 0x5133535032353337
def check(n, c, t=""):
    global ok
    if not c: print("FALLO", n, "\n", t); sys.exit(1)
    ok += 1; print("bien ", n)
NOM = "Over Reset Light Info AInit AOpen AClose AOuts ADef POpen PClose PSet PAdv PPush PFlush Bed ORes OUnres OSet PCaps ATerm".split()
class Juego:
    n = 0
    def __init__(s, spoof=1, menu=False, quest=True):
        Juego.n += 1; d = s.d = C.CDLL(shutil.copy(sys.argv[1], os.path.join(tempfile.mkdtemp(), "f%d.dll" % Juego.n))); s.out = ""
        def emit(p, n): s.out += C.string_at(p, n).decode()
        s.api = Api(L_(), I_(), L_(), I_(), NOW(lambda: 0), EMIT(emit))
        for f in ("h_call", "z_open7", "z_same", "z_a7", "i_game", "k_eye", "d_now", "z_real"): getattr(d, f).restype = U
        d.h_call.argtypes = [C.c_int] + [U] * 6; d.z_open7.argtypes = [C.c_int] + [U] * 7; d.z_same.argtypes = [C.c_int, C.c_int, U]; d.h_advance.argtypes = [U]; d.z_val.argtypes = [U]
        d.h_init(C.byref(s.api)); d.h_status(2); d.i_real(0x81110003, 1); d.v_trkerr(0x81260803); d.v_err(0x81110003); d.o_val(0); d.c_gpu(0); d.w_init(0)
        for i, f in enumerate((3, 2, 4, 0, 1)): d.h_bind(64 + i, f)
        for i in range(64): d.h_bind(400 + i, 13 + i)
        F = d.z_fn()
        for i in range(21): d.h_bind(700 + i, F + i)
        [d.h_bind(610 + k, 114 + k) for k in range(4)]; d.q_ds.restype = C.POINTER(C.c_uint8)
        d.p_init(spoof); d.h_module(7); d.d_sysmodule(); d.o_libs(12); d.h_tick(); d.d_set(1, 0x7f, 0)
        s.cb = CB(lambda: (d.d_service(), d.s_tick())); d.d_sleepcb(s.cb); s.m = d.i_game(0); s.k = 0
        s.red = []; s.quest = quest; s.q = (0., 0., 0., 1.); s.pos = (0., 0., 0.); s.fl = 2 | 1024; s.sq = 0; s.lq = 0; d.k_feed.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, C.c_uint32]
        s.got = 0
        def send(p, n, ip, port): b = C.string_at(p, n); s.red.append(b); s.got += b[:4] == b'PQF1'; return n
        s.scb = SENDF(send); d.k_init(s.scb); d.g_on(0, 0, 3000); s.c1 = CB(lambda: (s.pulso(), d.d_service(), d.s_tick())); d.d_sleepcb(s.c1); s.t_ = 0
    def pulso(s):            # la Quest: cabeza 72 veces por segundo
        t = s.d.d_now()
        if s.quest and t - s.lq > 13000: s.lq = t; s.sq += 1; b = struct.pack("<IIQQ4f7I3f", 0x31485150, s.sq, KEY, t, *s.q, s.fl | 256, 0, s.got, 0, s.got // 40, 60000, 1000, *s.pos); s.d.k_feed(b, 80, IP, PRT)
        s.d.a_send(); s.d.s_status()
    def tipo(s, m): return [b for b in s.red if b[:4] == m]
    def c(s, slot, *a): return s.d.h_call(slot, *([x & (2**64 - 1) for x in a] + [0] * (6 - len(a)))) & 0xffffffff
    def w(s, at, fmt, *v): p = s.m + at * 8; C.memmove(p, struct.pack("<" + fmt, *v), struct.calcsize("<" + fmt)); return p
    def r(s, p, fmt): return struct.unpack("<" + fmt, C.string_at(p, struct.calcsize("<" + fmt)))
    def seg(s, t):
        for _ in range(int(t * 60)): s.d.h_advance(16683); s.pulso(); s.d.w_tick(); s.d.s_tick()
        s.d.h_tick()
    def juega(s, n, cada=None):      # n imagenes a 30 por segundo, con los hilos de lectura trabajando
        for i in range(n):
            lab, r = s.capas(1, i, True); assert r == 0; cada and cada(i)
            for _ in range(66): s.d.h_advance(500); s.pulso(); [s.d.k_work() for _ in range(12)]
            s.d.w_tick(); s.d.s_tick()
    def ventana(s):          # como el juego: carga la ventana y la abre enseguida
        s.c(205, 0xEB); s.c(206); p = s.w(7300, "7Q2I", 48, 0, 0, 0, 0, 0, 64, 0x10000001, 0); r = s.c(207, p); st = [s.c(208)]; s.seg(1); s.c(208); s.seg(1.5); st.append(s.c(208)); q = s.w(7320, "8I", *[9] * 8); return r, st, s.c(210, q), s.r(q, "I")[0]
    def tex(s, at, eye, w=1200, h=1080):
        a = s.d.k_eye(eye) >> 8 & (1 << 38) - 1; return s.w(at, "8I", a & 0xffffffff, a >> 32 | 10 << 20, w - 1 | h - 1 << 14, 0xfac | 10 << 20 | 9 << 28, w + 79 - 1 << 13, 0, 0, 0)
    UV = (.5, .5, .25, .5, .5, .5, .75, .5); POSE = (.1, 1.5, -.2, 0., .3826834, 0., .9238795)
    def etiqueta(s, v=1): s.k = (s.k + 1) % 6; return s.w(6260 + s.k, "Q", v)      # como Farpoint: seis, por turnos; no usa una que la GPU no haya soltado
    def lado(s, at, w=1920, h=1080):      # FP_obs1: una textura con los dos ojos lado a lado
        a = s.d.k_eye(1) >> 8 & (1 << 38) - 1; return s.w(at, "8I", a & 0xffffffff, a >> 32 | 10 << 20, w - 1 | h - 1 << 14, 0xf2e | 14 << 20 | 9 << 28, w - 1 << 13, 0, 0, 0)
    UV2 = (.2093, .3959, .2527, .5, .2093, .3959, .7473, .5)
    def capas(s, n=1, flip=77, lado=False):
        lab = s.etiqueta(); l, r = (s.lado(6200),) * 2 if lado else (s.tex(6200, 0), s.tex(6204, 1)); far = s.w(6210, "8f", *(0, .38, 0, .92) * 2); b = b""
        for k in range(n): b += struct.pack("<5Q8f", l, r, 0, 0, s.m, *(s.UV2 if lado else s.UV)) + bytes(0x70 - 72) + struct.pack("<Q", far) + bytes(0xa8 - 0x78)
        C.memmove(s.m + 6400 * 8, b, len(b)); com = s.w(6500, "Q2I3Q", lab, 3000, 0, 0, 0, 5); pose = s.w(6520, "14f", *(s.vista() if lado else s.POSE), *[0.] * 7)
        return lab, s.c(430, s.m + 6400 * 8, n, com, pose, flip, 0)
    def encima(s, flip=78):
        lab = s.etiqueta(); par = s.w(6600, "3Q8fQ6I", s.tex(6200, 0), s.tex(6204, 1), s.m, *s.UV, lab, 4000, 0, 0, 0, 0, 0); o = s.w(6620, "3Q8f10I", s.tex(6208 + 40, 2), s.tex(6208 + 44, 3), s.m, *s.UV, *[0] * 10); pose = s.w(6520, "14f", *s.POSE, *[0.] * 7)
        return lab, s.c(700, par, pose, flip, o, 0)
    def pregunta(s, h): p = s.w(7400, "2I2IQ2I2I3I", 0x38, h, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0); o = s.m + 7600 * 8; C.memset(o, 7, 1520); return s.c(448, p, o), o
    def vista(s): r, o = s.pregunta(s.h); assert r == 0; f = s.r(o, "40f"); return f[32:35] + f[36:40]
    def visor(s): s.h = s.c(65, 0x10000001, 0, 0, 0); q = s.w(7340, "8I", *[0] * 8); return s.c(66, s.h, q), s.r(q, "8I")

s = Juego(); d = s.d
check("ganchos: las dos entregas de imagen, las 3 del mando y las 17 del sonido 3D", d.h_is(430, 43) == 2 and all(d.h_is(700 + i, d.z_fn() + i) == 2 for i in range(21)), [NOM[i] for i in range(21) if d.h_is(700 + i, d.z_fn() + i) != 2])
s.quest = False; p = s.w(7300, "7Q2I", 48, 0, 0, 0, 0, 0, 64, 0x10000001, 0); s.c(205, 0xEB); s.c(206); r = s.c(207, p); st = {s.c(208)}
for _ in range(40): s.seg(1); st.add(s.c(208))
check("sin la Quest: al juego se le dice que la ventana sigue abierta; ni la de la consola ni una respuesta", r == 0 and st == {2} and d.d_opens() == 0 and d.v_faking() == 0, (r, st, d.d_opens()))
q = s.w(7320, "8I", *[9] * 8); check("y el resultado aun no esta", s.c(210, q) == 0x80B80005 and s.r(q, "I")[0] == 9); check("pide a la Quest con un aviso", "TwinFrameXR listo" in s.out, s.out[-600:])
s.quest = True; s.seg(1); a = d.v_faking(); s.c(208); s.seg(1.2); x = s.c(208), s.c(210, q), s.r(q, "I")[0]; s.c(212); check("llega la Quest: empieza la VR sola y la ventana termina bien", a == 1 and x == (3, 0, 0), (a, x, s.out[-900:]))
r, q = s.visor(); check("la consulta del visor abierto da visor listo", r == 0 and q[0] == 0 and q[3:5] == (1920, 1080), (hex(r), q))
lab, r = s.capas(); check("una capa: contesta bien y la real no se llama", r == 0 and d.w_real(30) == 0, hex(r))
s.capas(); s.seg(.1); check("la etiqueta vuelve a cero al llegar la siguiente: el juego puede seguir", s.r(lab, "Q")[0] == 0)
check("queda anotado como es", "FP CAPAS #1 cuantas=1 flip=0x0000004d" in s.out and "tamano=1200x1080 paso=1279 formato=10 organizacion=10" in s.out and "senalado en +0x70" in s.out and "latencia_us=3000" in s.out, s.out[-3000:])
m = re.search(r"pose=([-\d.,]+)", s.out); check("con la postura que manda el juego", m and [round(float(x), 2) for x in m.group(1).split(",")][:3] == [.1, 1.5, -.2], m and m.group(1))
lab, r = s.encima(); s.encima(); s.seg(.1); check("dos capas (WithOverlay): igual", r == 0 and d.z_real(0) == 0 and s.r(lab, "Q")[0] == 0 and "FP DOS CAPAS (WithOverlay) #1 flip=0x0000004e" in s.out and "encima izq tamano=1200x1080" in s.out and "latencia_us=4000" in s.out, s.out[-2500:])
n = len(s.out); bad = 0; la = None
for i in range(600):
    lab, r = s.encima(i) if i % 3 else s.capas(1, i); d.h_advance(16683); d.w_tick(); d.s_tick(); bad += r != 0 or bool(la and s.r(la, "Q")[0]); la = lab
check("600 fotogramas alternando las dos: ninguno se queda parado", bad == 0, bad); check("y el registro no se llena", len(s.out) - n < 90000, len(s.out) - n)
check("parametros malos: error de Sony y no se lee nada", s.c(430, 8, 1, 16, 24, 0) == s.c(430, 0, 0, 0, 0, 0) == 0x81110008 and s.c(700, 0, 0, 0, 0, 0) == 0x81110008 and d.w_real(30) == d.z_real(0) == 0)
check("segunda capa ilegible: se anota y se sigue", s.c(700, s.m + 6600 * 8, s.m + 6520 * 8, 1, 0x1234, 0) == 0)
bad = [NOM[i] for i in range(1, 21) if i != 5 and d.z_same(700 + i, i, 3000)]; check("mando y sonido 3D: argumentos y respuesta intactos", not bad, bad)
r = d.z_open7(705, 0x11, 0xff, 0, 0, 256, 48000, 7); check("la de 7 argumentos llega con los 7", d.z_a7() == 7 and r & 0xffffffff == 5 and "sceAudio3dAudioOutOpen #1(0x00000011,0x000000ff,0x00000000,0x00000000,0x00000100,0x0000bb80,0x00000007) -> 0x00000005" in s.out, s.out[-600:])
n = s.out.count("sceAudio3dAudioOutOutputs #"); d.z_val(0x80ea0001); s.c(707, s.m, 1); d.z_val(5); check("un error de sonido queda anotado", s.out.count("sceAudio3dAudioOutOutputs #") == n + 1 and "0x80ea0001" in s.out)

def giro(q, v):
    x, y, z, w = q; a = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0]); return [v[0] + w * a[0] + y * a[2] - z * a[1], v[1] + w * a[1] + z * a[0] - x * a[2], v[2] + w * a[2] + x * a[1] - y * a[0]]
def yp(y, p): a, b = math.radians(y) / 2, math.radians(p) / 2; return math.cos(a) * math.sin(b), math.sin(a) * math.cos(b), -math.sin(a) * math.sin(b), math.cos(a) * math.cos(b)
cerca = lambda a, b, e=2e-3: all(abs(x - y) < e for x, y in zip(a, b))
r, o = s.pregunta(0x31); check("un mando sin registrar: la respuesta real, sin tocar nada", r == 0x81260803 and C.string_at(o, 1520) == b"\7" * 1520, hex(r)); d.v_trkerr(0); s.c(409, 1, 0x31); d.v_trkerr(0x81260803)
s.q = yp(40, 20); s.pos = (.1, 0., 0.); s.seg(.2); s.vista(); s.seg(1); v = s.vista(); r, o = s.pregunta(0x31); w = s.r(o, "16I"); f = s.r(o, "40f"); g = f[32:35], f[36:40]
check("registrado el DualShock, el arma existe: conectada, seguida y con su numero", r == 0 and w[:2] == (0x31, 1) and w[13:16] == (1, 9, 9), (hex(r), w)); check("apunta justo hacia donde se mira", cerca(g[1], v[3:]) and cerca(v[3:], yp(40, 20)), (g, v))
check("y esta 18 cm por debajo de los ojos y 35 por delante, girando con la cabeza", cerca([a - b for a, b in zip(g[0], v[:3])], giro(v[3:], (0, -.18, -.35))) and .05 < v[0] < .101, (g, v))
d.z_gun(b"15,30,20"); r, o = s.pregunta(0x31); f = s.r(o, "40f"); a = giro(f[36:40], (0, 0, -1)); check("inclinacion, altura y distancia se ajustan en config.txt", abs(math.degrees(math.asin(a[1])) - 35) < .2 and cerca([a - b for a, b in zip(f[32:35], v[:3])], giro(v[3:], (0, -.3, -.2))), (a, f[32:35]))
d.z_gun(b"99,5,-3"); d.z_gun(b"x"); r, o = s.pregunta(0x31); f = s.r(o, "40f"); check("un ajuste sin sentido no se usa", cerca([a - b for a, b in zip(f[32:35], v[:3])], giro(v[3:], (0, -.05, -.2)))); d.z_gun(b"0,18,35")
s.c(411, 0x31); r, o = s.pregunta(0x31); check("si el juego suelta el mando, se deja de contestar", r == 0x81260803 and s.r(o, "I")[0] == 0x07070707); s.c(409, 1, 0x31)
d.v_trkerr(0); s.c(409, 1, 0x31); d.v_trkerr(5); r, o = s.pregunta(0x31); check("si la consola contesta otra cosa, no se toca", r == 5, hex(r)); d.v_trkerr(0x81260803)
# --- imagen
d.g_tam(1920, 1080, 1920); bt = d.k_n(3); n = len(s.red); s.q = yp(-25, 5); s.pos = (0., 0., 0.); C.memset(d.k_eye(1), 0x60, 1920 * 1088 * 4); s.juega(90); im = [b for b in s.red[n:] if b[:4] == b"PQF1"]; fr = {struct.unpack("<I", b[4:8])[0] for b in im}
check("la imagen lado a lado de 1920x1080 sale hacia la Quest, casi todas", len(fr) >= 80 and d.k_n(3) == bt, (len(fr), [d.k_n(i) for i in range(9)], s.out[-1500:]))
x = im[-1]; q = struct.unpack("<4f", x[36:52]); hs_ = struct.unpack("<I", x[28:32])[0]; check("con el giro con que se dibujo y el numero de esa cabeza", cerca(q, yp(-25, 5), 5e-3) and s.sq - 60 < hs_ <= s.sq, (q, hs_, s.sq)); check("cada ojo es su mitad", struct.unpack("<2H", x[32:36]) == (960, 1080), struct.unpack("<2H", x[32:36]))
check("la GPU simulada no vio ninguna orden mala", d.g_n(1) == 0 and d.g_n(0) > 60, [d.g_n(i) for i in range(18)])
# --- sonido
d.z_val(0x20000006); d.z_open7(705, 0, 0xff, 0, 0, 1024, 48000, 7); check("el puerto del fondo se conoce: 8 canales, 1024 muestras", "SONIDO 3D abierto puerto=0x20000006 muestras=1024 canales=8 formato=decimal" in s.out, s.out[-500:]); d.z_val(5)
base = d.k_eye(3); LIS, BED, OB, AT = base, base + 4096, base + 65536, base + 98304
def bloque(i, fondo=.25, izq=None, der=None, f_obj=1000.):
    import array
    def tono(f, a, c): o = array.array("f", bytes(4096 * c)); [o.__setitem__(k * c + j, a * math.sin(2 * math.pi * f * (i * 1024 + k) / 48000)) for k in range(1024) for j in range(min(c, 2))] if a else None; return o.tobytes()
    C.memmove(BED, tono(400, fondo, 8), 32768); r = []
    for k, (o, x) in enumerate(((izq, -1.), (der, 1.))):
        if not o: continue
        b = OB + k * 8192; C.memmove(b, tono(f_obj, .5, 1), 4096); z = AT + k * 512
        C.memmove(z, struct.pack("<" + "IIQQ" * 4, 5, 0, z + 128, 4, 2, 0, z + 136, 4, 3, 0, z + 144, 12, 1, 0, z + 160, 24) + bytes(32) + struct.pack("<f4xI4x3f4xIIQII", o, 1, x * 2, .0, 0., 1, 0, b, 1024, 0), 184); r.append(s.c(718, 0, k, 4, z))
    C.memmove(LIS, struct.pack("<iIQ", 0x20000006, 0, BED), 16); r.append(s.c(707, LIS, 1)); s.d.h_advance(21333); s.pulso(); s.pulso(); s.pulso(); return r
def oye(n):
    import array; o = {}
    for b in s.red[n:]:
        if b[:4] == b"PQA1": o[struct.unpack("<I", b[4:8])[0]] = array.array("h", b[32:32 + 1024])
    k = sorted(o); return [x for i in k for x in o[i][0::2]], [x for i in k for x in o[i][1::2]]
def fuerza(v, f):
    n = len(v) // 480 * 480; a = sum(v[i] * math.cos(2 * math.pi * f * i / 48000) for i in range(n)); b = sum(v[i] * math.sin(2 * math.pi * f * i / 48000) for i in range(n)); return 2 * math.hypot(a, b) / n / 32767
n = len(s.red); [bloque(i) for i in range(30)]; l, r = oye(n); check("el fondo llega a la Quest, a su volumen y a 48 kHz", len(l) >= 27 * 1024 and abs(fuerza(l, 400) - .25) < .01 and abs(fuerza(r, 400) - .25) < .01, (len(l), fuerza(l, 400), fuerza(r, 400)))
n = len(s.red); x = [bloque(i, 0, 1.) for i in range(20)]; l, r = oye(n); l, r = l[4800:], r[4800:]; check("un sonido suelto a la izquierda se suma, y suena mas en ese lado", fuerza(l, 1000) > .5 and .08 < fuerza(r, 1000) < .2, (fuerza(l, 1000), fuerza(r, 1000)))
n = len(s.red); [bloque(i, .25, None, .5) for i in range(20)]; l, r = oye(n); l, r = l[4800:], r[4800:]; check("fondo y sonido a la derecha a la vez, y el anterior no se repite", fuerza(r, 1000) > 2.5 * fuerza(l, 1000) > .05 and abs(fuerza(l, 400) - .25) < .02, (fuerza(l, 1000), fuerza(r, 1000), fuerza(l, 400)))
d.z_arg7.restype = U; check("la consola recibe la misma lista de siempre", d.z_arg7() == LIS); s.fl |= 4; s.seg(.2); bloque(0); check("con la TV callada recibe silencio, en una lista nuestra", d.z_arg7() != LIS and s.r(LIS, "iIQ") == (0x20000006, 0, BED)); s.fl &= ~4; s.seg(.2)
r = [s.c(718, 0, 1, 4, 0), s.c(718, 0, 1, 99, AT), s.c(718, 0, 1, 4, 0x1238), s.c(717, 0, 1)]; C.memmove(AT + 160, struct.pack("<IIQII", 7, 0, 0x1238, 99999, 0), 24); s.c(718, 0, 0, 4, AT); check("datos de sonido sin sentido: no se leen, y la real contesta", r == [5] * 4)
s.c(706, 0x20000006); n = len(s.red); bloque(0); check("cerrado el puerto, deja de ser el del fondo", d.h_inside() == 0)
d.v_vr = 0; s.fl |= 1; [s.pulso() or s.seg(.05) for _ in range(20)]; check("salir desde la Quest: acaba la VR", d.v_faking() == 0 and "FIN pedido desde la Quest" in s.out, s.out[-600:]); s.fl &= ~1
lab, r = s.capas(); lab, r2 = s.encima(); s.capas(); s.seg(.1); check("acabada la prueba, las entregas siguen sin llegar a la consola", r == r2 == 0 and d.w_real(30) == d.z_real(0) == 0 and s.r(lab, "Q")[0] == 0)
s.c(210, s.w(7320, "8I", *[9] * 8)); s.d.h_call(206, *[0] * 6); r = s.c(207, s.w(7300, "7Q2I", 48, 0, 0, 0, 0, 0, 64, 0x10000001, 0)); check("si el juego vuelve a pedir el visor, no insiste ni ensena nada", r == 0 and s.c(208) == 2 and d.d_opens() == 0, (hex(r), d.d_opens()))
d.h_summary(); d.h_remove(); lab, r = s.encima(); check("retirados los ganchos, esta entrega sigue retenida", d.h_is(700, d.z_fn()) == 2 and d.h_is(430, 43) == 2 and r == 0 and d.z_real(0) == 0); check("y el resto vuelve a la real", all(d.h_is(700 + i, d.z_fn() + i) == 1 for i in range(1, 21)) and d.h_inside() == 0, d.h_inside())
s = Juego(); d = s.d; v = s.ventana(); check("con la app ya abierta, la VR empieza en cuanto el juego la pide", v == (0, [2, 3], 0, 0) and d.v_faking() == 1 and d.d_opens() == 0, (v, d.d_opens()))
s = Juego(0); d = s.d; s.c(205, 0xEB); s.c(206); s.c(207, s.w(7300, "7Q2I", 48, 0, 0, 0, 0, 0, 64, 0x10000001, 0)); check("con spoof=0 no se finge nada: sale la ventana real", d.v_faking() == 0 and d.d_opens() == 1)
s = Juego(); d = s.d; d.p_prep(0); v = s.ventana(); check("si la preparacion falla, no se finge", d.v_faking() == 0 and d.d_opens() == 0 and v[1][1] == 3 and v[3] == 1, (v, d.d_opens()))
s = Juego(quest=False); d = s.d; s.ventana(); d.h_advance(3700 * 10**6); s.seg(1); check("si pasa una hora sin la Quest: cancelada, y no se queda colgado", s.c(208) == 3 and d.v_faking() == 0)
s = Juego(quest=False); d = s.d; d.s_mark(1, 0, 0); d.s_start(); a = chr(d.s_get()); s.ventana(); b = chr(d.s_get()); check("cerrar el juego mientras espera a la Quest no cuenta como fallo", a == "A" and b == "B", (a, b)); s.quest = True; s.seg(1); check("  y en VR el seguro vigila", chr(d.s_get()) == "C")
s = Juego(quest=False); d = s.d; s.ventana(); s.c(211); check("si el juego cierra la ventana en espera: cancelada", s.c(208) == 3); s.c(212); s.quest = True; v = s.ventana(); check("  y si la vuelve a pedir, con la Quest entra", v[0] == 0 and d.v_faking() == 1, v)
s = Juego(); d = s.d; s.ventana(); s.visor(); s.vista(); BED0 = d.k_eye(3); LIS, BED, OB, AT = BED0, BED0 + 4096, BED0 + 65536, BED0 + 98304; d.z_arg7.restype = U; d.z_val(5); n = len(s.red)      # T6a
[bloque(i, .25, 1.) for i in range(60)]; l, r = oye(n); l, r = l[-9600:], r[-9600:]; check("si el puerto se abrio antes del gancho, se deduce y los sonidos sueltos llegan igual", fuerza(l, 1000) > .5 and abs(fuerza(l, 400) - .25) < .03, (len(l), fuerza(l, 1000), fuerza(l, 400), s.out[-700:]))
s = Juego(); d = s.d; s.ventana(); s.visor(); s.vista(); d.v_trkerr(0); s.c(409, 1, 0x31); d.v_trkerr(0x81260803)      # la mano
def mano(q, rel, on=1, ip=IP): mano.n += 1; b = struct.pack("<IIQQ7fI", 0x31435150, mano.n, KEY, d.d_now(), *q, *rel, on); d.k_feed(b, 56, ip, PRT)
mano.n = 0
def toca(bot, st=(128,) * 4): toca.n += 1; b = struct.pack("<IIQQI4BBBHHH", 0x314d5150, toca.n, KEY, d.d_now(), bot, *st, 0, 0, 1, 0, 0); b += bytes(40 - len(b)); d.k_feed(b, 40, IP, PRT)
toca.n = 0
def arma(): r, o = s.pregunta(0x31); f = s.r(o, "40f"); assert r == 0; return f[32:35], f[36:40]
s.q = yp(-30, 0); s.seg(1); v = s.vista(); Q = yp(50, 10); R = (.25, -.3, -.4); mano(Q, R); s.pulso(); a = arma(); check("la app manda la mano, pero aun no se ha usado ese mando: sigue a la vista", cerca(a[1], v[3:]), a)
toca(0x4000); mano(Q, R); a = arma(); check("al tocar un boton de la Quest, el arma va en la mano y no en la vista", cerca(a[1], Q) and cerca([x - y for x, y in zip(a[0], v[:3])], R), (a, v))
s.seg(.5); a = arma(); check("si se corta la mano, vuelve a la vista", cerca(a[1], v[3:]))
toca(0x4000); mano(Q, R, 0); a = arma(); check("si la Quest no ve el mando, a la vista", cerca(a[1], v[3:]))
mano(Q, R); a = arma(); mano((9, 0, 0, 1), R); mano(Q, (50., 0, 0)); mano(yp(0, 0), R, 1, 192 | 168 << 8 | 68 << 16 | 77 << 24); b = arma(); check("datos raros o de otro aparato: no cuentan", cerca(b[1], Q) and a[1] == b[1])
check("la PS4 avisa a la app de que usa las dos manos, de que juego es y de que sabe cerrarse", any(b[:4] == b"PQS1" and struct.unpack("<I", b[28:32])[0] == 0x307 for b in s.red))
DS = d.q_ds(); [DS.__setitem__(i, 128) for i in range(4, 8)]; DS[76] = 1; OUT = s.m + 7800 * 8
def lee(): assert s.c(612, 0x31, OUT) == 0; return s.r(OUT, "I")[0]
toca(0x4000); x = lee(); check("el boton de la Quest llega al juego", x & 0x4000 != 0, hex(x)); PM = 613; s.V = s.w(7700, "2B", 90, 200); s.c(PM, 0x31, s.V); check("usando la Quest, el DualShock no vibra", d.q_vib() == 0, d.q_vib()); n = len(s.red); s.seg(.2); check("  y la Quest si", any(b[:4] == b"PQV1" and b[16:18] == bytes((90, 200)) for b in s.red[n:]))
DS[1] = 0x40; d.h_advance(1000); lee(); DS[1] = 0; s.c(PM, 0x31, s.V); check("al coger el DualShock, vibra el", d.q_vib() == 90 | 200 << 8, d.q_vib()); mano(Q, R); a = arma(); check("  y el arma vuelve a la vista", cerca(a[1], v[3:])); n = len(s.red); s.seg(.3); check("  y la Quest se calla", any(b[:4] == b"PQV1" and b[16:18] == bytes(2) for b in s.red[n:]))
P = lambda t, *k: d.z_perfil(t, *k)
check("perfil: solo Farpoint y solo esta version", P(b"CUSA04508", 70272, 5232, 2720) == P(b"CUSA04508", 70257, 5222, 2720) == 0 and P(b"CUSA04508", 70400, 5232, 2720) == 2 and P(b"CUSA15089", 72944, 10448, 5328) == P(b"CUSA07202", 79984, 9936, 7504) == 1)
print("TODO CORRECTO:", ok)
