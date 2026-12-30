# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: seguro de arranque (seguro.h), perfil (perfil.h) y lo que se le cuenta a la Quest. Mismo banco que test_partida.py.
import struct
c = Chain(win=4000); d = c.d; L = lambda ch: (d.s_mark(1, ord(ch) if ch else 0, 0), d.s_start(), chr(d.s_get()))[1:]
check("primera vez, cierre normal o cierre desde el menu de la PS4: arranca", [L(x) for x in ("", "B", "M")] == [(1, "A")] * 3, [L(x) for x in ("", "B", "M")])
check("se corto en plena VR: seguro puesto", L("C") == (0, "F"), L("C")); check("y sigue puesto en los arranques siguientes", L("F") == (0, "F"))
check("un arranque sin llegar al menu: otra oportunidad; dos seguidos: seguro", L("A") == (1, "D") and L("D") == (0, "F"), (L("A"), L("D")))
d.s_mark(1, -1, 0); check("marca ilegible: seguro", d.s_start() == 0 and d.s_get() == ord("F")); d.s_mark(1, ord("B"), 1); check("si no se puede escribir la marca, no se activa", d.s_start() == 0)
d.s_mark(1, ord("F"), 0); d.s_start(); check("al quitarlo, el arranque siguiente va bien", d.s_free() == 1 and chr(d.s_get()) == "B" and d.s_start() == 1)
if __import__('os').environ.get('TFXR_JUEGO') == 'squadrons':
    check("perfil: Squadrons en la version probada", d.s_pf(b"CUSA15089", 72944, 10448, 5328) == 0); check("otro juego, o el mismo en otra version: no", d.s_pf(b"CUSA12346", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA1508", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA150890", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA15089", 72960, 10448, 5328) == 2)
else:
    check("perfil: Ace Combat 7 en la version vista, y Squadrons no", d.s_pf(b"CUSA07202", 79984, 9936, 7504) == 0 and d.s_pf(b"CUSA15089", 72944, 10448, 5328) == 1); check("otro juego, o el mismo en otra version: no", d.s_pf(b"CUSA12346", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA1508", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA150890", 72944, 10448, 5328) == 1 and d.s_pf(b"CUSA07202", 79984, 9936, 7505) == 2)
# confirmacion desde la Quest: hacen falta 3 paquetes seguidos con la orden
c.flags = 512; c.step(15); a = d.s_rearm(); c.step(60); b = d.s_rearm(); c.flags = 0; c.step(40); check("la orden de quitar el seguro necesita varios paquetes seguidos", a < 3 <= b and d.s_rearm() == 0, (a, b, d.s_rearm()))
# recorrido entero con el plan de verdad: menu, cuenta atras, VR, menu de la PS4, salida
def nuevo(quest=True):
    global c, d, s, st
    st = []; s = new(1); d = s.d; d.e_mem(0); d.s_mark(1, 0, 0); d.s_start(); d.q_ds.restype = C.POINTER(C.c_uint8)
    for f in ("d_now",): getattr(d, f).restype = U
    d.k_feed.argtypes = [C.c_char_p, C.c_int32, C.c_uint32, C.c_uint32]; r = Rx(); nuevo.n = 0
    def send(p, n, ip, port):
        b = C.string_at(p, n)
        if b[:4] == b"PQS1": st.append(struct.unpack("<IIQHBBIII", b)[3:8])
        return n
    nuevo.cb = SENDF(send); d.k_init(nuevo.cb)
    def seg(n, q=quest):
        o = ""
        for _ in range(n):
            if q:
                for _k in range(4): nuevo.n += 1; d.k_feed(r.head(nuevo.n, d.d_now(), [0, 0, 0, 1], seg.fl), 80, IPQ, PRT)
            o += secs(s, 1); d.w_tick(); d.s_status()
        return o
    seg.fl = 0; return seg
g = nuevo(False); o = g(290, False); check("sin la app abierta: no finge, no manda nada a nadie y solo avisa una vez de que la espera", d.v_faking() == 0 and o.count("NOTIF") == 1 and "Ábrelo en tu Quest" in o and not st and chr(d.s_get()) == "B", (o[-400:], st[:3], chr(d.s_get())))
if __import__('os').environ.get('TFXR_JUEGO') == 'squadrons':
    g = nuevo(); a = chr(d.s_get()); o = g(4); b = chr(d.s_get()); z = [x[1] for x in st]; o += g(6); e = chr(d.s_get()); check("arrancando: marca A; con el menu estable: B", (a, b, e) == ("A", "A", "B"), (a, b, e)); check("la Quest sabe que se espera el menu y luego la cuenta atras", set(z) <= {1} and st[-1][1] == 2 and 4 < st[-1][4] <= 13 and st[-1][0] == 137, (z, st[-1]))
    o = g(65); check("empieza la VR con la marca puesta antes", d.v_faking() == 1 and chr(d.s_get()) == "C" and st[-1][1] == 3 and o.count("La VR empieza en 10 segundos") <= 1 and "NOTIF psvr" not in o, (d.v_faking(), chr(d.s_get()), st[-1], o[-500:]))
else:
    g = nuevo(); a = chr(d.s_get()); o = g(4); b = chr(d.s_get()); z = [x[1] for x in st]; o += g(6); e = chr(d.s_get()); check("arrancando: marca A; con el menu estable: B", (a, b, e) == ("A", "A", "B"), (a, b, e)); check("la Quest sabe que se espera el menu y luego la cuenta atras", set(z) <= {1} and st[-1][1] == 2 and 4 < st[-1][4] <= 13 and st[-1][0] == 137, (z, st[-1]))
    o = g(65); check("empieza la VR con la marca puesta antes", d.v_faking() == 1 and chr(d.s_get()) == "C" and st[-1][1] == 3 and o.count("VR preparada") <= 1 and "NOTIF psvr" not in o, (d.v_faking(), chr(d.s_get()), st[-1], o[-500:]))
g.fl = 1; o = g(2); a = chr(d.s_get()); g.fl = 0; g(7); check("al salir desde la Quest: marca buena a los 5 s", d.v_faking() == 0 and a == "C" and chr(d.s_get()) == "B" and st[-1][1] == 4, (a, chr(d.s_get()), st[-1]))
w = d.s_writes(); g(20); check("y no se escribe mas en el disco", d.s_writes() == w)
g = nuevo(); d.s_mark(1, 0, 0); d.s_start(); g(12); d.s_mark(1, ord("B"), 1); o = g(70); check("si la marca no se puede escribir, no hay VR", d.v_faking() == 0 and st[-1][1] == 8, (d.v_faking(), st[-1], o[-300:]))
# avisos: uno por cambio
N = lambda o: [l[6:] for l in o.split("\n") if l.startswith("NOTIF ")]
if __import__('os').environ.get('TFXR_JUEGO') == 'squadrons':
    g = nuevo(); a = N(g(75)); check("con la app ya abierta: conectada y cuenta atras", a == ["Quest conectada", "La VR empieza en 10 segundos"], a)
else:
    g = nuevo(); a = N(g(75)); check("con la app ya abierta: conectada y cuenta atras", a == ["Quest conectada", "VR preparada"], a)
g = nuevo(False)
a = N(g(40, False)); b = N(g(100, True)); check("la espera y luego llega: un aviso por cambio", a == ["TwinFrameXR listo"] and b == ["Quest conectada"] and d.v_faking() == 1, (a, b, d.v_faking()))
a = N(g(2, False)); b = N(g(60, False)); e = N(g(10, True)); check("2 o 3 s de silencio no se avisan; mas, una sola vez; y al volver, otra", a == [] and b == ["Quest sin señal"] and e == ["Quest reconectada"], (a, b, e))
a = N(g(6, False)); b = N(g(5, True)); e = N(g(6, False)); f = N(g(5, True)); check("si va y viene, no repite avisos en 30 s", a == ["Quest sin señal"] and b == ["Quest reconectada"] and e == [] and f == [], (a, b, e, f))
g.fl = 1; a = N(g(2)); g.fl = 0; b = N(g(30, False)); check("tras salir de la VR ya no se avisa de la Quest", a + b == [], (a, b))
def cp(t, p, cap=1024): o = C.create_string_buffer(cap); d.s_copy(o, cap, t.encode(), p); return o.value.decode("utf-8", "replace")
T = "Ábrelo Reactívala señal… ¿Versión? ÁÉÍÓÚÑáéíóúñ"; check("con acentos, igual; sin ellos, letras sencillas", cp(T, 0) == T and cp(T, 1) == "Abrelo Reactivala senal... Version? AEIOUNaeioun", cp(T, 1)); check("y nunca se sale del sitio", len(cp(T * 9, 1, 50)) < 50 and len(cp(T * 9, 0, 50)) < 50)
