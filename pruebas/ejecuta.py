# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Ejecuta las pruebas en el PC (Windows x64). No usa la PS4, ni la Quest, ni la red de casa: todo es simulado.
Uso: python pruebas/ejecuta.py                 todas las de Squadrons (psvr_probe) y la app
     python pruebas/ejecuta.py --ac7           las de Ace Combat 7 (psvr_ac7)
     python pruebas/ejecuta.py --farpoint      las de Farpoint (psvr_farpoint)
     python pruebas/ejecuta.py -l              las enumera
     python pruebas/ejecuta.py cadena png      solo las que empiecen asi
     opciones: -j N  a la vez (por defecto 1)
Necesita Python 3.12 o posterior con numpy y Pillow, y LLVM_BIN en config.local.env. Todo se escribe en build/pruebas."""
import ast, builtins, os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); AC7 = "--ac7" in sys.argv; FP = "--farpoint" in sys.argv; PLUG = "psvr_probe"; T = os.path.join(R, PLUG, "test"); B = os.path.join(R, "build", "pruebas_farpoint" if FP else "pruebas_ac7" if AC7 else "pruebas"); TMP = os.path.join(B, "tmp")
sys.path[:0] = [os.path.join(R, "pruebas"), os.path.join(R, "scripts")]
lee = lambda p: open(p, encoding="utf-8").read()
def cfg(k):
    if os.environ.get(k): return os.environ[k]
    p = os.path.join(R, "config.local.env"); m = re.search(rf"^\s*{k}\s*=\s*(\S.*?)\s*$", lee(p), re.M) if os.path.exists(p) else None
    if not m: sys.exit(f"Falta {k}: ponlo en config.local.env (ver config.ejemplo.env)")
    return m[1]
def dll(src, nombre, *defs):
    L = cfg("LLVM_BIN"); o = os.path.join(B, nombre)
    subprocess.run([os.path.join(L, "clang.exe"), "--target=x86_64-pc-windows-msvc", "-O2", "-march=btver2", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-missing-field-initializers", "-Wno-unused-function",
                    "-Wno-misleading-indentation", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-mno-stack-arg-probe", "-I" + os.path.join(R, PLUG, "source"), *(["-DAC7"] if AC7 or FP else []), *(["-DFARPOINT"] if FP else []), *defs, "-c", os.path.join(T, src), "-o", o + ".obj"], check=True)
    subprocess.run([os.path.join(L, "lld.exe"), "-flavor", "link", "/dll", "/noentry", "/nodefaultlib", "/out:" + o + ".dll", o + ".obj"], check=True)
def D(n): return os.path.join(B, n + ".dll")
DLLS = [("host.c", "host"), ("host_rx.c", "rx"), ("host_tx.c", "tx"), ("host_etc2.c", "etc2"), ("host_sp.cpp", "sp"), ("host_app.cpp", "tmp/sim/app"), ("host_hooks.c", "hooks", "-DMD_T2M"), ("host_hooks.c", "hooksn"), ("host_hooks.c", "hooksc", "-DCADENA"),
        ("host_hooks.c", "hooksp", "-DCADENA", "-DPARTIDA", "-DCAD_TEST", "-DMD_BLK_US=2000000ull"),       # tramos de 2 s en vez de 90, para que quepan
        ("host_hooks.c", "hooksp90", "-DCADENA", "-DPARTIDA", "-DCAD_TEST")]                                    # tramos reales de 90 s
CORTOS = {0, 1, 2, 3, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 19, 22, 29}      # partes de test_partida.py que usan los tramos de 2 s
def definiciones(t):
    """De test_hooks.py, solo lo que otras pruebas reutilizan: importaciones, clases, funciones y constantes. Sus comprobaciones no se repiten.
    Constante: nombre que ninguna linea del archivo calcula a partir de una simulacion."""
    A = ast.parse(t); no = set()
    while True:
        sabe = set(dir(builtins)); propias = set(); sale = []; antes = len(no)
        for x in A.body:
            n = list(ast.walk(x)); pone = {y.id for y in n if isinstance(y, ast.Name) and isinstance(y.ctx, ast.Store)}
            carga = {y.id for y in n if isinstance(y, ast.Name) and isinstance(y.ctx, ast.Load)} - {y.arg for y in n if isinstance(y, ast.arg)} - {y.id for c in n if isinstance(c, ast.comprehension) for y in ast.walk(c.target) if isinstance(y, ast.Name)}
            if isinstance(x, (ast.Import, ast.ImportFrom)): sabe |= {(a.asname or a.name).split(".")[0] for a in x.names}; sale.append(x)
            elif isinstance(x, (ast.FunctionDef, ast.ClassDef)): sabe.add(x.name); propias.add(x.name); sale.append(x)
            elif isinstance(x, ast.Assign) and carga <= sabe and not carga & (propias - {"Api"}) and not (carga | pone) & no: sabe |= pone; sale.append(x)
            elif isinstance(x, ast.Assign): no |= pone
        if len(no) == antes: return "\n".join(ast.unparse(x) for x in sale) + "\n"
def pruebas():
    if FP:
        c = lee(os.path.join(T, "test_farpoint.py")); a = "s.got += b[:4] == b'PQF1'"; assert c.count(a) == 1; c = c.replace(a, "s.got += b[:4] in (b'PQF1', b'PQI1')"); F = []      # la app comprime: su Quest simulada tambien cuenta esos paquetes
        for k in ("una", "dos", "carga", "mano"): q = os.path.join(B, f"carga_{k}.py"); open(q, "w", encoding="utf-8").write(c[:c.index("\ns = Juego()")] + f"\nPARTE = {k!r}; FL = 4096 | 1 << 13\n" + lee(os.path.join(T, "test_farpoint_carga.py"))); F.append((f"carga_{k}", [q, D("hooksp90")]))
        return F + [("farpoint", [os.path.join(T, "test_farpoint.py"), D("hooksp90")])] + [(f"mano_izq_{k}", [os.path.join(T, "test_mano_izq.py"), D("hooksp90"), str(k)]) for k in range(1, 8)]
    P = [] if AC7 else [("png", [os.path.join(T, "test_png.py")]), ("etc2", [os.path.join(T, "test_etc2.py"), D("etc2")]), ("gcn", [os.path.join(T, "test_gcn.py"), D("etc2"), os.path.join(R, "psvr_probe", "gpu", "etc2_gcn.s")]), ("mandos", [os.path.join(T, "test_mandos.py"), D("sp")])]
    if not AC7: P += [(f"sonido_{k}", [os.path.join(T, "test_sonido.py"), D("sp"), str(k)]) for k in range(6)] + [("busca", [os.path.join(T, "test_busca.py")]), ("area", [os.path.join(T, "test_area.py"), D("sp"), TMP]), ("cuerpo", [os.path.join(T, "test_cuerpo.py"), D("sp")]), ("centro", [os.path.join(T, "test_centro.py"), D("sp")]), ("gcnui", [os.path.join(T, "test_gcnui.py"), D("etc2"), os.path.join(R, "psvr_probe", "gpu", "etc2ui_gcn.s")]), ("12h_sonido", [os.path.join(T, "test_12h_sonido.py"), D("sp")])]
    # Estas comparten las definiciones de test_hooks.py (juego simulado) y se parten por sus marcas "=== PARTE".
    base = definiciones(lee(os.path.join(T, "test_hooks.py"))); cab = lee(os.path.join(T, "test_cadena.py")).split("# === PARTE")[0]; partes = lee(os.path.join(T, "test_partida.py" if AC7 else "test_partida_squadrons.py")).split("# === PARTE")[1:]
    comun = [p for p in partes if p.startswith(" 38")]; comun = comun[0].split("\nl_dir(); l_cpu()")[0].split("\n", 1)[1] if comun else ""      # definiciones de la parte 38 que piden otras
    for i, p in enumerate(partes):
        k = re.match(r"\s*(\w+)", p)[1]; q = os.path.join(B, f"partida_{k}.py"); open(q, "w", encoding="utf-8").write(base + cab + "#" + p.replace("#MAS38", comun) + '\nprint("PARTE CORRECTA:", ok)\n'); P.append((f"partida_{k}", [q, D("hooksp" if i in CORTOS else "hooksp90")]))
    if not AC7: q = os.path.join(B, "mover.py"); open(q, "w", encoding="utf-8").write(base + cab + lee(os.path.join(T, "test_mover.py")) + '\nprint("PARTE CORRECTA:", ok)\n'); P.append(("mover", [q, D("hooksp90")]))
    if not AC7:
        s = lee(os.path.join(B, "partida_16.py")); assert "; g_img()" in s
        for k in ("fijo", "auto", "red"): q = os.path.join(B, f"comprimido_{k}.py"); open(q, "w", encoding="utf-8").write(s[:s.rindex("; g_img()")] + f"\nPARTE = {k!r}\n" + lee(os.path.join(T, "test_comprimido.py"))); P.append((f"comprimido_{k}", [q, D("hooksp90")]))
    return P
def corre(p):
    n, a = p; t = time.time(); e = dict(os.environ, TMP=TMP, TEMP=TMP, PYTHONIOENCODING="utf-8", PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1", TFXR_DLL=B, TFXR_JUEGO="farpoint" if FP else "ac7" if AC7 else "squadrons", PYTHONPATH=os.pathsep.join([os.path.join(R, "scripts"), os.path.join(R, "pruebas"), T]))
    r = subprocess.run([sys.executable, *a], capture_output=True, text=True, encoding="utf-8", errors="replace", env=e, cwd=T); s = r.stdout + r.stderr; open(os.path.join(B, n + ".txt"), "w", encoding="utf-8").write(s)
    mal = r.returncode or re.search(r"^FALLO", s, re.M); print(f"{'FALLO' if mal else 'bien '} {n:14} {len(re.findall(r'^bien ', s, re.M)):4} comprobaciones {time.time() - t:5.0f} s", flush=True)
    if mal: print("\n".join(x[:300] for x in s.splitlines() if x.startswith("FALLO") or "Error" in x)[:1500], flush=True)
    return not mal
def main(a):
    j = 1; a = [x for x in a if x not in ("--ac7", "--farpoint")]
    if "-j" in a: i = a.index("-j"); j = int(a[i + 1]); del a[i:i + 2]
    os.makedirs(os.path.join(TMP, "sim"), exist_ok=True); P = pruebas()
    if "-l" in a: print("\n".join(n for n, _ in P)); return 0
    if a: P = [p for p in P if any(p[0].startswith(x) for x in a)]
    import escena
    for d in DLLS:
        if os.path.exists(os.path.join(T, d[0])) and not ((AC7 or FP) and d[0] == "host_hooks.c" and "-DPARTIDA" not in d): dll(*d)      # el de Ace Combat 7 solo existe entero
    for e in (0, 1): open(os.path.join(TMP, f"ojo{e}.raw"), "wb").write(escena.crudo(e))
    with ThreadPoolExecutor(j) as x: r = list(x.map(corre, P))
    print(f"RESULTADO: {sum(r)} de {len(r)} correctas"); return 0 if all(r) else 1
if __name__ == "__main__": sys.exit(main(sys.argv[1:]))
