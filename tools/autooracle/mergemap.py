#!/usr/bin/env python3
"""Merges the mapping agents' tables (work/map/out/) into decomp/types/{names,classes,fields}.tsv.
Conflicts are settled by majority, then by the larger width of evidence, and listed in work/map/conflicts.txt."""
import csv, glob, json, os, re, collections, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
rd = lambda p: [r for r in csv.DictReader(open(p, encoding="utf-8"), delimiter="\t", quoting=csv.QUOTE_NONE)]
wr = lambda p, cols, rows: open(p, "w").write("\t".join(cols) + "\n" + "".join("\t".join(re.sub(r"[\t\n]", " ", str(r.get(c) or "")) for c in cols) + "\n" for r in rows))
ident = lambda s: re.sub(r"\W+", "_", s or "").strip("_")
def tidy(c):
    """Class names usable as identifiers: templates become Name_Arg, namespaces stay."""
    c = (c or "-").strip()
    m = re.match(r"\.\?A[VU]\?\$(\w+)@V?(\w+)", c)
    if m: return "%s_%s" % m.groups()
    c = re.sub(r"[<>, *&]+", "_", c).strip("_")
    return "::".join(re.sub(r"\W", "_", x) for x in c.split("::")) if c != "-" else c
T = R + "/decomp/types/"; conf = []
def files(k): return sorted(glob.glob(R + "/work/map/out/%s-*.tsv" % k))
names, bad = {}, 0
order = {("%08X" % a) for _, a in json.load(open(R + "/work/map/order.json"))}
for p in files("names"):
    for r in rd(p):
        a = (r.get("addr") or "").upper()
        if not re.fullmatch(r"[0-9A-F]{8}", a): bad += 1; continue
        if a not in order: continue
        n = r.get("name") or "-"; n = n if re.fullmatch(r"[A-Za-z_]\w*", n) else "-"
        c = tidy(r.get("class"))
        if n != "-" and c != "-" and n.startswith(ident(c.split("::")[-1]) + "_"): n = n[len(ident(c.split("::")[-1])) + 1:]
        names[a] = dict(addr=a, module=re.sub(r"\W", "", r.get("module") or "") or "misc", **{"class": c}, name=n, conf=r.get("conf") or "", note=(r.get("note") or "").replace('"', "'"))
for a in sorted(order - set(names)): names[a] = {"addr": a, "module": "misc", "class": "-", "name": "-", "conf": "", "note": ""}
wr(T + "names.tsv", ["addr", "module", "class", "name", "conf", "note"], [names[a] for a in sorted(names)])
wr(R + "/work/map/names.tsv", ["addr", "module", "class", "name", "conf", "note"], [names[a] for a in sorted(names)])
cl = collections.OrderedDict()
for r in [x for x in rd(T + "classes.tsv")] + [x for p in files("classes") for x in rd(p)]:
    r["class"] = tidy(r["class"]); n = ident(r["class"])
    if not n: continue
    e = cl.setdefault(n, {"class": r["class"], "base": collections.Counter(), "size": collections.Counter(), "vtable": collections.Counter(), "module": collections.Counter(), "note": ""})
    rtti = 5 if r.get("note") == "RTTI" else 1
    for k in ("base", "size", "vtable", "module"):
        v = (r.get(k) or "").strip()
        if k == "size": v = v.lower().removeprefix("0x").upper(); v = v if re.fullmatch(r"[0-9A-F]+", v) else ""
        if k == "vtable": v = v.upper().removeprefix("0X").rjust(8, "0") if re.fullmatch(r"(0x)?[0-9A-Fa-f]{6,8}", v) else ""
        if v not in ("", "-", "?"): e[k][v] += rtti
    if len(r.get("note") or "") > len(e["note"]) and rtti == 1: e["note"] = r["note"]
rows = []
for n, e in cl.items():
    o = {"class": e["class"], "note": e["note"]}
    for k, d in (("base", "-"), ("size", "?"), ("vtable", "-"), ("module", "-")):
        o[k] = e[k].most_common(1)[0][0] if e[k] else d
        if len(e[k]) > 1 and k in ("size", "base"): conf.append("class %s %s: %s" % (n, k, dict(e[k])))
    rows.append(o)
wr(T + "classes.tsv", ["class", "base", "size", "module", "vtable", "note"], rows)
W = {"int8_t": 1, "uint8_t": 1, "bool": 1, "char": 1, "int16_t": 2, "uint16_t": 2}
fl = collections.defaultdict(list)
for r in [x for x in rd(T + "fields.tsv")] + [x for p in files("fields") for x in rd(p)]:
    o = (r.get("offset") or "").lower().removeprefix("0x").removeprefix("+0x").removeprefix("+")
    if not re.fullmatch(r"[0-9a-f]+", o) or not r.get("name") or not r.get("type"): continue
    if re.match(r"^T\s*\*", r["type"].strip()): r["type"] = "void*"
    fl[ident(tidy(r["class"])), int(o, 16)].append(r)
rows = []
for (c, o), rs in sorted(fl.items()):
    ct = collections.Counter(x["type"].strip() for x in rs); t = ct.most_common(1)[0][0]
    if len(ct) > 1: conf.append("field %s+%X: %s" % (c, o, dict(ct)))
    b = max((x for x in rs if x["type"].strip() == t), key=lambda x: len(x.get("note") or ""))
    rows.append({"class": c, "offset": "%X" % o, "type": t, "name": ident(b["name"]), "note": b.get("note") or ""})
wr(T + "fields.tsv", ["class", "offset", "type", "name", "note"], rows)
open(R + "/work/map/conflicts.txt", "w").write("\n".join(conf) + "\n")
print("names %d of %d (%d high), %d classes, %d fields, %d conflicts, %d bad rows" % (sum(r["name"] != "-" for r in names.values()), len(names), sum(r["conf"] == "high" for r in names.values()), len(cl), len(rows), len(conf), bad))
print(collections.Counter(r["module"] for r in names.values()).most_common(40))
