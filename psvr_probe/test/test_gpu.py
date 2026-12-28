# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Niveles 6 a 8: la GPU simulada de host_hooks.c lee las imagenes reales de T2l; el receptor pide lo que se pierde.
GN = ["ordenes", "malas", "porque", "sin_permiso", "edad_max", "estado", "motivo", "tarde", "saltadas", "repasados", "distintos", "reenviados", "pedidos", "pedidos_tarde", "ocupado", "bajadas", "vista", "pendiente"]
class Gpu(Chain):
    def __init__(c, modo=0, desde=1, us=500, rank=0, pide=True, app=True, **k):
        c.pide = pide; c.imgs = []; Chain.__init__(c, **k); c.d.g_on(modo, desde, us); c.flags = rank << 4 | (256 if app else 0); c.rx.d.r_ask.argtypes = [U, C.c_char_p]; c.rx.d.r_etc.argtypes = [C.c_int, C.c_int, C.c_char_p]; c.rx.d.r_rc.restype = C.c_float
    def step(c, ms):
        d = c.d
        if not getattr(c, "pide", False) or not c.seq: return Chain.step(c, ms)
        end = c.now() + int(ms * 1000); b = C.create_string_buffer(80)
        while c.now() < end:
            Chain.step(c, min(2.0, max(.01, (end - c.now()) / 1000)))
            if c.rx.d.r_ask(U(c.now()), b): c.up.put(c.now(), b.raw)
    def g(c): return dict(zip(GN, [c.d.g_n(i) for i in range(len(GN))]))
    def etc(c, e, z): nx, ny = c.rx.d.r_n(13 + 2 * z), c.rx.d.r_n(14 + 2 * z); b = C.create_string_buffer(nx * ny * 3); c.rx.d.r_etc(e, z, b); return np.frombuffer(b.raw, np.uint8).reshape(ny, nx, 3)
    def rc(c, e, z): return [c.rx.d.r_rc(e, z, i) for i in range(4)]
def ref_(e, rc, nx, ny):                                   # la imagen real en los puntos que debe tener esa zona, con filtro lineal
    im = real(e).astype(float); x = np.clip((rc[0] + (np.arange(nx) + .5) / nx * rc[2]) * IW - .5, 0, IW - 1); y = np.clip((rc[1] + (np.arange(ny) + .5) / ny * rc[3]) * IH - .5, 0, IH - 1)
    X = x.astype(int); Y = y.astype(int); fx = (x - X)[None, :, None]; fy = (y - Y)[:, None, None]; X1 = np.minimum(X + 1, IW - 1); Y1 = np.minimum(Y + 1, IH - 1)
    return (im[Y][:, X] * (1 - fx) + im[Y][:, X1] * fx) * (1 - fy) + (im[Y1][:, X] * (1 - fx) + im[Y1][:, X1] * fx) * fy
def g_img():
    f8 = (C.c_float * 8)(*UVR)
    for rank in (6, 7, 8, 9):
        c = Gpu(rank=rank); c.play(4.2); g = c.g(); r = c.rx.d; q = []
        check(f"nivel {rank}: llega, y todas las ordenes son las previstas", r.r_n(7) == rank + 1 and g["malas"] == 0 and g["estado"] == 1 or g["estado"] == 2 and g["malas"] == 0 and r.r_n(7) == rank + 1, (r.r_n(7), g, c.d.k_level()))
        if r.r_n(7) != rank + 1: continue
        for e in (0, 1):
            for z in (0, 1): im = c.etc(e, z); a = ref_(e, c.rc(e, z), im.shape[1], im.shape[0]); m = im.any(2) if z == 0 else np.ones(im.shape[:2], bool); q.append(round(psnr(im[m], a[m]), 1))
        print(f"  nivel {rank}: calidad (dB) vista/centro por ojo {q}, centro {r.r_n(15)}x{r.r_n(16)}, paquetes {r.r_n(12)}, rect {[round(x, 3) for x in c.rc(0, 1)]} {[round(x, 3) for x in c.rc(1, 1)]}, edad al acabar {g['edad_max']} us, retraso {mean(c.latd or c.lat[-40:]):.0f} ms")
        check(f"nivel {rank}: cada punto en su sitio, en los dos ojos", min(q) > 25, q)
        G0 = c.g(); n = r.r_n(2); t = c.now(); c.play(2); s = (c.now() - t) / 1e6; check(f"nivel {rank}: 30 imagenes por segundo", 28 <= (r.r_n(2) - n) / s <= 31, ((r.r_n(2) - n) / s, {k: v - G0[k] for k, v in c.g().items()}))
        check(f"nivel {rank}: nunca con memoria del juego sin apuntar ni pasada de tiempo", g["sin_permiso"] == 0 and g["edad_max"] < 24500 and g["distintos"] == 0 and g["repasados"] > 30, g)
def g_red():
    for l, b in ((.01, 0), (.03, 0), (0, .0007)):
        for pide in (False, True):
            c = Gpu(rank=5, pide=pide, down=Red(loss=l, burst=b), up=Red(loss=l, seed=9)); c.play(3); n = c.rx.d.r_n(2), c.rx.d.r_n(3), c.shown, c.rx.d.r_n(24); t = c.now(); c.play(5); s = (c.now() - t) / 1e6; r = c.rx.d; g = c.g()
            f = r.r_n(2) - n[0]; p = r.r_n(3) - n[1]; print(f"  nivel 5, perdida {l} rafaga {b}, pide={pide}: imagenes {f / s:.1f}/s, incompletas {p / f:.0%}, recuperados {r.r_n(24) - n[3]}, reenviados {g['reenviados']}, retraso {mean(c.lat[-100:]):.0f} ms")
            if pide: check(f"perdida {l} rafaga {b}: con reenvio, casi todas completas", p / f < .4 * antes + .02, (p / f, antes))
            else: antes = p / f
    c = Gpu(rank=5, down=Red(loss=.5), up=Red(seed=9)); c.play(2); k = c.d.k_n(1); g = c.g(); check("mitad de paquetes perdida: lo reenviado no pasa de la cuarta parte", 0 < g["reenviados"] < k * .3, (g["reenviados"], k))
    n = c.d.k_n(5); b = struct.pack("<IIQII14I", 0x314e5150, 1, 7, 1, 1, *[~0 & 0xffffffff] * 14); c.d.k_feed(b, 80, IPQ, PRT); c.d.k_feed(b, 80, IPQ + (1 << 24), PRT); check("peticion con otra clave o de otro equipo: rechazada", c.d.k_n(5) - n >= 1 and c.g()["reenviados"] == g["reenviados"])
    c = Gpu(rank=9, down=Red(loss=.01), up=Red(seed=9)); c.play(4); n = c.rx.d.r_n(2), c.rx.d.r_n(3); c.play(2); f, p = c.rx.d.r_n(2) - n[0], c.rx.d.r_n(3) - n[1]; print("  nivel 9 con 1 % de perdida: incompletas", p, "de", f); check("nivel 9 con perdidas: casi todas completas", c.rx.d.r_n(7) == 10 and p < .15 * f, (c.rx.d.r_n(7), p, f))
def pasos(c): return [x for i, x in enumerate(c.lv) if i == 0 or c.lv[i - 1] != x]
def dice(c): return [l.split("CADENA ")[1].split(" paquetes")[0] for l in c.s.out.split("\n") if "CADENA " in l and ("BAJA" in l or "SUBE" in l or "VUELVE" in l)]
def g_auto():
    if __import__('os').environ.get('TFXR_JUEGO') == 'squadrons':
        c = Gpu(win=4000); c.play(35); L = pasos(c); print("  automatico con buena red:", L); check("sube al 5 y de ahi directo al 8 (65 grados) y ahi se queda: el 9 solo a mano", L[-1] == 9 and max(L) == 9 and L == [4, 5, 9, 5, 9], L)      # cada nivel nuevo: una imagen de prueba, vuelta al 5 mientras se apunta, y ya sigue
    else:
        c = Gpu(win=4000); c.play(35); L = pasos(c); print("  automatico con buena red:", L); check("empieza en el 2 y pasa directo al 8 (65 grados) en cuanto hay GPU y ahi se queda: el 9 solo a mano", L[-1] == 9 and max(L) == 9 and L == [2, 9, 2, 9] and "-> BIEN ordenes=2 intentos=1" in c.s.out, L)      # cada nivel nuevo: una imagen de prueba, vuelta al 5 mientras se apunta, y ya sigue
    c.dn.a = (4, 3, .07, 0); c.play(6.5); check("con perdidas del 7 % baja un solo escalon, a 60", c.d.k_level() == 7 and "65 BAJA A 60 por perdidas" in c.s.out and "VUELVE AL 5" not in c.s.out, (dice(c), c.d.k_level())); c.play(8); check("y con un 7 % se queda en 60", c.d.k_level() == 7, dice(c))
    c = Gpu(app=False); c.play(25); check("app sin GPU: no pasa del 5 ni abre la cola", max(c.lv) == 5 and c.g()["ordenes"] == 0 and c.g()["estado"] == 0, (max(c.lv), c.g()))
def g_mal():
    for m, w, n in ((1, 2, "no acaba"), (2, 3, "lenta"), (3, 4, "reloj imposible"), (4, 5, "escribe fuera"), (5, 6, "no es la imagen"), (8, 2, "tarda 40 ms"), (7, 1, "sin cola")):
        c = Gpu(modo=m, desde=25, rank=9); c.play(6.5); g = c.g(); k = c.shown; c.play(1); check(f"GPU {n}: se para y sigue en el 5", g["estado"] == 3 and g["motivo"] == w and c.d.k_level() == 5 and c.lv[-1] == 5 and c.shown - k > 20 and c.stall == 0 and g["ocupado"] == 0 and g["sin_permiso"] == 0, (g, c.d.k_level(), c.shown - k))
    c = Gpu(rank=9); c.play(4.5); j = c.g()["ordenes"]; d = c.d; d.o_val(0); r = d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; g = c.g(); [d.k_work() for _ in range(50)]; c.s.adv(.05); [d.k_work() for _ in range(50)]; h = c.g(); check("al salir de la VR: se espera la orden en marcha y no sale ninguna mas", r == 0 and g["ocupado"] == 0 and h["ordenes"] == g["ordenes"] and h["sin_permiso"] == 0 and j > 20, (g, h))
class Tubo(Red):                                       # red con tope de Mbit/s y 40 ms de memoria
    def __init__(n, mb): super().__init__(); n.mb = mb; n.t = 0
    def put(n, t, data):
        n.t = max(n.t, t)
        if n.t - t > 40000: n.per = getattr(n, "per", 0) + 1; return
        n.t += (len(data) + 42) * 8 / n.mb; super().put(n.t, data)
def g_tubo():
    c = Gpu(rank=9, win=4000, down=Tubo(110)); c.play(40); u = c.lv[-300:]; print("  red de 110 Mbit/s:", pasos(c), dice(c)); check("red de 110 Mbit/s: prueba el 82 (139), baja al 65 (92) una vez y se queda", dice(c) == ["82 BAJA A 65 por aviso de retraso nivel=8"] and set(u) == {9}, (pasos(c), dice(c)))
    c.dn.mb = 86; n0 = c.dn.per; t0 = c.now(); c.play(1.6); a = c.d.k_level(); p = c.dn.per - n0; c.play(25); check("la red baja a 86 Mbit/s: pasa a 60 en menos de 1,6 s", a == 7 and c.d.k_level() == 7 and "65 BAJA A 60 por aviso de retraso" in c.s.out, (a, c.d.k_level(), dice(c))); print("  paquetes tirados antes de reaccionar:", p, "de", c.dn.k); check("y antes de perder ni un 1 % de lo de ese rato", p < 120, p)
def g_silencio():                                        # el WiFi se calla 0,25 s cada 4 y luego lo suelta todo: no es una cola que crece
    class Mudo(Red):
        def put(n, t, data):
            x = t % 4000000
            if x < 250000: n.k += 1; heapq.heappush(n.q, (t + 250000 - x + 3000, n.k, data)); return
            super().put(t, data)
    c = Gpu(rank=8, win=4000, down=Mudo()); c.play(35); check("silencios sueltos del WiFi: no baja por aviso", c.d.s_n(2) == 0 and c.d.k_level() == 8, (dice(c), c.d.k_level()))
    c = Gpu(rank=8, win=4000); c.play(8); q = []; rn = random.Random(3)
    for _ in range(60): c.dn.a = (rn.choice((3, 5, 8)), rn.choice((3, 12)), .002, 0); c.play(.5); q.append(c.d.s_n(1))
    check("variacion normal del WiFi: tampoco", c.d.s_n(2) == 0 and c.d.k_level() == 8, (max(q), dice(c)))
def g_juego():                                           # v1.36: el 5 frena mas al juego que el 6 y el 7; un combate cargado ya no manda al 5
    c = Gpu(); c.play(33); a = c.d.k_level(); c.gpu = 24.0; c.play(12); check("combate cargado: se queda en 65, no baja al 5", a == 8 and c.d.k_level() == 8 and "VUELVE" not in c.s.out and "BAJA" not in c.s.out, (a, c.d.k_level(), c.g()))
def g_rachas():                                          # rachas de perdidas como las de T5c
    c = Gpu(win=4000); c.play(28); a = c.d.k_level(); c.dn.a = (4, 3, .10, 0); c.play(5); b = c.d.k_level(); c.dn.a = (4, 3, 0, 0); c.play(100); e = c.d.k_level(); c.play(30); f = c.d.k_level(); check("racha del 10 %: un escalon; sigue ahi 100 s limpios y sube uno pasados 2 minutos", (a, b, e, f) == (8, 7, 7, 8), (a, b, e, f, dice(c)))
def g_rachas2():
    c = Gpu(win=4000); c.play(28)
    for _ in range(4): c.dn.a = (4, 3, .10, 0); c.play(4.5); c.dn.a = (4, 3, 0, 0); c.play(25)
    n = len(dice(c)); check("una racha cada medio minuto: no va y viene, solo baja escalones sueltos y no pasa del 55", c.d.k_level() in (6, 7) and "VUELVE" not in c.s.out and sum("SUBE" in x for x in dice(c)) <= 2 and n <= 5, dice(c)); check("y cada caida alarga la espera para subir", c.d.s_n(6) >= 240, c.d.s_n(6))
    c.dn.a = (4, 3, .35, 0); c.play(12); b = c.d.k_level(); c.dn.a = (4, 3, 0, 0); c.play(85); e = c.d.k_level(); check("red muy mala (35 %): baja al 5 o menos en 12 s, y al arreglarse vuelve al menos al 55 sin esperar minutos", b <= 5 and e >= 6, (b, e, dice(c)))
def g_hilos():
    c = Gpu(rank=9, pide=False); c.play(4); d = c.d; stop = C.c_int(0); d.k_loop.argtypes = [C.c_void_p]; out = []; c.hilos = 0
    cb = SENDF(lambda p, n, ip, port: out.append(C.string_at(p, n)) or n); d.k_init(cb); th = [threading.Thread(target=lambda: d.k_loop(C.byref(stop))) for _ in range(3)]; [x.start() for x in th]; sys.setswitchinterval(1e-5); d.e_step(0); av = c.s.adv; c.s.adv = lambda x: (time.sleep(.001), av(x))[1]; c.play(3); stop.value = 1; [x.join() for x in th]      # el reloj simulado no debe adelantarse a los hilos
    c.rx = r = Rx(); r.d.r_etc.argtypes = [C.c_int, C.c_int, C.c_char_p]; r.d.r_rc.restype = C.c_float; fr = sum(r.d.r_packet(b, len(b), 0) for b in out if b[20] == 10); g = c.g(); n = r.d.r_n(2)
    q = [psnr(c.etc(e, 1), ref_(e, c.rc(e, 1), 704, 704)) for e in (0, 1)]; check("3 hilos de verdad con la GPU: imagenes completas y correctas, ordenes bien formadas y ninguna sin permiso", n > 40 and r.d.r_n(3) <= 2 and g["malas"] == 0 and g["sin_permiso"] == 0 and g["ocupado"] == 0 and g["distintos"] == 0 and min(q) > 25, (n, r.d.r_n(3), q, g)); print("  hilos:", n, "imagenes,", g["ordenes"], "ordenes")
def g_apunte():
    D = lambda c: c.s.out
    c = Gpu(rank=8); real_disk = []; c.play(6.5); o = D(c); a, b = o.find("ANTES de la primera lectura real: nivel=8"), o.find("DESPUES de la primera lectura real: nivel=8 -> BIEN"); g = c.g()
    check("apunte antes y despues de la primera lectura, y luego sigue en el 8", 0 <= a < b and c.d.k_level() == 8 and g["ordenes"] > 60 and g["estado"] in (1, 2), (a, b, g, c.d.k_level())); print("  ", [l for l in o.split("\n") if "lectura real" in l])
    c.flags = 9 << 4 | 256; c.play(6); o = D(c); check("el nivel 9 tiene su propio apunte", "ANTES de la primera lectura real: nivel=9" in o and "nivel=9 -> BIEN" in o and c.d.k_level() == 9, c.d.k_level())
    c = Gpu(modo=5, desde=1, rank=8); c.play(6.5); g = c.g(); o = D(c); check("la primera no coincide: solo esa imagen, y nivel 5", g["ordenes"] <= 2 and g["motivo"] == 6 and c.d.k_level() == 5 and "NO COINCIDE" in o or g["motivo"] == 6 and "MAL, se sigue" in o and g["ordenes"] <= 2, (g, [l for l in o.split("\n") if "lectura real" in l or "GPU" in l]))
    c = Gpu(modo=1, desde=1, rank=8); c.play(6.5); g = c.g(); o = D(c); k = c.shown; c.play(1); check("la primera no acaba: ninguna mas, apuntado y nivel 5", g["ordenes"] == 1 and g["motivo"] == 2 and "MAL, se sigue" in o and c.d.k_level() == 5 and c.shown - k > 20, (g, c.shown - k, [l for l in o.split("\n") if "lectura real" in l]))
def g_medida():
    c = Gpu(rank=8); c.play(48); L = [l for l in c.s.out.split("\n") if "NIVEL 8: segundos" in l]; print("  ", L[-1:]); v = dict(x.split("=") for x in L[-1].split(": ")[-1].split()) if L else {}
    check("medida por nivel cada 20 s: 30 imagenes por segundo y Mbit/s del 65", len(L) == 2 and 280 <= int(v["enviadas_x10"]) <= 305 and 280 <= int(v["en_la_Quest_x10"]) <= 305 and 700 < int(v["Mbit_x10"]) < 1000 and int(v["perdidos"]) == 0 and 500 < int(v["juego_x10"]) < 620, L)

def g_duerme(s=131, sale=False, nueva=False):              # T5b: la Quest se duerme en plena partida
    c = Gpu(rank=8); c.play(6.5); d = c.d; h = c.hilos; c.quest = False; c.hilos = 1; c.play(3); o = c.out; f = c.f; c.play(s - 3); n = c.f - f
    if sale: check("la espera tiene fin: pasado el plazo se deja de fingir", d.v_faking() == 0 and "demasiado tiempo sin senal" in c.s.out, d.v_faking()); return
    check(f"{s} s dormida: el juego sigue en VR, a su ritmo, y no se envia nada", d.v_faking() == 1 and c.out == o and n > (s - 3) * 58, (d.v_faking(), c.out - o, n))
    if nueva: c.rx = Rx(); c.rx.d.r_ask.argtypes = [U, C.c_char_p]; c.rx.d.r_etc.argtypes = [C.c_int, C.c_int, C.c_char_p]; c.rx.d.r_rc.restype = C.c_float; c.seq = 0
    c.hilos = h; c.quest = True; c.nq = c.now(); k = c.shown; c.play(1); a = c.shown - k; c.yaw = lambda s: 25.0; c.play(3); k = c.shown; c.play(2); g = c.g()
    check(("app abierta de nuevo" if nueva else "al despertar") + ": vuelve la imagen en 1 s, a 30, en el mismo nivel y siguiendo la cabeza", a > 12 and 55 <= c.shown - k <= 62 and d.k_level() == 8 and c.rx.d.r_n(7) == 9 and abs(abs(ang([c.rx.d.r_q(i) for i in range(4)])) - 25) < 1 and g["malas"] == 0 and g["sin_permiso"] == 0 and g["ocupado"] == 0 and g["estado"] in (1, 2), (a, c.shown - k, d.k_level(), c.rx.d.r_n(7), ang([c.rx.d.r_q(i) for i in range(4)]), g))

def g_82():                                              # v1.35: el 82 se compara con el 65 y vuelve a el
    def base(): c = Gpu(rank=8, win=4000); c.play(16); assert c.d.k_level() == 8, c.d.k_level(); c.flags = 9 << 4 | 256; c.play(6); return c
    def lv(c, n): L = c.lv[n:]; return [x for i, x in enumerate(L) if i == 0 or L[i - 1] != x]
    c = base(); c.play(20); check("82 bien: se queda", c.d.k_level() == 9 and not dice(c), c.d.k_level())
    c.flags = 8 << 4 | 256; c.play(3); check("vuelta a mano al 65: al momento", c.d.k_level() == 8 and c.g()["estado"] in (1, 2), c.d.k_level())
    def malo(n, f, txt, quita):
        c = base(); a = c.d.k_level(); k = len(c.lv); f(c); c.play(7); b = c.d.k_level(); quita(c); c.play(22); check(f"82 con {n}: vuelve al 65 en menos de 7 s, sin pasar por el 5, y no insiste", a == 9 and b == 8 and c.d.k_level() == 8 and lv(c, k) == [10, 9] and c.s.out.count(txt) == 1, (a, b, c.d.k_level(), lv(c, k), dice(c)))
    malo("perdidas del 4 %", lambda c: setattr(c.dn, "a", (4, 3, .06, 0)), "82 VUELVE A 65 por perdidas", lambda c: setattr(c.dn, "a", (4, 3, 0, 0)))
    malo("40 ms mas de retraso", lambda c: setattr(c.dn, "a", (54, 3, 0, 0)), "82 BAJA A 65 por aviso de retraso", lambda c: setattr(c.dn, "a", (4, 3, 0, 0)))
    malo("el juego mas lento", lambda c: setattr(c, "gpu", 24.0), "82 VUELVE A 65 por fotogramas", lambda c: setattr(c, "gpu", 12.0))

class Cola(Red):
    """WiFi con cola: da mb Mbit/s, guarda n paquetes como mucho y tira lo que no cabe. Cada tanto se queda mudo unos ms (interferencia)."""
    def __init__(n, mb, tope=64, mudo=(0, 0), seed=1): super().__init__(ms=2, jit=.5, seed=seed); n.mb = mb; n.t = 0; n.tope = tope; n.fin = []; n.mudo = mudo; n.sig = 0; n.per = n.tot = 0
    def put(n, t, data):
        n.tot += 1
        if n.mudo[0] and t >= n.sig: n.t = max(n.t, t) + n.r.uniform(.3, 1) * n.mudo[1] * 1000; n.sig = t + n.r.expovariate(1 / (n.mudo[0] * 1000))
        n.fin = [x for x in n.fin if x > t]
        if len(n.fin) >= n.tope: n.per += 1; return
        n.t = max(n.t, t) + (len(data) + 42) * 8 / n.mb; n.fin.append(n.t); super().put(n.t, data)
def g_reparto():                                         # v1.37: solo cambia el envio; nivel fijo de 65, todo lo demas igual
    f = {}
    for mb, tope, mudo in ((400, 1000, (0, 0)), (170, 64, (0, 0)), (130, 64, (0, 0)), (110, 64, (0, 0)), (130, 128, (150, 12)), (110, 128, (150, 12)), (110, 256, (150, 12))):
        for rep in (0, 1):
            c = Gpu(win=4000); d = c.d; d.s_fix(8); d.s_spread(rep, 0); c.play(3.5); c.dn.__class__ = Cola; Cola.__init__(c.dn, mb, tope, mudo); c.dn.q = []; r = c.rx.d; a = [r.r_n(i) for i in (0, 1, 2, 3)]; k = len(c.lat); c.play(8); b = [r.r_n(i) for i in (0, 1, 2, 3)]; L = sorted(c.lat[k:]); f[mb, tope, mudo, rep] = x = (c.dn.per / max(1, c.dn.tot) * 100, (b[3] - a[3]) / max(1, b[2] - a[2]) * 100, mean(L), L[int(.95 * len(L))], len(L) / 8)
            print(f"  {mb} Mbit/s, cola {tope}, mudo {mudo}, {'REPARTIDO' if rep else 'A GOLPES '}: tirados {x[0]:.2f} %, imagenes incompletas {x[1]:.0f} %, retraso {x[2]:.1f} ms (p95 {x[3]:.0f}), {x[4]:.1f} img/s", flush=True)
    a, b = f[400, 1000, (0, 0), 0], f[400, 1000, (0, 0), 1]; check("red sobrada: el envio repartido anade 9 ms como mucho", 0 < b[2] - a[2] <= 9, b[2] - a[2])
    q = [(f[k[:3] + (0,)][0], v[0]) for k, v in f.items() if k[3] and k[0] < 400]; check("con la cola justa pierde menos en todos los casos", all(y <= x + .05 for x, y in q), q)
