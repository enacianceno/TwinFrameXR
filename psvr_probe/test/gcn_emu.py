# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
"""Ejecuta en el PC el codigo gfx7 que genera scripts/gcn.py (su version en texto), con todos los hilos a la vez. Una instruccion desconocida es un error."""
import re, numpy as np
np.seterr(all="ignore"); F, U32, I32 = np.float32, np.uint32, np.int32
def run(path, sg, gx, gy, tx, ty, tex, store, desc=False):
    """sg: 16 palabras de usuario. tex(s, t) -> RGBA 0..1. store(direccion, a, b, mascara)."""
    N = len(gx); S = {i: np.full(N, v, U32) for i, v in enumerate(sg)}; S[16] = gx.astype(U32); S[17] = gy.astype(U32); V = {0: tx.astype(U32), 1: ty.astype(U32)}; M = {"exec": np.ones(N, bool)}; cnt = {}
    L = [l.split(";")[0].strip() for l in open(path)]; L = [l for l in L if l]; L = L[L.index("nucleo:") + 1:]; lab = {l[:-1]: i for i, l in enumerate(L) if l.endswith(":")}
    fl = lambda a: a.view(F); bi = lambda a: a.astype(F).view(U32)
    def raw(o):
        if o[0] == "v" and o[1:].isdigit(): return V[int(o[1:])]
        if o[0] == "s" and o[1:].isdigit(): return S[int(o[1:])]
        if re.fullmatch(r"-?\d+", o): return np.full(N, int(o) & 0xffffffff, U32)
        if o.startswith("0x"): return np.full(N, int(o, 16), U32)
        if re.fullmatch(r"-?\d+\.\d+", o): return np.full(N, float(o), F).view(U32)
        raise ValueError(o)
    def f(o):
        neg = o[0] == "-" and not re.fullmatch(r"-\d+(\.\d+)?", o); o = o[1:] if neg else o; ab = o[0] == "|"; o = o.strip("|"); x = raw(o)
        if re.fullmatch(r"-?\d+", o): x = np.full(N, float(int(o)) if -17 < int(o) < 65 and int(o) == 0 else np.nan, F).view(U32) if int(o) else x
        x = fl(x); x = np.abs(x) if ab else x; return -x if neg else x
    key = lambda o: o if o in ("vcc", "exec") else "s" + re.match(r"s\[(\d+):", o)[1]
    def mask(o): return np.full(N, o == "-1") if o in ("0", "-1") else M[key(o)]
    def setm(o, m): M[key(o)] = m
    def setv(o, x): i = int(o[1:]); e = M["exec"]; V[i] = np.where(e, x, V.get(i, np.zeros(N, U32))).astype(U32)
    CMP = {"gt": np.greater, "lt": np.less, "ge": np.greater_equal, "le": np.less_equal, "eq": np.equal, "ne": np.not_equal, "lg": np.not_equal}
    fma = lambda a, b, c: (a.astype(np.float64) * b + c).astype(F); pc = 0
    while True:
        l = L[pc]; pc += 1
        if l.endswith(":") or l.startswith("."): continue
        op, _, rest = l.partition(" "); A = [x.strip() for x in re.split(r",\s*(?![^\[]*\])", rest)]; cnt[op] = cnt.get(op, 0) + 1
        q = re.sub(r"_e(32|64)$", "", op)
        if A and " " in A[-1] and not q.startswith(("image", "buffer", "s_waitcnt")): raise ValueError("modificador: " + l)
        if q == "s_endpgm": return cnt
        if q == "s_waitcnt": continue
        if q == "s_cbranch_execz": pc = lab[A[0]] if not M["exec"].any() else pc; continue
        if q in ("s_cbranch_execnz", "s_branch") : raise ValueError(l)
        if q == "s_cmp_eq_u32": M["scc"] = raw(A[0]) == raw(A[1]); continue
        if q == "s_cselect_b64": setm(A[0], np.where(M["scc"], mask(A[1]), mask(A[2]))); continue
        if q == "s_movk_i32": S[int(A[0][1:])] = np.full(N, int(A[1], 0) & 0xffffffff, U32); continue
        if q.startswith("s_") and q.endswith("b64"):
            if q == "s_mov_b64": setm(A[0], mask(A[1])); continue
            if "saveexec" in q: e = M["exec"]; m = mask(A[1]); setm(A[0], e.copy()); M["exec"] = {"s_and_saveexec_b64": m & e, "s_andn2_saveexec_b64": m & ~e, "s_or_saveexec_b64": m | e}[q]; continue
            a, b = mask(A[1]), mask(A[2]); setm(A[0], {"s_and_b64": a & b, "s_or_b64": a | b, "s_xor_b64": a ^ b, "s_andn2_b64": a & ~b}[q]); continue
        if q.startswith("s_"):
            a = raw(A[1]); b = raw(A[2]) if len(A) > 2 else None; S[int(A[0][1:])] = {"s_mov_b32": lambda: a.copy(), "s_lshl_b32": lambda: a << (b & 31), "s_lshr_b32": lambda: a >> (b & 31), "s_and_b32": lambda: a & b, "s_or_b32": lambda: a | b, "s_add_i32": lambda: a + b, "s_mul_i32": lambda: a * b, "s_bfe_u32": lambda: (a >> (b & 31)) & ((np.uint32(1) << (b >> 16 & 127)) - np.uint32(1))}[q](); continue
        if (m := re.fullmatch(r"v_cmp_(n?)(gt|lt|ge|le|eq|ne|lg)_(f32|i32|u32)", q)):
            a, b = (f(A[1]), f(A[2])) if m[3] == "f32" else (raw(A[1]), raw(A[2])); a, b = (a.view(I32), b.view(I32)) if m[3] == "i32" else (a, b); r = CMP[m[2]](a, b); setm(A[0], (~r if m[1] else r) & M["exec"]); continue
        if q == "image_sample_lz":
            m = re.match(r"v\[(\d+):(\d+)\], v\[(\d+):(\d+)\], s\[(\d+):\d+\], s\[(\d+):\d+\] dmask:0x([7f])$", rest); T = [S[int(m[5]) + i][0] for i in range(8)]; P = [S[int(m[6]) + i][0] for i in range(4)]
            c = tex(fl(V[int(m[3])]), fl(V[int(m[4])]), T, P) if desc else tex(fl(V[int(m[3])]), fl(V[int(m[4])]))
            for i in range(3 if m[7] == "7" else 4): setv("v%d" % (int(m[1]) + i), c[:, i].astype(F).view(U32))
            continue
        if q == "buffer_store_dwordx2":
            m = re.match(r"v\[(\d+):\d+\], v\[(\d+):(\d+)\], s\[(\d+):(\d+)\], 0 addr64$", rest); b = int(m[4]); assert (S[b + 1] < 65536).all() and (S[b + 2] == 0).all() and (S[b + 3] == 0xf000).all(), "descriptor"
            store((S[b].astype(np.uint64) | S[b + 1].astype(np.uint64) << np.uint64(32)) + (V[int(m[2])].astype(np.uint64) | V[int(m[3])].astype(np.uint64) << np.uint64(32)), V[int(m[1])], V[int(m[1]) + 1], M["exec"]); continue
        if q == "v_lshl_b64": a = re.match(r"v\[(\d+):", A[0]); b = int(re.match(r"v\[(\d+):", A[1])[1]); x = (V[b].astype(np.uint64) | V[b + 1].astype(np.uint64) << np.uint64(32)) << raw(A[2]).astype(np.uint64); setv("v" + a[1], x & np.uint64(0xffffffff)); setv("v%d" % (int(a[1]) + 1), x >> np.uint64(32)); continue
        if q == "v_div_scale_f32": setv(A[0], f(A[2]).view(U32)); setm(A[1], np.zeros(N, bool)); continue
        if q == "v_cndmask_b32": c = mask(A[3]); fm = any(x[0] in "-|" and not x[1:].isdigit() for x in A[1:3]); a, b = (f(A[1]).view(U32), f(A[2]).view(U32)) if fm else (raw(A[1]), raw(A[2])); setv(A[0], np.where(c, b, a)); continue
        if q in ("v_add_i32", "v_sub_i32", "v_subrev_i32", "v_addc_u32"):
            a, b = raw(A[2]).astype(np.uint64), raw(A[3]).astype(np.uint64); one = np.uint64(1 << 32)
            r = a + b + (mask(A[4]).astype(np.uint64) if q == "v_addc_u32" else np.uint64(0)) if "add" in q else (a - b + one if q == "v_sub_i32" else b - a + one); setm(A[1], (r >= one) if "add" in q else r < one); setv(A[0], r & np.uint64(0xffffffff)); continue
        if q in ("v_div_fmas_f32", "v_fma_f32"): setv(A[0], fma(f(A[1]), f(A[2]), f(A[3])).view(U32)); continue
        if q == "v_div_fixup_f32": setv(A[0], f(A[1]).view(U32)); continue
        ff = {"v_add_f32": lambda a, b: a + b, "v_sub_f32": lambda a, b: a - b, "v_subrev_f32": lambda a, b: b - a, "v_mul_f32": lambda a, b: a * b, "v_min_legacy_f32": lambda a, b: np.where(a < b, a, b), "v_max_legacy_f32": lambda a, b: np.where(a >= b, a, b), "v_min_f32": np.fmin, "v_max_f32": np.fmax}
        if q in ff: setv(A[0], ff[q](f(A[1]), f(A[2])).astype(F).view(U32)); continue
        f1 = {"v_trunc_f32": np.trunc, "v_rcp_f32": lambda a: np.nextafter(F(1) / a, F(9))}
        if q in f1: setv(A[0], f1[q](f(A[1])).astype(F).view(U32)); continue
        if q == "v_cvt_u32_f32": setv(A[0], np.clip(np.nan_to_num(np.trunc(f(A[1]).astype(np.float64))), 0, 2**32 - 1)); continue
        if q == "v_cvt_i32_f32": setv(A[0], np.clip(np.nan_to_num(np.trunc(f(A[1]).astype(np.float64))), -2**31, 2**31 - 1).astype(I32).view(U32)); continue
        if q == "v_cvt_f32_i32": setv(A[0], bi(raw(A[1]).view(I32))); continue
        if q == "v_cvt_f32_u32": setv(A[0], bi(raw(A[1]))); continue
        if q == "v_cvt_f32_ubyte0": setv(A[0], bi(raw(A[1]) & 255)); continue
        X = [raw(o) for o in A[1:]]; sh = lambda a: a & 31
        ii = {"v_mov_b32": lambda a: a, "v_or_b32": lambda a, b: a | b, "v_and_b32": lambda a, b: a & b, "v_xor_b32": lambda a, b: a ^ b, "v_lshlrev_b32": lambda a, b: b << sh(a), "v_lshrrev_b32": lambda a, b: b >> sh(a), "v_ashrrev_i32": lambda a, b: (b.view(I32) >> sh(a).view(I32)).view(U32),
              "v_mul_lo_u32": lambda a, b: a * b, "v_alignbit_b32": lambda a, b, c: ((a.astype(np.uint64) << np.uint64(32) | b) >> sh(c).astype(np.uint64)) & np.uint64(0xffffffff), "v_bfi_b32": lambda a, b, c: (a & b) | (~a & c), "v_bfe_u32": lambda a, b, c: (a >> sh(b)) & ((U32(1) << sh(c)) - U32(1)),
              "v_min3_u32": lambda a, b, c: np.minimum(np.minimum(a, b), c), "v_min_u32": lambda a, b: np.minimum(a, b), "v_lshl_b32": lambda a, b: a << sh(b), "v_not_b32": lambda a: ~a, "v_bfrev_b32": lambda a: np.array([int(format(int(a[0]), "032b")[::-1], 2)] * N, U32) if (a == a[0]).all() else 1 / 0}
        if q not in ii: raise ValueError("instruccion sin emular: " + l)
        setv(A[0], ii[q](*X))
