# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Compila un nucleo de computo para la GPU de la PS4 (gfx701) con el clang que trae Zig, sin instalar nada.
Uso: python gcn.py entrada.c salida.h nombre. La funcion "nucleo" recibe primero lo que va en registros escalares de usuario, luego gx, gy (grupo) y tx, ty (hilo)."""
import os, re, struct, subprocess, sys, tempfile
ZIG = os.environ.get("ZIG", "zig"); USER = 16          # variable de entorno ZIG: ruta de zig.exe (probado con 0.17.1)
TC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", "zig")
def cc1(*a):
    r = subprocess.run([ZIG, "clang", "-cc1", "-triple", "amdgcn-amd-amdpal", "-target-cpu", "gfx701", "-O2", *a], capture_output=True, text=True, env={**os.environ, "ZIG_GLOBAL_CACHE_DIR": TC + "/cache", "ZIG_LOCAL_CACHE_DIR": TC + "/cache"})
    if r.returncode: sys.exit(r.stderr)
    return r.stderr
def text(o):                                           # seccion .text de un ELF64
    off, n, sx = struct.unpack_from("<Q", o, 40)[0], *struct.unpack_from("<HH", o, 60); S = [struct.unpack_from("<IIQQQQIIQQ", o, off + 64 * i) for i in range(n)]; nm = S[sx][4]
    name = lambda s: o[nm + s[0]:o.index(b"\0", nm + s[0])].decode()
    for s in S:
        if name(s) in (".rel.text", ".rela.text") and s[5]: sys.exit("el codigo necesita direcciones que no tenemos")
        if name(s).startswith((".rodata", ".data", ".bss")) and s[5]: sys.exit("el codigo usa datos en memoria: " + name(s))
    return next(o[s[4]:s[4] + s[5]] for s in S if name(s) == ".text")
def main(src, dst, name):
    with tempfile.TemporaryDirectory() as d:
        ll, cs, s, o = (os.path.join(d, x) for x in ("a.ll", "b.ll", "a.s", "a.o")); cc1("-emit-llvm", "-ffp-contract=off", "-o", ll, src); ir = open(ll).read()
        m = re.search(r"^define [^@]*@nucleo\((.*)\)([^{]*)\{", ir, re.M); P = [p.strip() for p in m[1].split(", ")]
        P = P[:-2 - 2] + P[-4:]; args = ", ".join(p if i >= len(P) - 2 else re.sub(r"^(<[^>]*>|\w+(?: addrspace\(\d+\))?)", r"\1 inreg", p) for i, p in enumerate(P))
        ir = ir[:m.start()] + "define amdgpu_cs void @nucleo(" + args + ") #900 {" + ir[m.end():] + '\nattributes #900 = { nounwind "amdgpu-flat-work-group-size"="64,64" "target-cpu"="gfx701" }\n'
        if len(re.findall(r"^define ", ir, re.M)) != 1: sys.exit("quedan funciones sin integrar")
        open(cs, "w").write(ir); cc1("-x", "ir", "-S", "-o", s, cs); cc1("-x", "ir", "-emit-obj", "-o", o, cs); a = open(s).read(); code = text(open(o, "rb").read())
    if (b := re.search(r"^\s+(s_getpc|s_swappc|s_setpc|scratch_|flat_|s_trap)\w*", a, re.M)): sys.exit("instruccion no admitida: " + b[1])
    g = lambda k: int(re.search(r"; %s: (\d+)" % k, a)[1])
    if g("ScratchSize"): sys.exit("necesita memoria auxiliar: %d" % g("ScratchSize"))
    if not re.search(r"^\s+s_endpgm\s*$", a, re.M): sys.exit("no termina")
    v, sg = g("NumVgprs"), g("TotalNumSgprs"); W = struct.unpack("<%dI" % (len(code) // 4), code)
    open(os.path.splitext(dst)[0] + ".s", "w").write(a)
    with open(dst, "w") as f:
        f.write("// Generado por scripts/gcn.py a partir de %s. No editar.\n#pragma once\n#define %s_VGPRS %du\n#define %s_SGPRS %du\nstatic const uint32_t %s[%d] = {\n" % (os.path.basename(src), name.upper(), v, name.upper(), sg, name, len(W)))
        for i in range(0, len(W), 10): f.write("    " + ", ".join("0x%08x" % x for x in W[i:i + 10]) + ",\n")
        f.write("};\n")
    print("%s: %d instrucciones en %d bytes, %d registros por hilo, %d escalares" % (name, len(re.findall(r"^\s+[sv]_|^\s+(?:image|buffer)_", a, re.M)), len(code), v, sg))
main(*sys.argv[1:4])
