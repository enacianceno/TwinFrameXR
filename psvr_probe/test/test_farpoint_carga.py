# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# Farpoint se quedaba borroso si la GPU iba tarde al cargar (30-12-2026). Mismo banco que test_farpoint.py, que se antepone al lanzarla; PARTE y FL los pone ejecuta.py.
CP = 3
def pon(tarde, cpu): s.tarde = tarde; s.cpu = cpu      # tarde: ninguna orden de la GPU es mala, pero una imagen de cada tres pasa de su limite de tiempo y se tira, como en la partida
def juega(seg):      # 30 imagenes por segundo; cpu: vueltas que da el hilo de lectura cada medio milisegundo
    for i in range(int(seg * 30)):
        s.d.lim_p.restype = C.POINTER(C.c_uint64); s.d.lim_p()[0] = 1000 if s.tarde and i % 3 == 0 else 24500; s.capas(1, i, True)
        for j in range(66): s.d.h_advance(500); s.pulso(); [s.d.k_work() for _ in range(s.cpu)]
        s.d.w_tick(); s.d.s_tick(); n = s.d.k_level(); s.t += 1 / 30; s.lv.append((round(s.t, 1), n)) if not s.lv or s.lv[-1][1] != n else None
s = Juego(); s.t = 0.; s.lv = []; s.cpu = 12; s.tarde = 0; s.ventana(); s.visor(); s.fl |= FL; s.d.g_tam(1920, 1080, 1920); C.memset(s.d.k_eye(1), 0x60, 1920 * 1088 * 4); juega(6); check("empieza a 65 por la GPU", s.d.k_level() == 8, s.lv)
if PARTE == "una":
    pon(1, CP); juega(7); n = s.d.k_level(); pon(0, CP); juega(20); m = s.d.k_level(); print("  niveles", s.lv)
    check("la GPU va tarde al cargar: baja al procesador", 0 < n <= 5, n)
    check("acabada la carga, vuelve sola a 65", m == 8 and s.out.count("la GPU otra vez") == 1, m); k = len(s.lv); juega(30); check("y ahi se queda", len(s.lv) == k, s.lv)
elif PARTE == "dos":
    pon(1, CP); juega(90); print("  niveles", s.lv); n = s.out.count("la GPU otra vez"); check("si la GPU sigue tarde minuto y medio, prueba cada vez menos", 2 <= n <= 5, n); pon(0, 12); juega(85); print("  niveles", s.lv); check("y al arreglarse vuelve a la GPU", s.d.k_level() >= 6, s.lv)
elif PARTE == "carga":
    for v in range(4): pon(1, CP); juega(6); pon(0, CP); juega(80)
    print("  niveles", s.lv); check("cuatro cargas lentas, separadas: cada vez vuelve a 65, sin quedar vetado", s.d.k_level() == 8 and s.out.count("la GPU otra vez") == 4, s.lv)
elif PARTE == "mano":
    s.fl |= 3 << 4; juega(3); pon(1, CP); juega(5); pon(0, CP); juega(20); check("un nivel pedido a mano se respeta", s.d.k_level() <= 3 and "la GPU otra vez" not in s.out, s.lv)
print("PARTE", PARTE, "correctas:", ok)
