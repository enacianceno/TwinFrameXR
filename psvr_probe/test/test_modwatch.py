# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Pruebas de modwatch.h con una consola simulada. Uso: python test_modwatch.py modwatch.dll"""
import ctypes as C, os, shutil, sys, tempfile
LIST = C.CFUNCTYPE(C.c_int32, C.POINTER(C.c_int32), C.c_size_t, C.POINTER(C.c_size_t))
INFO = C.CFUNCTYPE(C.c_int32, C.c_int32, C.c_void_p)
NOW = C.CFUNCTYPE(C.c_uint64)
EMIT = C.CFUNCTYPE(None, C.c_void_p, C.c_size_t)


class Api(C.Structure):
    _fields_ = [("lp", LIST), ("ip", INFO), ("li", LIST), ("ii", INFO), ("now", NOW), ("emit", EMIT)]


E = C.c_int32(0x80020016).value
sims = []


class Sim:
    def __init__(s, internal=True):
        sims.append(s)
        dll = shutil.copy(sys.argv[1], os.path.join(tempfile.mkdtemp(), "m%d.dll" % len(sims)))
        s.d = C.CDLL(dll)
        s.t = 0; s.out = ""; s.pub = {}; s.all = {}; s.ep = s.ei = 0; s.bad = {}; s.sizes = set()
        s.info_int_err = 0

        def lst(src, err):
            def f(h, mx, n):
                e = getattr(s, err)
                if e:
                    return e
                ks = list(getattr(s, src))
                n[0] = len(ks)
                for i, k in enumerate(ks[:mx]):
                    h[i] = k
                return 0
            return f

        def inf(src):
            def f(h, p):
                s.sizes.add(C.c_uint64.from_address(p).value)
                if src == "all" and s.info_int_err:
                    return s.info_int_err
                if h in s.bad:
                    return s.bad[h]
                nm = getattr(s, src).get(h)
                if nm is None:
                    return E
                C.memmove(p + 8, nm.encode() + b"\0", len(nm) + 1)
                return 0
            return f

        def emit(p, n):
            s.out += C.string_at(p, n).decode()
        s.api = Api(LIST(lst("pub", "ep")), INFO(inf("pub")), LIST(lst("all", "ei")), INFO(inf("all")),
                    NOW(lambda: s.t), EMIT(emit))
        s.d.t_init(C.byref(s.api), int(internal))

    def poll(s, dt=500000):
        s.t += dt
        a = len(s.out)
        s.d.t_poll()
        return s.out[a:]

    def summ(s):
        a = len(s.out)
        s.d.t_summary()
        return s.out[a:]


APP = {0: "eboot.bin", 0x13: "libSceFios2.prx", 0x14: "libc.prx"}
SYS = {**APP, 1: "libkernel.sprx", 5: "libSceCamera.sprx"}
ok = 0


def check(name, cond, txt=""):
    global ok
    if not cond:
        print("FALLO", name, "\n", txt)
        sys.exit(1)
    ok += 1
    print("bien ", name)


s = Sim(); s.pub = dict(APP); s.all = dict(SYS); o = s.poll()
check("lista interna: ve libkernel y camara",
      "METODO VALIDO" in o and "libSceCamera.sprx visto_por=I" in o and o.count("+ CARGADO") == 5, o)
check("sin cambios no escribe nada", s.poll() == "")
s.all[9] = "libSceHmd.sprx"; o = s.poll()
check("carga tardia", "+ CARGADO handle=0x00000009 libSceHmd.sprx" in o, o)
s.ei = E; o = s.poll()
check("fallo de lista = ERROR, no descarga",
      "ERROR consulta lista interna -> 0x80020016" in o and "DESCARGADO" not in o, o)
check("error repetido se escribe una vez", "ERROR" not in s.poll())
s.ei = 0; o = s.poll()
check("recuperacion", "RECUPERADA" in o and "DESCARGADO" not in o, o)
del s.all[9]; o = s.poll()
check("descarga real", o.count("- DESCARGADO") == 1 and "libSceHmd" in o, o)
o = s.summ()
check("resumen: visto y no concluyente", "libSceHmd: VISTO" in o and "libSceMove: NO CONCLUYENTE" in o, o)
check("no confunde Hmd con HmdSetupDialog", "libSceHmdSetupDialog: NO CONCLUYENTE" in o, o)
s.all[5] = "libSceMove.sprx"; o = s.poll()
check("numero reutilizado", "REEMPLAZADO por handle=0x00000005 libSceMove.sprx" in o, o)
o = s.poll(3000000)
check("hueco avisado", "AVISO hueco sin revisar de 3.000 s" in o, o)
check("tamanos de estructura", s.sizes == {0x160, 0x1a8}, s.sizes)

s = Sim(False); s.pub = dict(APP); s.all = dict(SYS); o = s.poll(); s.poll(); r = s.summ()
check("caso T2: metodo no valido -> DESCONOCIDO",
      "METODO NO VALIDO" in o and "libSceCamera: DESCONOCIDO" in r and "no visto" not in r, o + r)

s = Sim(); s.pub = dict(APP); s.all = dict(SYS); s.ei = E; o = s.poll()
check("barrido si falla la lista interna", "libkernel.sprx visto_por=B" in o and "METODO VALIDO" in o, o)

s = Sim(); s.pub = dict(APP); s.all = dict(SYS); s.bad = {5: E}; o = s.poll(); s.poll(); r = s.summ()
check("nombre fallido = ERROR",
      "ERROR al pedir el nombre handle=0x00000005 (nombre desconocido) -> 0x80020016" in o and "DESCONOCIDO" in r, o + r)
s.bad = {}; o = s.poll()
check("identificado despues", "+ IDENTIFICADO handle=0x00000005 libSceCamera.sprx" in o, o)

s = Sim(); s.pub = dict(APP); s.all = dict(SYS); s.poll(); s.poll(); r = s.summ()
check("ausencia afirmada solo si todo fue valido", "libSceHmd: no visto en 2 revisiones validas" in r, r)

s = Sim(); s.ep = s.ei = s.info_int_err = E; o = s.poll(); r = s.summ()
check("todo falla", o.count("ERROR consulta") == 2 and r.count("DESCONOCIDO") == 5, o + r)

s = Sim(); s.all = {i: "m%d.prx" % i for i in range(600)}; o = s.poll()
check("lista truncada no desborda", "lista truncada" in o, o[-300:])
print("PRUEBAS CORRECTAS:", ok)
