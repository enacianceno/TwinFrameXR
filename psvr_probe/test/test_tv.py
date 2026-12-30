# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# La pantalla de la TV (Ace Combat 7, antes de elegir VR) hasta la Quest. Se ejecuta con las definiciones de test_hooks.py y test_cadena.py delante.
TW, TH = 1920, 1080; TDIR = OP.direcciones(TW, 1088, TW, 2, True)
def pantalla(k):                                       # fondo en degradado, letras de 3 puntos de grueso y un cuadro que cambia en cada imagen
    y, x = np.mgrid[0:1088, 0:TW]; p = np.stack([x * 200 // TW + 20, y * 200 // 1088 + 20, np.full_like(x, 60)], -1).astype(np.uint8)
    for j in range(12): p[100 + j * 70:124 + j * 70, 200:1500] = np.where(((x[100 + j * 70:124 + j * 70, 200:1500] // 6) % 4 == 0)[..., None], 240, p[100 + j * 70:124 + j * 70, 200:1500])
    p[900:1000, 300 + k * 400:500 + k * 400] = (250, 40, 40); return p
VA = C.windll.kernel32.VirtualAlloc; VA.restype = C.c_void_p; VA.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32]; TV_SZ = 3 * TW * 1088 * 4 + 0x80000
TV_AT = next(p for p in (VA(0x2000000000 + i * 0x10000000, TV_SZ, 0x3000, 4) for i in range(64)) if p)      # por debajo de 2^40, como en la PS4
class Tv:
    def __init__(t, c, tile=10, uno=False, n=3, peq=True):
        t.c = c; d = t.d = c.d; d.tv_mem.argtypes = [U, U]; d.tv_sub.restype = d.tv_v.restype = U; d.tv_sub.argtypes = [C.c_int, U, U, U, U]; d.tv_idx.argtypes = [C.c_char_p]; t.n = n; t.base = TV_AT; d.tv_mem(TV_AT, TV_SZ); t.k = 0; t.at = c.now(); t.img = [pantalla(k) for k in range(n)]
        t.sub, t.fl, t.un = (d.tv_idx(x) for x in (b"sceGnmSubmitCommandBuffers", b"sceGnmSubmitAndFlipCommandBuffers", b"sceVideoOutUnregisterBuffers"))
        for i, f in enumerate((t.sub, t.fl, t.un)): d.h_bind(620 + i, f)
        c.s.do("h_tick"); assert all(d.h_is(620 + i, f) == 2 for i, f in enumerate((t.sub, t.fl, t.un)))
        for k in range(n):
            b = np.zeros(TW * 1088, "<u4"); v = t.img[k].astype(np.uint32); b[TDIR // 4] = v[..., 2] | v[..., 1] << 8 | v[..., 0] << 16 | 0xff000000; C.memmove(t.base + k * TW * 1088 * 4, b.tobytes(), b.nbytes)
        t.cmd = t.base + 3 * TW * 1088 * 4; t.arr = t.cmd + 0x70000
        for k in range(n):
            a = t.base + (0 if uno else k) * TW * 1088 * 4; rt = lambda ad, w, h, ti, f=10: [0xC00B6900, 0x318, ad >> 8 & 0xffffffff, w // 8 - 1, w * h // 64 - 1, 0, f << 2 | 1 << 11, ti] + [0] * 6
            nop = [0xC0021000, 1, 2, 3]; w = nop * 50 + rt(0x123400000, 1920, 1088, 14) + nop * 900 + (rt(a, TW, 1088, tile)) + nop * 300 + (rt(0x55500000, 512, 512, 14) if peq else []) + nop * 20
            t.len = len(w) * 4; C.memmove(t.cmd + k * 0x10000, struct.pack("<%dI" % len(w), *w), t.len)
    def flips(t, ms):
        e = t.c.now() + ms * 1000
        while t.c.now() < e:
            k = t.k % t.n; U.from_address(t.arr).value = t.cmd + k * 0x10000; C.c_uint32.from_address(t.arr + 64).value = t.len
            t.d.tv_sub(620, 1, t.arr, t.arr + 64, 0); t.d.tv_sub(621, 1, t.arr, t.arr + 64, k); t.k += 1; t.c.step(16.683)
    def ve(t):                                          # lo que ve la Quest, junto, y la que mas se le parece
        r = t.c.rx; q = np.concatenate([np.concatenate([r.img(e, z) for e in (0, 1)], 1) for z in (0, 1)], 0); f = [psnr(q, ((v[:TH:2, 0::2].astype(int) + v[:TH:2, 1::2] + 1) >> 1)) for v in t.img]; return q.shape, max(f), sorted(f)[-2]
def tv_bien():
    c = Chain(); c.flags = 2048; t = Tv(c); a = c.shown; t.flips(1500); d = c.d; check("encuentra las tres imagenes de la TV en segundo y medio", d.tv_v(0) == 1 and d.tv_v(1) == 0 and [d.tv_v(8 + i) for i in range(3)] == [t.base + i * TW * 1088 * 4 for i in range(3)], [hex(d.tv_v(i)) for i in range(11)])
    a = c.shown; t.flips(4000); n = c.shown - a; check("unas 12 por segundo", 40 <= n <= 52, n); sh, p, o = t.ve(); check("960x540, cada parte en su sitio, y no es otra imagen", sh == (540, 960, 3) and p > 26 and p > o + 2, (sh, p, o))
    check("la app la recibe como pantalla plana", c.rx.d.r_n(7) == 6 and c.rx.d.r_n(4) == 0); check("sin avisos ni imagenes a medias", c.rx.d.r_n(3) == 0 and c.s.out.count("TV: encontrada") == 1, c.rx.d.r_n(3))
    from PIL import Image; r = c.rx; Image.fromarray(np.concatenate([np.concatenate([r.img(e, z) for e in (0, 1)], 1) for z in (0, 1)], 0)).save(TMP + "/tv.png")
def tv_red():
    c = Chain(down=Red(loss=.05)); c.flags = 2048; t = Tv(c); t.flips(1500); a = c.shown; t.flips(3000); sh, p, o = t.ve(); check("con 5 % de perdidas sigue saliendo y se lee", c.shown - a >= 25 and p > 22, (c.shown - a, p)); d = c.d
    k = 0
    while d.k_state() != 1 and k < 5000: c.step(.2); k += 1
    check("se pilla en plena lectura", d.k_state() == 1); d.tv_sub(622, 0x55, 0, 0, 0); check("el juego retira la TV: nadie sigue leyendo", d.tv_v(5) == 0 and d.tv_v(6) == 0 and d.tv_v(1) == 1 and d.tv_v(7) == 0); d.tv_mem(0, 0); s0 = d.tv_v(4); c.step(500); check("y no se vuelve a leer, aunque la memoria ya no este", d.tv_v(4) == s0 and d.k_state() != 1)
    c.dn.a = (4, 3, 0, 0); f0 = c.rx.d.r_n(5); a = c.shown; o0 = c.rx.d.r_n(19); c.play(4); check("la VR empieza bien despues: la numeracion sigue hacia delante", c.shown - a > 80 and c.rx.d.r_n(5) > f0 and c.rx.d.r_n(19) - o0 < 5 and c.stall == 0 and c.rx.d.r_n(7) != 6, (c.shown - a, f0, c.rx.d.r_n(5), c.rx.d.r_n(19) - o0, c.stall, c.rx.d.r_n(7)))
def tv_no():
    c = Chain(fila=1200); c.flags = 2048; t = Tv(c); t.flips(4000); a = c.shown; t.flips(2000); check("si la consola tarda demasiado en leerla, pasa sola a 480x270 y se ve", "pasa a 480x270" in c.s.out and c.shown - a >= 15 and c.rx.img(0).shape == (270, 480, 3) and c.rx.d.r_n(7) == 6, (c.shown - a, c.rx.img(0).shape)); r = c.s.do("h_summary"); check("y el registro lo cuenta", "tv: encontrada=1" in r and "pequena=1" in r)
    c = Chain(); c.flags = 0; t = Tv(c); t.flips(2000); d = c.d; check("con una app que no la sabe leer no se busca ni se manda nada", d.tv_v(2) == 0 and d.tv_v(4) == 0 and c.shown == 0); c.flags = 2048; t.flips(1500); check("y con la nueva, si", d.tv_v(0) == 1)
    c = Chain(); c.flags = 2048; t = Tv(c, uno=True); t.flips(3000); d = c.d; check("todas en la misma direccion: no se fia", d.tv_v(0) == 0 and d.tv_v(4) == 0 and d.tv_v(3) > 0, d.tv_v(3))
    c = Chain(); c.flags = 2048; t = Tv(c, tile=14); t.flips(400 * 7 * 16.7 + 2000); d = c.d; check("un formato que no se sabe leer: se deja de buscar y se apunta", d.tv_v(0) == 0 and d.tv_v(1) == 1 and "TV: NO encontrada" in c.s.out and "TV vista: paso=1920" in c.s.out, c.s.out[-300:]); a = c.shown; c.play(3); check("y la VR va igual", c.shown - a > 60 and c.stall == 0, c.shown - a)
