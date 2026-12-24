#!/usr/bin/env python3
"""Class names, vtables, methods and base classes from the exe's own MSVC RTTI -> work/map/."""
import json, os, struct, sys, re
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import analyze as A
c = A.Code(); img = bytes(c.img); B = 0x400000
F = {int(k): v for k, v in json.load(open(os.path.join(A.ROOT, "work/an/facts.json"))).items()}
u = lambda a: struct.unpack_from("<I", img, a - B)[0]
ok = lambda a: 0x638000 <= a < 0x7A1000
def name(td):
    s = img[td + 8 - B:td + 200 - B].split(b"\0")[0].decode("latin1")
    return "::".join(reversed(s[4:-2].split("@"))) if s[:3] == ".?A" and "?$" not in s else s
def canon(a):
    n = 0
    while "thunk" in F.get(a, {}) and n < 20: a = F[a]["thunk"]; n += 1
    return a
out, cols = [], {}
for a in range(0x638000, 0x685000, 4):
    if u(a) == 0 and ok(u(a + 12)) and ok(u(a + 16)) and img[u(a + 12) + 8 - B:u(a + 12) + 12 - B] in (b".?AV", b".?AU"):
        td, chd = u(a + 12), u(a + 16)
        n, arr = u(chd + 8), u(chd + 12)
        if n > 40: continue
        cols[a] = (name(td), u(a + 4), [name(u(u(arr + 4 * i))) for i in range(1, n)])
for v in range(0x638004, 0x685000, 4):
    if u(v - 4) in cols:
        nm, off, bases = cols[u(v - 4)]
        m = []
        k = v
        while c.is_code(u(k)) and (k == v or u(k - 4) not in cols or k - 4 == v - 4): m.append(u(k)); k += 4
        out.append({"vtable": "%08X" % v, "class": nm, "offset": off, "bases": bases, "methods": ["%08X" % canon(x) for x in m]})
json.dump(out, open(os.path.join(A.ROOT, "work/map/classes.json"), "w"), indent=1)
print(len(out), "vtables", len({x["class"] for x in out}), "classes", len({m for x in out for m in x["methods"]}), "methods")
print(" ".join(sorted({x["class"] for x in out}))[:6000])
