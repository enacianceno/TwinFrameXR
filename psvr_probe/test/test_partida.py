# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.27 (partida entera, T4a): mismo banco que test_cadena.py; tramos de 2 s en vez de 90 para que quepa.
# (la funcion 'paron' esta en cada parte que la usa)
# === PARTE 0: mas de una vuelta de los 40 tramos (aqui de 2 s) y sigue
import re
yaw = lambda s: 35 * math.sin(s * .9)
c = Chain(yaw=yaw, down=Red(loss=.003), up=Red(loss=.003, seed=5)); c.flags = 2 << 4; c.play(80); d = c.d; s = c.s; L = sorted(c.lat)
check("empieza y sigue en el nivel 2, sin cambios", d.k_auto() == 2 and set(c.lv[3:]) == {2} and d.v_faking() == 1, (set(c.lv), d.k_auto()))
check("sin avisos, sin esperas y con imagenes seguidas", d.w_wakes() == 0 and c.stall == 0 and c.shown > 1900 and d.k_n(2) == 0, (d.w_wakes(), c.stall, c.shown))
check("cada tramo deja constancia en el disco", s.out.count("PARTIDA tramo=") >= 36, s.out.count("PARTIDA tramo="))
c.play(20); k = c.shown; c.play(2); check("pasados los 40 tramos sigue igual", d.v_faking() == 1 and c.stall == 0 and 44 <= c.shown - k <= 62 and s.out.count("PARTIDA tramo=") >= 46, (c.shown - k, s.out.count("PARTIDA tramo=")))
v = [int(re.search(r"fotogramas=(\d+)", l).group(1)) for l in s.out.split("\n") if "PARTIDA tramo=" in l]; check("y cada tramo cuenta solo lo suyo, tambien en la segunda vuelta", all(115 <= x <= 122 for x in v[1:]), v)
c.flags = 2 << 4 | 1; c.play(2); check("al pedirlo desde la Quest: acaba, guarda la medida y deja de fingir", d.v_faking() == 0 and d.v_stopped() == 5 and "MEDIDA GUARDADA" in s.out, d.v_stopped())
import analiza_t3w as A3; d.e_file.restype = C.c_void_p; A = A3.ps4(C.string_at(d.e_file(0), d.e_size(0))); check("el analizador la lee: 40 tramos", len(A["tramos"]) == 40, len(A["tramos"]))
# === PARTE 1: nivel a peticion y perdidas
import re
c = Chain(); c.flags = 2 << 4; c.play(6); d = c.d; a = d.k_level(); c.flags = 3 << 4; c.play(1.5); b = d.k_level(); c.flags = 1 << 4; c.play(1.5); e = d.k_level(); c.flags = 2 << 4; c.play(1.5)
check("la Quest cambia el nivel 2, 3, 1, 2", (a, b, e, d.k_level()) == (2, 3, 1, 2), (a, b, e, d.k_level()))
c.flags = 4 << 4; c.play(1.5); check("y el nivel 4", d.k_level() == 4 and c.lv[-1] == 4); c.flags = 12 << 4; c.play(.5); check("un nivel que no existe no cambia nada", d.k_level() == 4); c.flags = 2 << 4; c.play(1.5)
c.dn.a = (4, 3, .3, 0); c.play(4); z = d.k_level(); c.play(7); lo = d.k_level(); c.dn.a = (4, 3, 0, 0); c.play(14); mid = d.k_level(); c.play(11); check("30 % de perdidas: aguanta 4 s, baja al 1 a los 8 y vuelve al 2 tras 20 s buenos", z == 2); check("(niveles)", (lo, mid, d.k_level()) == (1, 1, 2) and "SUBE" in c.s.out, (lo, mid, d.k_level()))
c.dn.a = (4, 3, .3, 0); c.play(10); c.flags = 3 << 4; c.dn.a = (4, 3, 0, 0); c.play(1); check("pedir otro nivel anula la bajada", d.k_level() == 3, d.k_level())
class Mudo(Red):                                       # el WiFi se calla a ratos, como en T4a: pierde todo lo de ese rato, o lo entrega junto al final
    def __init__(n, cada, dura, junta=False, **k): super().__init__(**k); n.m = (cada, dura, junta)
    def put(n, t, data):
        a, b, j = n.m; x = (t / 1e6) % a
        if x < b:
            if j: n.k += 1; heapq.heappush(n.q, (int(t + (b - x) * 1e6), n.k, data))
            return
        super().put(t, data)
c = Chain(down=Mudo(3, .2)); c.flags = 2 << 4; c.play(20); d = c.d; check("silencios de 0,2 s cada 3 s: no baja de nivel", d.k_level() == 2 and d.k_down() == 0, (d.k_level(), d.k_down()))
c = Chain(yaw=lambda s: 30 * math.sin(s), up=Mudo(5, .93, True, seed=2)).play(24); d = c.d; g = [x for t, x in c.given if x is not None]; st = [abs(b - a) for a, b in zip(g, g[1:])]; iv = [(b - a) / 1000 for a, b in zip(c.fr, c.fr[1:])]
check("cabeza retenida 0,93 s: la imagen no se corta y no vuelve al frente", max(iv[30:]) < 120 and d.k_n(6) == 0, (max(iv[30:]), d.k_n(6)))
r = c.s.do("h_summary"); q = re.search(r"cabeza_peor_retraso_us=(\d+) cabezas_tarde=(\d+) peor_pausa_sin_escuchar_us=(\d+)", r); q = [int(x) for x in q.groups()]; check("y el registro dice que fue la red, no nuestro hilo", 800000 < q[0] < 1000000 and q[1] > 200 and q[2] < 30000, q)
# === PARTE 1b: automatico
c = Chain().play(5); d = c.d; a = d.k_level(); c.play(12); check("automatico: empieza en el 4 y sube solo al 5", (a, d.k_level()) == (4, 5) and d.k_down() == 0 and c.stall == 0, (a, d.k_level()))
c.play(12); check("y se queda en el 5", d.k_level() == 5); c.dn.a = (4, 3, .3, 0); c.play(9.5); e = d.k_level(); c.dn.a = (4, 3, 0, 0); c.play(12); f = d.k_level(); c.play(14); check("30 % de perdidas: baja al 4, y no vuelve al 5 hasta pasados 20 s buenos", (e, f, d.k_level()) == (4, 4, 5), (e, f, d.k_level()))
# === PARTE 1c: lectura lenta
def tramos(c): return [k for i, k in enumerate(c.lv) if i == 0 or k != c.lv[i - 1]]
c = Chain(fila=268); d = c.d; c.play(16); a = tramos(c); n5 = [i for i, k in enumerate(c.lv) if k == 5]; nb = c.s.out.count("BAJA por lectura lenta"); c.play(10)
check("si el 5 tarda demasiado en leerse, vuelve solo al 4, con imagen", "CADENA SUBE nivel=5" in c.s.out.replace("  ", " ") and nb == 1 and d.k_level() == 4 and c.lv.count(4) > 300 and c.stall == 0, (a, nb, d.k_level(), c.lv.count(4)))
# === PARTE 1f: no insiste
c = Chain(fila=268); d = c.d; c.play(78); n0 = c.s.out.count("BAJA por lectura lenta"); c.play(95)
check("tras fallar 3 veces no insiste mas con el 5", n0 == 3 and c.s.out.count("BAJA por lectura lenta") == 3 and d.k_level() == 4, (n0, d.k_level()))
# === PARTE 1g: el 4 tambien lento
c = Chain(fila=245); c.flags = 5 << 4; c.play(8); check("tambien baja del 5 si se pide a mano", c.d.k_level() == 4 and c.shown > 100, (c.d.k_level(), c.shown))
c = Chain(fila=340).play(12); check("si ni el 4 cabe (todas abandonadas), baja en 4 s y vuelve la imagen", c.d.k_level() < 4 and c.shown > 150 and c.stall == 0, (c.shown, c.d.k_level()))
# === PARTE 1d: cabeza casi quieta, con el error de tamano del predictor (T4b)
yq = yaw_q; rn = random.Random(9)
def yaw_q(y): k = 1 + rn.uniform(-1, 1) * 1e-5; return [v * k for v in yq(y)]
c = Chain(yaw=lambda s: 12 + .02 * math.sin(s * 1.3) + rn.gauss(0, .003)); c.play(12); L = sorted(c.lat[60:]); check("cabeza casi quieta: cada imagen lleva el giro correcto, sin retrasos falsos", L[-1] < 80, (L[len(L) // 2], L[-1]))
# === PARTE 1e: red estrecha
class Tubo(Red):                                       # una red que solo deja pasar tantos Mbit/s
    def __init__(n, mb): super().__init__(); n.mb = mb; n.t = 0
    def put(n, t, data):
        n.t = max(n.t, t)
        if n.t - t > 40000: return
        n.t += len(data) * 8 / n.mb; super().put(n.t, data)
c = Chain(down=Tubo(40)).play(75); lv = sorted(set(c.lv)); t5 = sum(k == 5 for k in c.lv) / len(c.lv); check("red de 40 Mbit/s: prueba el 5 (49), no cabe, y pasa casi todo el tiempo en el 4 (30)", 5 in lv and t5 < .45 and sum(k == 4 for k in c.lv) / len(c.lv) > .5, (lv, t5))
c = Chain(down=Tubo(24)).play(45); check("red de 24 Mbit/s: baja del 4 al 3 (22)", c.d.k_level() in (3, 4) and 3 in c.lv, (sorted(set(c.lv)), c.d.k_level()))
# === PARTE 2: cargas
def paron(c, seg, k=0):
    d = c.d; n = c.now() + seg * 1e6
    while c.now() < n: c.step(5)
c = Chain(yaw=lambda s: 10.).play(6); d = c.d; w0 = d.w_wakes(); paron(c, 1.5); w1 = d.w_wakes(); c.play(1); check("paron de 1,5 s: no se envia nada", w0 == w1 == 0 and d.v_faking() == 1)
paron(c, 25); w2 = d.w_wakes(); check("carga de 25 s sin fotogramas: se avisa al juego y la VR no se cierra", w2 > 500 and d.v_faking() == 1, w2)
c.play(3); w3 = d.w_wakes(); c.play(8); check("al volver el juego, los avisos se dejan", d.w_wakes() == w3 and w3 - w2 < 60 and "se dejan de enviar" in c.s.out, (w2, w3, d.w_wakes())); n = c.shown; c.play(2); check("y la imagen sigue", c.shown - n > 45, c.shown - n)
paron(c, 3); c.play(1.5); paron(c, 3); w = d.w_wakes(); c.play(3); check("si se vuelve a parar enseguida, quedan fijos", d.w_wakes() - w > 120 and "quedan fijos" in c.s.out, d.w_wakes() - w)
# el juego sale de la VR y vuelve a entrar (carga con cambio de modo)
c = Chain().play(6); d = c.d; d.o_val(0); r = d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; o = c.out; c.step(4000); a = c.out - o; c.play(3); check("sale de la VR 4 s y vuelve: sigue fingiendo y enviando", d.v_faking() == 1 and a == 51 * d.k_ml(5) == 153 and c.out - o > 500, (r, a, d.k_ml(5), c.out - o))      # AC7: solo salen los tres «Cargando»
# === PARTE 3: salidas
def paron(c, seg, k=0):
    d = c.d; n = c.now() + seg * 1e6
    while c.now() < n: c.step(5)
c = Chain(yaw=lambda s: 0).play(5); d = c.d; c.up.down = True; c.play(60); a = d.v_faking(); c.up.down = False; c.play(2); b = c.shown; c.play(1); check("un minuto sin gafas: la VR sigue y la imagen vuelve", a == 1 and d.v_faking() == 1 and c.shown - b > 20, (a, c.shown - b))
c.flags = 1 | 2 << 4; c.play(.6); check("salida desde la Quest en plena partida: deja de fingir enseguida", d.v_faking() == 0 and d.k_stop() == 5); paron(c, .5); check("y guarda la medida en menos de medio segundo", "MEDIDA GUARDADA" in c.s.out)
c = Chain().play(5); d = c.d; paron(c, 5); c.flags = 1; paron(c, .6); check("tambien se puede salir en medio de una carga", d.v_faking() == 0 and d.k_stop() == 5)
# === PARTE 4: dos minutos sin senal
def paron(c, seg, k=0):
    d = c.d; n = c.now() + seg * 1e6
    while c.now() < n: c.step(5)
c = Chain(win=4000).play(5); d = c.d; c.up.down = True; paron(c, 600); b = d.v_faking(); paron(c, 1195); a = d.v_faking(); paron(c, 8); check("10 y 29 minutos sin la Quest: sigue (T5b); a los 30 sale", b == 1 and a == 1 and d.v_faking() == 0 and d.k_stop() == 6, (a, d.k_stop()))
# === PARTE 5: carga con pantalla plana
class Mem:                                             # memoria legible del juego simulado: 8 KB para bloques de sonido y huecos pequenos
    def __init__(m, d): m.b = d.i_game(0); m.k = 0
    def obj(m, n):
        if n > 64: return m.b + 6400 * 8
        m.k = (m.k + 1) % 32; return m.b + (7500 + m.k * 8) * 8
class Plana(Chain):
    """Como en T4c: el juego deja las gafas y ensena su menu de carga con sceHmdReprojectionStart2dVr."""
    def plana(c, seg, w=1920, h=1080):
        d = c.d; s = Mem(d); e = c.now() + seg * 1e6; k = 0; c.pl = getattr(c, "pl", []); ds = [ts_(d.k_eye(2 + i), w, h, w, tile=10) for i in (0, 1)]
        for x in ds: x[3] |= 0xf2e
        t2 = s.obj(32); lab = s.obj(8); par = s.obj(48)
        while c.now() < e:
            for i in range(8): C.c_uint32.from_address(t2 + 4 * i).value = ds[k & 1][i]
            U.from_address(par).value = t2; U.from_address(par + 32).value = lab; U.from_address(lab).value = 1
            n = c.now(); d.h_call(441, par, c.f, 0, 0, 0, 0); c.step(max(.5, 16.68 - (c.now() - n) / 1000)); c.f += 1; k += 1
c = Plana().play(6); d = c.d; lv = d.k_level(); n0 = c.shown; o = len(c.lv); st = c.stall; c.plana(16); n = c.shown - n0; z = c.lv[o + 3:]
check("carga de 16 s: la Quest recibe unas 15 imagenes planas por segundo", 200 < n < 260 and set(z) == {6}, (n, set(z), [d.k_flat(i) for i in range(3)]))
check("sin salir de la VR, sin avisos ni esperas, y el nivel no baja", d.v_faking() == 1 and d.k_level() >= lv and c.stall == st and d.w_wakes() == 0, (d.v_faking(), d.k_level(), lv, c.stall, d.w_wakes()))
im = c.rx.img(0); check("la imagen llega entera, de 480x270", im.shape[:2] == (270, 480) and im.std() > 5 and c.rx.d.r_n(11) == c.rx.d.r_n(12) == 51, (im.shape, im.std(), c.rx.d.r_n(11)))
o = len(c.lv); n1 = c.shown; c.play(3); check("al volver el juego vuelve la imagen de gafas, al mismo nivel", c.lv[-1] >= lv and c.shown - n1 > 70 and 6 not in c.lv[o + 6:], (c.lv[-5:], c.shown - n1))
c.play(2); r = c.s.do("h_summary"); check("y el registro lo cuenta", "cadena_plana:" in r, r[-900:])
# === PARTE 6: sonido
import struct
class Mem:                                             # memoria legible del juego simulado: 8 KB para bloques de sonido y huecos pequenos
    def __init__(m, d): m.b = d.i_game(0); m.k = 0
    def obj(m, n):
        if n > 64: return m.b + 6400 * 8
        m.k = (m.k + 1) % 32; return m.b + (7500 + m.k * 8) * 8
c = Chain().play(2); d = c.d; s = c.s; M = Mem(d)
d.a_last.restype = d.a_zero.restype = U; d.a_n.restype = C.c_uint32; AU = 108; OPEN, CLOSE, OUT, OUTS, VOL, ST = range(6)
for k in range(6): d.h_bind(600 + k, AU + k)
d.o_libs(12); s.do("h_tick"); check("se ponen los 6 ganchos de sonido", all(d.h_is(600 + k, AU + k) == 2 for k in range(6)), [d.h_is(600 + k, AU + k) for k in range(6)])
snd = []; class_send = c.cb
def send(p, n, ip, port):
    b = C.string_at(p, n)
    if b[:4] == b"PQA1": snd.append(b); return n
    c.dn.put(d.d_now(), b); c.out += 1; return n
c.cb2 = SENDF(send); d.k_init(c.cb2)
def llama(fn, *a): a = list(a) + [0] * (6 - len(a)); return d.h_call(600 + fn, *a) & 0xffffffff
def bloque(fmt, n, p, amp=.4):
    x = amp * np.sin(2 * np.pi * 440 * np.arange(p, p + n) / 48000)
    if fmt == 5: b = np.zeros((n, 8), np.float32); b[:, 0] = x; b[:, 1] = -x; return b
    if fmt == 4: return np.stack([x, -x], 1).astype(np.float32)
    return (np.stack([x, -x], 1) * 32767).astype(np.int16)
buf = M.obj(8192)
def toca(h, fmt, n, seg, por_lista=False, amp=.4):
    e = c.now() + seg * 1e6; p = toca.p
    while c.now() < e:
        b = bloque(fmt, n, p, amp).tobytes(); C.memmove(buf, b, len(b)); p += n
        if por_lista: L = M.obj(16); C.c_int32.from_address(L).value = h; U.from_address(L + 8).value = buf; r = llama(OUTS, L, 1)
        else: r = llama(OUT, h, buf)
        assert r == 256; toca.ult = d.a_last(0); assert bytes(C.string_at(buf, len(b))) == b, "se tocaron los datos del juego"
        for _ in range(max(1, n // 256)): c.step(n / 48 / max(1, n // 256)); d.a_send()
    toca.p = p
toca.p = 0
h = llama(OPEN, 0xff, 0, 0, 256, 48000, 5); toca(h, 5, 256, .5); check("la Quest no lo ha pedido: no se envia nada y la TV recibe lo suyo", not snd and toca.ult == buf and d.a_n(0) == 0)
c.flags = 2; c.step(100); toca(h, 5, 256, 2); a = [struct.unpack_from("<IIQQHHI", b) for b in snd]; pos = sorted({x[1] for x in a})
check("pedido: sale todo, sin huecos y con copia", 360 < len(pos) < 390 and all(y - x == 256 for x, y in zip(pos, pos[1:])) and len(a) > 1.95 * len(pos), (len(pos), len(a)))
m = {x[1]: np.frombuffer(b[32:], np.int16).reshape(-1, 2) for x, b in zip(a, snd)}; w = np.concatenate([m[p] for p in pos]); q = np.abs(np.fft.rfft(w[:, 0] * np.hanning(len(w)))); f = q.argmax() * 48000 / len(w)
check("48 kHz estereo sin comprimir, igual que lo que suena en la TV", abs(f - 440) < 2 and abs(int(np.abs(w[:, 0]).max()) - 13107) < 8 and np.abs(w[:, 0].astype(int) + w[:, 1]).max() <= 1 and all(len(b) == 1056 for b in snd), (f, np.abs(w[:, 0]).max()))
u = np.array([(x[1], x[3]) for x in a], float); z = np.polyfit(u[:, 0], u[:, 1] - u[0, 1], 1); e_ = np.abs(u[:, 1] - u[0, 1] - np.polyval(z, u[:, 0])).max(); check("la hora de cada trozo es la de la PS4", e_ < 1500 and abs(z[0] - 20.83) < .7, (e_, z))
check("la TV sigue recibiendo el bloque del juego", toca.ult == buf and d.a_n(2) == 0)
c.flags = 2 | 4; c.step(100); toca(h, 5, 256, .5); check("silenciar la TV: recibe ceros, el juego no nota nada y la Quest sigue oyendo", toca.ult == d.a_zero() and len(snd) > len(a) + 150, len(snd) - len(a))
toca(h, 5, 256, .3, True); check("tambien si entrega por lista", toca.ult == d.a_zero())
hv = llama(OPEN, 0xff, 2, 0, 256, 48000, 0); k = d.a_n(0); r = llama(OUT, hv, buf); check("la voz del chat ni se envia ni se calla", d.a_last(0) == buf and d.a_n(0) == k)
c.up.down = True; c.step(3500); n = len(snd); toca(h, 5, 256, 1); check("si se va la Quest, vuelve el sonido a la TV y no se envia", toca.ult == buf and len(snd) == n, len(snd) - n); c.up.down = False; c.flags = 2; c.step(300)
llama(CLOSE, h); h2 = llama(OPEN, 0xff, 0, 0, 1024, 48000, 1); snd.clear(); toca(h2, 1, 1024, 1.5); check("cierra y abre otro de 1024 en 16 bits: sigue", len(snd) > 500, len(snd))
v = M.obj(32); [C.c_int32.from_address(v + 4 * i).__setattr__("value", 16384) for i in range(8)]; llama(VOL, h2, 3, v); snd.clear(); toca(h2, 1, 1024, .5); x = max(int(np.abs(np.frombuffer(b[32:], np.int16)).max()) for b in snd[40:]); check("respeta el volumen que pone el juego", abs(x - 6553) < 20, x)
d.h_removef(); check("al retirarse, el juego queda con las funciones de siempre", all(d.h_is(600 + k, AU + k) == 1 for k in range(6)))
# === PARTE 7: sonido de un puerto abierto antes de los ganchos (reutiliza las definiciones de la parte 6, que escribe pruebas/ejecuta.py)
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
for fmt, n, ch in ((5, 256, 8), (4, 512, 2), (1, 1024, 2)):
    c = None; exec("c = Chain().play(1); d = c.d; s = c.s; d.a_last.restype = d.a_zero.restype = U; d.a_n.restype = C.c_uint32"); [d.h_bind(600 + k, AU + k) for k in range(6)]; d.o_libs(12); s.do("h_tick"); snd.clear(); c.cb2 = SENDF(send); d.k_init(c.cb2); d.a_chan(ch); M = Mem(d); buf = M.obj(8192)
    c.flags = 2; c.step(200); toca(0x20000007, fmt, n, 5); check(f"deducido: {ch} canales, formato {fmt}, {n} muestras", d.a_n(8) == 1 and d.a_n(6) == fmt and d.a_n(7) == n and len(snd) > 100, [d.a_n(i) for i in (8, 6, 7, 0)])
# === PARTE 8: formato que no se reconoce
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
ruido = np.random.default_rng(3).bytes(4096); C.memmove(buf, ruido, 4096); d.a_chan(2); c.flags = 2; c.step(200); snd.clear()
for _ in range(2300): llama(OUT, 0x20000009, buf); c.step(5.333); d.a_send()
check("datos sin sentido: no se envia, la TV suena igual y queda apuntado", not snd and d.a_last(0) == buf and "SONIDO NO RECONOCIDO" in c.s.out, len(snd))

# === PARTE 9: los mandos de la Quest en el DualShock
import struct
class Mem:
    def __init__(m, d): m.b = d.i_game(0); m.k = 0
    def obj(m, n):
        if n > 64: return m.b + 6400 * 8
        m.k = (m.k + 1) % 32; return m.b + (7500 + m.k * 8) * 8
c = Chain().play(1); d = c.d; s = c.s; M = Mem(d); PD = 114; d.q_ds.restype = C.POINTER(C.c_uint8); d.q_n.restype = C.c_uint32
for k in range(4): d.h_bind(610 + k, PD + k)
d.o_libs(12); s.do("h_tick"); check("se ponen los 4 ganchos del mando", all(d.h_is(610 + k, PD + k) == 2 for k in range(4)), [d.h_is(610 + k, PD + k) for k in range(4)])
vb = []
def send(p, n, ip, port):
    b = C.string_at(p, n)
    if b[:4] == b"PQV1": vb.append((d.d_now(), b)); return n
    c.dn.put(d.d_now(), b); c.out += 1; return n
c.cb2 = SENDF(send); d.k_init(c.cb2); ds = d.q_ds(); buf = M.obj(8192); H = 0x31; KEY = 0x5133535032353337; seq = [0]
def ll(fn, *a): return d.h_call(610 + fn, *(list(a) + [0] * (6 - len(a)))) & 0xffffffff
def dual(b=0, st=(128,) * 4, l2=0, r2=0, con=1, n=1, dedos=0):
    for i in range(max(n, 1)): C.memmove(C.addressof(ds.contents) + 120 * i, struct.pack("<I6BH40xB7x16xB3xQ16xB15x", b, *st, l2, r2, 0, dedos, con, 1000 + i, 1), 120)
    d.q_set(n, H)
def quest(b=0, st=(128,) * 4, l2=0, r2=0, fl=1, xy=(0, 0), key=KEY, ip=IPQ, sq=None):
    if sq is None: seq[0] += 1
    p = struct.pack("<IIQQI6B3H", 0x314d5150, seq[0] if sq is None else sq, key, 0, b, *st, l2, r2, fl, *xy); d.k_feed(p, len(p), ip, PRT)
def lee(fn=2, n=1):
    C.memset(buf, 0xcc, 120 * 64); r = ll(1, H, buf, 64) if fn == 1 else ll(2, H, buf); o = []
    for i in range(r if fn == 1 and r < 65 else 1): x = C.string_at(buf + 120 * i, 120); v = struct.unpack_from("<I6B", x); o.append(dict(b=v[0], st=v[1:5], l2=v[5], r2=v[6], ded=x[52], xy=struct.unpack_from("<2H", x, 60), con=x[76], t=struct.unpack_from("<Q", x, 80)[0], raw=x))
    return r, o
N = (128,) * 4
assert ll(0, 0x10000000, 0, 0, 0) == H; dual(0x4000, (10, 128, 128, 128), 30); r, o = lee(); check("sin mandos de la Quest: el DualShock, byte a byte", r == 0 and o[0]["raw"] == C.string_at(ds, 120), o)
quest(0x2000 | 0x100, (255, 128, 200, 128), 255, 9); r, o = lee(); z = o[0]; check("se suman: botones de los dos, joystick mas movido y gatillo mas apretado", z["b"] == 0x6100 and z["st"] == (255, 128, 200, 128) and (z["l2"], z["r2"]) == (255, 9) and z["t"] == 1000 and z["con"] == 1, z)
quest(0, (140, 128, 128, 128)); z = lee()[1][0]; check("el DualShock sigue mandando si es el que se mueve", z["b"] == 0x4000 and z["st"] == (10, 128, 128, 128) and z["l2"] == 30, z)
dual(n=5); quest(0x8000); r, o = lee(1); check("lectura de varias muestras: en todas", r == 5 and [z["b"] for z in o] == [0x8000] * 5 and [z["t"] for z in o] == [1000 + i for i in range(5)], (r, o))
dual(); quest(0x100000, fl=3, xy=(480, 471)); z = lee()[1][0]; check("panel tactil", z["b"] == 0x100000 and z["ded"] == 1 and z["xy"] == (480, 471), z)
dual(dedos=1); z = lee()[1][0]; check("si hay un dedo en el DualShock, manda el suyo", z["ded"] == 1 and z["xy"] == (0, 0), z)
dual(); quest(0x4000); c.step(100); a = lee()[1][0]["b"]; c.step(80); b = lee()[1][0]["b"]; check("si dejan de llegar, a los 150 ms no queda nada apretado", a == 0x4000 and b == 0, (a, b))
quest(0x4000); quest(0x2000, sq=seq[0] - 1); check("uno viejo no cuenta", lee()[1][0]["b"] == 0x4000); quest(0x8000, key=1); quest(0x8000, ip=IPQ + (1 << 24)); quest(0x8000 | 1 | 1 << 16, fl=1); z = lee()[1][0]["b"]; check("ni uno ajeno; y los bits que no son botones se quitan", z == 0x8000, hex(z))
quest(0x4000, fl=0); check("mandos apagados en el menu: solo el DualShock", lee()[1][0]["b"] == 0)
quest(0x4000); dual(con=0); z = lee()[1][0]; check("DualShock desconectado: no se inventa nada", z["b"] == 0 and z["con"] == 0, z); d.q_set(-1, H); r, o = lee(); check("y un error se devuelve tal cual", r == 0x80920003 and o[0]["raw"] == b"\xcc" * 120, hex(r))
dual(); d.q_set(1, H + 1); ll(0, 0x10000000, 2, 0, 0); quest(0x4000); r = d.h_call(612, H + 1, buf, 0, 0, 0, 0); z = struct.unpack_from("<I", C.string_at(buf, 4))[0]; check("un mando especial (volante, palanca) no se toca", z == 0); d.q_set(1, H)
v = M.obj(8)
def vibra(g, p): C.memmove(v, bytes([g, p]), 2); return ll(3, H, v)
def corre(ms):
    for _ in range(ms): c.step(1); d.a_send()
vibra(200, 40); corre(400); w = [struct.unpack("<IIQBB6x", b) for _, b in vb]; check("vibracion: llega al DualShock y a la Quest, y se repite mientras dura", d.q_vib() == 200 | 40 << 8 and 5 <= len(w) <= 8 and all(x[3:5] == (200, 40) and x[2] == KEY for x in w), (d.q_vib(), len(w)))
vb.clear(); vibra(0, 0); corre(400); w = [b[16:18] for _, b in vb]; check("al parar se dice tres veces y se calla", w == [b"\0\0"] * 3 and d.q_vib() == 0, w)
c.up.down = True; c.step(3500); quest(0x4000, sq=seq[0] + 50); vb.clear(); vibra(9, 9); corre(200); check("si se va la Quest: ni mandos ni vibracion por la red; el DualShock, igual", lee()[1][0]["b"] == 0 and not vb and d.q_vib() == 9 | 9 << 8, len(vb)); c.up.down = False; c.step(300)
seq[0] += 60; quest(0x4000); check("y al volver, vuelve", lee()[1][0]["b"] == 0x4000)
r = s.do("h_summary"); check("el registro lo cuenta", "mando: id=" in r, r[-600:])
d.h_removef(); check("al retirarse, el juego queda con las funciones de siempre", all(d.h_is(610 + k, PD + k) == 1 for k in range(4))); dual(0x10); quest(0x4000); check("y el mando normal funciona solo", lee()[1][0]["b"] == 0x10)
# === PARTE 16: niveles 6 a 8 (v1.34): imagen, geometria y ordenes de la GPU
exec(open("test_gpu.py", encoding="utf-8").read()); g_img()
# === PARTE 17: reenvio de paquetes perdidos
exec(open("test_gpu.py", encoding="utf-8").read()); g_red()
# === PARTE 18: sube y baja solo
exec(open("test_gpu.py", encoding="utf-8").read()); g_auto()
# === PARTE 19: fallos de la GPU y salida del juego
exec(open("test_gpu.py", encoding="utf-8").read()); g_mal()
# === PARTE 20: red que da para el 7 pero no para el 8
exec(open("test_gpu.py", encoding="utf-8").read()); g_tubo()
# === PARTE 21: el juego va mas lento
exec(open("test_gpu.py", encoding="utf-8").read()); g_juego()
# === PARTE 22: hilos de verdad
exec(open("test_gpu.py", encoding="utf-8").read()); g_hilos()
# === PARTE 23: apunte de la primera lectura
exec(open("test_gpu.py", encoding="utf-8").read()); g_apunte()
# === PARTE 24: medida por nivel
exec(open("test_gpu.py", encoding="utf-8").read()); g_medida()
# === PARTE 25: la Quest se duerme y despierta
exec(open("test_gpu.py", encoding="utf-8").read()); g_duerme()
# === PARTE 26: se duerme, y se abre la app de nuevo
exec(open("test_gpu.py", encoding="utf-8").read()); g_duerme(20, nueva=True)
# === PARTE 27: el 82 vuelve al 65
exec(open("test_gpu.py", encoding="utf-8").read()); g_82()
# === PARTE 28: rachas de perdidas
exec(open("test_gpu.py", encoding="utf-8").read()); g_rachas()
# === PARTE 29: el envio repartido, medido solo
exec(open("test_gpu.py", encoding="utf-8").read()); g_reparto()
# === PARTE 30: rachas seguidas y red muy mala
exec(open("test_gpu.py", encoding="utf-8").read()); g_rachas2()
# === PARTE 31: silencios sueltos del WiFi
exec(open("test_gpu.py", encoding="utf-8").read()); g_silencio()
# === PARTE 32: seguro de arranque y perfil
exec(open("test_seguro.py", encoding="utf-8").read())
# === PARTE 33: 4 horas y busqueda
exec(open("test_red.py", encoding="utf-8").read())
# === PARTE 34: bordes sin mezclar posturas
exec(open("test_borde.py", encoding="utf-8").read())
# === PARTE 35: 12 horas
exec(open("test_12h.py", encoding="utf-8").read())
# === PARTE 36: la ventana «Conecta PlayStation VR» al terminar la VR
exec(open("test_ventana.py", encoding="utf-8").read())

# === PARTE 37: entrega por capas (Ace Combat 7)
yaw = lambda s: 35 * math.sin(s * .9)
c = Chain(yaw=yaw).play(12); d = c.d; check("una capa, con la postura dentro: imagenes seguidas y con la postura exacta", c.shown > 200 and c.stall == 0 and max(c.err) < 1e-6 and "postura=en_la_capa+0x00000054" in c.s.out, (c.shown, c.stall, max(c.err)))
im = c.rx.img(0); print("nivel", c.rx.d.r_n(7)); check("la imagen es la de la primera capa", im.mean() > 1, im.mean())
ML_N[0] = 3; c.play(6); check("con 3 capas sigue saliendo la escena, y se apunta el cambio", c.stall == 0 and "cuantas=3" in c.s.out and max(c.err) < 1e-6 and c.s.out.count("   capa 2 ") == 1); a = c.shown
ML_N[0] = 1; ML_POSE[0] = False; k = len(c.err); c.play(6); check("sin la postura dentro: usa la ultima entregada y no se corta", c.stall == 0 and c.shown - a > 100 and "postura=la_ultima_entregada" not in c.s.out[:200] and max(c.err[k:]) < 1e-3, (c.shown - a, max(c.err[k:])))
ML_POSE[0] = True; k = MLA + 4 * 0xa8; H8 = 0x81110008; rr = [d.h_call(430, *x, 0, 0, 0) for x in ((0, 1, k), (MLA, 0, k), (MLA, 5, k), (MLA, 1, 0), (MLA + 3, 1, k), (0x10, 1, k), (MLA, 1, 0x10))]
check("parametros nulos, ilegibles o cantidad imposible: error, sin leerlos", rr == [H8] * 7, [hex(x) for x in rr])
c.play(3); check("y despues sigue", c.stall == 0)
# === PARTE 38: los dos ojos en una imagen, organizacion 14 (Ace Combat 7, AC7_vr1)
exec(open("test_gpu.py", encoding="utf-8").read())
SW, SH, SP = 2112, 1188, 2176; THIN = 0x80000000; UVS = [.2093, .3959, .2527, .5, .2093, .3959, .7473, .5]
from PIL import Image
D14 = OP.direcciones(SW, SH, SP, 2, False); LADO2 = np.concatenate([np.asarray(Image.fromarray(real(e).copy()).resize((SW // 2, SH), Image.BILINEAR)) for e in (0, 1)], 1)
def pinta(im, D, p): h, w = im.shape[:2]; b = np.zeros(p * ((h + 63) // 64 * 64), "<u4"); q = np.full((h, w, 4), 255, np.uint8); q[..., [2, 1, 0]] = im; b[D // 4] = q.copy().view("<u4")[..., 0]; return b.tobytes()
R14 = pinta(LADO2, D14, SP)
class Lado(Gpu):
    def __init__(c, tam=(SW, SH, SP), dato=None, **k):
        Gpu.__init__(c, **k); d = c.d; dato = dato or R14; d.g_tam(*tam)
        for i in (0, 2): C.memmove(d.k_eye(i), dato, len(dato))
        c.desc = [[ts_(d.k_eye(2 * i), *tam, tile=14)] * 2 for i in (0, 1)]; [x.__setitem__(3, x[3] | 0xf2e) for q in c.desc for x in q[:1]]; (C.c_float * 8).from_address(c.m.p + 24)[:] = UVS; ML_POSE[0] = False
def vent(e): w = LADO2.shape[1] // 2; return LADO2[:, w * e:w * e + w].astype(float)
def refl(e, rc, nx, ny):
    im = vent(e); h, w = im.shape[:2]; x = np.clip((rc[0] + (np.arange(nx) + .5) / nx * rc[2]) * w - .5, 0, w - 1); y = np.clip((rc[1] + (np.arange(ny) + .5) / ny * rc[3]) * h - .5, 0, h - 1)
    X = x.astype(int); Y = y.astype(int); fx = (x - X)[None, :, None]; fy = (y - Y)[:, None, None]; X1 = np.minimum(X + 1, w - 1); Y1 = np.minimum(Y + 1, h - 1)
    return (im[Y][:, X] * (1 - fx) + im[Y][:, X1] * fx) * (1 - fy) + (im[Y1][:, X] * (1 - fx) + im[Y1][:, X1] * fx) * fy
def l_dir(): d = new(1).d; r = random.Random(5); check("organizacion 14: cada punto donde dice la referencia, y la mitad derecha con su direccion corrida", all(d.k_at(x, y, SP | THIN) == D14[y, x] and (x < 1024 or d.k_at(x - 1024, y, SP | THIN) + 0x40000 == D14[y, x]) for x, y in ((r.randrange(SW), r.randrange(SH)) for _ in range(20000))))
def l_cpu():
    for rank in (4, 5):
        c = Lado(rank=rank); c.play(4); im = [c.rx.img(e) for e in (0, 1)]; w = [np.asarray(Image.fromarray(vent(e).astype(np.uint8)).resize(im[e].shape[1::-1], Image.BILINEAR)) for e in (0, 1)]; q = [round(psnr(im[e], w[e]), 1) for e in (0, 1)]; z = [round(psnr(im[e], w[1 - e]), 1) for e in (0, 1)]
        print("  nivel", c.rx.d.r_n(7), "parecido", q, "cruzado", z, "malas", c.d.k_n(3)); check(f"procesador nivel {rank}: sale, cada ojo el suyo", c.shown > 60 and min(q) > 17 and min(q) > max(z) + 1 and c.d.k_n(3) == 0 and c.stall == 0, (c.shown, q, z, c.d.k_n(3)))
def l_gpu(*r):
    for rank in r:
        c = Lado(rank=rank); c.play(4.5); g = c.g(); q = []
        check(f"nivel {rank}: llega por la GPU, con ordenes bien formadas", c.rx.d.r_n(7) == rank + 1 and g["malas"] == 0 and g["sin_permiso"] == 0 and g["distintos"] == 0 and g["repasados"] > 30, (c.rx.d.r_n(7), g, c.d.k_n(3)))
        for e in (0, 1):
            for z in (0, 1):
                im = c.etc(e, z); a = refl(e, c.rc(e, z), im.shape[1], im.shape[0]); m = im.any(2) if z == 0 else np.ones(im.shape[:2], bool)
                q.append(round(psnr(im[m], a[m]), 1))
        print("  nivel", rank, "calidad", q, g); check(f"nivel {rank}: cada punto en su sitio", min(q) > 25, q)
def l_label():
    for rank in (5, 8):
        c = Lado(rank=rank); f = c.frame
        class Cero(int): pass
        c.play(4); n = c.shown; ant = globals()["ml_call"]
        def cero(k): L = U.from_address(k.m.p + 56).value; U.from_address(L).value = 0; ant(k)
        globals()["ml_call"] = cero; c.play(4); globals()["ml_call"] = ant; g = c.g(); check(f"etiqueta siempre a cero, nivel {rank}: sigue saliendo", c.shown - n > 100 and g["malas"] == 0 and g["sin_permiso"] == 0 and c.d.k_level() == rank, (c.shown - n, c.d.k_level(), g))
def l_30():
    c = Lado(rank=8, gpu=26.0); c.play(9); n = c.shown; t = c.now(); c.play(3); s = (c.now() - t) / 1e6; v = (c.shown - n) / s; g = c.g(); print("  juego a 30:", round(v, 1), "imagenes/s", g); check("juego a 30: llegan las 30, no 15", v > 27 and g["malas"] == 0 and g["sin_permiso"] == 0, (v, g))
def l_capa():
    W = 1920; H = 1080; D = OP.direcciones(W, H, W, 2, False); menu = np.asarray(Image.fromarray(LADO2).resize((W, H), Image.BILINEAR)); negro = bytes(len(R14)); m2 = pinta(menu, D, W)
    c = Lado(rank=5, dato=negro); d = c.d; C.memmove(d.k_eye(2), m2, len(m2)); c.desc[1] = c.desc[0]; T = (C.c_uint32 * 8).from_address(d.i_game(0) + 6400 * 8 + 2048); T[:] = ts_(d.k_eye(2), W, H, W, tile=14); T[3] |= 0xf2e; ant = globals()["ml_call"]
    def dos(k):
        ML_N[0] = 1; b = d.i_game(0) + 6400 * 8; r = d.h_call; 
        def h(sl, a, n, *z):
            if sl == 430: C.memmove(a + 0xa8, a, 0xa8); U.from_address(a + 0xa8).value = U.from_address(a + 0xb0).value = C.addressof(T); C.c_uint32.from_address(a + 0xa8 + 0x78).value = 2; n = 2
            return r(sl, a, n, *z)
        class P: pass
        k2 = P(); k2.__dict__.update(k.__dict__); k2.d = type("D", (), {"h_call": staticmethod(h), "i_game": staticmethod(d.i_game)})(); ant(k2)
    globals()["ml_call"] = dos; c.play(5); im = [c.rx.img(e) for e in (0, 1)]; q = [round(psnr(im[e], np.asarray(Image.fromarray(menu[:, 960 * e:960 * e + 960]).resize(im[e].shape[1::-1], Image.BILINEAR))), 1) for e in (0, 1)]
    check("escena en negro y menu en la segunda capa: se ve el menu, cada ojo el suyo", min(q) > 17 and "se envia la 1" in c.s.out, (q, c.d.k_n(3), [l for l in c.s.out.split("\n") if "a la vista" in l][-2:]))
    C.memmove(d.k_eye(0), R14, len(R14)); n = c.shown; c.play(3); globals()["ml_call"] = ant; check("al volver la escena, vuelve a ella", c.s.out.count("se envia la 0") >= 2 and c.shown - n > 60 and c.stall == 0, c.shown - n)
EV = lambda d: (C.c_uint64 * 4).from_address(d.i_game(0) + 6400 * 8 + 3072)
def l_espera():
    """La medida de las esperas: no cambia nada, y dice en que funcion, en que hilo, cuanto y con que aviso."""
    c = Lado(rank=5, gpu=20.0); d = c.d; d.q_es.argtypes = [C.c_uint32, C.c_uint32, U, U, U]; d.q_me.argtypes = [U]; d.q_ec(1); e = EV(d); out = d.i_game(0) + 6400 * 8 + 3200; ant = globals()["ml_call"]; v = []
    for s, f in ((620, 118), (621, 119), (622, 120), (623, 124), (624, 129)): d.h_bind(s, f)
    d.h_tick(); assert d.h_is(621, 119) == 2; est = [0]
    def f(k):
        n = est[0]; est[0] += 1; d.q_me(7); d.q_es(9000, 0, 7 << 48, 0xfff3, 1 << 12 if n % 2 else 2 << 12); r = d.h_call(621, 0x55, C.addressof(e), 1, out, 0, 0); v.append((r, e[0], d.h_call(620, C.addressof(e), 0, 0, 0, 0, 0)))
        ant(k); d.q_me(8); d.q_es(3000, 0x8002003c, 0, 0, 0); v.append((d.h_call(622, 1, 2, 3, 0, 0, 0) & 0xffffffff, 0, 0)); d.q_es(500, 0, 0, 0, 0); d.h_call(623, 500, 0, 0, 0, 0, 0); d.q_me(7)
    globals()["ml_call"] = f; c.play(28); globals()["ml_call"] = ant; o = c.s.out; L = [l for l in o.split("\n") if "ESPERAS ventana" in l]; R = [l for l in o.split("\n") if "us_por_imagen=" in l]; P = [l for l in o.split("\n") if l.startswith("      +")]
    print("\n".join(L + R[:6] + P[:8])); check("cada funcion se llama una vez y su respuesta pasa intacta", d.q_esn(0) == est[0] and d.q_esn(1) == est[0] and d.q_esn(5) == est[0] and v[0] == (0, 7 << 48, 1) and v[1][0] == 0x8002003c and c.stall == 0, (d.q_esn(0), est[0], v[:2]))
    check("una ventana de 10 s, a los 15 s de VR", len(L) == 1 and d.k_ml(3) == 1 and " refresco=" in L[0] and " cambio=0" in L[0], L)
    a = [l for l in R if "WaitEqueue" in l]; b = [l for l in R if "WaitEventFlag" in l]; check("dice funcion, hilo, tiempo y aviso", len(a) == 1 and "hilo=h7/ENTREGA" in a[0] and "media_us=90" in a[0] and "refresco=" in a[0] and "de_dos_o_mas=" in a[0] and len(b) == 1 and "hilo=h8/-" in b[0] and "sin_aviso=" in b[0], (a, b))
    check("y el paso a paso de unas imagenes", len(P) > 30 and any("ENTREGA la imagen" in l for l in P) and any("(refresco)" in l for l in P) and any("cuenta de refrescos=1" in l for l in P), P[:4])
    d.q_ec(-5); check("la cuenta de refrescos pasa tal cual, tambien un error", d.h_call(620, C.addressof(e), 0, 0, 0, 0, 0) & 0xffffffff == 0xfffffffb); d.q_ec(3); check("  y un puntero raro", d.h_call(620, 0x10, 0, 0, 0, 0, 0) == 3)
def l_cargando():
    """v0.6: sin 12 s en blanco. La GPU lee desde los 1,5 s; y si no hay imagen, la Quest ensena «Cargando»."""
    c = Lado(gpu=26.0); t0 = c.now(); c.play(1.2); a = c.shown; c.play(1.6); print("  arranque: a los 1,2 s", a, "imagenes; niveles", pasos(c)); check("arranque: imagen desde el primer segundo y a 65 grados antes de 3 s, sin pasar por la pantalla de carga", a > 20 and c.d.k_level() == 8 and 6 not in c.lv, (a, c.d.k_level(), pasos(c)))
    b = c.desc; c.desc = [[list(x) for x in q] for q in b]
    for q in c.desc:
        for x in q: x[1] = (x[1] & ~(63 << 20)) | 4 << 20
    n = c.shown; c.play(1.5); z = c.shown - n; c.play(3.5); im = c.rx.img(0); d = c.d; d.k_ink.restype = C.c_void_p; tinta = np.frombuffer(C.string_at(d.k_ink(), 480 * 270), np.uint8).reshape(270, 480); ref = np.stack([8 + tinta * (224 / 255), 10 + tinta * (228 / 255), 16 + tinta * (234 / 255)], 2)
    check("sin imagen 2 s: la Quest ensena «Cargando»", z < 4 and c.lv[-1] == 6 and im.shape[:2] == (270, 480) and psnr(im, ref) > 28 and d.k_ml(5) >= 3 and "CARGANDO" in c.s.out, (z, c.lv[-3:], im.shape, d.k_ml(5)))
    c.desc = b; n = c.shown; o = len(c.lv); c.play(1); q = calidad(c); check("vuelve la imagen: enseguida, sin restos de la carga", c.shown - n > 25 and 6 not in c.lv[o + 2:] and c.lv[-1] == 9 and min(q) > 25 and c.g()["malas"] == 0, (c.shown - n, c.lv[o:o + 6], q)); k = d.k_ml(5); c.play(4); check("y no se vuelve a ensenar", d.k_ml(5) == k)
    c.step(88000); k2 = d.k_ml(5); c.step(12000); check("a los 90 s sin nada, se calla", k2 - k > 25 and d.k_ml(5) - k2 <= 2, (k, k2, d.k_ml(5)))
    c = Lado(app=False, fila=900, gpu=26.0); c.play(12); fr = [y - x for x, y in zip(c.fr, c.fr[1:])]; print("  procesador lento y sin GPU: niveles", pasos(c), "mayor hueco", max(fr) / 1e6); check("si el procesador no llega, nunca mas de 3 s sin nada que ver", max(fr) < 3e6 and c.stall == 0, max(fr))
def l_cuenta():
    """AC7_vr3: se entro en el modo VR antes de que acabara la cuenta atras y salio la ventana de la consola."""
    exec(open("test_ventana.py", encoding="utf-8").read().split("def fin()")[0], globals())
    def arma(quest=True, prep=1):
        s = dlg(0); d = s.d; s.cb2 = SENDF(lambda p, n, ip, port: n); d.k_init(s.cb2); d.k_feed.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, C.c_uint32]; d.s_mark(1, 0, 0); d.s_start(); d.p_prep(prep); d.p_init(1); s.rx = Rx(); s.n = 0; s.c(LOAD, 0xEB); d.d_service(); s.c(INIT)
        def cabeza():
            s.n += 1; p = s.rx.head(s.n, d.d_now(), [0, 0, 0, 1], 256, 0); quest and d.k_feed(p, len(p), IPQ, PRT)
        def tic(): s.tk = getattr(s, "tk", 0) + 1; (s.tk % 5 == 0 and cabeza()); (s.tk % 25 == 0 and d.s_tick())       # el hilo de observacion, cada 50 ms
        s.cabeza = cabeza; s.keep = SLEEP(tic); d.d_sleepcb(s.keep); cabeza(); d.s_tick(); return s
    s = arma(); d = s.d; t = d.d_now(); r = s.c(OPEN, PA); us = d.d_now() - t; check("con la Quest conectada: empieza al momento y la ventana de la consola no sale", r == 0 and d.d_opens() == 0 and d.p_state() == 4 and d.s_get() == ord("C") and us < 400000 and "se empieza ya" in s.out, (r, d.d_opens(), d.p_state(), us, s.out[-600:]))
    s.cabeza(); s.adv(1.1); s.cabeza(); check("y al juego se le dice que el visor esta conectado", s.c(UPD) == 3 and res(s)[1][0] == 0 and s.c(TERM) == 0); b = (C.c_uint32 * 8)(); s.cabeza(); d.h_call(64, C.addressof(b), 0, 0, 0, 0, 0); check("  y listo", b[0] == 0 and b[3] == 1920, list(b))
    s = arma(quest=False); d = s.d; t = d.d_now(); r = s.c(OPEN, PA); check("sin la Quest: la ventana de siempre, sin esperas", r == 0 and d.d_opens() == 1 and d.p_state() == 1 and d.d_now() - t < 50000, (d.d_opens(), d.p_state()))
    s = arma(prep=0); d = s.d; r = s.c(OPEN, PA); check("si no se puede preparar: ventana de la consola, sin quedarse colgado", r == 0 and d.d_opens() == 1 and d.p_state() == 6, (d.d_opens(), d.p_state()))
    s = arma(); d = s.d; s.keep = SLEEP(lambda: None); d.d_sleepcb(s.keep); t = d.d_now(); r = s.c(OPEN, PA); us = d.d_now() - t; s.cabeza(); d.s_tick(); check("si el otro hilo no contesta: 3 s como mucho, y no empieza despues por su cuenta", d.d_opens() == 1 and us < 3200000 and d.p_state() == 1, (us, d.p_state()))
    s = arma(); d = s.d
    for i in range(30): d.p_second(64, 61, 1); s.cabeza()
    check("sin tocar nada: cuenta de 10 s en vez de 60", d.p_state() in (4, 3) and "espera de 10 s" in s.out, (d.p_state(), s.out[-300:]))
# La segunda capa como en el hangar: 1056x1188, la misma para los dos ojos, con sus propias coordenadas.
LW, LH, LP = 1056, 1188, 1152; LUV = [.4186, .3959, .5055, .5] * 2
def hud(modo, vacia=False):
    q = np.zeros((LH, LW, 4), np.uint8); 
    if not vacia: q[200:520, 300:760] = (0, 230, 40, 255); q[620:760, 200:900] = (60, 60, 60, 128) if modo != 1 else (120, 120, 120, 128)
    if modo == 2: q[..., 3] = 255
    if modo == 1: q[800:1000, 100:900] = (250, 200, 0, 100)
    D = OP.direcciones(LW, LH, LP, 2, False); b = np.zeros(LP * ((LH + 63) // 64 * 64), "<u4"); r = q[..., [2, 1, 0, 3]].copy(); b[D // 4] = r.view("<u4")[..., 0]; return q.astype(float), b.tobytes()
def con_capa(c, crudo, uv=LUV, w3=0xf2e, tam=(LW, LH, LP), dir=None):
    d = c.d; a = dir or d.k_eye(1); C.memmove(d.k_eye(1), crudo, len(crudo)); d.g_lay.argtypes = [U, C.c_uint32, C.c_uint32, C.c_uint32]; d.g_lay(a, *tam); T = (C.c_uint32 * 8).from_address(d.i_game(0) + 6400 * 8 + 2048); T[:] = ts_(a, *tam, tile=14); T[3] |= w3
    def f(k):
        ML_N[0] = 1; r = d.h_call
        def h(sl, a, n, *z):
            if sl == 430: C.memmove(a + 0xa8, a, 0xa8); U.from_address(a + 0xa8).value = U.from_address(a + 0xb0).value = C.addressof(T); (C.c_float * 8).from_address(a + 0xa8 + 0x28)[:] = uv; C.c_uint32.from_address(a + 0xa8 + 0x78).value = 2; n = 2
            return r(sl, a, n, *z)
        class P: pass
        q = P(); q.__dict__.update(k.__dict__); q.d = type("D", (), {"h_call": staticmethod(h), "i_game": staticmethod(d.i_game)})(); ML0(q)
    globals()["ml_call"] = f; return T
def mezcla(e, q, modo, LETRA=.75):                        # referencia: la mitad de cada ojo con la capa encima, encogida hacia el centro de la vista, punto a punto
    sc = LADO2[:, 1056 * e:1056 * e + 1056].astype(float); h, w = sc.shape[:2]; s = (np.arange(w) + .5) / w; t = (np.arange(h) + .5) / h; p = LUV[2] + LUV[0] / LETRA * (s - (.5054, .4946)[e]) / .4186; r = .5 + (t - .5) / LETRA; ip, ir = (p >= 0) & (p <= 1), (r >= 0) & (r <= 1)
    x = np.clip(p * LW - .5, 0, LW - 1); X = x.astype(int); fx = (x - X)[None, :, None]; y = np.clip(r * LH - .5, 0, LH - 1); Y = y.astype(int); fy = (y - Y)[:, None, None]; g = lambda Q: q[Q][:, X] * (1 - fx) + q[Q][:, np.minimum(X + 1, LW - 1)] * fx
    u = (g(Y) * (1 - fy) + g(np.minimum(Y + 1, LH - 1)) * fy) * (ip[None, :, None] & ir[:, None, None]); al = u[..., 3:] / 255; return np.minimum((u[..., :3] * (al if modo == 1 else 1)) + sc * (1 if modo == 2 else 1 - al), 255)
def l_mezcla(ranks, modos=(0, 1, 2)):
    global vent; vent0 = vent; globals()["ML0"] = ml_call
    for modo in modos:
        q, crudo = hud(modo)
        for rank in ranks:
            c = Lado(rank=rank); con_capa(c, crudo); c.play(4.5); g = c.g(); globals()["ml_call"] = ML0; r = []; dif = []
            globals()["vent"] = lambda e: mezcla(e, q, modo)
            for e in (0, 1):
                if rank >= 6:
                    im = c.etc(e, 1); a = refl(e, c.rc(e, 1), im.shape[1], im.shape[0]); globals()["vent"] = vent0; b = refl(e, c.rc(e, 1), im.shape[1], im.shape[0]); globals()["vent"] = lambda e: mezcla(e, q, modo)
                else:
                    im = c.rx.img(e); a, b = (np.asarray(Image.fromarray(k.astype(np.uint8)).resize(im.shape[1::-1], Image.BILINEAR)) for k in (mezcla(e, q, modo), vent0(e)))
                r.append(round(psnr(im, a), 1)); dif.append(round(psnr(im, b), 1))
            globals()["vent"] = vent0; l = [x for x in c.s.out.split("\n") if "SEGUNDA CAPA" in x][-1:]
            print("  modo", modo, "nivel", rank, "con menu", r, "sin menu", dif, "ordenes de dos capas", c.d.g_ui(), l)
            check(f"dos capas, modo {modo}, nivel {rank}: se ven las dos, en su sitio, en los dos ojos", min(r) > (24 if rank >= 6 else 16) and all(x > y + 3 for x, y in zip(r, dif)) and f"-> modo {modo}" in (l or [""])[0] and c.rx.d.r_n(7) == rank + (rank >= 6) and c.stall == 0 and c.d.k_n(3) == 0, (r, dif, l, c.rx.d.r_n(7), c.d.k_n(3), g))
            if rank >= 6: check("  ordenes bien formadas, comprobadas y anotadas en disco", g["malas"] == 0 and g["sin_permiso"] == 0 and g["distintos"] == 0 and g["repasados"] > 30 and c.d.g_ui() > 100 and "DOS_CAPAS -> BIEN" in c.s.out, (g, c.d.g_ui()))
def l_mezcla_mal():
    globals()["ML0"] = ml_call; q, crudo = hud(0)
    for n, k in (("otro orden de colores", dict(w3=0xfac)), ("memoria que no se puede leer", dict(dir=0x7000000000))):
        c = Lado(rank=8); con_capa(c, crudo, **k); c.play(4); g = c.g(); globals()["ml_call"] = ML0; check(f"segunda capa con {n}: se envia solo la escena, sin cortes", c.d.g_ui() == 0 and c.shown > 60 and c.stall == 0 and g["malas"] == 0 and c.d.k_level() == 8, (c.d.g_ui(), c.shown, g))
    c = Lado(rank=8); T = con_capa(c, crudo); c.play(4); a = c.d.g_ui(); globals()["ml_call"] = ML0; c.play(2); b = c.d.g_ui(); con_capa(c, crudo); c.play(2); globals()["ml_call"] = ML0; g = c.g()
    check("el menu aparece y desaparece: sin cortes, y cada vez con su programa", a > 50 and b - a < 6 and c.d.g_ui() - b > 80 and c.stall == 0 and g["malas"] == 0 and g["distintos"] == 0, (a, b, c.d.g_ui(), g))
    q, vac = hud(0, True); c = Lado(rank=8); con_capa(c, vac); c.play(4.5); globals()["ml_call"] = ML0; r = [round(psnr(c.etc(e, 1), refl(e, c.rc(e, 1), *c.etc(e, 1).shape[1::-1])), 1) for e in (0, 1)]; check("capa vacia: la escena no cambia", min(r) > 25, r)
    c = Lado(rank=8, modo=5, desde=40); con_capa(c, crudo); c.play(6); globals()["ml_call"] = ML0; g = c.g(); check("si lo comprimido no coincide, se para la GPU y sigue en el 5", g["motivo"] == 6 and c.d.k_level() <= 5 and c.stall < 3, (g, c.d.k_level(), c.stall))
def l_puntero():
    c = Lado(rank=5, yaw=lambda s: 35 * math.sin(s * .9)); c.play(3); d = c.d; ant = globals()["ml_call"]; F = d.i_game(0) + 6400 * 8 + 1024; n = d.k_ml(1)
    def g(k):
        C.memset(F, 0, 256); C.memmove(F + 40, k.m.pose + 12, 16); r = d.h_call
        def h(sl, a, m, *z):
            U.from_address(a + 0x80).value = F; return r(sl, a, m, *z)
        class P: pass
        q = P(); q.__dict__.update(k.__dict__); q.d = type("D", (), {"h_call": staticmethod(h), "i_game": staticmethod(d.i_game)})(); ant(q)
    globals()["ml_call"] = g; k = len(c.err); c.play(4); globals()["ml_call"] = ant; check("la postura detras del puntero de la capa: se encuentra y es exacta", d.k_ml(1) - n > 200 and max(c.err[k + 5:]) < 1e-6, (d.k_ml(1) - n, max(c.err[k + 5:])))
# v0.6: otros tamanos. En la mision, 1920x1080 para los dos ojos, con la segunda capa tambien lado a lado.
def tamano(w, h, p):
    global SW, SH, SP, LADO2, D14, R14
    SW, SH, SP = w, h, p; D14 = OP.direcciones(w, h, p, 2, False); LADO2 = np.concatenate([np.asarray(Image.fromarray(real(e).copy()).resize((w // 2, h), Image.BILINEAR)) for e in (0, 1)], 1); R14 = pinta(LADO2, D14, p)
def calidad(c, ref=None):
    q = []
    for e in (0, 1):
        for z in (0, 1): im = c.etc(e, z); a = refl(e, c.rc(e, z), im.shape[1], im.shape[0]); m = im.any(2) if z == 0 else np.ones(im.shape[:2], bool); q.append(round(psnr(im[m], a[m]), 1))
    return q
def l_tam(*casos):
    for w, h, p in casos:
        tamano(w, h, p); c = Lado(tam=(w, h, p), gpu=26.0); c.play(6); g = c.g(); n = c.shown; t = c.now(); c.play(3); v = (c.shown - n) * 1e6 / (c.now() - t); q = calidad(c); print("  ", w, h, "nivel", c.d.k_level(), "calidad", q, "img/s", round(v, 1), g)
        check(f"escena de {w}x{h}: por la GPU, a 65 grados, cada punto en su sitio y sin cortes", c.d.k_level() == 8 and min(q) > 25 and v > 27 and g["malas"] == 0 and g["sin_permiso"] == 0 and g["distintos"] == 0 and g["repasados"] > 30 and c.d.k_n(3) == 0 and "DESCONOCIDO" not in c.s.out, (c.d.k_level(), q, v, g, c.d.k_n(3)))
def l_sep(w, h, p):
    D = OP.direcciones(w, h, p, 2, False); I = [np.asarray(Image.fromarray(real(e).copy()).resize((w, h), Image.BILINEAR)) for e in (0, 1)]; ant = globals()["vent"]; globals()["vent"] = lambda e: I[e].astype(float)
    c = Lado(tam=(w, h, p), gpu=26.0); d = c.d; b = [pinta(I[e], D, p) for e in (0, 1)]; assert len(b[0]) <= 8355840
    for i in range(4): C.memmove(d.k_eye(i), b[i & 1], len(b[0]))
    c.desc = [[ts_(d.k_eye(2 * i + e), w, h, p, tile=14) for e in (0, 1)] for i in (0, 1)]; [x.__setitem__(3, x[3] | 0xf2e) for q in c.desc for x in q]; (C.c_float * 8).from_address(c.m.p + 24)[:] = UVR; c.play(8); g = c.g(); q = calidad(c); globals()["vent"] = ant
    print("  separadas", w, h, "nivel", c.d.k_level(), q, g); check(f"un ojo en cada textura, {w}x{h}: tambien por la GPU", c.d.k_level() == 8 and min(q) > 25 and g["malas"] == 0 and g["distintos"] == 0 and c.d.k_n(3) == 0, (c.d.k_level(), q, g, c.d.k_n(3)))
def l_cambio():
    """El hangar, y de pronto la mision: otro tamano a media partida; y vuelta."""
    globals()["ML0"] = ml_call; tamano(2112, 1188, 2176); hang = R14; c = Lado(gpu=26.0); d = c.d; c.play(6); a = [list(x) for x in c.desc[0]], c.desc[:]
    tamano(1920, 1080, 1920); C.memmove(d.k_eye(1), R14, len(R14)); C.memmove(d.k_eye(3), R14, len(R14)); viejo = c.desc; c.desc = [[ts_(d.k_eye(2 * i + 1), 1920, 1080, 1920, tile=14)] * 2 for i in (0, 1)]; [x.__setitem__(3, x[3] | 0xf2e) for q in c.desc for x in q[:1]]; d.g_tam(1920, 1080, 1920)
    n = c.shown; L = len(c.lv); c.play(.5); m = c.shown - n; c.play(2.5); g = c.g(); q = calidad(c); print("  cambio: imagenes en el primer medio segundo", m, "en 3 s", c.shown - n, "nivel", d.k_level(), q, g)
    check("al entrar en la mision: sin parones, por la GPU y a 65 grados", m >= 10 and c.shown - n > 80 and d.k_level() == 8 and min(q) > 25 and g["malas"] == 0 and g["distintos"] == 0 and c.stall == 0, (m, c.shown - n, d.k_level(), q, g)); check("el tamano nuevo se comprueba aparte y queda en el disco", c.s.out.count("ANTES de la primera") >= 2 and "tamano=960x1080" in c.s.out and c.s.out.count("-> BIEN") >= 2)
    c.desc = viejo; d.g_tam(2112, 1188, 2176); tamano(2112, 1188, 2176); n = c.shown; k = c.s.out.count("ANTES de la primera"); c.play(2); g = c.g(); q = calidad(c); check("y al volver, sin comprobar otra vez", c.s.out.count("ANTES de la primera") == k and c.shown - n > 50 and min(q) > 25 and g["malas"] == 0, (c.shown - n, q, g))
def l_mision():
    """La mision con su segunda capa lado a lado: cada ojo ve solo su mitad, y no se encoge."""
    globals()["ML0"] = ml_call; tamano(1920, 1080, 1920); W, H = 1920, 1080; q = np.zeros((H, W, 4), np.uint8); q[300:420, 200:760] = (0, 230, 40, 255); q[300:420, 1180:1740] = (240, 40, 40, 255); D = OP.direcciones(W, H, W, 2, False); b = np.zeros(W * 1088, "<u4"); b[D // 4] = q[..., [2, 1, 0, 3]].copy().view("<u4")[..., 0]
    esc = LADO2.copy(); junto = LADO2.copy(); junto[q[..., 3] > 0] = q[..., :3][q[..., 3] > 0]
    for rank in (8, 4):
        c = Lado(tam=(W, H, W), rank=rank, gpu=26.0); con_capa(c, b.tobytes(), uv=UVS, tam=(W, H, W)); c.play(6); globals()["ml_call"] = ML0; g = c.g(); globals()["LADO2"] = junto
        if rank == 8: r = calidad(c)
        else: r = [round(psnr(im, np.asarray(Image.fromarray(vent(e).astype(np.uint8)).resize(im.shape[1::-1], Image.BILINEAR))), 1) for e in (0, 1) for im in [c.rx.img(e)]]
        globals()["LADO2"] = esc; check(f"mision con segunda capa, nivel {rank}: cada ojo la suya, sin encoger", min(r) > (23 if rank == 8 else 16) and c.d.k_level() == rank and g["malas"] == 0 and g["distintos"] == 0 and c.stall == 0, (r, c.d.k_level(), g))
def l_raro():
    for n, k, t in (("formato", dict(dfmt=4), "formato=4"), ("demasiado pequena", dict(tam=(128, 128, 128)), "128x128")):
        c = Lado(); d = c.d; c.play(3); a = c.shown; w, h, p = k.get("tam", (SW, SH, SP)); c.desc = [[ts_(d.k_eye(2 * i), w, h, p, tile=14)] * 2 for i in (0, 1)]
        for q in c.desc:
            for x in q[:1]: x[3] |= 0xf2e; x[1] = (x[1] & ~(63 << 20)) | k.get("dfmt", 10) << 20
        viejo = c.shown; c.play(3); L = [l for l in c.s.out.split("\n") if "DESCONOCIDO" in l]; print("  ", L); check(f"textura rara ({n}): se anota una vez y no se lee", (len(L) == 1 and t in L[0]) and c.stall == 0 and c.g()["malas"] == 0, (L, c.shown - viejo))
class Ritmo(Lado):
    """Como en AC7_sesion: trabaja, espera un refresco, pregunta cuantos son y espera otro. La TV refresca cada 16,683 ms."""
    def __init__(c, tr=lambda s: 10.0, doble=True, hilo=7, rank=8, **k):
        Lado.__init__(c, rank=rank, **k); d = c.d; d.q_es.argtypes = [C.c_uint32, C.c_uint32, U, U, U]; d.q_me.argtypes = [U]; d.q_ec(1); c.tr = tr; c.hilo = hilo; c.reales = c.malos = c.pedidos = 0; c.ent = []; c.doble = doble
        for s, f in ((620, 118), (621, 119)): d.h_bind(s, f)
        d.h_tick(); assert d.h_is(621, 119) == 2
    def refresco(c, eq=0x55, me=None):
        d = c.d; e = EV(d); out = d.i_game(0) + 6400 * 8 + 3200; e[:] = [0] * 4; C.c_int32.from_address(out).value = 0; d.q_me(me or c.hilo); d.q_es(0, 0, 7 << 48, 0xfff3, c.now() & ~0xffff | 1 << 12); n = d.q_esn(0); r = d.h_call(621, eq, C.addressof(e), 1, out, 0, 0); c.pedidos += 1
        if d.q_esn(0) != n: c.reales += 1; c.step(max(.01, (16683 - (c.now() - c.v0) % 16683) / 1000))
        c.malos += r != 0 or e[0] != 7 << 48 or C.c_int32.from_address(out).value != 1; d.q_me(7)
    def frame(c):
        d = c.d; i = c.f & 1; L = c.lab[i]; t0 = c.now(); c.pose_of = {} if c.f == 0 else c.pose_of
        while U.from_address(L).value: c.step(.5); c.stall += 1; assert c.stall < 5000, "juego colgado"
        r, o = head(c.s); o = [fl(x) for x in o]; c.step(c.tr((t0 - c.v0) / 1e6))
        for e in (0, 1): (C.c_uint32 * 8).from_address(c.m.t[e])[:] = c.desc[i][e]
        U.from_address(L).value = 1
        if r == 0: (C.c_float * 7).from_address(c.m.pose)[:] = o[32:35] + o[36:40]; c.pose_of[c.f + 1] = o[36:40]
        U.from_address(c.m.p + 56).value = L; c.refresco(); d.q_me(c.hilo); d.h_call(620, C.addressof(EV(d)), 0, 0, 0, 0, 0); d.q_me(7)
        if c.doble: c.refresco()
        ml_call(c); c.f += 1; c.ent.append(c.now()); c.step(.05)
    def mide(c, s):
        n = c.shown; f = c.f; t = c.now(); a = len(c.lat); c.play(s); q = (c.now() - t) / 1e6; l = sorted(c.lat[a:]); return round((c.f - f) / q, 1), round((c.shown - n) / q, 1), round(l[len(l) // 2]) if l else 0
lin = lambda c: [l for l in c.s.out.split("\n") if "RITMO DEL JUEGO" in l]
def l_r60():
    c = Ritmo(); c.play(8); a = c.mide(8); e = c.reales; check("antes de los 20 s: a 30, sin tocar nada", 29 < a[0] < 31 and c.d.k_rt(1) == 0 and e == c.pedidos, a)
    c.play(12); b = c.mide(12); g = c.g(); print("  a 30:", a, " a 60:", b, g, lin(c)); check("despues: el juego a 60 y la Quest sigue recibiendo 30", b[0] > 58.5 and b[1] > 28 and b[1] >= a[1] - 1 and c.d.k_rt(0) == 1, (a, b)); check("con menos retraso", b[2] < a[2] - 5, (a, b))
    check("cada aviso contestado es igual que uno real, y uno de cada dos sigue siendo real", c.malos == 0 and c.d.k_rt(1) > 500 and c.pedidos - c.reales == c.d.k_rt(1) and c.stall == 0, (c.malos, c.pedidos, c.reales, c.d.k_rt(1))); check("la GPU sigue leyendo bien y el nivel no baja", g["malas"] == 0 and g["sin_permiso"] == 0 and g["distintos"] == 0 and c.d.k_level() == 8 and "BAJA" not in c.s.out, (g, c.d.k_level()))
    s = [y - x for x, y in zip(c.ent[-300:], c.ent[-299:])]; check("nunca corre sin freno: ninguna imagen en menos de un refresco", min(s) > 16000, min(s))
def l_rlento():
    c = Ritmo(); c.play(34); a = c.mide(3); c.tr = lambda s: 22.0 if c.d.k_rt(0) and c.f % 3 == 0 else 10.0; c.play(8); b = c.mide(8); print("  ", a, b, lin(c)); check("si no aguanta los 60, a los pocos segundos vuelve a 30 fijas", c.d.k_rt(2) == 1 and c.d.k_rt(0) == 0 and 28.5 < b[0] < 31 and b[1] > 27.5, (a, b))
    c.tr = lambda s: 10.0; c.play(22); b = c.mide(5); check("y cuando el juego se alivia, prueba otra vez y se queda a 60", c.d.k_rt(0) == 1 and b[0] > 58 and b[1] > 28, (b, lin(c)))
def l_rno():
    c = Ritmo(); c.d.k_rtcfg(0); c.play(30); a = c.mide(4); check("ritmo=30 en config.txt: todo como antes", 29 < a[0] < 31 and c.d.k_rt(1) == 0 and c.pedidos == c.reales, a)
    c = Ritmo(doble=False); c.play(26); a = c.mide(4); check("un juego que ya va a 60 no se toca", a[0] > 58 and c.d.k_rt(1) == 0, a)
def l_rraro():
    c = Ritmo(); c.play(26); d = c.d; assert d.k_rt(0) == 1; k = d.k_rt(1); ec = lambda me: (d.q_me(me), d.h_call(620, C.addressof(EV(d)), 0, 0, 0, 0, 0))
    c.refresco(); ec(7); c.refresco(eq=0x66); check("otra cola: se espera de verdad", d.k_rt(1) == k)
    c.refresco(); c.refresco(); check("sin preguntar cuantos son: de verdad", d.k_rt(1) == k)
    c.refresco(); ec(7); c.refresco(me=9); check("otro hilo: de verdad", d.k_rt(1) == k)
    c.refresco(); ec(7); c.step(5); c.refresco(); check("tarde: de verdad", d.k_rt(1) == k)
    d.q_ec(2); c.refresco(); ec(7); c.refresco(); d.q_ec(1); check("si el aviso ya resume dos: de verdad", d.k_rt(1) == k)
    b = c.mide(5); check("y despues sigue a 60", b[0] > 58 and c.stall == 0, b)
def l_racha():
    """AC7_60_2026-12-28: centro de 55 pedido a mano, una racha del WiFi, y se quedo en el nivel 2 diez minutos."""
    c = Ritmo(rank=6); c.play(26); a = c.mide(3); check("con 55 pedido a mano tambien pasa a 60", a[0] > 58 and c.d.k_level() == 6 and c.d.k_rt(0) == 1, (a, c.d.k_level(), lin(c)))
    v = c.dn.a; c.dn.a = (4, 3, .22, 0.0); c.play(9); n = c.d.k_level(); c.dn.a = v; print("  en la racha:", n, [l for l in c.s.out.split("\n") if "CADENA" in l][-3:]); check("en la racha se queda en 55", n == 6, n)
    c.dn.a = (4, 3, .45, 0.0); c.play(14); n = c.d.k_level(); c.dn.a = v; check("una red malisima que dura: baja", n < 6, n); c.play(16); check("y al arreglarse vuelve a 55 en segundos, no se queda atascado", c.d.k_level() == 6, (c.d.k_level(), [l for l in c.s.out.split("\n") if "CADENA" in l][-8:]))
    c.play(4); b = c.mide(4); check("y al pasar sigue nitido y con sus 30", c.d.k_level() == 6 and b[1] > 28 and c.stall == 0, (c.d.k_level(), b))
l_dir(); l_cpu()
# === PARTE 39: lo mismo por la GPU
#MAS38
l_gpu(6, 8)
# === PARTE 40
#MAS38
l_gpu(7, 9); l_label()
# === PARTE 41
#MAS38
l_30(); l_capa()
# === PARTE 42
#MAS38
l_puntero(); l_cuenta()
# === PARTE 43: las esperas del juego
#MAS38
l_espera()
# === PARTE 44: la segunda capa encima
#MAS38
l_mezcla((8,), (0, 1))
# === PARTE 45
#MAS38
l_mezcla((4, 5), (0,))
# === PARTE 46
#MAS38
l_mezcla_mal()
# === PARTE 47
#MAS38
l_mezcla((8, 7), (2,))
# === PARTE 48
#MAS38
l_mezcla((5,), (1, 2))
# === PARTE 49: la mision y otros tamanos
#MAS38
l_tam((1920, 1080, 1920), (2560, 1440, 2560))
# === PARTE 50
#MAS38
l_tam((1536, 864, 1536), (3072, 1080, 3072)); l_sep(1280, 1440, 1280)
# === PARTE 51
#MAS38
l_cambio()
# === PARTE 52
#MAS38
l_mision()
# === PARTE 53
#MAS38
l_raro()
# === PARTE 54
#MAS38
l_cargando()
# === PARTE 55: el juego suena por varios puertos a la vez, como Ace Combat 7 (v0.7)
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
import random
rnd = random.Random(7); B = [buf, buf - 8192, buf - 16384]; fase = {}
def onda(fmt, n, p, hz, amp):
    x = (amp * np.sin(2 * np.pi * hz * np.arange(p, p + n) / 48000)).astype(np.float32); z = np.zeros((n, 8 if fmt == 5 else 2), np.float32); z[:, 0] = x; z[:, 1] = x; return z.tobytes()
def orquesta(seg, voces, jit=0):                        # voces: (puerto, formato, muestras, Hz, amplitud, por lista); cada una con su reloj
    t0 = c.now(); prox = {v[0]: t0 for v in voces}
    while c.now() < t0 + seg * 1e6:
        for i, (h, fmt, n, hz, amp, lista) in enumerate(voces):
            if c.now() < prox[h] + rnd.random() * jit: continue
            p = fase.get(h, 0); b = onda(fmt, n, p, hz, amp); C.memmove(B[i], b, len(b)); fase[h] = p + n; prox[h] += n * 1e6 / 48000
            if lista: L = M.obj(16); C.c_int32.from_address(L).value = h; U.from_address(L + 8).value = B[i]; llama(OUTS, L, 1)
            else: llama(OUT, h, B[i])
            assert bytes(C.string_at(B[i], len(b))) == b, "se tocaron los datos del juego"
        c.step(1); d.a_send()
def oido():
    m = {}
    for b in snd: m[struct.unpack_from("<I", b, 4)[0]] = np.frombuffer(b[32:], np.int16).reshape(-1, 2)
    pos = sorted(m); return np.concatenate([m[p] for p in pos])[:, 0].astype(float), all(y - x == 256 for x, y in zip(pos, pos[1:]))
def nivel(w, hz): k = np.arange(len(w)); v = np.hanning(len(w)); return abs((w * v * np.exp(-2j * np.pi * hz * k / 48000)).sum()) * 2 / v.sum() / 32767
def resto(w, *hz):                                      # lo que queda al quitar los tonos: un chasquido se ve aqui
    k = np.arange(len(w)); A = np.concatenate([[np.sin(2 * np.pi * f * k / 48000), np.cos(2 * np.pi * f * k / 48000)] for f in hz]).T; return float(np.abs(w - A @ np.linalg.lstsq(A, w, rcond=None)[0]).max()) / 32767
c.flags = 2; c.step(100); chico = llama(OPEN, 0xff, 0, 0, 512, 48000, 4); mudo = llama(OPEN, 0xff, 0, 0, 256, 48000, 4); gran = llama(OPEN, 0xff, 0, 0, 256, 48000, 5)
V = [(gran, 5, 256, 440, .3, False), (chico, 4, 512, 1000, .2, True), (mudo, 4, 256, 100, 0, True)]
orquesta(1, V[1:]); check("empieza sonando solo el puerto pequeno (lo que paso en AC7_vr4)", d.a_n(3) in (chico, mudo) and len(snd) > 100, hex(d.a_n(3)))
orquesta(.5, V); snd.clear(); orquesta(4, V); w, seguido = oido(); a = nivel(w[24000:], 440), nivel(w[24000:], 1000)
check("al llegar el principal, manda el y se oyen los dos", d.a_n(3) == gran and abs(a[0] - .3) < .005 and abs(a[1] - .2) < .005, a)
x = resto(w[24000:], 440, 1000); check("sin huecos ni chasquidos", seguido and x < .002, (seguido, x))
n = {}; [n.setdefault(struct.unpack_from("<I", b, 4)[0], []).append(b[8:16] + b[32:]) for b in snd]; q = sorted(n)[8:-8]; check("cada trozo sale tres veces, identico", q and all(len(n[p]) == 3 and len({x[8:] for x in n[p]}) == 1 for p in q), [len(n[p]) for p in q[:9]])
snd.clear(); orquesta(6, V, 6000); w, seguido = oido(); x = resto(w, 440, 1000); check("con entregas irregulares (6 ms) sigue limpio", seguido and x < .002, (seguido, x))
snd.clear(); orquesta(2, V[:1]); w, seguido = oido(); q = np.abs(np.diff(w, 2)).max() / 32767; check("si el pequeno calla, el principal sigue y sin chasquido", seguido and nivel(w[-48000:], 1000) < .002 and abs(nivel(w[-48000:], 440) - .3) < .005 and q < .012, (nivel(w[-48000:], 1000), q))
orquesta(1, V); llama(CLOSE, gran); snd.clear(); orquesta(2, V[1:]); w, _ = oido(); check("si se cierra el principal, se oye el que queda", abs(nivel(w[-48000:], 1000) - .2) < .005, nivel(w[-48000:], 1000))
c.flags = 2 | 4; c.step(100); orquesta(.5, V[1:]); check("silenciar la TV sigue sirviendo", d.a_last(0) == d.a_zero())
c.flags = 2; orquesta(31, V[1:2]); check("el registro apunta que puerto suena y cuanto", "SONIDO NIVELES" in c.s.out and "SONIDO manda" in c.s.out, c.s.out[-600:])
# === PARTE 56: cuantos canales lleva un puerto que ya estaba abierto (v0.8). La consola contesta siempre 2, los de la TV
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
r = np.random.default_rng(5); N = 48000 * 3; buf = d.i_game(0) + 32768
def voz(s): x = r.standard_normal(N); q = np.fft.rfft(x); f = np.fft.rfftfreq(N, 1 / 48000); y = np.fft.irfft(q / (1 + (f / 900) ** 1.2) * (f > 40), N); return (s * y / np.abs(y).max()).astype(np.float32)      # parecido a musica: mas graves que agudos
A, B2, Z = voz(.5), voz(.5), np.zeros(N, np.float32); casi = (A * .97 + B2 * .03).astype(np.float32)
casos = {"8 canales, solo delante (como AC7_vr5)": ([A, B2, Z, Z, Z, Z, Z, Z], 8), "8 canales, igual a los dos lados": ([A, A, Z, Z, Z, Z, Z, Z], 8), "8 canales llenos": ([A, B2, casi, Z, B2 * .3, A * .3, voz(.2), voz(.2)], 8), "estereo": ([A, B2], 2), "estereo igual a los dos lados": ([A, A], 2), "estereo casi igual": ([A, casi], 2), "un canal": ([A], 1)}
puerto = 0x20000020
for nom, (cs, ch) in casos.items():
    for ent in (False, True):
        for n in (256, 512):
            puerto += 1; z = np.stack(cs, 1); z = (z * 32767).astype(np.int16) if ent else z.astype(np.float32); d.a_chan(2); c.flags = 2; c.step(20); o = len(c.s.out); snd.clear(); k = 0
            while k + n <= N: b = z[k:k + n].tobytes(); C.memmove(buf, b, len(b)); llama(OUT, puerto, buf); k += n; c.step(n / 48); d.a_send()
            llama(CLOSE, puerto); m = {struct.unpack_from("<I", b, 4)[0]: np.frombuffer(b[32:], np.int16).reshape(-1, 2) for b in snd}; w = np.concatenate([m[p] for p in sorted(m)])[:, 0] / 32767 if m else np.zeros(1); q = 0
            ref = sum(g * x for g, x in zip((1, 0, .7071, 0, .7071, 0, .7071, 0), cs)) if ch == 8 else cs[0]
            if len(w) > 20000: v = w[4000:12000]; F = np.fft.rfft(ref, 1 << 18) * np.conj(np.fft.rfft(v, 1 << 18)); a = int(np.fft.irfft(F).argmax()); q = float(np.abs(np.clip(ref[a:a + 8000], -1, 1) - v).max()) if a + 8000 <= N else 9
            check(f"{nom}, {'16 bits' if ent else 'decimal'}, {n} muestras", f"puerto=0x{puerto:08x} -> {ch} " in c.s.out[o:] and len(w) > 20000 and q < .001, (c.s.out[o:][-300:], len(w), q))
# === PARTE 57: v1.38, desplazamiento de la cabeza
exec(open("test_mover.py", encoding="utf-8").read())
# === PARTE 58: el juego a 60 (ac7-0.11)
#MAS38
l_r60()
# === PARTE 59: el juego a 60 (ac7-0.11)
#MAS38
l_rlento()
# === PARTE 60: el juego a 60 (ac7-0.11)
#MAS38
l_rno()
# === PARTE 61: el juego a 60 (ac7-0.11)
#MAS38
l_rraro()
# === PARTE 62: una racha del WiFi con 55 grados pedidos (ac7-0.12)
#MAS38
l_racha()

# === PARTE 63: la imagen de la TV en la Quest antes de la VR (ac7-0.14)
exec(open("test_tv.py", encoding="utf-8").read()); tv_bien()
# === PARTE 64: la TV con perdidas, y el paso a la VR (ac7-0.14)
exec(open("test_tv.py", encoding="utf-8").read()); tv_red()
# === PARTE 65: la TV cuando no se puede encontrar, o la app es antigua (ac7-0.14)
exec(open("test_tv.py", encoding="utf-8").read()); tv_no()
