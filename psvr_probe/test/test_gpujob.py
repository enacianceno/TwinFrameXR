# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Pruebas de gpujob.h (v1.32, T2o) con una GPU simulada que interpreta el anillo palabra por palabra y rechaza lo no previsto.
# Se ejecuta con las definiciones comunes de test_hooks.py delante (juego simulado Game, Sim, check). GRUPO: ordenes por apunte del plugin que se prueba.
import analiza_t2o as AJ, re, os
GR = int(os.environ.get("GRUPO", "30"))
OK_, HANG, LATE, CORRUPT, NOCOPY, CLOCK, SLOW, GUARD, SRC, MID = range(10)
FINE, NOMEM, NOMAP, ORDEN_TARDE, MAL, RELOJ_MAL, ORDEN_LENTA, FUERA, SIN_DISCO = range(9)
def jgame(mode=OK_, at=0, busy=0, mbps=4000, share=0.0, avoid=None, queues=0, front=12.0, on=True, step=1.0, fail=0, dus=0):
    # share: que parte de lo que dura la carga retrasa el dibujo del juego
    G = Game(step=step, gnm=True, front=front, turned=front); d = G.d
    for n in ("j_us", "j_late"): getattr(d, n).restype = U
    d.j_queues.argtypes = [U]; d.jd_text.restype = C.c_char_p; d.jd_set(fail, dus)
    if on: d.j_on(mode, at, busy, mbps)
    if avoid is not None: d.j_avoid(avoid)
    if queues: d.j_queues(queues)
    f0 = G.frame
    def frame():
        n = d.j_jobs(); keep = G.c; k = n > getattr(G, "nj", 0); G.nj = n
        G.c = (keep[0] + (share * d.j_us() / 1000 if k else 0), keep[1], keep[2], keep[3]); f0(); G.c = keep
    G.frame = frame; return G
def fin(G, seg=95): G.s.adv(seg); [(G.s.adv(.005), G.d.m_poll(), G.d.w_tick()) for _ in range(80)]; return G.s.do("h_summary")
def hechas(d): return [d.j_done(k) for k in range(5)]
def diario(d): return d.jd_text().decode()
def parada(G, why, jobs=None):       # tras el freno no sale ninguna orden mas y el juego sigue
    d = G.d; n = d.j_jobs(); f = G.f; G.play(3); return d.j_why() == why and d.j_state() == 4 and d.j_jobs() == n and G.f - f > 150 and G.stall == 0 and (jobs is None or n == jobs)
# === PARTE 0: guion, formatos y prueba completa
G = jgame(); d = G.d; s = G.s; L = [d.j_level(k) for k in range(24)]; lv = [x & 15 for x in L]; on = [bool(x >> 4 & 15) for x in L]
check("24 tramos: 3 tamanos de 8, siempre de frente y con el mismo registro", lv == [2] * 8 + [3] * 8 + [4] * 8 and all(x >> 8 == 2 for x in L))
check("en cada tamano, 4 con y 4 sin, y los puestos suman lo mismo", all(sum(on[g * 8:g * 8 + 8]) == 4 and sum(k + 1 for k in range(8) if on[g * 8 + k]) == 18 for g in range(3)))
check("nunca tres seguidos iguales", all(len(set(on[i:i + 3])) == 2 for i in range(22)))
check("cada orden cabe en su hueco y el relleno cierra exacto", [d.j_words(k) for k in range(5)] == [21, 69, 69, 69, 69], [d.j_words(k) for k in range(5)])
check("dura 58 s y cabe en el tope de 90", d.m_start(24) == 58000000)
G.play(9.8); check("la subida acaba dentro de la entrada: 10 ordenes de cada tamano", hechas(d) == [10] * 5 and d.j_lim() == 4 and "SUBIDA: completa" in s.out, (hechas(d), s.out[-600:]))
G.play(49.7); r = fin(G, 1); o = s.out
check("prueba completa: todo terminado, los 3 tamanos medidos, archivo guardado", "T2o=EXITO" in r and d.j_why() == FINE and d.j_top() == 4 and d.v_faking() == 0 and "MEDIDA GUARDADA" in o, r[-900:])
check("la GPU simulada no vio nada fuera de lo previsto: ni direcciones ajenas, ni dos ordenes a la vez", d.j_bad() == 0 and d.j_jobs() > 1300 and d.j_disp() == d.j_jobs() - 10 and d.j_pend() == 0, (d.j_bad(), d.j_jobs(), d.j_disp()))
check("mas de 400 ordenes midiendo cada tamano", all(d.j_done(k) > 400 for k in (2, 3, 4)) and d.j_done(1) == 10, hechas(d))
check("una sola cola abierta, y la comprobacion final sale bien", d.j_maps() == 1 and d.j_final() == 1 and d.j_pipe() == 6)
check("ningun aviso al juego y ninguna espera por nuestra culpa", d.w_wakes() == 0 and G.stall == 0)
A = AJ.analiza(G.raw()); q = A["tramos"]; check("en los tramos sin carga no sale ninguna orden; en los demas, una por fotograma", all((x["ordenes"] == 0) if not x["carga"] else abs(x["ordenes"] - x["fotogramas"]) <= 6 for x in q), q)
E = A["escalones"]; esp = [5 + f * 102300 / 4000 for f in (3, 10, 15, 41)]; check("el analisis mide la duracion simulada de cada tamano y el reloj de 100 MHz", abs(A["reloj_gpu_mhz"] - 100) < .1 and all(abs(e["gpu_us_mediana"] - x) < 15 for e, x in zip(E, esp)), (A["reloj_gpu_mhz"], E, esp))
check("y dice que no se nota", all(e["completo"] and e["lectura"] == "no se nota" for e in E[1:]), E)
# === PARTE 1: diario
G = jgame().play(59.5); d = G.d; J = diario(d); n = d.j_jobs(); a = re.findall(r"ANTES orden=(\d+)(?: a (\d+))? tamano=(\d)", J); uno = [int(x) for x, y, z in a if not y]; gr = [(int(x), int(y)) for x, y, z in a if y]
check("ninguna orden sale sin su apunte previo en el disco", d.jd_wrong() == 0 and n > 1300, (d.jd_wrong(), n))
check("en la subida, un apunte antes y otro despues de cada una", all(k in uno for k in range(1, 51)) and all(("DESPUES orden=%d BIEN" % k) in J for k in range(1, 51)), uno[:60])
cub = set(uno) | {k for x, y in gr for k in range(x, y + 1)}; check("midiendo, todas quedan dentro de un grupo apuntado", set(range(1, n + 1)) <= cub, sorted(set(range(1, n + 1)) - cub)[:9])
nl = J.count("\n"); check("apuntes totales: pocos si van por grupos", nl < 260 if GR > 1 else nl > 2000, nl)
if GR > 1: check("los tramos de comparacion escriben al mismo ritmo", 25 <= J.count("SIN ORDENES") <= 60, J.count("SIN ORDENES"))
G = jgame(dus=25000).play(59.5); d = G.d; check("con un disco lento (25 ms) el juego no espera, la subida acaba y se miden los tres", d.jd_wrong() == 0 and d.j_lim() == 4 and d.j_why() == FINE and G.stall == 0 and d.j_done(4) > 100, (d.jd_wrong(), d.j_lim(), hechas(d)))
# === PARTE 2: coste
G = jgame(share=1.0, front=14.0, mbps=2000, step=.5).play(59.5); d = G.d; E = AJ.analiza(G.raw())["escalones"]
check("si el ojo entero retrasa el dibujo, el analisis lo dice, y el cuarto no", E[3].get("lectura") == "baja el ritmo" and E[1]["lectura"] == "no se nota", E)
# === PARTE 3: coste excesivo
G = jgame(share=9.0, front=14.0, mbps=1400, step=1.).play(59.5); d = G.d; r = fin(G, 1)
check("si un tamano le cuesta mas de 8 ms al juego, no se mide el siguiente", d.j_lim() < 4 and "MEDIDA: NO se mide" in G.s.out and d.j_done(4) == 10 and d.j_why() == FINE and "T2o=EXITO" in r, (d.j_lim(), hechas(d), G.s.out[-900:]))
# === PARTE 4: freno en la subida
G = jgame(HANG, 1).play(8); check("si la PRIMERA orden no termina, no sale otra y el juego sigue", parada(G, ORDEN_TARDE, 1) and G.d.j_pend() == 1); r = fin(G)
check("y se cierra bien: archivo guardado y motivo escrito", "motivo_de_parada=ORDEN_TARDE" in r and "MEDIDA GUARDADA" in G.s.out and G.d.v_faking() == 0 and G.d.j_bad() == 0 and G.d.j_jobs() == 1 and "CARGA DETENIDA: ORDEN_TARDE" in G.s.out)
G = jgame(HANG, 14).play(9); J = diario(G.d).strip().split("\n"); check("si se cuelga el primer compresor, freno, y el diario dice cual", parada(G, ORDEN_TARDE, 14) and "ANTES orden=14 tamano=1" in J[-2] and "PARADA: ORDEN_TARDE orden=14" in J[-1], J[-3:])
G = jgame(LATE, 15).play(9); check("si llega tarde (40 ms) tambien es freno, aunque acabe, y se anota cuanto tardo", parada(G, ORDEN_TARDE, 15) and 39000 < G.d.j_late() < 43000, G.d.j_late())
G = jgame(NOCOPY, 25).play(9); check("si una orden no escribe nada, freno: no aprueba restos de la anterior", parada(G, MAL, 25), (G.d.j_why(), G.d.j_jobs()))
G = jgame(CORRUPT, 33).play(9); check("un bit mal en un punto vigilado, freno", parada(G, MAL, 33))
G = jgame(MID, 25).play(9); check("un bit mal fuera de los puntos vigilados: lo ve la comparacion entera antes de la siguiente", parada(G, MAL, 25), (G.d.j_why(), G.d.j_jobs()))
G = jgame(CLOCK, 10).play(8); check("reloj de la GPU imposible, freno", parada(G, RELOJ_MAL, 10))
# === PARTE 5: lentas y previsiones
G = jgame(SLOW, 33).play(14); d = G.d; J = diario(d); check("una sola orden de mas de 8 ms en la subida: se para ahi", parada(G, ORDEN_LENTA, 33) and d.j_top() == 3 and d.j_lim() == 2 and d.j_done(4) == 0, (d.j_top(), d.j_lim(), hechas(d), G.s.out[-500:]))
G = jgame(mbps=400).play(14); d = G.d; check("si se preve que el ojo entero pasara de 8 ms, no se llega a enviar", d.j_top() == 3 and d.j_lim() == 3 and "NO se prueba el tamano 4" in G.s.out and d.j_why() == FINE, (d.j_top(), d.j_lim(), G.s.out[-500:]))
G = jgame(HANG, 300).play(24); check("si se cuelga midiendo, freno y el juego sigue; el diario dice el grupo", parada(G, ORDEN_TARDE, 300) and "PARADA: ORDEN_TARDE orden=300" in diario(G.d), diario(G.d)[-300:])
G = jgame(SLOW, 100).play(16); check("midiendo, una sola orden de mas de 8 ms, se para ahi", parada(G, ORDEN_LENTA, 100), (G.d.j_why(), G.d.j_jobs()))
G = jgame(fail=20).play(9); d = G.d; n = d.j_jobs(); G.play(3); check("si el disco falla, no sale ninguna orden mas y el juego sigue", d.j_why() == SIN_DISCO and d.j_jobs() == n and d.jd_wrong() == 0 and G.stall == 0, (d.j_why(), n, d.j_jobs()))
# === PARTE 6: cola, memoria y salidas
G = jgame(GUARD, 80).play(13); r = fin(G); check("algo escrito fuera del destino: la comprobacion final lo dice", G.d.j_final() == 2 and "FUERA_DE_SITIO" in r and "comprobacion_final=MAL" in r)
G = jgame(MID, 100).play(14.2); r = fin(G); check("un bit mal midiendo: lo ve la comparacion del tramo siguiente", "motivo_de_parada=RESULTADO_MAL" in r)
G = jgame(busy=1 << 6).play(6); check("tuberia 6 ocupada: prueba la 5", G.d.j_pipe() == 5 and G.d.j_maps() == 2 and G.d.j_jobs() > 20)
G = jgame(busy=0x7f).play(6); check("todas ocupadas: 3 intentos como mucho y ninguna orden", G.d.j_maps() == 3 and G.d.j_jobs() == 0 and G.d.j_why() == NOMAP and G.d.v_faking() == 1 and G.stall == 0)
G = jgame(avoid=6, queues=1 << (5 * 8 + 4)).play(6); check("no usa la tuberia de la reproyeccion ni las del juego", G.d.j_pipe() == 4 and G.d.j_maps() == 1)
G = jgame(on=False).play(6); check("sin memoria propia no hace nada", G.d.j_maps() == 0 and G.d.j_state() == 0)
G = jgame().play(14); n = G.d.j_jobs(); fin(G); k = G.d.j_jobs(); G.play(1); check("terminada la ficcion no sale ninguna orden", G.d.v_faking() == 0 and n > 100 and k == n == G.d.j_jobs() and G.d.j_final() == 1, (n, k, G.d.j_final()))
G = jgame(HANG, 20).play(6.5); G.d.o_val(0); r = G.d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; check("con una orden colgada el juego puede salir de la VR", r == 0 and G.d.j_why() == ORDEN_TARDE)
s = cv(90); d = s.d; w = (C.c_uint32 * 13)(); w[8] = 5; w[9] = 2; b = d.i_game(3000); C.memmove(b, w, 52); d.h_bind(470, 13 + 28); s.do("h_tick"); d.h_call(470, b, 0, 0, 0, 0, 0); check("lee del juego que tuberia cede a la reproyeccion", d.j_avoided() == 5, d.j_avoided())
# === PARTE 7: hilos de verdad: el juego entrega, dos vigilan y uno observa
G = jgame(); d = G.d; go = [True]; G.obs = False
def wp():
    while go[0]: d.m_poll()
def wo():
    while go[0]: d.w_tick(); time.sleep(.0003)
th = [threading.Thread(target=wo), threading.Thread(target=wp)]; [x.start() for x in th]; G.play(16); go[0] = False; [x.join() for x in th]
check("con hilos de verdad: nunca dos ordenes a la vez, ninguna mal", d.j_bad() == 0 and d.j_why() in (FINE, ORDEN_TARDE) and d.j_jobs() > 60 and d.jd_wrong() == 0, (d.j_bad(), d.j_why(), d.j_jobs(), d.jd_wrong()))
