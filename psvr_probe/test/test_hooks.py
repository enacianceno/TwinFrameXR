# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Pruebas de hookslots.h con un juego simulado. Uso: python test_hooks.py hooks.dll"""
import ctypes as C, os, shutil, sys, tempfile, threading, time
LIST = C.CFUNCTYPE(C.c_int32, C.POINTER(C.c_int32), C.c_size_t, C.POINTER(C.c_size_t))
INFO = C.CFUNCTYPE(C.c_int32, C.c_int32, C.c_void_p)
NOW = C.CFUNCTYPE(C.c_uint64); EMIT = C.CFUNCTYPE(None, C.c_void_p, C.c_size_t)
class Api(C.Structure):
    _fields_ = [("lp", LIST), ("ip", INFO), ("li", LIST), ("ii", INFO), ("now", NOW), ("emit", EMIT)]
U = C.c_uint64
class Sim:
    n = 0
    def __init__(s):
        Sim.n += 1
        s.d = C.CDLL(shutil.copy(sys.argv[1], os.path.join(tempfile.mkdtemp(), "h%d.dll" % Sim.n)))
        s.out = ""
        def emit(p, n): s.out += C.string_at(p, n).decode()
        s.api = Api(LIST(), INFO(), LIST(), INFO(), NOW(lambda: 0), EMIT(emit))
        s.d.h_call.restype = U; s.d.h_call.argtypes = [C.c_int] + [U] * 6
        s.d.h_stress.restype = U; s.d.h_stress.argtypes = [C.c_int, C.c_int, U, U]
        s.d.h_flip.restype = U; s.d.h_advance.argtypes = [U]; s.d.h_fakewin.argtypes = [C.c_int64]
        s.d.h_stress_info.restype = U; s.d.h_stress_info.argtypes = [C.c_int, U]
        s.d.h_init(C.byref(s.api))
    def do(s, f, *a):
        k = len(s.out); getattr(s.d, f)(*a); return s.out[k:]
ok = 0
def check(name, cond, txt=""):
    global ok
    if not cond: print("FALLO", name, "\n", txt); sys.exit(1)
    ok += 1; print("bien ", name)

s = Sim(); d = s.d
for i in range(5): d.h_bind(100 + i, i)
d.h_bind(5000, 3); d.h_prot(0, 1)                      # pagina 0 solo lectura (como la tabla de importaciones)
before = [d.h_call(100 + i, 11, 22, 33, 44, 55, 66) for i in range(3)]
o = s.do("h_module", 7) ; check("localiza las 24 funciones de libSceHmd", o.count(": localizada") == 24, o)
o = s.do("h_tick"); check("intercepta los 6 punteros", o.count("GANCHO ") == 6 and all(d.h_is(100 + i, i) == 2 for i in range(5)), o)
check("la pagina vuelve a solo lectura", d.h_getprot(0) == 1 and d.h_bad() == 0)
check("argumentos y respuesta de 64 bits intactos", before == [d.h_call(100 + i, 11, 22, 33, 44, 55, 66) for i in range(3)])
buf = (C.c_uint32 * 8)(); r = d.h_call(103, C.addressof(buf), 0, 0, 0, 0, 0)
check("estado sin fingir: sigue NO_DETECTADO", r == 0xFEED00000000 and buf[0] == 2 and list(buf[2:]) == [0] * 6)
s.do("h_tick"); o = s.out; check("registro de llamadas", "SALE  sceHmdOpen #1(0x0000000b, 0x00000016, 0x00000021, puntero) -> 0x8" in o and "estado=2(NO_DETECTADO) usuario=0x10000001 panel=0x0 latencias=0/0 puesto=0" in o, o)
check("Open se escribe antes de entrar y al salir", 0 < o.index("ENTRA sceHmdOpen #1") < o.index("SALE  sceHmdOpen #1"))
o = s.do("h_tick"); check("no vuelve a interceptar lo ya hecho", "GANCHO" not in o)
r = d.h_call(103, 0, 0, 0, 0, 0, 0); o = s.do("h_tick"); check("error devuelto tal cual y sin leer el puntero nulo", r == 0x81110001 and "(NULL) -> 0x81110001\n" in o, o)
for _ in range(500): d.h_call(103, C.addressof(buf), 0, 0, 0, 0, 0)
o = s.do("h_tick"); check("no inunda: solo primeras y cambios", o.count("LLAMADA") <= 8, o.count("LLAMADA"))
d.h_status(0); d.h_call(103, C.addressof(buf), 0, 0, 0, 0, 0); o = s.do("h_tick"); check("cambio de estado registrado", o.count("LLAMADA") == 1 and "LISTO" in o, o)
d.h_bind(300, 4); o = s.do("h_tick"); check("puntero que aparece mas tarde", "ByHandle" in o and d.h_is(300, 4) == 2, o)
o = s.do("h_remove"); check("retira todo", "7 punteros restaurados, 0 sin restaurar" in o and all(d.h_is(100 + i, i) == 1 for i in range(5)) and d.h_getprot(0) == 1, o)
s.do("h_tick"); check("no reinstala tras retirar", d.h_is(100, 0) == 1)

s = Sim(); s.do("h_module", 7); s.do("h_tick"); o = s.do("h_summary")
check("sin punteros -> SIN REFERENCIA, no '0 llamadas'", o.count("SIN REFERENCIA") == 24 and "0 llamadas" not in o, o)
s = Sim(); s.d.h_missing(2); s.d.h_bind(9, 2); [s.do("h_module", 7) for _ in range(5)]; check("libreria a medio cargar: espera sin dar error", "ERROR" not in s.out); s.do("h_module", 7); s.do("h_tick"); o = s.do("h_summary")
check("funcion no localizada -> ERROR", "sceHmdOpen: ERROR, no localizada -> 0x80020003" in o and s.d.h_is(9, 2) == 1, o)
s = Sim(); s.d.h_prot(0, 1); s.d.h_fail(1); s.d.h_bind(9, 0); s.do("h_module", 7); o = s.do("h_tick")
check("si no puede cambiar el permiso no toca nada", "ERROR al interceptar" in o and s.d.h_is(9, 0) == 1, o)
s = Sim(); s.d.h_prot(0, 1 | 4); s.d.h_bind(9, 0); s.do("h_module", 7); s.do("h_tick"); check("no toca paginas de codigo", s.d.h_is(9, 0) == 1)

# Concurrencia: 6 hilos llamando por el mismo puntero mientras se instala y retira.
s = Sim(); d = s.d; d.h_bind(64, 2); s.do("h_module", 7); bad = []; flips = []
cal = [threading.Thread(target=lambda k=k: bad.append(d.h_stress(64, 2, 3000000, k * 10**9))) for k in range(6)]
fl = threading.Thread(target=lambda: flips.append(d.h_flip(64, 2))); fl.start()
for t in cal: t.start()
for t in cal: t.join()
d.h_flipstop(); fl.join()
print("      llamadas=18000000 interceptadas=%d cambios=%d" % (d.h_calls(2), flips[0]))
check("concurrencia: ninguna respuesta erronea", sum(bad) == 0 and d.h_bad() == 0 and d.h_inside() == 0 and d.h_calls(2) > 0 and flips[0] > 100)

# --- v1.14: respuesta fingida -------------------------------------------------
def new(spoof):
    s = Sim(); s.d.h_bind(64, 3); s.d.h_bind(65, 2); s.d.h_bind(66, 4); s.do("h_module", 7); s.do("h_tick"); s.d.p_init(spoof); return s
def ask(s, slot=64):
    b = (C.c_uint32 * 8)(*[0xEEEEEEEE] * 8); a = C.addressof(b)
    r = s.d.h_call(slot, a, 0, 0, 0, 0, 0) if slot == 64 else s.d.h_call(slot, 5, a, 0, 0, 0, 0)
    return r, list(b)
REAL = (0xFEED00000000, [2, 0x10000001, 0, 0, 0, 0, 0, 0])
FAKE = (0xFEED00000000, [0, 0x10000001, 0, 1920, 1080, 13000 | 10000 << 16, 1, 0])
def secs(s, n, calls=60, thread=1):
    k = len(s.out)
    for _ in range(n): s.d.p_second(64, calls, thread)
    return s.out[k:]

for txt, want in (("spoof=1", 1), ("a\nspoof=1 \r\nload=0", 1), ("spoof=0\n", 0), ("#spoof=1", 0), ("spoof=10", 0), ("xspoof=1", 0), ("", 0), ("SPOOF=1", 0)):
    check("config %r -> %d" % (txt, want), s.d.p_cfg(txt.encode()) == want)

s = new(0); o = secs(s, 290)
check("spoof=0: 290 s sin fingir ni avisar", s.d.h_fakes() == 0 and ask(s) == REAL and "PLAN" not in o and "NOTIF" not in o and s.d.p_prepn() == 0, o)

s = new(1); o = secs(s, 30, 1100); check("spoof=1: no empieza durante la carga", s.d.p_state() == 1 and "PLAN" not in o, o)
o = secs(s, 7); check("detecta el menu y avisa", "en 60 s se fingira" in o and s.d.p_state() == 2, o)
o = secs(s, 55); check("antes de 60 s la respuesta es real", ask(s) == REAL and s.d.h_fakes() == 0 and "NOTIF" not in o, o)
o = secs(s, 6); check("avisa antes de fingir", "FINGIENDO VISOR, CAMARA Y CABEZA 1 minuto" in o and s.d.h_fakes() == 0, o)
o = secs(s, 5); check("finge solo los campos previstos", ask(s) == FAKE and "PRIMERA RESPUESTA FINGIDA" in o, o)
check("el registro distingue real y entregado", "REAL: estado=2(NO_DETECTADO)" in o and "ENTREGADO: visor LISTO (fingido)" in o, o)
check("ByHandle no se finge", ask(s, 66)[1] == REAL[1])
r0 = s.d.h_call(65, 1, 0, 0, 0, 0, 0); check("Open no se finge", r0 & 0x80000000 != 0)
o = secs(s, 80); check("a los 80 s sigue fingiendo", ask(s) == FAKE and s.d.p_state() == 4, o); o = secs(s, 10); check("vuelve a la respuesta real", ask(s) == REAL and "vuelve la respuesta real" in o and s.d.p_state() == 5, o)
n = s.d.h_fakes(); o = secs(s, 100); check("no repite en el mismo arranque", s.d.h_fakes() == n and s.d.p_prepn() == 1 and "FINGIENDO" not in o, o)

s = new(1); secs(s, 72); s.d.p_state()
while s.d.p_state() != 4: secs(s, 1)
secs(s, 5); a = ask(s); secs(s, 86, 60, 0); check("caduca aunque el hilo de observacion se quede parado", a == FAKE and ask(s) == REAL)
s = new(1); secs(s, 40); o = secs(s, 4, 900); check("una carga reinicia la espera", "se reinicia la espera" in o and s.d.p_state() == 1, o)
s = new(1); secs(s, 40); secs(s, 1, 900); check("un segundo suelto no la reinicia", s.d.p_state() == 2)
s = new(1); o = secs(s, 215, 1000); check("sin menu estable no finge", s.d.p_state() == 6 and s.d.h_fakes() == 0 and "NO se fingira" in o, o)
s = new(1); s.d.p_prep(0); o = secs(s, 90); check("si ya se uso o falla la preparacion, no finge", s.d.p_state() == 6 and s.d.h_fakes() == 0 and ask(s) == REAL, o)
s = new(1); secs(s, 72)
while s.d.p_state() != 4: secs(s, 1)
s.d.h_status(0); k = s.d.h_fakes(); r = ask(s); check("si el visor real estuviera listo no se toca", s.d.h_fakes() == k and r[1][3] == 0)
s.d.h_status(2); s.do("h_remove"); check("retirar ganchos deja de fingir", ask(s) == REAL)
s = new(0); o = secs(s, 5) + secs(s, 3, 2000) + secs(s, 5); check("ritmo: anota solo los cambios", [l.split("RITMO ")[1] for l in o.splitlines() if "RITMO" in l] == ["60 consultas/s", "2000 consultas/s", "60 consultas/s"] or o.count("RITMO") == 3, o)
o = s.do("h_summary"); check("resumen con origen de las consultas", "consultas por origen: 0x" in o, o)

s = new(0); d = s.d; bad = []; go = [True]
def tog():
    while go[0]: d.h_fakewin(10**9); time.sleep(0.0005); d.h_fakewin(0); time.sleep(0.0005)
tg = threading.Thread(target=tog); tg.start()
def drn():
    while go[0]: d.h_tick(); time.sleep(0.001)
dr = threading.Thread(target=drn); dr.start()
cal = [threading.Thread(target=lambda: bad.append(d.h_stress_info(64, 2000000))) for _ in range(6)]
for t in cal: t.start()
for t in cal: t.join()
go[0] = False; tg.join(); dr.join()
f = d.h_fakes() & 0xffffffff; print("      consultas=12000000 fingidas=%d" % f)
check("concurrencia: ninguna respuesta mezclada", sum(bad) == 0 and 0 < f < 12000000)

# --- v1.15: ventana de configuracion --------------------------------------------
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

s = dlg(); c = s.c
check("otras librerias: carga intacta y sin espera", c(LOAD, 0xD4) == 0xD4 * 3 and "0xEB" not in s.out)
check("la carga de la ventana deja los ganchos puestos antes de volver", c(LOAD, 0xEB) == 0 and "ganchos listos" in s.out and all(s.d.h_is(k, k - 200) == 2 for k in range(206, 213)), s.out)
check("Initialize va a la libreria real", c(INIT) == 0 and s.d.d_rst() == 1)
check("abrir: aceptado y la ventana real no se abre", c(OPEN, PA) == 0 and s.d.d_opens() == 0 and s.d.d_rst() == 1)
check("registro de abrir con sus parametros", "ENTRA sceHmdSetupDialogOpen #1(puntero) base=48 tam=104 usuario=0x10000001 sin_pantalla_de_cambio=0" in s.out and "-> 0x00000000 FINGIDO" in s.out, s.out)
check("en marcha: estado 2 en las dos consultas y sin resultado aun", c(UPD) == 2 and c(GET) == 2 and res(s) == (0x80B80005, [0xEEEEEEEE] * 9))
check("abrir dos veces: error de estado", c(OPEN, PA) == 0x80B80006 and s.d.d_opens() == 0)
s.adv(1.1); check("tras 1 s: estado 3 en las dos consultas", c(UPD) == 3 and c(GET) == 3)
check("resultado OK y solo se escribe ese campo", res(s) == (0, [0] + E))
check("resultado con puntero nulo: error", c(RES, 0) == 0x80B8000D)
check("cerrar una ventana ya terminada: error", c(CLOSE) == 0x80B8000B)
r = c(65, 1); check("sceHmdOpen sigue real y registrada", r & 0x80000000 and "ENTRA sceHmdOpen #1" in s.out and "SALE  sceHmdOpen #1" in s.out)
check("Terminate real; despues todo es real", c(TERM) == 0 and s.d.d_rst() == 0 and c(UPD) == 0 and c(GET) == 0)
k = len(s.out)
for _ in range(600): c(UPD)
check("estado repetido: no inunda el disco", len(s.out) == k)
o = s.do("h_remove"); check("retira todos los ganchos", "0 sin restaurar\n" in o and all(s.d.h_is(j, j - 200) == 1 for j in range(205, 213)), o)

s = dlg(0); c = s.c; c(LOAD, 0xEB); s.d.d_service(); c(INIT)
check("sin fingir: la ventana es la real", c(OPEN, PA) == 0 and s.d.d_opens() == 1 and c(UPD) == 2 and "FINGIDO" not in s.out and "ganchos listos" not in s.out)
s.adv(5); check("sin fingir: sigue esperando como en T2d", c(UPD) == 2 and c(CLOSE) == 0 and res(s)[1][0] == 1)

s = dlg(3); c = s.c; c(LOAD, 0xEB); c(INIT); s.adv(2.5); c(OPEN, PA); a = c(UPD); s.adv(0.6)
check("plazo vencido a medias: termina CANCELADA", a == 2 and c(UPD) == 3 and res(s) == (0, [1] + E) and "vencio el plazo a medias" in s.out, s.out)
check("y la siguiente apertura es la real", c(OPEN, PA) == 0 and s.d.d_opens() == 1)
s = dlg(3); c = s.c; c(LOAD, 0xEB); c(INIT); c(OPEN, PA); s.adv(1.1); c(UPD); s.adv(5)
check("plazo vencido tras terminar: el resultado no cambia", c(UPD) == 3 and res(s) == (0, [0] + E) and c(TERM) == 0)
s = dlg(3); c = s.c; c(LOAD, 0xEB); c(INIT); s.adv(5); check("abrir con el plazo vencido: ventana real", c(OPEN, PA) == 0 and s.d.d_opens() == 1)

s = dlg(); c = s.c; c(LOAD, 0xEB); c(INIT); c(OPEN, PA)
check("cerrar en marcha: termina CANCELADA", c(CLOSE) == 0 and c(UPD) == 3 and res(s)[1][0] == 1)
s = dlg(); c = s.c; c(LOAD, 0xEB); c(INIT); v = []
for _ in range(5): c(OPEN, PA); s.adv(1.1); c(UPD); v.append(res(s)[1][0])
check("si la reabre sin parar: siempre OK, nunca cancelada", v == [0] * 5 and s.d.d_opens() == 0 and "CANCELADA" not in s.out, v)
s = dlg(300); c = s.c; c(LOAD, 0xEB); c(INIT); v = []
for _ in range(100): c(OPEN, PA); s.adv(1.1); c(UPD); v.append(res(s)[1][0])
f1 = s.d.v_faking(); c(OPEN, PA); check("tope de seguridad: a la 101 se deja de fingir todo, una sola vez", v == [0] * 100 and f1 == 1 and s.d.v_faking() == 0 and s.d.v_stopped() == 4 and s.out.count("TOPE: el juego ha abierto la ventana 100 veces") == 1 and "parado_por_tope=SI" in s.do("h_summary"), v)

s = dlg(); c = s.c; c(LOAD, 0xEB); c(INIT); c(OPEN, PA); o = s.do("h_remove")
check("fin de la observacion con la ventana a medias: sus ganchos siguen", "siguen puestos" in o and s.d.h_is(UPD, UPD - 200) == 2 and s.d.h_is(64, 3) == 1 and s.d.h_is(LOAD, 5) == 1, o)
check("y el juego puede terminarla", c(UPD) == 3 and res(s)[1][0] == 1 and c(TERM) == 0 and c(UPD) == 0)
s = dlg(); s.c(LOAD, 0xEB); s.c(INIT); s.c(OPEN, PA); s.do("h_removef"); check("al descargar el plugin se retira todo", all(s.d.h_is(j, j - 200) == 1 for j in range(205, 213)))

s = dlg(bind=0x7f & ~(1 << 4)); c = s.c; c(LOAD, 0xEB); c(INIT); check("falta un gancho: no se finge ninguna funcion", c(OPEN, PA) == 0 and s.d.d_opens() == 1 and c(UPD) == 2 and "SIN ganchos completos" in s.out, s.out)
s = dlg(bind=0x7f & ~(1 << 2)); c = s.c; c(LOAD, 0xEB); c(INIT); c(OPEN, PA); s.adv(1.1); check("si el juego solo usa GetStatus tambien vale", c(GET) == 3 and s.d.d_opens() == 0)
s = dlg(); c = s.c; c(LOAD, 0xEB); check("sin Initialize: contesta la libreria real", c(OPEN, PA) == 0x80B80006 and "no esta preparada" in s.out)
c(INIT); check("parametro nulo: contesta la libreria real", c(OPEN, 0) == 0x80B8000D)
s = dlg(err=1); t = s.d.d_now(); check("si la carga falla: error intacto y sin espera", s.c(LOAD, 0xEB) == 0x805a1000 and s.d.d_now() - t < 1000)
s = dlg(svc=0); t = s.d.d_now(); r = s.c(LOAD, 0xEB); check("hilo parado: espera 1 s como mucho y sigue", r == 0 and 900000 < s.d.d_now() - t < 1100000 and "SIN ganchos" in s.out, s.out)
s.c(INIT); check("y entonces se ve la ventana real", s.c(OPEN, PA) == 0 and s.d.d_opens() == 1)

# Hilos de verdad: el juego carga y abre mientras otro hilo pone los ganchos y otros consultan.
bad = 0
for _ in range(40):
    s = dlg(); cb = SLEEP(lambda: time.sleep(0.0005)); s.d.d_sleepcb(cb); go = [True]
    def wt():
        while go[0]: s.d.d_service(); time.sleep(0.0005)
    def rd():
        while go[0]: ask(s); time.sleep(0.0002)
    th = [threading.Thread(target=wt)] + [threading.Thread(target=rd) for _ in range(3)]
    for t in th: t.start()
    s.c(LOAD, 0xEB); s.c(INIT); r = s.c(OPEN, PA); s.adv(1.1)
    if r or s.c(UPD) != 3 or res(s) != (0, [0] + E) or s.c(TERM) or s.d.d_opens(): bad += 1
    go[0] = False
    for t in th: t.join()
    if s.d.h_inside(): bad += 1
check("40 repeticiones con hilos reales: siempre a tiempo", bad == 0, bad)

# --- v1.16: funciones que solo se observan ------------------------------------
HELD = {1, 2, 5, 6, 27, 30, 41, 42, 43, 44}                               # v1.20: no llegan a la real
KEEP = {1, 2, 5, 6, 19, 27, 30, 31, 32, 34, 36, 41, 42, 43, 44, 46, 50, 51}
BUSY = {0, 21, 23, 60, 61, 62, 63}
def lib_ready(win=30):
    s = dlg(win); n = s.d.o_n(); F = s.d.o_first()
    for i in range(n): s.d.h_bind(400 + i, F + i)
    before = [0 if i in HELD else callob(s, i) for i in range(n)]
    s.do("o_libs", 5); return s, n, F, before
def callob(s, i, vals=(11, 22, 33, 44, 55, 66)):
    b = (C.c_uint32 * 12)(*[0xEEEEEEEE] * 12); v = list(vals); o = s.d.o_out(i)
    if o >= 0: v[o] = C.addressof(b)
    r = s.d.h_call(400 + i, *v)
    if o >= 0: r ^= (v[o] * (3, 5, 7)[o]) & ~0xffffffff   # la direccion del bufer cambia en cada llamada
    return r if o < 0 else r & 0xffffffff, list(b)
s, n, F, before = lib_ready()
check("las %d funciones nuevas quedan interceptadas" % n, all(s.d.h_is(400 + i, F + i) == 2 for i in range(n)), s.out)
check("respuesta y estructura de salida identicas a las reales", before == [0 if i in HELD else callob(s, i) for i in range(n)])
o = s.do("h_tick"); check("se anotan con argumentos, respuesta, salida y origen", "OBS sceCameraIsAttached #1(0x0000000b) -> 0x00000001 desde=0x" in o and "OBS sceUserServiceGetLoginUserIdList #1(puntero) -> 0x00000001 salida=0x00000001,0x00000002,0x00000003,0x00000004 desde=" in o and o.count("OBS ") == n - len(HELD), o)
for _ in range(500): callob(s, 0)
o = s.do("h_tick"); check("repetidas: solo las 4 primeras", o.count("sceCameraIsAttached") == 3, o)
s.d.o_val(0); callob(s, 0); o = s.do("h_tick"); check("cambio de respuesta anotado", "sceCameraIsAttached #502(0x0000000b) -> 0x00000000" in o, o)
r = s.d.h_call(400 + 21, 0, 0, 0, 0, 0, 0); o = s.do("h_tick"); check("error con puntero nulo: intacto y sin leer la salida", r == 0x80AA0001 and "(NULL) -> 0x80aa0001 desde=" in o, o)
for k in range(1000): callob(s, 24, (k & 1, 0, 0, 0, 0, 0)); s.d.h_tick() if k % 100 == 99 else None
check("respuestas que alternan: limitadas", s.out.count("sceSysmoduleIsLoaded") <= 210 and s.d.h_dropped() == 0)

c = s.c; callob(s, 0); s.do("h_tick"); c(LOAD, 0xEB); c(INIT); c(OPEN, PA); s.adv(1.1); c(UPD); res(s); k = len(s.out); c(TERM)
for _ in range(50): callob(s, 0)
c(LOAD, 0xEB); o = s.do("h_tick"); o = s.out[k:]
check("hueco entre ventanas: 2 anotadas y todas contadas", o.count("HUECO 1 sceCameraIsAttached") == 2 and s.d.o_gapcalls(0) == 50, o)
c(INIT); c(OPEN, PA); g = s.d.o_gapcalls(0); callob(s, 0); check("fuera del hueco no se cuenta", s.d.o_gapcalls(0) == g)
s.adv(1.1); c(UPD); c(TERM); callob(s, 0); o = s.do("h_tick"); check("segundo hueco numerado", "HUECO 2 sceCameraIsAttached" in o, o)
o = s.do("h_summary"); check("resumen con el recuento en huecos", "sceCameraIsAttached: " in o and "en huecos=51" in o, o)
o = s.do("h_remove"); check("retira tambien los nuevos, salvo los de video VR y reproyeccion", all(s.d.h_is(400 + i, F + i) == (2 if i in KEEP else 1) for i in range(n)) and "18 siguen puestos (video VR" in o, o)
s.do("h_removef")

s, n, F, before = lib_ready(0)
check("sin fingir: tampoco cambian nada", before == [0 if i in HELD else callob(s, i) for i in range(n)] and s.d.h_fakes() == 0)
o = s.do("h_remove"); check("sin haber fingido nunca se retira todo", all(s.d.h_is(400 + i, F + i) == 1 for i in range(n)) and "siguen puestos" not in o, o)

s = dlg(3); c = s.c; ask(s); c(LOAD, 0xEB); c(INIT); s.adv(5); s.d.h_bind(207, 7); k = len(s.out); c(LOAD, 0xEB); c(OPEN, PA)
check("vencido el plazo: la ventana real queda anotada y no se finge", "ganchos listos" in s.out[k:] and "ENTRA sceHmdSetupDialogOpen" in s.out[k:] and "-> 0x00000000 REAL" in s.out[k:] and s.d.d_opens() == 1, s.out[k:])

s, n, F, before = lib_ready(); s.d.o_inv(b"sceUserServiceGetForegroundUser", 700); s.d.o_inv(b"sceCameraGetDeviceID", 701); buf = (U * 8192)(); s.d.o_copy(buf)
o = s.do("o_invrun", 1 << 3 | 1 << 6); check("inventario: nombra lo importado sin gancho y no toca nada", "libSceUserService (localizadas=" in o and "sin gancho: sceUserServiceGetForegroundUser\n" in o and "sin gancho: sceCameraGetDeviceID\n" in o and s.d.o_same(buf) == 0, o)
s = Sim(); o = s.do("o_invrun", 1 << 4); check("inventario de una libreria no cargada: sin datos", "no cargada, sin datos" in o, o)

s, n, F, before = lib_ready(); bad = []; go = [True]
def w():
    while go[0]: s.d.h_tick(); time.sleep(0.001)
def g(k):
    x = 0
    for j in range(20000):
        i = (j + k) % n
        if i in HELD: continue
        if callob(s, i) != before[i]: x += 1
    bad.append(x)
tw = threading.Thread(target=w); tw.start(); ts = [threading.Thread(target=g, args=(k,)) for k in range(6)]
for t in ts: t.start()
for t in ts: t.join()
go[0] = False; tw.join(); check("120000 llamadas desde 6 hilos: ninguna alterada", sum(bad) == 0 and s.d.h_inside() == 0 and s.d.h_bad() == 0, bad)

# --- v1.17: camara fingida y sceHmdOpen real ----------------------------------
def cam(win=30, real=0):
    s, n, F, b = lib_ready(win); s.d.o_val(real); s.cam = lambda i=0: s.d.h_call(400, i, 0, 0, 0, 0, 0) & 0xffffffff
    return s
def gaps(s, k):                                  # k ventanas completas, con consulta de camara en cada hueco
    for _ in range(k): s.c(LOAD, 0xEB); s.c(INIT); s.c(OPEN, PA); s.adv(1.1); s.c(UPD); res(s); s.c(TERM); s.cam(); s.cam(); s.do("h_tick")
s = cam(0); check("sin fingir: la camara contesta 0", s.cam() == 0 and s.d.o_camfakes() == 0)
check("sin fingir: el resumen no da veredicto", "T2i=SIN_FINGIR" in s.do("h_summary"))
s = cam(); check("fingiendo: la camara 0 contesta 1 y las demas no cambian", s.cam() == 1 and s.cam(1) == 0 and s.d.o_camfakes() == 1)
o = s.do("h_tick"); check("se anota la respuesta y que la real no se llamo", "(0x00000000) -> 0x00000001 RETENIDA: la real no se llamo desde=" in o and o.count("RETENIDA") == 1, o)
s.adv(31); check("al vencer el plazo vuelve a contestar 0", s.cam() == 0)
s = cam(real=1); n0 = s.d.w_real(0); check("aunque la real dijera que hay camara, no se le pregunta", s.cam() == 1 and s.d.w_real(0) == n0)
s = cam(real=0x7fffffff); check("para otro numero de camara contesta la real", s.cam(1) == 0x7fffffff and s.d.o_camfakes() == 0)
s = cam(); gaps(s, 2); check("2 huecos sin sceHmdOpen: NO_VALIDA", s.d.o_camgaps() == 2 and "T2i=NO_VALIDA" in s.do("h_summary"), s.out[-900:])
gaps(s, 1); o = s.do("h_summary"); check("3 huecos sin sceHmdOpen: tampoco es valida", "en_huecos_distintos=3 sceHmdOpen_mientras_se_fingia=0\n" in o and "T2i=NO_VALIDA" in o, o)
s = cam(); real = s.d.h_call; k = len(s.out); r = s.c(65, 1); o = s.out[k:]
want = (0xABCD000000000000 ^ 3 ^ 2) | 0x80000000
check("sceHmdOpen: respuesta real completa, escrita en el acto antes y despues", r == want and 0 <= o.index("ENTRA sceHmdOpen #1") < o.index("SALE  sceHmdOpen #1") < o.index("respuesta REAL 0x%08x" % (want & 0xffffffff)), o)
check("tras sceHmdOpen se sigue fingiendo; con error no hay identificador", s.cam() == 1 and ask(s) == FAKE and s.d.i_handle() == -1 and "T2i=NO_VALIDA" in s.do("h_summary"))
s = cam(); s.adv(31); k = len(s.out); s.c(65, 1); check("sceHmdOpen fuera del plazo no cuenta como exito", "mientras se fingia" not in s.out[k:] and "SALE  sceHmdOpen" in s.out[k:] and "T2i=NO_VALIDA" in s.do("h_summary"))
s = new(1); secs(s, 70)
while s.d.p_state() != 4: secs(s, 1)
secs(s, 2); s.d.h_call(65, 1, 0, 0, 0, 0, 0); o = secs(s, 1); check("sceHmdOpen no acorta el plan", s.d.p_state() == 4 and ask(s) == FAKE, o); o = secs(s, 90); check("y el plan vence a su hora", s.d.p_state() == 5 and "vuelve la respuesta real" in o and ask(s) == REAL, o)
s = cam(); s.d.o_val(0x40); callob(s, 26); o = s.do("h_tick")
check("capacidad de TV: anotada sin cambiar nada", "sceVideoOutGetDeviceCapabilityInfo_ #" in o and "salida=0x00000040,0x00000041 desde=" in o, o)
s = cam(); bad = []
def cw(k):
    x = 0
    for _ in range(200000): x += s.cam() not in (0, 1) or s.cam(1) != 0
    bad.append(x)
go = [True]; tg = threading.Thread(target=tog); tw = threading.Thread(target=w); d = s.d; tg.start(); tw.start()
ts = [threading.Thread(target=cw, args=(k,)) for k in range(4)]
for t in ts: t.start()
for t in ts: t.join()
go[0] = False; tg.join(); tw.join(); check("1600000 consultas de camara desde 4 hilos mientras se activa y desactiva", sum(bad) == 0 and s.d.h_inside() == 0 and s.d.o_camfakes() > 0, bad)

# --- v1.18: consulta por identificador y etapa siguiente ----------------------
H = 0x0f010000; EH = 0x81110003; NT = 14
def byh(win=30, err=EH, opened=True):
    s, n, F, b = lib_ready(win); d = s.d; d.o_val(0); d.i_game.restype = U; d.i_trstress.restype = U; d.i_trstress.argtypes = [C.c_int, U, U]
    d.h_bind(66, 4); [d.h_bind(500 + k, d.i_trfirst() + k) for k in range(NT)]; s.do("h_tick"); d.i_real(err, 1)
    s.tr = lambda k: d.h_call(500 + k, 1, 2, 3, 4, 5, 6)
    s.buf = (C.c_uint32 * 10).from_address(d.i_game(3000))
    def q(h=H, p=None):
        for i in range(10): s.buf[i] = 0xEEEEEEEE
        return d.h_call(66, h, d.i_game(3000) if p is None else p, 0, 0, 0, 0), list(s.buf)
    s.q = q; s.open = lambda: d.h_call(65, 0x10000001, 0, 0, 0, 0, 0)
    if opened: assert s.open() == H
    return s
NOT = [0xEEEEEEEE] * 10; GOOD = FAKE[1] + [0xEEEEEEEE] * 2
s = byh(opened=False); check("antes de sceHmdOpen la consulta por identificador es la real", s.q() == (EH, NOT) and s.d.i_fakes() == 0)
s = byh(); check("sceHmdOpen: se guarda el identificador de la real", s.d.i_handle() == H and "se sigue fingiendo" in s.out)
r = s.q(); check("por identificador: exito, 32 bytes y ni uno mas", r == (0, GOOD), r)
b = ask(s); check("mismos datos que la consulta normal", b[1] == r[1][:8])
check("se escribe antes, y despues la real y la entregada", "ENTRA sceHmdGetDeviceInformationByHandle #1(0x0f010000, puntero)" in s.out and "-> 0x81110003 REAL | ENTREGADO: 0x00000000 estado=0(LISTO) usuario=0x10000001 panel=1920x1080 latencias=13000/10000 puesto=1 (fingido)" in s.out, s.out[-600:])
check("sin nada despues: avance parcial y sin paso nuevo", "etapa_buscada=0 otros_pasos=0 paso_nuevo=NO criterio_T2i=AVANCE_PARCIAL" in s.do("h_summary"), s.out[-900:])
check("otro identificador, puntero nulo o destino no escribible: real", s.q(H + 1) == (EH, NOT) and s.q(H, 0) == (EH, NOT) and s.q(H, 0x10) == (EH, NOT) and s.d.i_fakes() == 1)
s.d.h_prot(1, 1); check("destino de solo lectura: no se escribe", s.q() == (EH, NOT)); s.d.h_prot(1, 3)
s.d.i_real(0x81110002, 1); check("otro error distinto pasa intacto", s.q() == (0x81110002, NOT))
s.d.i_real(0, 1); check("si la real contesta NO_DETECTADO se corrige igual", s.q() == (0, GOOD)); s.d.h_status(0); check("si la real dice LISTO no se toca", s.q()[1][3] == 0); s.d.h_status(2); s.d.i_real(EH, 1)
s.adv(31); check("vencido el plazo vuelve el error real", s.q() == (EH, NOT))
s = byh(); s.q(); s.d.o_val(0); s.d.h_call(413, H + 5, 0, 0, 0, 0, 0); check("cerrar otro identificador no lo anula", s.d.i_handle() == H)
s.d.h_call(413, H, 0, 0, 0, 0, 0); o = s.do("h_summary"); check("al cerrar deja de valer; cerrar no es exito", s.d.i_handle() == -1 and s.q() == (EH, NOT) and "cierres_del_visor=2 " in o and "T2i=AVANCE_PARCIAL" in o, o)
s.open(); check("si lo vuelve a abrir, vuelve a valer", s.q() == (0, GOOD))
s = byh(0); check("sin fingir: el identificador no se usa", s.d.i_handle() == -1 and s.q() == (EH, NOT) and "T2i=SIN_FINGIR" in s.do("h_summary"))
EXITO = {7: "sceVrTrackerQueryMemory", 8: "sceVrTrackerInit", 9: "", 10: "", 27: "sceVideoOutConfigureOutputMode_", 28: "sceHmdReprojectionInitialize", 29: "", 30: "sceHmdReprojectionStart", 34: "", 35: "sceHmdReprojectionAddDisplayBuffer", 41: "sceHmdReprojectionStart2dVr"}
EXITO.update({i: "" for i in range(46, 60)})
PARTE = {1: "sceCameraOpen", 3: "", 4: "", 5: "sceCameraStart", 16: "sceHmdGet2DEyeOffset", 26: "sceVideoOutGetDeviceCapabilityInfo_", 37: "sceHmdReprojectionQueryGarlicBuffAlign", 38: "", 39: "", 40: "sceHmdReprojectionQueryOnionBuffSize", 42: "sceCameraGetFrameData", 43: "", 44: "", 45: "sceVideoOutModeSetAny_"}
s = byh(); s.q(); base = (s.d.i_stage(), s.d.v_part()); bad = []
for i in range(64):
    s = byh(); callob(s, i); a0 = (s.d.i_stage(), s.d.v_part()); s.q(); k = len(s.out); callob(s, i); x = s.out[k:]; o = s.do("h_summary")
    want = (1, 0) if i in EXITO else (0, 1) if i in PARTE else (0, 0)
    verd = "T2i=EXITO" if i in EXITO else "T2i=AVANCE_PARCIAL"
    if a0 != (0, 0) or (s.d.i_stage(), s.d.v_part()) != want or verd not in o or (i not in BUSY and "ANTES " not in x) or EXITO.get(i, "") + PARTE.get(i, "") not in x: bad.append((i, a0, want, x[-200:]))
check("criterio funcion por funcion (64): exito solo con seguimiento, modo de video o reproyeccion; y solo despues de la consulta", not bad, bad)
s = byh(); s.q(); [callob(s, i) for i in (0, 2, 6, 11, 12, 13, 14, 17, 20, 21, 23, 31, 32, 33)]; check("cerrar, consultas de rutina y otras no cuentan", s.d.i_stage() == 0)
s = byh(); s.q(); k = len(s.out); [callob(s, 30) for _ in range(50)]; o = s.out[k:]; check("sceHmdReprojectionStart en bucle: 3 escritas antes, sin inundar", o.count("ANTES sceHmdReprojectionStart") == 3 and s.do("h_tick").count("sceHmdReprojectionStart ") <= 8, o)

s = byh(); s.tr(0); s.do("h_tick"); s.q(); s.tr(0); s.tr(4); s.tr(1); o = s.do("h_tick")
check("contadas: orden exacto respecto a la consulta", "PASO_ANTES sceHmdReprojectionSetOutputMinColor #1" in s.out and 0 <= o.find("PASO sceHmdReprojectionSetOutputMinColor #2") < o.find("PASO sceVrTrackerCpuPopMarker #1") < o.find("PASO sceVideoOutRegisterBuffers #1"), s.out[-900:])
check("contadas: seguimiento es exito, color minimo es parcial, video corriente nada", (s.d.i_stage(), s.d.v_part()) == (1, 1))
s = byh(); s.tr(0); s.q(); s.do("h_tick"); check("si llamo antes de la consulta no cuenta, aunque se lea despues", (s.d.i_stage(), s.d.v_part()) == (0, 0))
check("decimales y argumentos en la pila llegan intactos", s.d.i_mix() == 1)
s = byh(); [s.tr(0) for _ in range(3000)]; s.do("h_tick"); check("cola desbordada: sigue bien", "sceHmdReprojectionSetOutputMinColor: 3000 llamadas" in s.do("h_summary")); s.q(); s.tr(1); s.tr(4); s.do("h_tick"); check("y despues cuenta lo que debe", s.d.i_stage() == 1)
s = byh(); d = s.d; go = [True]; bad = []
tw = threading.Thread(target=lambda: [(d.h_tick(), time.sleep(0.0005)) for _ in iter(lambda: go[0], False)]); tw.start()
ts = [threading.Thread(target=lambda k=k: bad.append(d.i_trstress(500, 20000, k * 10**9))) for k in range(6)]
for t in ts: t.start()
for t in ts: t.join()
go[0] = False; tw.join(); check("1680000 llamadas contadas desde 6 hilos: ninguna alterada ni perdida en el recuento", sum(bad) == 0 and all(d.h_calls(d.i_trfirst() + k) == 120000 for k in range(NT)), bad)
o = s.do("h_remove"); check("retira tambien las contadas", all(d.h_is(500 + k, d.i_trfirst() + k) == 1 for k in range(NT)) and "0 sin restaurar" in o, o)

s = byh(); s.q(); s.d.o_libs(-1); s.d.i_trk(1); s.d.d_set(1, 0x7f, 0); k = len(s.out); r = s.c(LOAD, 0xED); o = s.out[k:]
check("carga del seguimiento: ganchos puestos antes de volver, y cuenta", r == 0 and "SEGUIMIENTO: ganchos listos" in o and all(s.d.h_is(220 + i, 20 + i) == 2 for i in range(6)) and s.d.i_stage() == 1, o)
s = byh(); s.d.o_libs(-1); s.d.i_trk(1); s.d.d_set(1, 0x7f, 0); t0 = s.d.d_now(); r = s.c(LOAD, 0xED); check("antes de la consulta esa carga no espera ni cuenta", r == 0 and s.d.d_now() - t0 < 1000 and s.d.i_stage() == 0)

s = byh(); d = s.d; bad = []; go = [True]
def fl():
    while go[0]: d.h_fakewin(10**9); time.sleep(0.0003); d.h_fakewin(0); time.sleep(0.0003)
def bw(k):
    x = 0; m = (C.c_uint32 * 8).from_address(d.i_game(3000 + 16 * (k + 1)))
    for _ in range(100000):
        for i in range(8): m[i] = 0xEEEEEEEE
        r = d.h_call(66, H, C.addressof(m), 0, 0, 0, 0); v = list(m)
        x += (r, v) not in ((0, FAKE[1]), (EH, [0xEEEEEEEE] * 8))
    bad.append(x)
def dr2():
    while go[0]: d.h_tick(); time.sleep(0.001)
hs = [threading.Thread(target=fl), threading.Thread(target=dr2)]; ts = [threading.Thread(target=bw, args=(k,)) for k in range(4)]
for t in hs + ts: t.start()
for t in ts: t.join()
go[0] = False; [t.join() for t in hs]; check("400000 consultas por identificador mientras se activa y desactiva: nunca una mezcla", sum(bad) == 0 and d.i_fakes() > 0 and d.h_inside() == 0, bad)

# --- v1.19: campo de vision, ojos, tope de reaperturas y ultimo fallo -----------
import struct
FOV = struct.unpack("4I", struct.pack("4f", 1.20743, 1.181346, 1.262872, 1.262872)); EYE = struct.unpack("6I", struct.pack("6f", -.0315, 0, 0, .0315, 0, 0)); Z = 0xEEEEEEEE
def op(win=30, err=EH, opened=True):
    s = byh(win, opened=opened); s.d.v_err(err); g = s.d.i_game
    def fov(h=H, p=None):
        b = (C.c_uint32 * 6).from_address(g(3100)); b[:] = [Z] * 6
        return s.d.h_call(415, h, g(3100) if p is None else p, 0, 0, 0, 0) & 0xffffffff, tuple(b)
    def eye(h=H, p=None, q=None):
        b = (C.c_uint32 * 16).from_address(g(3200)); b[:] = [Z] * 16
        return s.d.h_call(416, h, g(3200) if p is None else p, g(3200) + 32 if q is None else q, 0, 0, 0) & 0xffffffff, tuple(b)
    s.fov, s.eye = fov, eye; s.close = lambda h=H: s.d.h_call(413, h, 0, 0, 0, 0, 0); return s
NF = (EH, (Z,) * 6); NE = (EH, (Z,) * 16); GF = (0, FOV + (Z,) * 2); GE = (0, EYE[:3] + (Z,) * 5 + EYE[3:] + (Z,) * 5)
s = op(); r = s.fov(); check("campo de vision: exito, 16 bytes exactos y ni uno mas", r == GF, r)
r = s.eye(); check("ojos: exito, 12 bytes en cada uno; lo reservado no se toca", r == GE, r)
o = s.do("h_tick"); check("el registro separa la real y la entregada", "sceHmdGetFieldOfView #1(0x0f010000, puntero) -> 0x81110003 | ENTREGADO: 0, campo de vision 1.20743" in o and "sceHmdGet2DEyeOffset #1(0x0f010000, puntero, puntero) -> 0x81110003 | ENTREGADO: 0, ojos" in o, o)
check("otro identificador, nulos o destino no escribible: error real y nada escrito", s.fov(H + 1) == NF and s.fov(H, 0) == NF and s.fov(H, 0x10) == NF and s.eye(H + 1) == NE and s.eye(H, 0) == NE and s.eye(H, None, 0) == NE and s.eye(H, None, 0x10) == NE and (s.d.v_fov(), s.d.v_eye()) == (1, 1))
s.d.h_prot(1, 1); check("destino de solo lectura: no se escribe", s.fov() == NF and s.eye() == NE); s.d.h_prot(1, 3)
e = s.d.i_game(4096) - 8; check("destino que se sale de la zona escribible: no se escribe", s.fov(H, e)[0] == EH and s.eye(H, None, e)[0] == EH)
for c in (0x81110008, 0x81110002): s.d.v_err(c); check("otro error (0x%x) pasa intacto" % c, s.fov() == (c, (Z,) * 6) and s.eye() == (c, (Z,) * 16))
s.d.v_err(0); s.d.o_val(0x55); check("si la real contesta bien, sus datos no se tocan", s.fov() == (0x55, (0x55, 0x56, 0x57, 0x58, Z, Z)) and s.d.v_fov() == 1); s.d.o_val(0); s.d.v_err(EH)
s.adv(31); check("vencido el plazo vuelve el error real", s.fov() == NF and s.eye() == NE)
s = op(0); check("sin fingir (spoof=0): error real", s.fov() == NF and s.eye() == NE)
s = op(opened=False); check("sin sceHmdOpen: error real", s.fov() == NF and s.eye() == NE)
s = op(); s.d.o_val(0); s.close(); check("cerrado el visor: error real", s.fov() == NF and s.eye() == NE)
s = op(); s.q(); s.fov(); check("solo campo de vision: avance parcial y sin paso nuevo respecto a T2h", "paso_nuevo=NO criterio_T2i=AVANCE_PARCIAL" in s.do("h_summary"))
s.eye(); check("ojos: avance parcial con paso nuevo", "otros_pasos=1 paso_nuevo=SI criterio_T2i=AVANCE_PARCIAL" in s.do("h_summary"))
s.d.h_call(428, 1, 2, 3, 0, 0, 0); o = s.do("h_summary"); check("reproyeccion: EXITO", "etapa_buscada=1 otros_pasos=1 paso_nuevo=SI criterio_T2i=EXITO" in o and "ALCANZADA sceHmdReprojectionInitialize veces=1" in o, o)

# El mismo bucle de T2h: abrir, consultar, campo de vision, cerrar. Con v1.19 el fallo pasa a otra funcion.
def cycle(s, n, bad_fn):
    for _ in range(n):
        s.open(); s.q(); s.fov(); s.d.o_val(0x80290016 if bad_fn else 0) if bad_fn else None
        if bad_fn: s.d.h_call(400 + bad_fn, 1, s.d.i_game(3300), s.d.i_game(3300), 0, 0, 0)
        s.d.o_val(0); s.close(); s.d.h_tick()
s = op(opened=False); cycle(s, 41, 0); check("40 reaperturas: se sigue fingiendo", s.d.v_faking() == 1 and s.d.v_stopped() == 0)
k = len(s.out); s.open(); o = s.out[k:]; check("la 41 deja de fingir en el acto y lo escribe", s.d.v_faking() == 0 and s.d.v_stopped() == 1 and "TOPE: el juego ha reabierto el visor 41 veces" in o and "Ultimo fallo: ninguno" in o and "Ultima llamada antes de cerrar: sceHmdGetFieldOfView -> 0x00000000" in o, o)
check("desde ahi todo es real", s.q()[0] == EH and s.fov() == NF and s.eye() == NE and ask(s) == REAL)
cycle(s, 50, 0); check("y el aviso sale una sola vez", s.out.count("TOPE:") == 1)
o = s.do("h_summary"); check("resumen: parado por tope, sin confundir los errores posteriores", "parado_por_tope=SI" in o and "ultimo_fallo=ninguno; antes_de_cerrar=sceHmdGetFieldOfView -> 0x00000000" in o and "T2i=AVANCE_PARCIAL" in o, o)
s = op(opened=False); s.d.v_err(0x81110008); cycle(s, 42, 0); o = s.out; check("guarda que fallo y con que codigo", "Ultimo fallo: sceHmdGetFieldOfView -> 0x81110008" in o and "FALLO sceHmdGetFieldOfView veces=41 ultimo=0x81110008" in s.do("h_summary"), s.out[-1500:])
s = op(); s.q(); s.fov(); s.d.i_real(EH, 1); s.d.h_call(66, H + 9, s.d.i_game(3000), 0, 0, 0, 0); s.eye(); check("un fallo anterior no se borra con un acierto", "ultimo_fallo=sceHmdGetDeviceInformationByHandle -> 0x81110003" in s.do("h_summary"), s.out[-900:])
s = new(1); secs(s, 70)
while s.d.p_state() != 4: secs(s, 1)
s.d.i_real(EH, 1)
for _ in range(42): s.d.h_call(65, 1, 0, 0, 0, 0, 0)
o = secs(s, 1); check("el plan termina antes por el tope y avisa", s.d.p_state() == 5 and "FIN por tope de reaperturas" in o and "respuesta real restaurada" in o and ask(s) == REAL, o)

s = Sim(); [s.d.h_bind(800 + i, f) for i, f in enumerate((20, 21, 22, 61))]; buf = (U * 8192)(); s.d.o_copy(buf); o = s.do("v_trk")
check("seguimiento al arrancar: nombra lo importado y no toca nada", "(localizadas=30), importadas: sceVrTrackerQueryMemory sceVrTrackerInit sceVrTrackerRegisterDevice sceVrTrackerGetResult\n" in o and s.d.o_same(buf) == 0, o)
s = Sim(); o = s.do("v_trk"); check("seguimiento sin enlazar: no se da por descartado", "no concluyente" in o, o)

s = op(); d = s.d; bad = []; go = [True]
def fl3():
    while go[0]: d.h_fakewin(10**9); time.sleep(0.0003); d.h_fakewin(0); time.sleep(0.0003)
def dr3():
    while go[0]: d.h_tick(); time.sleep(0.001)
def ow(k):
    x = 0; m = (C.c_uint32 * 6).from_address(d.i_game(3400 + 16 * k)); a = C.addressof(m)
    for _ in range(100000):
        for i in range(6): m[i] = Z
        r = d.h_call(415, H, a, 0, 0, 0, 0) & 0xffffffff
        x += (r, tuple(m)) not in (GF, NF)
    bad.append(x)
hs = [threading.Thread(target=fl3), threading.Thread(target=dr3)]; ts = [threading.Thread(target=ow, args=(k,)) for k in range(4)]
for t in hs + ts: t.start()
for t in ts: t.join()
go[0] = False; [t.join() for t in hs]; check("400000 consultas de campo de vision mientras se activa y desactiva: nunca una mezcla", sum(bad) == 0 and d.v_fov() > 0 and d.h_inside() == 0, bad)
# --- v1.20: modo VR y reproyeccion retenidos --------------------------------------
F = 13; PORT = 0x4e110200; EM = 0x80290019; VR120 = (0x20, 0xffffffff, 0x0d, 0); VR90 = (0x20, 0xffffffff, 0x23, 0); TV = (0x20, 0xffffffff, 0x03, 0); HDRTV = (0x20, 0xff09ffff, 0x03, 0)
def vm(win=30, werr=0):
    s = op(win); d = s.d; d.w_eq.restype = U; d.w_modes.restype = U; d.w_modes.argtypes = [U, U, U]; d.w_init(werr); s.q() if win else None
    d.w_game.argtypes = [U, U, C.c_void_p, C.c_int, C.c_int, C.c_int]; g = d.i_game
    def mode(m, port=PORT, p=None):
        b = (C.c_uint32 * 8).from_address(g(1200)); b[:4] = m
        return d.h_call(427, port, 0, g(1200) if p is None else p, 0, 0, 0)
    def res_(port=PORT):
        b = (C.c_uint32 * 10).from_address(g(1210)); b[:] = [Z] * 10
        return d.h_call(419, port, g(1210), 0, 0, 0, 0) & 0xffffffff, list(b)
    s.mode, s.res = mode, res_; return s
s = vm(); check("los bytes exactos de T2i: aceptado y la real no se llama", s.mode(VR120) == 0 and s.d.w_real(27) == 0 and s.d.w_port() == PORT and "VIDEO RETENIDO (la real no se llama): modo VR, contestado ACEPTADO puerto=0x4e110200 modo=0x00000020,0xffffffff,0x0000000d,0x00000000" in s.out, s.out[-500:])
r = s.res(); check("resolucion despues: 1920x1080 a 0x0d; el resto, lo real", r == (0, [1920, 1080, 1920, 1080, 0x0d, 0, 6, 7, Z, Z]), r)
o = s.do("h_tick"); check("y el registro guarda la real", "salida=0x00000000,0x00000001,0x00000002" in o and "ENTREGADO: 1920x1080 a la frecuencia VR" in o and "RETENIDA: la real no se llamo" in o, o)
check("otro puerto: resolucion real", s.res(PORT + 1)[1][:6] == [0, 1, 2, 3, 4, 5])
s = vm(); check("90 Hz: igual, con su codigo", s.mode(VR90) == 0 and s.res()[1][4] == 0x23 and s.d.w_real(27) == 0)
check("otro modo o HDR durante la ficcion: 0 sin llamar", s.mode(TV) == 0 and s.mode(HDRTV) == 0 and s.d.w_real(27) == 0 and s.d.w_port() == -1)
check("al volver al modo normal la resolucion es la real", s.res()[1][4] == 4)
s = vm(); check("modo nulo, ilegible o cortado por el final de la memoria: error y nada llega", s.mode(VR120, PORT, 0) == EM and s.mode(VR120, PORT, 0x10) == EM and s.mode(VR120, PORT, s.d.i_game(8191)) == EM and s.d.w_real(27) == 0 and s.d.w_port() == -1)
s = vm(0); check("sin fingir: modo VR rechazado; los demas van a la real", s.mode(VR120) == EM and s.mode(VR90) == EM and s.d.w_real(27) == 0 and s.mode(TV) & 0xffffffff == 0 and s.d.w_real(27) == 1)
s = vm(); s.mode(VR120); s.adv(31)
check("vencido el plazo: VR rechazado y la resolucion sigue coherente", s.mode(VR120) == EM and s.res()[1][4] == 0x0d and s.d.w_real(27) == 0)
s.do("h_remove"); check("tras los 5 minutos sigue retenido", s.d.h_is(427, F + 27) == 2 and s.mode(VR120) == EM and s.d.w_real(27) == 0)
check("la vuelta a la TV se contesta una vez y despues todo es real", s.mode(TV) == 0 and s.d.w_real(27) == 0 and s.res()[1][4] == 4 and s.mode(TV) & 0xffffffff == 0 and s.d.w_real(27) == 1)
check("y el modo VR sigue sin llegar", s.mode(VR120) == EM and s.mode(VR90) == EM and s.d.w_real(27) == 1)
s = vm(); d = s.d; s.mode(VR120); go = [True]; bad = []; m = d.i_game(1200); base = d.w_held()
th = [threading.Thread(target=fl3), threading.Thread(target=dr3)]; ts = [threading.Thread(target=lambda: bad.append(d.w_modes(PORT, m, 20000))) for _ in range(4)]
for x in th + ts: x.start()
for x in ts: x.join()
go[0] = False; [x.join() for x in th]; check("80000 peticiones VR desde 4 hilos mientras vence y empieza el plazo: ninguna llega", sum(bad) == 0 and d.w_real(27) == 0 and d.w_held() - base == 80000 and d.h_inside() == 0, bad)
check("y si insiste no inunda el disco: 40 lineas como mucho", s.out.count("VIDEO RETENIDO") == 40, s.out.count("VIDEO RETENIDO"))

# Texturas
def ts_(addr, w=64, h=32, pitch=64, df=10, nf=0, tile=0xe, typ=9, sl=0):
    a = addr >> 8 & (1 << 38) - 1
    return [a & 0xffffffff, a >> 32 | df << 20 | nf << 26, (w - 1) | (h - 1) << 14, tile << 20 | typ << 28, (pitch - 1) << 13, sl, 0, 0]
v = (U * 10)(); s.d.w_decode((C.c_uint32 * 8)(*ts_(0x1234567800, 1152, 1296, 1280, 7, 7, 0xe, 13, 5)), v)
check("descriptor de textura: todos los campos", list(v) == [0x1234567800, 1152, 1296, 1280, 7, 7, 0xe, 13, 5, 1280 * 1296 * 4], list(v))
class Gm:                                              # memoria: dos ojos de 8 KB (64x32, 4 bytes), alineados a 256
    def __init__(g, s, same=False, **k):
        g.s, d = s, s.d; b = d.i_game(0); g.L = b + 4096 * 8; g.R = b + 5120 * 8
        assert g.L & 255 == 0
        g.t = [b + 6200 * 8, b + 6210 * 8]; g.p = b + 6220 * 8; g.pose = b + 6240 * 8; g.lab = [b + (6260 + i) * 8 for i in range(3)]
        for i, a in enumerate((g.L, g.L if same else g.R)): (C.c_uint32 * 8).from_address(g.t[i])[:] = ts_(a, **k)
        q = (U * 16).from_address(g.p); q[0], q[1], q[2] = g.t[0], g.t[1], g.t[0]; q[7] = g.lab[0]
        (C.c_float * 8).from_address(g.p + 24)[:] = [.5, .5, .5, .5, .4, -.4, .6, .5]; (C.c_uint32 * 1).from_address(g.p + 64)[0] = 5000
        (C.c_float * 7).from_address(g.pose)[:] = [0, 0, 0, 0, 0, 0, 1]
    def paint(g, eye, f):
        (U * 1024).from_address((g.L, g.R)[eye])[:] = [f(i) & 0xffffffffffffffff for i in range(1024)]
    def label(g, i, v=None):
        c = U.from_address(g.lab[i])
        if v is not None: c.value = v
        return c.value
    def start(g, i=0, done=1, flip=7, pose=None):
        U.from_address(g.p + 56).value = g.lab[i]; g.label(i, done)
        return g.s.d.h_call(430, g.p, g.pose if pose is None else pose, flip, 0, 0, 0)
A = lambda i: (i + 1) * 0x9E3779B97F4A7C15; B = lambda i: (i + 5) * 0xC2B2AE3D27D4EB4F; K0 = lambda i: 0; KA = lambda i: 0xff000000ff000000
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); k = len(s.out); r = g.start(0); o = s.out[k:]
check("inicio de reproyeccion: 0 y la real no se llama", r == 0 and s.d.w_real(30) == 0)
adr = "%x" % (g.L & 0xffffffff)
check("anota direccion, tamano, formato y organizacion de los dos ojos", "OJO IZQ #1 direccion=0x" in o and adr in o and "OJO DER #1" in o and o.count("tamano=64x32 paso=64 formato=10(8_8_8_8) numero=0(unorm) organizacion=14(mosaico) tipo=9 capa=0 bytes_minimos=8192") == 2 and o.count("descriptor:") == 2, o)
check("y encuadre, latencia y pose", "uv_izq=0.5000,0.5000,0.5000,0.5000 uv_der=0.4000,-0.4000,0.6000,0.5000 latencia_us=5000 pose=0.0000,0.0000,0.0000,0.0000,0.0000,0.0000,1.0000" in o and "descriptores=DOS" in o, o)
check("con un solo fotograma: aun parcial", "ojos=AVANCE_PARCIAL" in s.do("h_summary") and s.d.w_samples() == 0)
k = len(s.out); g.start(1); o = s.out[k:]
check("al llegar el segundo se lee el primero: los dos con contenido y distintos", o.count("CON CONTENIDO lecturas=1024 no_cero=1024 distintas=1024 mapa=################") == 2 and "gpu=TERMINADA por=juego" in o and "ojos DISTINTOS, difieren 1024 de 1024" in o, o)
check("EXITO", "ojos=EXITO" in s.do("h_summary") and s.d.w_ok() == 1)
check("la etiqueta sustituida se libera; la ultima no", (g.label(0), g.label(1)) == (0, 1))
s.d.w_tick(); f0 = s.d.v_faking(); s.adv(2.1); s.d.w_tick(); check("con los dos ojos comprobados la VR sigue: no se corta", f0 == 1 and s.d.v_faking() == 1 and "OBJETIVO" not in s.out and "parado_por_tope=NO" in s.do("h_summary"))
def two(a, b, **k):
    s = vm(); g = Gm(s, **k); s.mode(VR120); g.paint(0, a); g.paint(1, b); g.start(0); x = len(s.out); g.start(1); return s, g, s.out[x:], s.do("h_summary")
s, g, o, r = two(K0, K0); check("dos imagenes en negro: UNIFORME y parcial", o.count("UNIFORME") == 2 and "no_cero=0 distintas=1 mapa=................" in o and "ojos=AVANCE_PARCIAL" in r, o)
s, g, o, r = two(KA, KA); check("negro opaco (no son ceros): tambien UNIFORME", o.count("UNIFORME") == 2 and "ojos=AVANCE_PARCIAL" in r, o)
s, g, o, r = two(A, K0); check("solo un ojo con contenido: parcial", o.count("CON CONTENIDO") == 1 and o.count("UNIFORME") == 1 and "ojos=AVANCE_PARCIAL" in r and "con_contenido_izq=1 con_contenido_der=0" in r, r)
s, g, o, r = two(A, A); check("dos ojos iguales: exito por contenido, y se dice que son iguales", "ojos IGUALES, difieren 0" in o and "ojos=EXITO" in r and "ojos_distintos=0" in r, o)
def both(uv, f, w=32, h=256, tile=0xe, sl=(0, 0)):          # una textura para los dos, de 16 KB
    s = vm(); g = Gm(s, same=True, w=w, h=h, pitch=w, df=2, tile=tile); s.mode(VR120); (C.c_float * 8).from_address(g.p + 24)[:] = uv
    for i in (0, 1): (C.c_uint32 * 8).from_address(g.t[i])[5] = sl[i]
    (U * 2048).from_address(g.L)[:] = [f(i) & 0xffffffffffffffff for i in range(2048)]; g.start(0); x = len(s.out); g.start(1); return s.out[x:], s.do("h_summary")
LADO, PILA, UNA = [.5, 1, 0, 0, .5, 1, .5, 0], [1, .5, 0, 0, 1, .5, 0, .5], [1, 1, 0, 0] * 2
o, r = both(LADO, A); check("textura compartida lado a lado, contenido en todas las columnas: exito", "contenido en todas las columnas" in o and "ojos=EXITO" in r and "misma_textura=1" in r and "como=una al lado de otra" in r, o + r)
for hh in (64, 128, 256):                                  # mosaico: celdas de hh filas, la mitad izquierda en la primera mitad de cada banda
    band = 32 * hh * 2 // 8
    o, r = both(LADO, lambda i: A(i) if i % band < band // 2 else 0); check("mosaico de %d filas con un solo ojo pintado: no es exito" % hh, "no se puede asegurar" in o and "ojos=AVANCE_PARCIAL" in r and "con_contenido_der=0" in r, o)
o, r = both(LADO, lambda i: A(i) if i % 8 < 4 else 0, tile=8); check("lineal con un solo ojo pintado: no es exito", "ojos=AVANCE_PARCIAL" in r, o)
o, r = both(LADO, A, tile=8); check("lineal con los dos pintados: exito", "las dos con contenido" in o and "ojos=EXITO" in r, o)
o, r = both(PILA, A); check("una zona sobre la otra: exito", "zonas una sobre otra" in o and "ojos=EXITO" in r, o)
o, r = both(PILA, lambda i: A(i) if i < 1000 else 0); check("una sobre otra con un solo ojo pintado: no es exito", "ojos=AVANCE_PARCIAL" in r, o)
o, r = both(UNA, A); check("los dos ven la misma zona: exito, y se dice", "los dos ven la misma zona" in o and "ojos=EXITO" in r, o)
o, r = both(LADO, A, sl=(0, 1)); check("capas distintas: no se asegura", "ojos=AVANCE_PARCIAL" in r, o)
o, r = both([9.] * 8, A); check("sin encuadre valido: no se asegura", "ojos=AVANCE_PARCIAL" in r, o)
s, g, o, r = two(lambda i: A(i) if i < 64 else 0, lambda i: B(i) if 512 <= i < 576 else 0); check("el mapa dice donde hay imagen", "mapa=#..............." in o and "mapa=........#......." in o and "ojos=EXITO" in r, o)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0, 0); g.start(1, 0); check("si la GPU no ha terminado no cuenta como comprobado", "gpu=SIN_CONFIRMAR" in s.out and "ojos=AVANCE_PARCIAL" in s.do("h_summary"))
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0); s.d.w_tick(); n0 = s.d.w_samples(); s.adv(.6); s.d.w_tick()
check("si solo entrega un fotograma, lo lee en el acto el hilo de observacion", n0 == 1 and "por=observador" in s.out and "ojos=EXITO" in s.do("h_summary"))
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.start(0); s.d.h_prot(2, 0); g.start(1); check("memoria ilegible: no se lee y se dice", s.out.count("ILEGIBLE, no se ha leido nada") == 2 and "ojos=AVANCE_PARCIAL" in s.do("h_summary"), s.out[-900:])
for kw, nm in ((dict(w=1, h=1, pitch=1), "1x1"), (dict(w=16384, h=16384, pitch=16384, df=14), "gigante")):
    s = vm(); g = Gm(s, **kw); g.start(0); g.start(1); check("textura %s: no se lee" % nm, s.out.count("SIN LEER: tamano no valido") == 2)
s = vm(); g = Gm(s, w=1024, h=1024, pitch=1024); g.start(0); g.start(1); check("textura que se sale de la memoria asignada: no se lee nada", s.out.count("ILEGIBLE") == 2)
s = vm(); g = Gm(s); q = (U * 16).from_address(g.p); H8 = 0x81110008; rr = [s.d.h_call(430, 0, g.pose, 0, 0, 0, 0), s.d.h_call(430, 0x10, g.pose, 0, 0, 0, 0), s.d.h_call(430, g.p, 0, 0, 0, 0, 0)]
for j in (0, 1, 7): keep = q[j]; q[j] = 0; rr.append(s.d.h_call(430, g.p, g.pose, 0, 0, 0, 0)); q[j] = 0x13; rr.append(s.d.h_call(430, g.p, g.pose, 0, 0, 0, 0)); q[j] = keep
check("parametros nulos, ilegibles o desalineados: error propio, sin leer y sin real", rr == [H8] * 9 and s.d.w_real(30) == 0 and s.d.w_lock() == 0, rr)
s = vm(); g = Gm(s); q = (U * 16).from_address(g.p); q[4] = g.lab[2]; g.label(2, 1); g.paint(0, A); r = [s.d.h_call(441, g.p, 9, 0, 0, 0, 0) for _ in range(2)]
check("imagen plana (Start2dVr): retenida, leida y parcial", r == [0, 0] and s.d.w_real(41) == 0 and "imagen=2D CON CONTENIDO" in s.out and "Start2dVr #1" in s.out and "ojos=NO_VALIDA" in s.do("h_summary"))
s.mode(VR120); check("con el modo VR pedido, parcial", "ojos=AVANCE_PARCIAL" in s.do("h_summary"))
s = vm(); s.mode(VR120); check("modo pedido y nada mas: sin avance", "ojos=SIN_AVANCE" in s.do("h_summary"))
s = vm(); check("si no pide el modo: no valida", "ojos=NO_VALIDA" in s.do("h_summary"))
s = vm(0); check("sin fingir: sin veredicto", "ojos=SIN_FINGIR" in s.do("h_summary"))
buf1 = (U * 8192)(); s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0); s.d.o_copy(buf1); g.start(1)
buf2 = (U * 8192)(); s.d.o_copy(buf2); ch = [i for i in range(8192) if buf1[i] != buf2[i]]; check("en la memoria del juego solo cambia la etiqueta liberada", set(ch) <= {6260, 6261, 6227}, ch)

# Etiquetas: un juego que espera a que se libere la siguiente
for late in (0, 1):
    for nl in (2, 3):
        s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0); lb = (U * 3)(*g.lab); r = s.d.w_game(g.p, g.pose, lb, nl, 900, late)
        check("900 fotogramas con %d etiquetas (%s): el juego no se queda sin bufer" % (nl, "GPU tardia" if late else "GPU a tiempo"), r == 900 and s.d.w_real(30) == 0 and s.d.w_samples() <= 200 and s.d.w_lock() == 0 and s.d.w_nosync() == 0, r)
check("las lineas no inundan el disco", s.out.count("REPROYECCION RETENIDA") == 6 and s.out.count("VIVO") <= 20, s.out.count("VIVO"))
check("el pulso por segundo dice donde esta", "VIVO (por segundo) fase=OBSERVANDO etapa=FRENTE reproyeccion=" in s.out and " SubmitFlip=0 " in s.out)

# Salida
EQ = 0x1cb0000004e; ev = lambda s: s.d.h_call(434, EQ, 1, 0, 0, 0, 0)
def ticks(s, sec):
    for _ in range(int(sec * 100)): s.adv(.01); s.d.w_tick()
# Aviso durante la ficcion (v1.21)
s = vm(); d = s.d; d.w_vb(1); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0); ev(s); g.start(0); ticks(s, 1.9)
check("los primeros 2 s sin fotogramas solo se observa", d.w_wakes() == 0 and "PRIMER AVISO" not in s.out and "fase=OBSERVANDO" in s.out)
ticks(s, .2); check("a los 2 s, con los ojos en negro, primer aviso y su marca", d.w_wakes() >= 1 and d.w_eq() == EQ and d.w_id() == 1 and s.out.count("MARCA ======== PRIMER AVISO") == 1 and "antes, sin intervenir: fotogramas=1 muestras=1 parado_ms=20" in s.out and "ritmo=TV" in s.out and "AVISO 1 -> 0x00000000" in s.out, s.out[-900:])
n0 = d.w_wakes()
for _ in range(1000): s.adv(.001); d.w_tick()
dn = d.w_wakes() - n0; check("al ritmo real de la TV: 60 por segundo, uno por imagen", 58 <= dn <= 61, dn)
k = len(s.out); g.paint(0, A); g.paint(1, B); g.start(1); ticks(s, .3); g.start(0); o = s.out[k:]
check("lo que llega despues queda marcado, y el fotograma se vuelve a detallar", "REPROYECCION RETENIDA" in o and "fase=TRAS_AVISO" in o and "fase=OBSERVANDO" not in o, o)
n1 = d.w_wakes(); ticks(s, 1); r = s.do("h_summary"); n2 = d.w_wakes() - n1
check("comprobados los dos ojos se siguen enviando: el juego los necesita y la VR continua", 55 <= n2 <= 62 and "ojos=EXITO" in r and "contenido_comprobado_en=TRAS_AVISO" in r, r)
check("el resumen separa antes y despues", "aviso_durante_la_ficcion=SI" in r and "ritmo=TV fotogramas_antes=1 fotogramas_despues=2 muestras_antes=1" in r and "llamadas tras el primer aviso:" in r and "sceHmdReprojectionStart=2" in r, r)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); ev(s); g.start(0); ticks(s, 1); g.start(1); ticks(s, 1.5); g.start(0); ticks(s, 1.5); r = s.do("h_summary")
check("si el contenido se comprueba antes, no hay aviso ni marca", s.d.w_wakes() == 0 and "PRIMER AVISO" not in s.out and "aviso_durante_la_ficcion=NO" in r and "contenido_comprobado_en=OBSERVANDO" in r, r)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0); ev(s)
for i in range(60): g.start(i % 2); ticks(s, .1)
check("juego que entrega sin parar, aunque en negro: no se interviene", s.d.w_wakes() == 0)
check("con imagenes negras sigue muestreando", s.d.w_samples() >= 20 and s.d.w_ok() == 0, s.d.w_samples())
g.paint(0, KA); g.paint(1, KA); g.start(0); ticks(s, .3); g.start(1); ticks(s, .3); g.paint(0, A); g.paint(1, B); g.start(0); ticks(s, .3); g.start(1)
check("y si al final aparece contenido, lo encuentra", s.d.w_ok() == 1 and "ojos=EXITO" in s.do("h_summary"))
s = vm(); s.mode(VR120); ev(s); ticks(s, 1.9); n0 = s.d.w_wakes(); ticks(s, .3); check("registra el aviso y no entrega nada: a los 2 s se le avisa", n0 == 0 and s.d.w_wakes() > 5 and "fotogramas=0 muestras=0" in s.out)
n0 = s.d.w_wakes()
for _ in range(1000): s.adv(.001); s.d.w_tick()
check("sin cuenta de la TV usa un reloj de 59,94 y lo dice", 57 <= s.d.w_wakes() - n0 <= 61 and "ritmo=RELOJ" in s.out, s.d.w_wakes() - n0)
s = vm(); g = Gm(s); s.mode(VR120); g.start(0); ticks(s, 6); check("si no registro ningun aviso, no se envia", s.d.w_wakes() == 0)
s = vm(werr=1); s.mode(VR120); ev(s); ticks(s, 8); check("aviso con error: uno, anotado, y ninguno mas", s.d.w_wakes() == 1 and "ERROR: no se envian mas" in s.out)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0); ev(s); g.start(0); g.label(0, 0); lb = (U * 3)(*g.lab); ticks(s, 3); n0 = s.d.w_wakes(); r = s.d.w_game(g.p, g.pose, lb, 2, 600, 1)
check("un juego despertado sigue recibiendo un aviso por imagen", r == 600 and 550 <= s.d.w_wakes() - n0 <= 620 and s.out.count("REPROYECCION RETENIDA") == 4 + 2, (r, s.d.w_wakes() - n0, s.out.count("REPROYECCION RETENIDA")))

# Zona de cada ojo
def zone(uv, same=True, slices=(0, 0), w=64, h=32):
    s = vm(); g = Gm(s, same=same); (C.c_float * 8).from_address(g.p + 24)[:] = uv
    for i in (0, 1): c = (C.c_uint32 * 8).from_address(g.t[i]); c[5] = slices[i]
    g.start(0); return [l for l in s.out.splitlines() if "ZONAS" in l][0]
o, n_, v_ = 1.20743, 1.181346, 1.262872; sx = .5 / (o + n_); sy = 1 / (2 * v_)
r = zone([sx, sy, sx * o, .5, sx, sy, .5 + sx * n_, .5]); check("textura compartida lado a lado: zona de cada ojo", "textura=COMPARTIDA capas=MISMA IZQ x=0..32 y=0..32 DER x=32..64 y=0..32 zonas=SEPARADAS lectura=tangentes" in r, r)
r = zone([sx, -sy, sx * o, .5, sx, -sy, .5 + sx * n_, .5]); check("con el eje vertical invertido, igual", "IZQ x=0..32 y=0..32 DER x=32..64 y=0..32" in r, r)
r = zone([.5, .5, 0, 0, .5, .5, .5, .5]); check("si el encuadre viene como escala directa, lo dice", "IZQ x=0..32 y=0..16 DER x=32..64 y=16..32 zonas=SEPARADAS lectura=escala_directa" in r, r)
r = zone([2 * sx, sy, 2 * sx * o, .5, 2 * sx, sy, 2 * sx * n_, .5], slices=(0, 1)); check("misma direccion en capas distintas", "capas=DISTINTAS IZQ x=0..64" in r and "zonas=SOLAPADAS" in r, r)
r = zone([9, 9, 9, 9, 9, 9, 9, 9]); r2 = zone([float("nan")] * 8); check("encuadre imposible o no numerico: no se inventa", "NO_INDICADAS" in r and "NO_INDICADAS" in r2, r2)
r = zone([2 * sx, sy, 2 * sx * o, .5, 2 * sx, sy, 2 * sx * n_, .5], same=False); check("una textura por ojo", "textura=UNA_POR_OJO IZQ x=0..64 y=0..32 DER x=0..64 y=0..32" in r, r)

# Salida: con los ojos ya comprobados no hubo avisos antes
def done():
    s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); ev(s); g.start(0); ticks(s, .1); g.start(1); return s, g
s, g = done(); ticks(s, 1.5); check("logrado: durante la ficcion no se envia nada", s.d.w_wakes() == 0)
s.d.h_fakewin(0); ticks(s, .7); check("recien terminada la ficcion, tampoco si acaba de entregar", s.d.v_faking() == 0 and s.d.w_wakes() < 25)
ticks(s, 2.5); n1 = s.d.w_wakes(); check("juego parado 2 s: avisos de desbloqueo a su cola y con su numero", n1 > 20 and s.d.w_eq() == EQ and s.d.w_id() == 1 and "SALIDA: 2 s sin fotogramas" in s.out)
g.start(0); ticks(s, 1); check("si vuelve a entregar fotogramas, se callan", s.d.w_wakes() == n1)
s.d.o_val(0); fz = s.d.w_real(32); s.d.h_call(432, 0, 0, 0, 0, 0, 0); ticks(s, 5); check("al finalizar la reproyeccion acaban para siempre", s.d.w_wakes() == n1 and s.d.w_real(32) == fz + 1)
check("y libera todas las etiquetas", g.label(0) == 0)
check("despues vuelve a la TV y queda fuera de VR", s.mode(TV) == 0 and s.d.w_port() == -1 and "sigue_en_vr=NO" in s.do("h_summary"))
s, g = done(); s.d.h_fakewin(0); ticks(s, 30); check("en la salida, nunca mas de 600 avisos", s.d.w_wakes() == 600, s.d.w_wakes())
s = vm(); s.mode(VR120); ev(s); s.d.h_call(436, 0, 0, 0, 0, 0, 0); ticks(s, 36); check("si el juego quito el aviso, no se envia", s.d.w_wakes() == 0)
s = vm(); g = Gm(s); s.mode(VR120); g.start(0); ticks(s, 31); s.do("h_remove"); lb = (U * 3)(*g.lab); g.label(0, 0); r = s.d.w_game(g.p, g.pose, lb, 2, 300, 0); check("tras los 5 minutos la reproyeccion sigue retenida y el juego avanza", r == 300 and s.d.w_real(30) == 0, r)
s = vm(); s.mode(VR120); n1 = s.d.w_real(1); [s.d.h_call(401, 0xff, 0, 0, 0, 0, 0) for _ in range(5001)]; s.d.w_tick(); check("tope de camara: mas de 5000 aperturas, y ninguna llego a la real", s.d.w_real(1) == n1); check("y se deja de fingir", s.d.v_faking() == 0 and "TOPE: demasiadas aperturas de camara" in s.out)
s = vm(); s.mode(VR120); g = Gm(s); g.paint(0, A); g.paint(1, B); d = s.d; bad = []; go = [True]
def wt2():
    while go[0]: d.w_tick(); time.sleep(0.0002)
def gm(k):
    pr = d.i_game(6300 + 40 * k); C.memmove(pr, g.p, 128); lab = d.i_game(6480 + k); U.from_address(pr + 56).value = lab; x = 0
    for i in range(5000): U.from_address(lab).value = 1; x += d.h_call(430, pr, g.pose, i, 0, 0, 0) != 0
    bad.append(x)
tw = threading.Thread(target=wt2); tw.start(); ts = [threading.Thread(target=gm, args=(k,)) for k in range(4)]
for t in ts: t.start()
for t in ts: t.join()
go[0] = False; tw.join(); check("20000 entregas desde 4 hilos con el observador: sin errores ni cerrojo colgado", sum(bad) == 0 and d.w_real(30) == 0 and d.w_lock() == 0 and d.h_inside() == 0, bad)

# --- v1.22: camara fingida, cabeza fija y cambios de textura ---------------------
G42 = 440 + 2
def cv(win=60, no=0):
    s = vm(win); d = s.d; d.c_gpu(no); d.c_img.restype = U; d.c_cycle.restype = U; d.c_cycle.argtypes = [U] * 4; s.g = d.i_game
    s.k = lambda i, *a: d.h_call(400 + i, *(list(a) + [0] * (6 - len(a)))) & 0xffffffff
    s.cfg = lambda typ=5, size=104: ((C.c_uint32 * 26).from_address(s.g(7000)).__setitem__(slice(0, 26), [size, typ] + [0] * 24), s.g(7000))[1]
    s.st = ((C.c_uint32 * 6).from_address(s.g(7020)).__setitem__(slice(0, 6), [24, 1, 1, 0, 0, 0]), s.g(7020))[1]
    def fr(size=584, mode=0x10):
        b = (C.c_uint32 * 150).from_address(s.g(7100)); b[:] = [Z] * 150; b[0], b[1] = size, mode; return s.k(42, 0x100, s.g(7100)), list(b)
    s.fr = fr; return s
CAMF = (0, 1, 2, 5, 6, 42, 43, 44)
s = cv(); k = s.k; d = s.d; s0 = [d.w_real(i) for i in CAMF]
check("orden normal: hay camara, abrir 0x100, configurar, sincronizar, iniciar", [k(0, 0), k(1, 0xff), k(43, 0x100, s.cfg()), k(44, 0x100, s.g(7000)), k(5, 0x100, s.st)] == [1, 0x100, 0, 0, 0])
r, b = s.fr(); im = d.c_img()
check("imagen: contestada, dos ojos de 1280x800 y estado correcto", r == 0 and b[4:6] == [1280, 800] and b[20:22] == [1280, 800] and b[58:60] == [1, 1] and b[50] == b[54] == 2048000, b)
check("los punteros son de nuestra memoria a cero, en las dos listas", all(b[j] | b[j + 1] << 32 == im for j in (34, 42, 130, 138)) and C.string_at(im, 2048000) == bytes(2048000))
check("formatos segun el tipo 5: 0 y 1 en cada ojo; niveles reducidos", b[61] == 0 and b[65] == 1 and b[51] == 640 * 400 * 2 and b[8:10] == [640, 400], b)
check("no se escribe fuera de lo que pide", b[146:] == [Z] * 4)
r, b2 = s.fr(520); check("estructura antigua (520 bytes): sin la lista nueva", r == 0 and b2[130:] == [Z] * 20 and b2[58] == 1, b2[125:])
check("tamano absurdo, nulo o ilegible: error de parametro", [s.fr(16)[0], s.fr(4000)[0], k(42, 0x100, 0), k(42, 0x100, 0x10), k(43, 0x100, 0), k(5, 0x100, 0), k(44, 0x100, 0), k(43, 0x100, s.cfg(9))] == [0x802e0000] * 8)
n0 = s.fr()[1][70]; t0 = d.d_now(); r, b = s.fr(584, 1); dt = d.d_now() - t0; check("modo de espera: siguiente imagen, a 60 por segundo como mucho", r == 0 and b[70] > n0 and dt <= 16800, (n0, b[70], dt))
fs = [s.fr(584, 0)[1][70] for _ in range(60)]; check("60 imagenes seguidas: numeradas sin repetir", fs == sorted(set(fs)), fs)
check("cerrar: 0; pedir imagen despues: no abierta", k(2, 0x100) == 0 and s.fr()[0] == 0x802e0004 and d.c_refs() == 0)
check("en todo eso la real no recibio ninguna llamada", [d.w_real(i) for i in CAMF] == s0)
check("y el registro lo cuenta", "CAMARA FINGIDA pide configurar: tamano_estructura=104 tipo=0x00000005 formatos_izq=0,0,0,0 formatos_der=1,0,0,0 por_segundo=60" in s.out and "pide iniciar: tamano_estructura=24" in s.out and "pide imagen: tamano_estructura=584 modo=0x00000010 -> fotograma vacio (ceros) 1" in s.out and "imagenes=" in s.do("h_summary"), s.out[-3000:])
s = cv(); k = s.k; check("pedir imagen sin iniciar: no iniciada", k(1, 0xff) == 0x100 and s.fr()[0] == 0x802e0006 and k(5, 0x100, s.st) == 0 and s.fr()[0] == 0 and k(6, 0x100) == 0 and s.fr()[0] == 0x802e0006)
check("usar un numero que no es el nuestro: parametro", k(43, 7, s.cfg()) == 0x802e0000 and s.d.w_real(43) == 0)
s = cv(no=1); k = s.k; k(1, 0xff); k(43, 0x100, s.cfg()); check("sin memoria para la GPU: sin imagen y ocupada, nunca un puntero", k(5, 0x100, s.st) == 0 and [s.fr()[0], s.fr()[1][58:60], s.fr()[1][34:50]] == [0x802e000c, [0xffffffff] * 2, [Z] * 16] and "SIN IMAGEN" in s.out)
[k(5, 0x100, s.st) for _ in range(9)]; check("la memoria se pide una sola vez", s.d.c_gpun() == 1)
s = cv(); k = s.k; k(1, 0xff); k(43, 0x100, s.cfg()); k(5, 0x100, s.st); s.adv(61); t0 = s.d.d_now(); r = s.fr()[0]
check("vencido el plazo: nuestro numero da desconectada, con pausa, sin llegar a la real", r == 0x802e0010 and s.d.d_now() - t0 > 16000 and k(43, 0x100, s.cfg()) == 0x802e0010 and s.d.w_real(42) == s.d.w_real(43) == 0)
s.do("h_remove"); check("tras los 5 minutos el juego aun puede cerrarla", s.d.h_is(402, 15) == 2 and k(2, 0x100) == 0 and s.d.w_real(2) == 0 and s.d.c_refs() == 0)
s.d.o_val(3); r = k(1, 0xff); check("y despues la camara vuelve a ser la real", r == 3 and s.d.w_real(1) == 1 and k(2, 3) == 3 and s.d.w_real(2) == 1)
s = cv(0); s.d.o_val(5); k = s.k; k(1, 0xff); s.d.h_fakewin(60 * 10**6); check("una camara real abierta antes de fingir se cierra en la real", k(2, 5) == 5 and s.d.w_real(2) == 1)
s = cv(); k = s.k; a = [d_ for d_ in (46, 50, 51)]; r0 = [s.d.w_real(i) for i in a]; [k(i, s.g(7000)) for i in a]; r1 = [s.d.w_real(i) for i in a]
k(1, 0xff); v = [k(i, s.g(7000)) for i in a]; s.adv(61); k(2, 0x100); v += [k(i, s.g(7000)) for i in a]
check("con la camara fingida, el trabajo de seguimiento no llega a la GPU ni despues", [y - x for x, y in zip(r0, r1)] == [1] * 3 and v == [0] * 6 and [s.d.w_real(i) for i in a] == r1, (r0, r1, v))
check("ganchos imprescindibles: los de camara que enlaza el juego, no Stop ni los del seguimiento", [i for i in range(64) if s.d.c_need(i)] == [1, 2, 5, 19, 27, 30, 31, 32, 34, 36, 41, 42, 43, 44])
s = cv(); d = s.d; bad = []; go = [True]
def wt3():
    while go[0]: d.w_tick(); time.sleep(0.0002)
cf = s.cfg(); st = s.st; tw = threading.Thread(target=wt3); tw.start(); ts = [threading.Thread(target=lambda j=j: bad.append(d.c_cycle(cf, st, s.g(7200 + 100 * j), 300))) for j in range(4)]
for x in ts: x.start()
for x in ts: x.join()
go[0] = False; tw.join(); check("1200 ciclos completos de camara desde 4 hilos: nada raro y todo cerrado", sum(bad) == 0 and d.c_refs() == 0 and all(d.w_real(i) == 0 for i in (1, 2, 5, 42, 43)) and d.h_inside() == 0, bad)

# Cabeza
ND = 0x81260803
def head(s, h=H, p=None, out=None, at=0):
    q = (C.c_uint32 * 14).from_address(s.g(7300)); q[:] = [56, h, 0, 0, at & 0xffffffff, at >> 32, 0, 0, 0, 77, 0, 0, 0, 0]; b = (C.c_uint32 * 384).from_address(s.g(7400)); b[:] = [Z] * 384
    return s.k(48, s.g(7300) if p is None else p, s.g(7400) if out is None else out), list(b)
def fl(w): return C.c_float.from_buffer(C.c_uint32(w)).value
def trk(s): s.d.o_val(0); s.d.v_trkerr(ND)
s = cv(); trk(s); s.mode(VR120); r, b = head(s)
check("cabeza desde el principio: conectada, siguiendo, calidad completa", r == 0 and b[0] == H and b[1] == 1 and b[13:16] == [1, 9, 9] and b[112] == 77, b[:20])
check("quieta y mirando al frente, ojos a 31,5 mm", b[16:28] == [0] * 12 and fl(b[31]) == 1 and [round(fl(x), 4) for x in b[32:40]] == [0, 0, 1.5, 0, 0, 0, 0, 1] and round(fl(b[48]), 4) == -.0315 and round(fl(b[64]), 4) == .0315 and fl(b[80]) == 0 and fl(b[82]) == 1.5)
check("escribe exactamente 1520 bytes", b[380:] == [Z] * 4 and Z not in b[:380])
check("sensores: 0", s.k(59, s.g(7000)) == 0)
check("otro identificador (un mando) o destino no valido: error real", head(s, H + 1)[0] == ND and head(s, p=0)[0] == ND and head(s, out=0x10)[0] == ND and head(s, out=s.g(8100))[0] == ND)
s.do("h_tick"); check("el registro lo cuenta", "ENTREGADO: 0, cabeza simulada (fingido)" in s.out and "CABEZA entregada: tamano=56" in s.out and "etapa=FRENTE" in s.out)
s.d.v_trkerr(0); s.d.o_val(9); r, b = head(s); check("si la real contesta otra cosa no se toca", r == 9 and b == [Z] * 384); trk(s)
s.adv(61); check("vencido el plazo vuelve el error real", head(s)[0] == ND)
def run(s, g, sec, fps=10):
    for i in range(int(sec * fps)): g.start(i % 2); ticks(s, 1 / fps)

# Texturas
s = cv(); g = Gm(s, w=1, h=1, pitch=1); s.mode(VR120); g.paint(0, A); g.paint(1, B); run(s, g, 1); k = len(s.out)
for i, a in enumerate((g.L, g.R)): (C.c_uint32 * 8).from_address(g.t[i])[:] = ts_(a)
g.start(0); n0 = s.d.w_samples(); s.d.w_tick(); o = s.out[k:]
check("al dejar de ser 1x1: se anota y se muestrea en el acto, sin esperar otro fotograma", o.count("TEXTURA ojo=") == 2 and "tamano=64x32 formato=10(8_8_8_8)" in o and "| antes=1x1 formato=10" in o and "TAMANO REAL en los dos ojos desde el fotograma 11" in o and s.d.w_samples() == n0 + 1 and "por=observador" in o, o)
check("y con contenido en los dos es exito", "ojos=EXITO" in s.do("h_summary") and "contenido_en_etapa=FRENTE" in s.do("h_summary") and "tamano_real=1 pequenas=10" in s.do("h_summary"))
s = cv(); g = Gm(s, w=31, h=31, pitch=31, df=14); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0); g.start(1); check("con contenido pero demasiado pequena: no es exito", "CON CONTENIDO" in s.out and "ojos=AVANCE_PARCIAL" in s.do("h_summary"))
s = cv(); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0)
for i in range(300):
    for e in (0, 1): (C.c_uint32 * 8).from_address(g.t[e])[:] = ts_((g.L, g.R)[e ^ (i & 1)])
    g.start(i % 2)
check("alternar dos buferes no llena el registro: 2 lineas por ojo", s.out.count("TEXTURA ojo=") == 4 and "cambios_de_textura=600" in s.do("h_summary"), s.out.count("TEXTURA ojo="))
for i in range(600):
    for e in (0, 1): (C.c_uint32 * 8).from_address(g.t[e])[:] = ts_(g.L, 32 + i % 60, 32)
    g.start(i % 2)
check("y nunca mas de 200 lineas", s.out.count("TEXTURA ojo=") == 200, s.out.count("TEXTURA ojo="))

# --- v1.24 (T2m): tiempos, tramos, registro minimo, coste y GPU ---------------------------
TRAP = C.CFUNCTYPE(None); import math, struct
# Otro hilo entrega un fotograma justo despues de que el de observacion haya leido la hora (lo que paso en T2k).
def between(s, f, n=1): s.keep = TRAP(f); s.d.e_trap(s.keep, n)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, K0); g.paint(1, K0); ev(s)
for i in range(300): between(s, lambda i=i: g.start(i % 2)); s.d.w_tick(); s.adv(.0166)
check("CARRERA 1: fotogramas que llegan tras leer la hora: el juego no esta parado, ningun aviso", s.d.w_wakes() == 0 and "PRIMER AVISO" not in s.out, s.out[-600:])
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0); s.d.w_tick(); s.d.w_tick()
check("CARRERA 2: contenido comprobado dentro de la misma vuelta: no se corta", s.d.w_ok() == 1 and s.d.v_faking() == 1 and "OBJETIVO" not in s.out)
s = vm(); g = Gm(s); s.mode(VR120); g.paint(0, A); g.paint(1, B); g.start(0)
for i in range(100): between(s, lambda i=i: g.start(i % 2)); s.d.w_tick(); s.adv(.0166)
check("CARRERA 3: y con fotogramas cruzados, tampoco", s.d.w_ok() == 1 and s.d.v_faking() == 1 and s.d.w_wakes() == 0)
s.d.e_since.restype = U; s.d.e_since.argtypes = [U, U]; check("una hora posterior cuenta como 0, no como 584 000 anos", [s.d.e_since(5, 9), s.d.e_since(9, 5), s.d.e_since(5, 5)] == [0, 4, 0])

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(sys.argv[0] if "test_hooks" in sys.argv[0] else "test_hooks.py")), "..", "..", "scripts"))
import analiza_t2m as AN
GN = 91; DUR = 51.5
def proto(d):
    for n in ("e_file", "e_real0", "m_start", "m_stat", "m_stress"): getattr(d, n).restype = U
    d.m_start.argtypes = [C.c_int]; d.m_where.argtypes = [U]; d.m_stat.argtypes = [C.c_int, C.c_int]; d.m_stress.argtypes = [C.c_int, U, U]; d.e_yaw.argtypes = [U, C.c_void_p]; d.m_emit.argtypes = [C.c_char_p, U]
s = new(1); d = s.d; proto(d); pl = [d.m_plan(k) for k in range(8)]
check("8 tramos: cada combinacion dos veces y con la misma suma de puestos", all([sum(k + 1 for k in range(8) if pl[k] == c), pl.count(c)] == [9, 2] for c in range(4)), pl)
check("orden: el registro y la cabeza alternan; la suma de puestos de cada factor tambien es igual", pl == pl[::-1] and sum(k for k in range(8) if pl[k] & 1) == sum(k for k in range(8) if not pl[k] & 1) == 14 and sum(a != b for a, b in zip(pl, pl[1:])) == 6)
check("tiempos: empieza a los 4 s y acaba a los 51,5", d.m_start(0) == 4000000 and d.m_start(8) == 51500000 and [d.m_where(x) for x in (0, 3999999, 4000000, 7999999, 8000000, 10499999, 10500000, 51499999, 51500000)] == [8, 8, 0, 0, 9, 9, 1, 7, 10], [d.m_start(k) for k in range(9)])
GX = [d.m_mix(k) for k in range(17)]; check("envio con 10 argumentos y decimales: todo llega intacto, en los 17 ganchos", GX == [1] * 17, GX)
s = new(1); d = s.d; proto(d); [d.h_bind(500 + k, GN + k) for k in range(17)]; s.do("m_gnm", 4); s.do("h_tick")
check("los 17 punteros de envio quedan interceptados", all(d.h_is(500 + k, GN + k) == 2 for k in range(17)))
bad = []; th = [threading.Thread(target=lambda k=k: bad.append(d.m_stress(500, 20000, k * 10**9))) for k in range(6)]; [x.start() for x in th]; [x.join() for x in th]
check("2 millones de envios desde 6 hilos: todas las respuestas correctas y todos contados", sum(bad) == 0 and all(d.h_calls(GN + k) == 120000 for k in range(17)), bad)
s.do("h_remove"); check("y se retiran", all(d.h_is(500 + k, GN + k) == 1 for k in range(17)))
s = new(1); d = s.d; proto(d); d.h_missing(GN + 12); [s.do("m_gnm", 4) for _ in range(7)]; check("si la consola no tiene la copia por DMA, se dice y el resto sigue", "sceGnmSdmaOpen: ERROR" in s.out and "sceGnmDingDong: localizada" in s.out)
check("ninguno es imprescindible para fingir", not any(d.m_need(k) for k in range(17)))

class Game:                                            # dos buferes por ojo; la GPU tarda gpu(turned) ms; se entrega al terminar y se espera al refresco
    def __init__(g, win=90, w=32, h=32, mem=1, big=True, front=12.0, turned=8.0, full=0.0, warm=0.0, gnm=True, early=False, step=.5):
        g.s = s = cv(win); d = g.d = s.d; proto(d); trk(s)
        if mem: d.e_mem(0)
        s.mode(VR120); g.m = Gm(s, w=w, h=h, pitch=w); b = d.i_game(0); g.b = [[b + (4096 + 512 * (2 * i + e)) * 8 for e in (0, 1)] for i in (0, 1)]
        g.lab = g.m.lab[:2]; g.f = 0; g.big = big; g.wh = (w, h); g.c = (front, turned, full, warm); g.early = early; g.step = step; g.sub = 0; g.yaws = []; g.stall = 0; g.obs = True; g.q0 = (0, 0); g.dirty = 0; g.nt = 0; ev(s)
        for l in g.lab: U.from_address(l).value = 0
        if gnm: [d.h_bind(500 + k, GN + k) for k in range(17)]; s.do("m_gnm", 4); s.do("h_tick")
        # lista de ordenes simulada: relleno, EOP que escribe la etiqueta y otra con el reloj de la GPU
        g.dcb = b + 6400 * 8; g.arr = b + 6900 * 8; g.siz = b + 6910 * 8; (C.c_uint32 * 400).from_address(g.dcb)[:] = [0x80000000 | k for k in range(400)]
        U.from_address(g.arr).value = g.dcb; C.c_uint32.from_address(g.siz).value = 1600
    def now(g): return g.d.d_now()
    def wait(g, ms):
        end = g.now() + int(ms * 1000)
        while g.now() < end:
            g.s.adv(g.step / 1000); g.d.m_poll()
            q = g.d.m_quiet(); n = len(g.s.out)
            if q and g.q0[0] and n != g.q0[1]: g.dirty += 1
            g.q0 = (q, n)
            if g.obs and g.now() >= g.nt: g.d.w_tick(); g.d.h_tick(); g.nt = g.now() + (50000 if g.d.m_quiet() else 5000)
    def frame(g):
        d = g.d; i = g.f & 1; L = g.lab[i]; t0 = g.now(); v = (t0 - d.e_real0()) / 1e6 if d.e_real0() else 0
        while U.from_address(L).value:
            g.wait(1); g.stall += 1
            if g.stall > 3000: raise SystemExit("juego colgado")
        r, o = head(g.s); y = 2 * math.degrees(math.asin(fl(o[37]))) if r == 0 else 0; g.yaws.append((v, y)); u = -y / 20
        gpu = g.c[0] * (1 - u) + g.c[1] * u + (0 if d.m_quiet() else g.c[2]) + g.c[3] * max(0, 1 - v / 15)
        q = (C.c_uint32 * 400).from_address(g.dcb); q[300:306] = [0xC0044700, 0x504, L & 0xffffffff, (L >> 32) | 2 << 29, 0xffffffff, 0xffffffff]; q[310:316] = [0xC0044700, 0x504, 0x1000, 3 << 29, 0, 0]
        a = d.h_call(500, 1, g.arr, g.siz, 0, 0, 0); g.ans = a; g.wait(gpu / 2)
        if g.early: U.from_address(L).value = 1
        for e in (0, 1):
            C.memmove(g.b[i][e], struct.pack("<Q", (g.f * 4 + e + 1) * 0x9E3779B97F4A7C15 & (1 << 64) - 1) * 512, 4096)
            (C.c_uint32 * 8).from_address(g.m.t[e])[:] = ts_(g.b[i][e], *(g.wh + (g.wh[0],) if g.big else (1, 1, 1)))
        d.h_call(504, 0, 0, 0, 0, 0, 0); g.wait(gpu / 2)
        U.from_address(L).value = 1
        if r == 0: (C.c_uint32 * 7).from_address(g.m.pose)[:] = o[32:35] + o[36:40]
        U.from_address(g.m.p + 56).value = L; g.wait(.6); d.h_call(430, g.m.p, g.m.pose, g.f, 0, 0, 0); g.f += 1
        g.v0 = getattr(g, "v0", t0)                    # refrescos de la TV: rejilla fija
        g.wait((16683 - (g.now() - g.v0) % 16683) / 1000)
    def play(g, sec):
        e = g.now() + sec * 1e6
        while g.now() < e: g.frame()
        return g
    def raw(g): return C.string_at(g.d.e_file(0), g.d.e_size(0))
G = Game().play(DUR + 1.5); s = G.s; d = s.d; r = s.do("h_summary"); o = s.out
check("prueba completa: 8 tramos medidos, archivo guardado, se deja de fingir por haber acabado", "T2m=EXITO" in r and d.v_faking() == 0 and d.v_stopped() == 3 and "todos los tramos completados" in o and "MEDIDA GUARDADA" in o and d.m_lost() == 0, r)
te = [l for l in o.splitlines() if "OBJETIVO" in l][0]; tv = float(te[1:te.index("]")]) - d.e_real0() / 1e6; check("duracion de la VR: 51,5 s", 51.4 < tv < 51.7, tv)
check("ningun aviso al juego, ninguna espera por nuestra culpa, ningun cerrojo puesto", d.w_wakes() == 0 and G.stall == 0 and d.w_lock() == 0 and d.m_busy() == 0 and d.e_opens() == d.e_closes() == 1)
Y = G.yaws; at = lambda k: [y for v, y in Y if d.m_start(k) / 1e6 <= v < d.m_start(k) / 1e6 + 4]
check("en cada tramo la cabeza esta quieta donde dice la tabla", all(len(at(k)) > 150 and all(abs(y + 20 * (pl[k] & 1)) < 1e-3 for y in at(k)) for k in range(8)), [(k, min(at(k)), max(at(k))) for k in range(8)])
sp = [abs(b[1] - a[1]) / (b[0] - a[0]) for a, b in zip(Y, Y[1:]) if b[0] > a[0]]; check("gira sin saltos, 15 grados por segundo como mucho, y termina de frente", max(sp) < 15.2 and abs(Y[-1][1]) < 1e-3, max(sp))
def span(o, k): a = (d.e_real0() + d.m_start(k)) / 1e6; return [l for l in o.splitlines() if l[:1] == "[" and a + .06 < float(l[1:l.index("]")]) < a + 3.95]
sl = [len(span(o, k)) for k in range(8)]; check("en los tramos minimos no se escribe nada; en los completos, si", all((n == 0) == (not pl[k] >> 1) for k, n in enumerate(sl)), sl)
check("con registro minimo no llega nada al disco, ni con hora falsa", G.dirty == 0)
e_ = AN.lee(G.raw()); mi = [k for t, k, a, x in e_["ev"] for b in range(8) if not pl[b] >> 1 and e_["st"][b] <= t < e_["st"][b] + 4e6]; check("y en memoria solo la hora de cada fotograma: ni etiquetas, ni imagenes, ni envios", set(mi) <= {1, 5} and mi.count(1) > 900, sorted(set(mi)))
check("cada tramo queda marcado", all(("TRAMO %d: %s, REGISTRO %s" % (k + 1, "GIRADA" if pl[k] & 1 else "FRENTE", "COMPLETO" if pl[k] & 2 else "MINIMO")) in o for k in range(8)))
A_ = AN.analiza(G.raw()); q = A_["tramos"]; check("el analisis lee el archivo: 8 tramos a 60 y sin causa que buscar", all(59 < x["fps"] < 61 for x in q) and A_["causa"].startswith("ninguna"), A_)
g_ = A_["gpu"]; check("y mide la GPU que se simulo: 12 ms de frente y 8 girada", abs(g_["frente"]["ocupada_como_mucho_ms"] - 12) < 1.1 and abs(g_["girada"]["ocupada_como_mucho_ms"] - 8) < 1.1 and g_["frente"]["fotogramas"] > 400, g_)
f_ = A_["fin_del_dibujo"]; check("dibujo terminado siempre antes de entregar, y nada se pinta despues de la etiqueta", f_["entregas"] == f_["ya_terminadas_al_entregar"] > 800 and f_["pintados_con_etiqueta_puesta"] == 0 and .4 < f_["etiqueta_antes_de_entregar_ms"]["frente"] < 1.2 and f_["repintado_tras_devolver_ms"] > 1, f_)
check("un envio y un cierre por fotograma", abs(A_["envios_por_fotograma"]["Submit"] - 1) < .02 and abs(A_["envios_por_fotograma"]["SubmitDone"] - 1) < .02, A_["envios_por_fotograma"])
check("encuentra quien escribe la etiqueta y que el juego apunta el reloj de la GPU", "ES_LA_ETIQUETA" in r and "(RELOJ_GPU)" in r and "etiqueta_en_envio=0x00000001" in r and 0 < d.m_looks() <= 400, r)
k = d.m_looks(); check("solo mira las listas en los 4 primeros segundos", k < 260, k)
check("coste propio medido en los dos niveles", all(d.m_stat(k, 4) > 0 and d.m_stat(k, 5) >= d.m_stat(k, 4) / d.m_stat(k, 0) for k in range(8)) and "nuestro_us=" in r)
# Causas conocidas: el analisis debe nombrar la verdadera
def causa(**k): G = Game(gnm=False, step=1.0, **k).play(DUR + 1.2); return AN.analiza(G.raw())
a1 = causa(front=18, turned=10); check("si la culpa es de la vista de frente, lo dice", a1["causa"] == "la vista de frente", (a1["causa"], a1["efecto_ms"], a1["tramos"]))
a2 = causa(front=12, turned=12, full=6); check("si la culpa es de nuestro registro, lo dice", a2["causa"] == "nuestro registro completo", (a2["causa"], a2["efecto_ms"]))
a3 = causa(front=12, turned=12, warm=9); check("si es un calentamiento, no culpa a la vista ni al registro", a3["causa"].startswith("el calentamiento"), (a3["causa"], a3["efecto_ms"], a3["tramos"]))
G = Game(early=True, step=1.0).play(14); d = G.d; [G.s.adv(90)]; [d.w_tick() for _ in range(80)]; b = AN.analiza(G.raw())["fin_del_dibujo"]; check("si la etiqueta sale antes de acabar el dibujo, se ve", b["pintados_con_etiqueta_puesta"] > 100 and b["ultimo_pintado_tras_etiqueta_ms"] < 9, b)
# Fallos y salidas
G = Game(step=1.0); G.play(12); d = G.d; s = G.s; q0 = d.m_quiet(); d.m_emit(b"HOLA EN MINIMO\n", 15); k = "HOLA" in s.out; G.play(4); check("texto de un tramo minimo: espera en memoria y sale en la pausa siguiente", q0 == 1 and not k and "HOLA EN MINIMO" in s.out and d.m_ramlost() == 0)
G = Game(step=1.0); G.play(12); d = G.d; s = G.s; [d.m_emit(b"x" * 999 + b"\n", 1000) for _ in range(80)]; check("si no cabe, se cuenta y no se desborda", d.m_ram() <= 65536 and 15 <= d.m_ramlost() <= 17)
G.s.adv(95); [d.w_tick() for _ in range(3)]; check("vencido el tope en un tramo minimo: vuelve el registro y sale todo", d.v_faking() == 0 and d.m_quiet() == 0 and d.m_ram() == 0 and s.out.count("x" * 999) == 80 - d.m_ramlost())
G = Game(step=1.0); d = G.d; s = G.s; G.play(6); g1 = d.m_go(); s.d.o_val(0); r = d.h_call(431, 0, 0, 0, 0, 0, 0) & 0xffffffff; k = d.m_head(); [C.memset(G.b[i][e], 0x11, 4096) for i in (0, 1) for e in (0, 1)]; [(s.adv(.0005), d.m_poll()) for _ in range(20)]
check("si el juego sale de la VR, nadie vuelve a leer sus imagenes", g1 == 1 and r == 0 and d.m_go() == 0 and d.m_head() == k and d.m_busy() == 0)
G = Game(step=1.0); d = G.d; s = G.s; G.play(6); s.adv(.2); k = d.m_head(); [C.memset(G.b[i][e], 0x11, 4096) for i in (0, 1) for e in (0, 1)]; [d.m_poll() for _ in range(5)]; check("ni si lleva 100 ms sin entregar fotogramas", d.m_head() == k)
G = Game(step=1.0); d = G.d; G.play(5); d.m_sethead(262144 - 40); G.play(1); check("memoria de sucesos llena: se cuentan los perdidos y nada se sale", d.m_head() == 262144 and d.m_lost() > 0)
G = Game(big=False, step=1.0).play(6); check("solo texturas de 1x1: no empieza ningun tramo", G.d.e_real0() == 0 and "T2m=SIN_TEXTURAS_REALES" in G.s.do("h_summary") and G.d.m_head() == 0)
def corta(**k): G = Game(step=1.0); G.play(9); G.d.e_disk(*k["disk"]); G.s.adv(90); [G.d.w_tick() for _ in range(80)]; return G
G = corta(disk=(1, 0)); r = G.s.do("h_summary"); check("si el archivo ya existe no se pisa y se dice", "MEDIDA NO GUARDADA" in G.s.out and "archivo=ERROR" in r and "T2m=INCOMPLETA" in r and G.d.e_size(0) == 0)
G = corta(disk=(0, 2)); check("error al escribir: se cierra y se dice", "error=0x8002001c" in G.s.out and G.d.e_closes() == 1 and G.d.m_filest() == 4)
G = corta(disk=(0, 0)); n = len(G.raw()); check("cortada a los 9 s: se guarda lo que hay", "MEDIDA GUARDADA" in G.s.out and n == 512 + 16 * G.d.m_head() and "T2m=INCOMPLETA" in G.s.do("h_summary") and G.d.v_faking() == 0)
G = Game(mem=0, step=1.0).play(5); check("sin memoria no se apunta nada, y la VR sigue", G.d.m_head() == 0 and G.d.v_faking() == 1)
s = new(1); s.d.e_mem(1); s.d.h_advance(0)
o = secs(s, 90); check("sin memoria para la medida: no se finge y el intento no se gasta", s.d.p_state() == 6 and s.d.p_prepn() == 0 and s.d.h_fakes() == 0 and "el intento no se gasta" in o, o)
# Hilos de verdad: uno vigila, otro observa, tres envian y el juego entrega
G = Game(); d = G.d; go = [True]; G.obs = False; bad = []
def wp():
    while go[0]: d.m_poll()
def wo():
    while go[0]: d.w_tick(); time.sleep(.0003)
def ws(k):
    while go[0]: bad.append(d.m_stress(500, 20, k * 10**9))
th = [threading.Thread(target=wp), threading.Thread(target=wo)] + [threading.Thread(target=ws, args=(k,)) for k in range(3)]; [x.start() for x in th]; G.play(13); go[0] = False; [x.join() for x in th]
check("con hilos de verdad: ningun envio alterado, nada colgado", sum(bad) == 0 and len(bad) > 50 and d.m_busy() == 0 and d.w_lock() == 0 and d.v_faking() == 1 and G.stall < 50, (sum(bad), len(bad), G.stall))
print("PRUEBAS CORRECTAS:", ok)
