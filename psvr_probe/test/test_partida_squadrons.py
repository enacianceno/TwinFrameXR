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
c = Chain().play(6); d = c.d; d.o_val(0); r = d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; o = c.out; c.step(4000); a = c.out - o; c.play(3); check("sale de la VR 4 s y vuelve: sigue fingiendo y enviando", d.v_faking() == 1 and a == 0 and c.out - o > 500, (r, a, c.out - o))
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
v = M.obj(32); [C.c_int32.from_address(v + 4 * i).__setattr__("value", 16384) for i in range(8)]; llama(VOL, h2, 3, v); snd.clear(); toca(h2, 1, 1024, .5); x = max(int(np.abs(np.frombuffer(b[32:], np.int16)).max()) for b in snd[8:]); check("respeta el volumen que pone el juego", abs(x - 6553) < 20, x)
d.h_removef(); check("al retirarse, el juego queda con las funciones de siempre", all(d.h_is(600 + k, AU + k) == 1 for k in range(6)))
# === PARTE 7: sonido de un puerto abierto antes de los ganchos (reutiliza las definiciones de la parte 6, que escribe pruebas/ejecuta.py)
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
for fmt, n, ch in ((5, 256, 8), (4, 512, 2), (1, 1024, 2)):
    c = None; exec("c = Chain().play(1); d = c.d; s = c.s; d.a_last.restype = d.a_zero.restype = U; d.a_n.restype = C.c_uint32"); [d.h_bind(600 + k, AU + k) for k in range(6)]; d.o_libs(12); s.do("h_tick"); snd.clear(); c.cb2 = SENDF(send); d.k_init(c.cb2); d.a_chan(ch); M = Mem(d); buf = M.obj(8192)
    c.flags = 2; c.step(200); toca(0x20000007, fmt, n, 5); check(f"deducido: {ch} canales, formato {fmt}, {n} muestras", d.a_n(8) == 1 and d.a_n(6) == fmt and d.a_n(7) == n and len(snd) > 100, [d.a_n(i) for i in (8, 6, 7, 0)])
# === PARTE 8: formato que no se reconoce
exec(open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[0])), "partida_6.py"), encoding="utf-8").read().split('h = llama(OPEN')[0].rsplit("import struct", 1)[1].replace("check(", "(lambda *a: None)("))
d.a_chan(5); c.flags = 2; c.step(200); snd.clear(); toca(0x20000009, 4, 256, 12); check("canales raros: no se envia, la TV suena igual y queda apuntado", not snd and toca.ult == buf and "SONIDO NO RECONOCIDO" in c.s.out, len(snd))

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
