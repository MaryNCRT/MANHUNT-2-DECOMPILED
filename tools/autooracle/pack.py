#!/usr/bin/env python3
"""Cuts undecompiled functions into work packs: pack.py WAVE --min N --max N --budget INSTRS --count K
-> work/packs/WAVE/NNN.txt (dossiers with assembly) and work/packs/WAVE/index.json"""
import argparse, contextlib, csv, io, json, multiprocessing as mp, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import analyze as A, show
R = A.ROOT
def write(t):
    path, src, items = t
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf): show.main([("%08X" % a) for a, _ in items] + ["--asm"])
    out = buf.getvalue()
    for a, n in items: out = re.sub(r"(?m)^=+ %08X.*$" % a, lambda m: "\nFUNCTION %08X   %s   %s" % (a, n, m.group(0).strip("= ")), out, count=1)
    open(path, "w").write("PACK for %s\n%s" % (src, out)); return len(out)
def main():
    ap = argparse.ArgumentParser(); ap.add_argument("wave"); ap.add_argument("--min", type=int, default=0); ap.add_argument("--max", type=int, default=60)
    ap.add_argument("--budget", type=int, default=1500); ap.add_argument("--most", type=int, default=40); ap.add_argument("--count", type=int, default=9999); a = ap.parse_args()
    F = {int(k): v for k, v in json.load(open(R + "/work/an/facts.json")).items()}
    st = {int(r["addr"], 16): r for r in csv.DictReader(open(R + "/decomp/functions.tsv"), delimiter="\t")}
    nm = {int(r["addr"], 16): r for r in csv.DictReader(open(R + "/work/map/names.tsv"), delimiter="\t")}
    taken = set()
    for d, _, fs in os.walk(R + "/work/packs"):
        for f in fs:
            if f.endswith(".txt"): taken |= {int(x, 16) for x in re.findall(r"^FUNCTION ([0-9A-F]{8})", open(os.path.join(d, f)).read(), re.M)}
    order = [x for _, x in json.load(open(R + "/work/map/order.json"))]
    todo = [x for x in order if x not in taken and "piece_of" not in F[x] and st[x]["status"] == "todo" and st[x]["category"] in ("game", "secu") and a.min <= F[x]["n"] <= a.max]
    mod = lambda x: nm[x]["module"] if x in nm else "misc"
    packs, cur, cost = [], {}, {}
    for x in todo:                            # neighbours in link order, one module per pack
        m = mod(x); cur.setdefault(m, []); cost.setdefault(m, 0)
        if cur[m] and (cost[m] + F[x]["n"] > a.budget or len(cur[m]) >= a.most): packs.append((m, cur[m])); cur[m] = []; cost[m] = 0
        cur[m].append(x); cost[m] += F[x]["n"]
    packs += [(m, c) for m, c in cur.items() if c]
    packs.sort(key=lambda p: -sum(F[x]["called"] for x in p[1]) / len(p[1])); packs = packs[:a.count]
    d = R + "/work/packs/" + a.wave; os.makedirs(d, exist_ok=True); jobs, idx = [], []
    for i, (m, c) in enumerate(packs):
        cls = {}
        for x in c:
            k = nm[x]["class"].split("::")[-1] if x in nm and nm[x]["class"] != "-" else ""; cls[k] = cls.get(k, 0) + 1
        top = max(cls, key=cls.get); base = top if top and cls[top] * 2 > len(c) else m.capitalize()
        src = "decomp/%s/%s_%08X.cpp" % (m, re.sub(r"\W", "", base), c[0])
        def n(x):
            r = nm.get(x); return "-" if not r or r["name"] == "-" else (r["class"].split("::")[-1] + "_" if r["class"] != "-" else "") + r["name"] + (" (%s: %s)" % (r["conf"], r["note"]) if r["note"] else "")
        jobs.append(("%s/%03d.txt" % (d, i), src, [(x, n(x)) for x in c])); idx.append({"pack": "work/packs/%s/%03d.txt" % (a.wave, i), "src": src, "module": m, "n": len(c), "instr": sum(F[x]["n"] for x in c)})
        os.makedirs(R + "/decomp/" + m, exist_ok=True)
    with mp.get_context("fork").Pool(6) as p: sizes = p.map(write, jobs, chunksize=4)
    json.dump(idx, open(d + "/index.json", "w"), indent=0)
    print(len(packs), "packs,", sum(i["n"] for i in idx), "functions,", sum(i["instr"] for i in idx), "instructions; average text", sum(sizes) // max(1, len(sizes)), "bytes")
main()
