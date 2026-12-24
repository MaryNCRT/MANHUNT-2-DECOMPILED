#!/usr/bin/env python3
"""Merges work/proposals/*.tsv (what agents learned about classes) into decomp/types/, then regenerates headers.
Accepted: a field where nothing is known yet; a size where it is unknown; a name where there was none.
Everything that contradicts the tables is listed in work/map/proposal-conflicts.txt for a person or judge."""
import csv, glob, os, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T = R + "/decomp/types/"
rd = lambda p: list(csv.DictReader(open(p, encoding="utf-8"), delimiter="\t", quoting=csv.QUOTE_NONE))
def wr(p, cols, rows): open(p, "w").write("\t".join(cols) + "\n" + "".join("\t".join(str(r.get(c) or "") for c in cols) + "\n" for r in rows))
ident = lambda s: re.sub(r"\W+", "_", s or "").strip("_")
C, F, N = rd(T + "classes.tsv"), rd(T + "fields.tsv"), rd(T + "names.tsv")
cl = {ident(r["class"]): r for r in C}; fl = {(ident(r["class"]), int(r["offset"], 16)): r for r in F}; nm = {r["addr"]: r for r in N}
n = [0, 0, 0]; bad = []; done = R + "/work/proposals/merged"; os.makedirs(done, exist_ok=True)
for p in sorted(glob.glob(R + "/work/proposals/*.tsv")):
    for l in open(p, encoding="utf-8", errors="replace"):
        t = [x.strip() for x in l.rstrip("\n").split("\t")]
        try:
            if t[0] == "field" and len(t) >= 5:
                c, o = ident(t[1]), int(t[2].lower().removeprefix("0x"), 16); ty, name = t[3], ident(t[4]); note = (t[5] if len(t) > 5 else "")[:90]
                if not c or not name or re.match(r"^(T|word_t|undefined)", ty): continue
                k = fl.get((c, o))
                if k is None: fl[c, o] = {"class": c, "offset": "%X" % o, "type": ty, "name": name, "note": note}; n[0] += 1
                elif k["type"] != ty: bad.append("%s: %s+%X is %s %s, proposed %s %s (%s)" % (os.path.basename(p), c, o, k["type"], k["name"], ty, name, note))
                if c not in cl: cl[c] = {"class": c, "base": "-", "size": "?", "module": "-", "vtable": "-", "note": ""}
            elif t[0] == "size" and len(t) >= 3:
                c, z = ident(t[1]), t[2].upper().removeprefix("0X"); int(z, 16)
                r = cl.setdefault(c, {"class": c, "base": "-", "size": "?", "module": "-", "vtable": "-", "note": ""})
                if r["size"] in ("?", ""): r["size"] = z; n[1] += 1
                elif int(r["size"], 16) != int(z, 16): bad.append("%s: size of %s is %s, proposed %s" % (os.path.basename(p), c, r["size"], z))
            elif t[0] == "name" and len(t) >= 3:
                r = nm.get(t[1].upper().removeprefix("0X"))
                if r and re.fullmatch(r"[A-Za-z_]\w*", t[2]):
                    x = t[2]; k = ident(r["class"].split("::")[-1]) + "_"; x = x[len(k):] if x.startswith(k) else x
                    if r["name"] == "-" or r["conf"] != "high": r["name"] = x; r["note"] = (t[3] if len(t) > 3 else "")[:80]; n[2] += 1
        except (ValueError, IndexError): bad.append("%s: unreadable %r" % (os.path.basename(p), l[:80]))
    os.replace(p, done + "/" + os.path.basename(p))
wr(T + "classes.tsv", ["class", "base", "size", "module", "vtable", "note"], cl.values())
wr(T + "fields.tsv", ["class", "offset", "type", "name", "note"], [fl[k] for k in sorted(fl)])
wr(T + "names.tsv", ["addr", "module", "class", "name", "conf", "note"], N); wr(R + "/work/map/names.tsv", ["addr", "module", "class", "name", "conf", "note"], N)
open(R + "/work/map/proposal-conflicts.txt", "a").write("".join(b + "\n" for b in bad))
print("accepted: %d fields, %d sizes, %d names; %d conflicts" % (*n, len(bad)))
subprocess.run([sys.executable, R + "/tools/autooracle/gentypes.py"])
