# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: 12 horas seguidas de VR sin limite de tiempo. Mismo banco que test_partida.py.
exec(open("test_gpu.py", encoding="utf-8").read())
HORAS = 12; c = Gpu(win=100000, rank=8); d = c.d; d.s_mark(1, 0, 0); d.s_start(); d.s_plan(4); d.s_jump.argtypes = [U]; d.s_long.restype = U; d.s_long.argtypes = [U, U, U, C.c_void_p, C.c_void_p, C.c_void_p, C.c_void_p, C.c_uint32, C.c_uint32, C.POINTER(C.c_uint32), C.c_uint32, C.c_uint32]
c.play(6); d.s_tick(); t0 = c.now(); lab = (U * 2)(*c.lab); ds = (C.c_uint32 * 32)(*[x for i in (0, 1) for e in (0, 1) for x in c.desc[i][e]]); w = C.c_uint32(); nada = SENDF(lambda p, n, ip, port: n); tam = []; hr = []
import time as tm
for h in range(HORAS):                                         # cada hora: 59 min 57 s de bucle continuo y 5 s de partida completa, con imagenes
    a = len(c.s.out); d.k_init(nada); n = d.s_long(3597 * 10 ** 6, c.m.p, C.addressof(c.m.pose) if hasattr(c.m.pose, "_length_") else c.m.pose, lab, c.m.t[0], c.m.t[1], ds, c.f, c.seq, C.byref(w), IPQ, PRT); tam.append(len(c.s.out) - a)
    c.f += n; c.seq += 324000; j = c.now(); c.up.q = []; c.dn.q = []; c.nq = c.nw = c.nv = j; c.v0 = j; d.k_init(c.cb); c.rx = Rx(); c.rx.d.r_ask.argtypes = [U, C.c_char_p]; g0 = c.g(); c.play(3); k = c.shown; c.play(2); d.s_tick(); g = c.g()
    hr.append((d.v_faking() == 1 and 55 <= c.shown - k <= 62 and g["malas"] == 0 and g["sin_permiso"] == 0 and c.stall == 0, n, c.shown - k, d.k_level(), d.s_n(4)))
print("  por hora (bien, fotogramas, imagenes en 2 s, nivel, segundos jugados):", hr); print("  registro, KB por hora:", [round(x / 1024, 1) for x in tam], "peor espera del juego, vueltas de 5 ms:", w.value)
check("12 horas: la VR no se corta y a cada hora sale imagen a 30", all(x[0] for x in hr), hr); check("el juego va a 60 todo el rato", all(abs(x[1] - 3597 * 59.94) < 3597 * .3 for x in hr), hr)
check("el tiempo jugado cuenta bien pasadas las 12 horas", 43150 < hr[-1][4] < 43300, hr[-1][4]); check("ningun aviso de final", "quedan" not in c.s.out and "OBJETIVO" not in c.s.out)
check("el registro no se acelera con las horas", max(tam[1:]) < 1.5 * min(tam[1:]) + 4096, tam)
# contadores al borde de dar la vuelta (2^32 paquetes: unos 7 dias)
d.s_bias.argtypes = [C.c_uint32]; d.s_bias(0xffffffff - 3000); k = c.shown; c.play(4); check("los contadores dan la vuelta sin cortes", d.v_faking() == 1 and 110 <= c.shown - k <= 125 and c.g()["malas"] == 0 and c.stall == 0, (c.shown - k, c.stall, d.k_level()))
c.flags |= 1; c.play(1); check("y al pedirlo desde la Quest, sale", d.v_faking() == 0 and d.v_stopped() == 5, (d.v_faking(), d.v_stopped()))
