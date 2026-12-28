# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: si a la vista completa le falta un trozo. Se toman los paquetes de un juego simulado y se reparten a mano a varios receptores nuevos.
exec(open("test_gpu.py", encoding="utf-8").read())
c = Gpu(rank=8); caja = []; f0 = c.dn.put
def put(t, b): caja.append((t, b)); f0(t, b)
c.dn.put = put; c.play(3.5); r0 = c.rx; F = {}
for t, b in caja:
    if b[:4] == b"PQF1" and b[20] == 9: F.setdefault(struct.unpack_from("<I", b, 4)[0], {})[struct.unpack_from("<H", b, 16)[0]] = b
ks = [k for k, v in sorted(F.items()) if len(v) == struct.unpack_from("<H", next(iter(v.values())), 18)[0]]; N = len(F[ks[-1]]); mid = [c.rx.d.r_mid(i) for i in range(N)]
check("los paquetes del centro van primero en cada ojo", 0 < sum(mid) < N and [i for i in range(1, N) if mid[i] > mid[i - 1]] in ([N // 2], [i for i in range(1, N) if mid[i] > mid[i - 1]][:1]), (N, sum(mid)))
class V:                                                   # un receptor nuevo
    def __init__(v): v.r = Rx(); v.d = v.r.d; v.t = 10 ** 9; v.d.r_etc.argtypes = [C.c_int, C.c_int, C.c_char_p]; v.d.r_ask.argtypes = [U, C.c_char_p]
    def da(v, k, falta=(), sucio=False):                   # entrega la imagen k menos esos paquetes. sucio: con otros colores. Devuelve si salio
        ok = 0
        for i in sorted(F[k]):
            if i in falta: continue
            b = F[k][i]; b = b[:112] + bytes((x * 7 + 13) & 255 for x in b[112:]) if sucio else b; ok |= v.d.r_packet(b, len(b), U(v.t)); v.t += 60
        for _ in range(20): v.t += 1000; ok |= v.d.r_tick(U(v.t))
        return ok
    def ve(v, e, z): nx, ny = v.d.r_n(13 + 2 * z), v.d.r_n(14 + 2 * z); b = C.create_string_buffer(nx * ny * 3); v.d.r_etc(e, z, b); return np.frombuffer(b.raw, np.uint8).reshape(ny, nx, 3).copy()
k = ks[-1]; borde = [i for i in range(N) if not mid[i]]; ojo1 = [i for i in borde if i < N // 2]
v = V(); a = v.da(k); check("completa: no se marca ningun borde", a and v.d.r_n(26) == 0 and v.d.r_n(27) == 0); C0 = [v.ve(e, 1) for e in (0, 1)]; B0 = [v.ve(e, 0) for e in (0, 1)]
v = V(); a = v.da(k, borde[:1]); check("falta un trozo del borde del primer ojo: se ensena y se marca solo ese ojo", a and (v.d.r_n(26), v.d.r_n(27)) == (1, 0), (a, v.d.r_n(26), v.d.r_n(27)))
v = V(); a = v.da(k, borde); check("falta todo el borde: el centro sale entero y se marcan los dos ojos", a and (v.d.r_n(26), v.d.r_n(27)) == (1, 1) and all((v.ve(e, 1) == C0[e]).all() for e in (0, 1)))
w = V(); [w.da(x, sucio=True) for x in ks[-4:-1]]; w.da(k, borde); check("y el relleno no lleva nada de imagenes anteriores", all((v.ve(e, 0) == w.ve(e, 0)).all() for e in (0, 1)), [int((v.ve(e, 0) != w.ve(e, 0)).sum()) for e in (0, 1)])
m = B0[0].any(2); d = abs(v.ve(0, 0).astype(int) - B0[0])[m].mean(); n = B0[0][m].mean(); g = abs(B0[0][m].astype(int) - B0[0][m].mean(0)).mean(); print("  borde sin ningun dato, solo con el centro: diferencia media", round(float(d), 1), "; en negro seria", round(float(n), 1), "; con un solo color,", round(float(g), 1)); check("mejor que dejarlo en negro", d < n, (d, n))
q = random.Random(5).sample(borde, len(borde) // 4); v = V(); w = V(); v.da(k, q); [w.da(x, sucio=True) for x in ks[-4:-1]]; w.da(k, q); d = abs(v.ve(0, 0).astype(int) - B0[0])[m].mean(); check("falta la cuarta parte: tampoco, y se parece mucho", all((v.ve(e, 0) == w.ve(e, 0)).all() for e in (0, 1)) and d < 15, d)
v = V(); falta = set(random.Random(6).sample(range(N), 60)); b = C.create_string_buffer(80); ped = []
for i in range(N):
    if i in falta: continue
    v.d.r_packet(F[k][i], len(F[k][i]), U(v.t)); v.t += 60
    if v.d.r_ask(U(v.t), b): x = struct.unpack("<IIQII14I", b.raw); ped.append([j for j in range(N) if x[5 + j // 32] >> (j & 31) & 1])
v.t += 6000
while v.d.r_ask(U(v.t), b): x = struct.unpack("<IIQII14I", b.raw); ped.append([j for j in range(N) if x[5 + j // 32] >> (j & 31) & 1]); v.t += 500
u = {j for p in ped for j in p}; check("se pide todo lo que falta", u == falta, (len(u), len(falta), len(ped)))
