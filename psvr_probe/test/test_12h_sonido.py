# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: 12 horas de sonido (altavoz.h), con relojes que no van igual. Uso: python test_12h_sonido.py sp.dll
import ctypes as C, sys, concurrent.futures as F
def uno(a):
    ppm, loss, pos, ps, n = a; d = C.CDLL(sys.argv[1]); d.p_new(); o = (C.c_double * 80)(); j = C.c_uint32(); d.p_long.argtypes = [C.c_int, C.c_double, C.c_uint32, C.c_uint32, C.c_uint64, C.c_void_p, C.POINTER(C.c_uint32)]; g = d.p_long(n, ppm, loss, pos, ps, o, C.byref(j)); return a, g, j.value, [(o[2 * i] / 1000, o[2 * i + 1] / 1000) for i in range(n)]
if __name__ == "__main__":
    bad = 0; C_ = [(0, 100, 0, 10 ** 9, 12), (100, 100, 0, 10 ** 9, 12), (-100, 100, 0, 10 ** 9, 12), (50, 300, 0xffffffff // 256 * 256 - 256 * 700000, 2 ** 32 - 10 ** 9, 12)]
    with F.ProcessPoolExecutor(4) as p:
        for (ppm, l, pos, ps, n), g, j, h in p.map(uno, C_):
            ok = j <= 1 and all(m < 12 and x < 40 for m, x in h) and abs(h[-1][0] - h[0][0]) < 3; bad += not ok
            print("bien " if ok else "FALLO", f"{n} h, relojes distintos en {ppm} por millon, perdida {l / 100} %{', contador dando la vuelta' if pos else ''}: huecos {g}, saltos tras el del arranque {max(0, j - 1)}, desfase con la imagen: hora 1 {h[0][0]:.1f} ms, hora {n} {h[-1][0]:.1f} ms, peor {max(x for _, x in h):.1f} ms")
    print("PARTE CORRECTA: 4" if not bad else "HAY FALLOS")
