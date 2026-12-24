#!/usr/bin/env python3
"""One line per function, in address order, cut into ranges for the mapping agents -> work/map/range-NN.txt"""
import csv, json, os, sys, collections, struct
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import analyze as A
R = A.ROOT; N = int(sys.argv[1]) if len(sys.argv) > 1 else 20
F = {int(k): v for k, v in json.load(open(R + "/work/an/facts.json")).items()}
names = {int(r["addr"], 16): r["name"] for r in csv.DictReader(open(R + "/decomp/functions.tsv"), delimiter="\t") if r["name"]}
for r in csv.DictReader(open(R + "/decomp/crt.tsv"), delimiter="\t"): names.setdefault(int(r["addr"], 16), r["name"])
def canon(a):
    n = 0
    while "thunk" in F.get(a, {}) and n < 20: a = F[a]["thunk"]; n += 1
    return a
strs = {}
for r in csv.DictReader(open(R + "/OUTPUT/inventory/strings.tsv"), delimiter="\t", quoting=csv.QUOTE_NONE):
    strs[int(r["addr"], 16)] = r["text"]
vt = collections.defaultdict(list); vts = {}
for c in json.load(open(R + "/work/map/classes.json")):
    vts[int(c["vtable"], 16)] = c["class"]
    for i, m in enumerate(c["methods"]): vt[int(m, 16)].append("%s.v%d%s" % (c["class"], i, "" if not c["offset"] else "(+%X)" % c["offset"]))
home = {}
for a, f in F.items():                     # a function SecuROM moved belongs where its jump stub sits
    if "thunk" in f and f["cat"] in ("game", "secu"): home.setdefault(canon(a), a)
rows = []
for a, f in F.items():
    if f["cat"] not in ("game", "secu") or "thunk" in f or "piece_of" in f: continue
    h = home.get(a, a)
    s = "%08X" % a + ("" if h == a else "@%08X" % h) + " n%d" % f["n"]
    if a in names: s += " NAME=" + names[a]
    v = vt.get(a, [])
    if v: s += " [" + ",".join(v[:3]) + ("+%d" % (len(v) - 3) if len(v) > 3 else "") + "]"
    if "ecx" in f["regs"]: s += " this"
    if f["retn"]: s += " r%d" % (f["retn"] // 4)
    cs = list(dict.fromkeys(canon(x) for x in f["calls"]))
    if cs: s += " ->" + ",".join(names.get(x, "%X" % x) for x in cs[:7]) + ("+%d" % (len(cs) - 7) if len(cs) > 7 else "")
    s += " <-%d" % len(f["callers"])
    x = ["ctor/dtor:" + vts[g] for g in f["globs"] if g in vts] + [repr(strs[g][:60]) for g in f["globs"] if g in strs and len(strs[g]) > 3]
    if x: s += " " + " ".join(x[:6])
    rows.append((h, s, a))
rows.sort()
k = (len(rows) + N - 1) // N
for i in range(N):
    p = rows[i * k:(i + 1) * k]
    open(R + "/work/map/range-%02d.txt" % i, "w").write("\n".join(s for _, s, _ in p) + "\n")
print(len(rows), "functions;", N, "ranges;", sum(len(s) for _, s, _ in rows) // N, "bytes each")
json.dump([[h, a] for h, _, a in rows], open(R + "/work/map/order.json", "w"))
