# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: al salir de la VR, la primera ventana de Sony no se ensena. Mismo banco que test_hooks.py.
LOAD, INIT, OPEN, UPD, GET, RES, CLOSE, TERM = range(205, 213)
SLEEP = C.CFUNCTYPE(None)
P = (C.c_uint8 * 104)(); C.c_uint64.from_buffer(P, 0).value = 48; C.c_uint64.from_buffer(P, 48).value = 104
C.c_uint32.from_buffer(P, 56).value = 0x10000001; PA = C.addressof(P)
def dlg(win=30, svc=1, bind=0x7f, err=0):
    s = Sim(); s.d.h_bind(64, 3); s.d.h_bind(65, 2); s.do("h_module", 7); s.d.d_now.restype = U
    s.d.d_sysmodule(); s.d.d_set(svc, bind, err)
    if win: s.d.h_fakewin(win * 10**6)
    s.c = lambda slot, a=0: s.d.h_call(slot, a, 0, 0, 0, 0, 0)
    s.adv = lambda sec: s.d.h_advance(int(sec * 10**6)); return s
def res(s):
    b = (C.c_uint32 * 9)(*[0xEEEEEEEE] * 9); r = s.c(RES, C.addressof(b)); return r, list(b)
E = [0xEEEEEEEE] * 8


def fin(): s = dlg(3); s.c(LOAD, 0xEB); s.c(INIT); s.c(OPEN, PA); s.adv(1.1); s.c(UPD); res(s); s.adv(5); return s
s = fin(); c = s.c; check("al terminar la VR: la ventana que pide el juego no se abre", c(OPEN, PA) == 0 and s.d.d_opens() == 0 and "no se ensena" in s.out, s.out)
v = []
for _ in range(590): s.adv(1); v.append(c(UPD))
check("el juego la ve en marcha y espera, sin repetirla", set(v) == {2} and res(s)[0] == 0x80B80005 and c(OPEN, PA) == 0x80B80006 and s.d.d_opens() == 0)
s.adv(11); check("a los 10 minutos termina como cancelada", c(UPD) == 3 and res(s) == (0, [1] + E))
check("y la siguiente ya es la de la consola", c(OPEN, PA) == 0 and s.d.d_opens() == 1 and c(UPD) == 2)
s = fin(); c = s.c; c(OPEN, PA); check("si el juego la cierra: termina, y la siguiente es la real", c(CLOSE) == 0 and c(UPD) == 3 and res(s)[1][0] == 1 and c(OPEN, PA) == 0 and s.d.d_opens() == 1)
s = fin(); c = s.c; c(OPEN, PA); check("si el juego descarga la ventana: todo vuelve a ser real", c(TERM) == 0 and c(UPD) == 0 and s.d.d_rst() == 0)
s = dlg(0); c = s.c; c(LOAD, 0xEB); s.d.d_service(); c(INIT); check("sin VR en este arranque: la ventana es la de siempre", c(OPEN, PA) == 0 and s.d.d_opens() == 1)
s = fin(); c = s.c; check("parametro nulo: contesta la libreria real", c(OPEN, 0) == 0x80B8000D)
