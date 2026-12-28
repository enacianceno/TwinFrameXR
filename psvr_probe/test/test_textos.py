# TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
# v1.37: los avisos de textos.h caben y no llevan datos tecnicos; y no queda ninguno suelto en el codigo de la partida.
import re
s = open("../source/textos.h", encoding="utf-8").read(); T = dict(re.findall(r'#define (TX_\w+)\s+"((?:[^"\\]|\\.)*)"', s)); n = bad = 0
def check(a, c, x=""):
    global n, bad
    n += 1; bad += not c; print("bien " if c else "FALLO", a, "" if c else x)
A = {k: v.split("\\n") for k, v in T.items() if re.fullmatch(r"TX_(OPEN|READY|COUNT|CONN|LOST|BACK|DONE|LOCK|REARMED|OTHER|LATE|ERROR)", k)}
check("doce avisos", len(A) == 12, list(A)); check("dos lineas y cortas", all(1 <= len(v) <= 2 and max(map(len, v)) <= 46 for v in A.values()), A)
check("sin datos tecnicos", not any(re.search(r"psvr_probe|v1\.|0x|spoof|Mbit|nivel|plugin", " ".join(v), re.I) for v in A.values()), A)
used = "".join(open(f, encoding="utf-8").read() for f in ("../source/main.c", "../source/fakeplan.h", "../../quest_cadena/pantallas.h", "../../quest_cadena/main.cpp"))
check("todos se usan", all(re.search(r"\b" + k + r"\b", used) for k in T), [k for k in T if not re.search(r"\b" + k + r"\b", used)])
print("PRUEBAS CORRECTAS:" if not bad else "FALLOS:", n)
