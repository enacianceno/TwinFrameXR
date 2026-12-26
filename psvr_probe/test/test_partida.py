# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.27 (partida entera, T4a): mismo banco que test_cadena.py; tramos de 2 s en vez de 90 para que quepa.
# (la funcion 'paron' esta en cada parte que la usa)
# === PARTE 0: una hora (aqui 84 s) y el fin por tope
yaw = lambda s: 35 * math.sin(s * .9)
c = Chain(yaw=yaw, down=Red(loss=.003), up=Red(loss=.003, seed=5)); c.flags = 2 << 4; c.play(80); d = c.d; s = c.s; L = sorted(c.lat)
check("empieza y sigue en el nivel 2, sin cambios", d.k_auto() == 2 and set(c.lv[3:]) == {2} and d.v_faking() == 1, (set(c.lv), d.k_auto()))
check("sin avisos, sin esperas y con imagenes seguidas", d.w_wakes() == 0 and c.stall == 0 and c.shown > 1900 and d.k_n(2) == 0, (d.w_wakes(), c.stall, c.shown))
check("cada tramo deja constancia en el disco", s.out.count("PARTIDA tramo=") >= 36, s.out.count("PARTIDA tramo="))
c.play(7); r = s.do("h_summary"); check("tope de tiempo: acaba, guarda la medida y deja de fingir", d.v_faking() == 0 and d.v_stopped() == 3 and "MEDIDA GUARDADA" in s.out, r[-600:])
import analiza_t3w as A3; d.e_file.restype = C.c_void_p; A = A3.ps4(C.string_at(d.e_file(0), d.e_size(0))); check("el analizador la lee: 40 tramos a 60", len(A["tramos"]) == 40 and all(58 < x["fps"] < 62 for x in A["tramos"][:39]) and A["sucesos_perdidos"] == 0, A["tramos"][:2])
# === PARTE 1: nivel a peticion y perdidas
import re
c = Chain(); c.flags = 2 << 4; c.play(6); d = c.d; a = d.k_level(); c.flags = 3 << 4; c.play(1.5); b = d.k_level(); c.flags = 1 << 4; c.play(1.5); e = d.k_level(); c.flags = 2 << 4; c.play(1.5)
check("la Quest cambia el nivel 2, 3, 1, 2", (a, b, e, d.k_level()) == (2, 3, 1, 2), (a, b, e, d.k_level()))
c.flags = 4 << 4; c.play(1.5); check("y el nivel 4", d.k_level() == 4 and c.lv[-1] == 4); c.flags = 7 << 4; c.play(.5); check("un nivel que no existe no cambia nada", d.k_level() == 4); c.flags = 2 << 4; c.play(1.5)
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
c = Chain().play(5); d = c.d; c.up.down = True; paron(c, 118); a = d.v_faking(); paron(c, 4); check("2 minutos sin la Quest: sale", a == 1 and d.v_faking() == 0 and d.k_stop() == 6, (a, d.k_stop()))
