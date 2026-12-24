#!/usr/bin/env python3
"""Brings decompiled files and oracle results into the tracker.

    integrate.py [RESULT.json ...]

- Every `// @fn` in decomp/ becomes at least `readable`; a passing oracle result makes it `verified`.
  A result only counts for the exact source file it was run on (hash in the result); a file
  edited since then falls back to `readable` until it is tested again.
- Jump stubs and split-off pieces take the status of the function they belong to.
- decomp/oracle-results.tsv keeps the evidence. work/map/protos.tsv gets every known prototype.
"""
import csv, glob, hashlib, json, os, re, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(HERE)); sys.path.insert(0, os.path.join(R, "tools"))
from tracking import load, save, TRACK
RT = os.path.join(R, "decomp", "oracle-results.tsv"); COL = ["addr", "status", "cases", "coverage", "mode", "oracle", "file", "sha", "note"]
VERSION = int(re.search(r"^VERSION = (\d+)", open(os.path.join(HERE, "oracle.py")).read(), re.M).group(1))
FN = re.compile(r"//\s*@fn\s+0x([0-9A-Fa-f]{8})\s+(\w+\([^)]*\))[^\n]*\n(?:\s*//[^\n]*\n)*\s*extern \"C\"\s+([^{;]+?)\s*\{", re.M)
def main():
    F = {int(k): v for k, v in json.load(open(R + "/work/an/facts.json")).items()}
    res = {}
    if os.path.exists(RT): res = {r["addr"]: r for r in csv.DictReader(open(RT), delimiter="\t", quoting=csv.QUOTE_NONE)}
    for f in sys.argv[1:]:
        for r in json.load(open(f)):
            note = "; ".join(r.get("div") or []) or r.get("warn") or r.get("why") or ("missed " + " ".join(r["missed"]) if r.get("missed") else "")
            note = re.sub(r"/(?:home|Users)/[^\s\"']*/", "", note)  # never record local paths
            res[r["addr"]] = dict(addr=r["addr"], status=r["status"], cases=str(r.get("valid", 0)), coverage=str(r.get("cov", "")), mode=r.get("mode", ""), oracle=str(r.get("oracle", 1)), file=r["file"], sha=r.get("sha", ""), note=re.sub(r"\s+", " ", note)[:220])
    have, protos, sha, dup = {}, {}, {}, []
    for p in sorted(glob.glob(R + "/decomp/**/*.cpp", recursive=True)):
        s = open(p, encoding="utf-8").read(); rel = os.path.relpath(p, R); sha[rel] = hashlib.sha1(s.encode()).hexdigest()[:12]
        for m in FN.finditer(s):
            a = int(m.group(1), 16); sig = re.sub(r"\s+", " ", m.group(3))
            if a in have: dup.append("%08X in %s and %s" % (a, have[a][1], rel)); continue
            nm = re.search(r"(\w+)_%08X\s*\(" % a, sig, re.I)
            have[a] = (nm.group(1) if nm else "", rel); protos[a] = "%s;  // %s" % (sig, m.group(2))
    rows = load(TRACK); by = {int(r["addr"], 16): r for r in rows}; n = collections.Counter(); stale = 0
    for a, (nm, rel) in have.items():
        r = by[a]; t = res.get("%08x" % a); ok = t and t["status"] == "verified" and t["sha"] == sha[rel] and int(t.get("oracle") or 1) >= VERSION
        if t and t["sha"] != sha[rel]: stale += 1
        r.update(status="verified" if ok else "readable", name=nm if nm and not nm.startswith("Sub") else r["name"], file=rel)
    for a, r in by.items():                  # lifted before, no longer: start over
        if a not in have and r["file"].startswith("decomp/small/"): r.update(status="todo", file="")
    for a, r in by.items():
        f = F.get(a, {}); o = f.get("piece_of")
        if o is None and "thunk" in f:
            o, k = f["thunk"], 0
            while "thunk" in F.get(o, {}) and k < 20: o = F[o]["thunk"]; k += 1
        if o in by and o in have:
            r.update(status=by[o]["status"], file=by[o]["file"])
            if not r["name"]: r["name"] = ("part of " if "piece_of" in f else "stub of ") + "%08x" % o
    save(rows)
    with open(RT, "w") as f:
        f.write("\t".join(COL) + "\n")
        for k in sorted(res):
            if int(k, 16) in have: f.write("\t".join(res[k].get(c) or "" for c in COL) + "\n")
    os.makedirs(R + "/work/map", exist_ok=True)
    open(R + "/work/map/protos.tsv", "w").write("".join("%08X\t%s\n" % (a, p) for a, p in sorted(protos.items())))
    g = [r for r in rows if r["category"] in ("game", "secu")]; c = collections.Counter(r["status"] for r in g)
    real = [r for r in g if not {"thunk", "piece_of"} & set(F.get(int(r["addr"], 16), {}))]; d = collections.Counter(r["status"] for r in real)
    print("tracked game entries %d: %s" % (len(g), dict(c))); print("real functions %d: %s" % (len(real), dict(d)))
    print("instructions done %d of %d" % (sum(F[int(r["addr"], 16)]["n"] for r in real if r["status"] != "todo"), sum(F[int(r["addr"], 16)]["n"] for r in real)))
    print("oracle:", dict(collections.Counter(v["status"] for k, v in res.items() if int(k, 16) in have)), "stale", stale, "duplicates", dup[:5])
main()
