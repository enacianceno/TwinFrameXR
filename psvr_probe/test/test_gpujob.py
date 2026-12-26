# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Pruebas de gpujob.h (v1.25, T2n) con una GPU simulada que interpreta el anillo palabra por palabra y rechaza lo no previsto.
# Se ejecuta con las definiciones comunes de test_hooks.py delante (juego simulado Game, Sim, check).
import analiza_t2n as AJ
OK_, HANG, LATE, CORRUPT, NOCOPY, CLOCK, SLOW, GUARD, SRC, MID = range(10)
FINE, NOMEM, NOMAP, ORDEN_TARDE, COPIA_MAL, RELOJ_MAL, ORDEN_LENTA, FUERA = range(8)
def jgame(mode=OK_, at=0, busy=0, mbps=4000, share=0.0, avoid=None, queues=0, front=12.0, on=True, step=1.0):
    # share: que parte de lo que dura la carga retrasa el dibujo del juego
    G = Game(step=step, gnm=True, front=front, turned=front); d = G.d
    for n in ("j_us", "j_late"): getattr(d, n).restype = U
    d.j_queues.argtypes = [U]
    if on: d.j_on(mode, at, busy, mbps)
    if avoid is not None: d.j_avoid(avoid)
    if queues: d.j_queues(queues)
    f0 = G.frame
    def frame():
        n = d.j_jobs(); keep = G.c; k = n > getattr(G, "nj", 0); G.nj = n
        G.c = (keep[0] + (share * d.j_us() / 1000 if k else 0), keep[1], keep[2], keep[3]); f0(); G.c = keep
    G.frame = frame; return G
def fin(G, seg=95): G.s.adv(seg); [(G.s.adv(.005), G.d.m_poll(), G.d.w_tick()) for _ in range(80)]; return G.s.do("h_summary")
def parada(G, why, jobs=None):       # tras el freno no sale ninguna orden mas y el juego sigue
    d = G.d; n = d.j_jobs(); f = G.f; G.play(3); return d.j_why() == why and d.j_state() == 4 and d.j_jobs() == n and G.f - f > 150 and G.stall == 0 and (jobs is None or n == jobs)
# === PARTE 0: guion, formatos y prueba completa
G = jgame(share=0.0); d = G.d; s = G.s; L = [d.j_level(k) for k in range(24)]; lv = [x & 15 for x in L]; on = [bool(x >> 4 & 15) for x in L]
check("24 tramos: 3 escalones de 8, siempre de frente y con el mismo registro", lv == [1] * 8 + [2] * 8 + [3] * 8 and all(x >> 8 == 2 for x in L))
check("en cada escalon, 4 con y 4 sin, y los puestos suman lo mismo", all(sum(on[g * 8:g * 8 + 8]) == 4 and sum(k + 1 for k in range(8) if on[g * 8 + k]) == 18 for g in range(3)))
check("nunca tres seguidos iguales", all(len(set(on[i:i + 3])) == 2 for i in range(22)))
check("cada orden cabe en su hueco y el relleno cierra exacto", [d.j_words(k) for k in range(4)] == [21, 28, 28, 69], [d.j_words(k) for k in range(4)])
check("dura 52 s y cabe en el tope de 90", d.m_start(24) == 52000000)
G.play(53.5); r = fin(G, 1); o = s.out
check("prueba completa: todo terminado, sube los 3 escalones, archivo guardado", "T2n=EXITO" in r and d.j_why() == FINE and d.j_top() == 3 and d.v_faking() == 0 and "MEDIDA GUARDADA" in o, r[-900:])
check("la GPU simulada no vio nada fuera de lo previsto: ni direcciones ajenas, ni dos ordenes a la vez", d.j_bad() == 0 and d.j_jobs() > 1300 and d.j_disp() > 400 and d.j_pend() == 0, (d.j_bad(), d.j_jobs()))
check("escalon 0: 30 envios de solo marcas antes de copiar nada", d.j_done(0) == 30 and all(d.j_done(k) > 400 for k in (1, 2, 3)), [d.j_done(k) for k in range(4)])
check("una sola cola abierta, y la comprobacion final de origen, copia y vigilancia sale bien", d.j_maps() == 1 and d.j_final() == 1 and d.j_pipe() == 6)
check("ningun aviso al juego y ninguna espera por nuestra culpa", d.w_wakes() == 0 and G.stall == 0)
A = AJ.analiza(G.raw()); q = A["tramos"]; check("en los tramos sin carga no sale ninguna orden; en los demas, una por fotograma", all((x["ordenes"] == 0) if not x["carga"] else abs(x["ordenes"] - x["fotogramas"]) <= 4 for x in q), q)
E = A["escalones"]; check("el analisis mide la duracion simulada (4 GB/s) y el reloj de 100 MHz", abs(A["reloj_gpu_mhz"] - 100) < .1 and abs(E[2]["gpu_us_mediana"] - 1053) < 15 and abs(E[1]["gpu_us_mediana"] - 267) < 10, (A["reloj_gpu_mhz"], E))
check("y dice que no se nota", all(e["completo"] and e["lectura"] == "no se nota" for e in E), E)
# === PARTE 1: coste conocido y subida
G = jgame(share=1.0, front=14.0, mbps=2500, step=.5).play(53.5); d = G.d; A = AJ.analiza(G.raw()); E = A["escalones"]
check("si el compresor retrasa el dibujo, el analisis lo dice y los pequenos no", E[2].get("lectura") == "baja el ritmo" and E[0]["lectura"] == "no se nota", E)
# === PARTE 1b
G = jgame(share=6.0, front=14.0, mbps=2500, step=.5).play(53.5); d = G.d; r = fin(G, 1)
check("si 1 MB ya cuesta mas de 1 ms por fotograma, NO se sube al compresor", d.j_top() == 2 and d.j_done(3) == 0 and "NO sube al escalon 3" in G.s.out and d.j_why() == FINE and "T2n=EXITO" in r, (d.j_top(), d.j_done(3), G.s.out[-1500:]))
# === PARTE 2: freno
G = jgame(HANG, 1).play(8); check("si la PRIMERA orden no termina, no sale otra y el juego sigue", parada(G, ORDEN_TARDE, 1) and G.d.j_pend() == 1); r = fin(G)
check("y se cierra bien: archivo guardado y motivo escrito", "motivo_de_parada=ORDEN_TARDE" in r and "MEDIDA GUARDADA" in G.s.out and G.d.v_faking() == 0 and G.d.j_bad() == 0 and G.d.j_jobs() == 1 and "CARGA DETENIDA: ORDEN_TARDE" in G.s.out)
G = jgame(HANG, 200).play(11); check("si se cuelga copiando 64 KB, freno", parada(G, ORDEN_TARDE, 200))
G = jgame(LATE, 40).play(9); check("si llega tarde (40 ms) tambien es freno, aunque acabe, y se anota cuanto tardo", parada(G, ORDEN_TARDE, 40) and 39000 < G.d.j_late() < 43000, G.d.j_late())
G = jgame(NOCOPY, 31).play(9); check("si no copia nada, freno", parada(G, COPIA_MAL, 31))
G = jgame(CORRUPT, 100).play(9); check("un bit mal en un punto vigilado, freno", parada(G, COPIA_MAL, 100))
G = jgame(MID, 31).play(9); check("un bit mal fuera de los puntos vigilados: lo ve la comparacion entera de la primera copia", parada(G, COPIA_MAL, 31))
G = jgame(CLOCK, 10).play(8); check("reloj de la GPU imposible, freno", parada(G, RELOJ_MAL, 10))
G = jgame(SLOW, 50).play(9); check("tres ordenes de mas de 8 ms, freno", parada(G, ORDEN_LENTA, 52))
G = jgame(HANG, 1000).play(42); check("si el compresor no termina, freno y el juego sigue", G.d.j_top() == 3 and G.d.j_disp() > 0 and G.d.j_why() == ORDEN_TARDE and G.stall == 0, (G.d.j_top(), G.d.j_disp(), G.d.j_why()))
# === PARTE 3: cola, memoria y salidas
G = jgame(GUARD, 100).play(8); r = fin(G); check("algo escrito fuera del destino: la comprobacion final lo dice", G.d.j_final() == 2 and "FUERA_DE_SITIO" in r and "comprobacion_final=MAL" in r)
G = jgame(MID, 100).play(8); r = fin(G); check("un bit mal que nadie vio al vuelo: tambien", G.d.j_final() == 2 and "motivo_de_parada=COPIA_MAL" in r)
G = jgame(SRC, 100).play(8); r = fin(G); check("origen alterado: tambien", G.d.j_final() == 2)
G = jgame(busy=1 << 6).play(6); check("tuberia 6 ocupada: prueba la 5", G.d.j_pipe() == 5 and G.d.j_maps() == 2 and G.d.j_jobs() > 20)
G = jgame(busy=0x7f).play(6); check("todas ocupadas: 3 intentos como mucho y ninguna orden", G.d.j_maps() == 3 and G.d.j_jobs() == 0 and G.d.j_why() == NOMAP and G.d.v_faking() == 1 and G.stall == 0)
G = jgame(avoid=6, queues=1 << (5 * 8 + 4)).play(6); check("no usa la tuberia de la reproyeccion ni las del juego", G.d.j_pipe() == 4 and G.d.j_maps() == 1)
G = jgame(on=False).play(6); check("sin memoria propia no hace nada", G.d.j_maps() == 0 and G.d.j_state() == 0)
G = jgame().play(8); n = G.d.j_jobs(); fin(G); k = G.d.j_jobs(); G.play(1); check("terminada la ficcion no sale ninguna orden", G.d.v_faking() == 0 and n > 100 and k == n == G.d.j_jobs() and G.d.j_final() == 1)
G = jgame(HANG, 20).play(6.5); G.d.o_val(0); r = G.d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; check("con una orden colgada el juego puede salir de la VR", r == 0 and G.d.j_why() == ORDEN_TARDE)
s = cv(90); d = s.d; w = (C.c_uint32 * 13)(); w[8] = 5; w[9] = 2; b = d.i_game(3000); C.memmove(b, w, 52); d.h_bind(470, 13 + 28); s.do("h_tick"); d.h_call(470, b, 0, 0, 0, 0, 0); check("lee del juego que tuberia cede a la reproyeccion", d.j_avoided() == 5, d.j_avoided())
# Hilos de verdad: el juego entrega, dos vigilan y uno observa
G = jgame(); d = G.d; go = [True]; G.obs = False
def wp():
    while go[0]: d.m_poll()
def wo():
    while go[0]: d.w_tick(); time.sleep(.0003)
th = [threading.Thread(target=wo), threading.Thread(target=wp)]; [x.start() for x in th]; G.play(14); go[0] = False; [x.join() for x in th]
check("con hilos de verdad: nunca dos ordenes a la vez, ninguna mal", d.j_bad() == 0 and d.j_why() in (FINE, ORDEN_TARDE) and d.j_jobs() > 100, (d.j_bad(), d.j_why(), d.j_jobs()))
