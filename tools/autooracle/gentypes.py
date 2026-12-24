#!/usr/bin/env python3
"""Build decomp/include/mh2/classes/*.h from the two shared tables, so nobody hand-edits types.

decomp/types/classes.tsv: class, base, size (hex or ?), module, vtable (hex or -), note
decomp/types/fields.tsv:  class, offset (hex), type, name, note
Field types: int8_t..uint32_t, float, bool, char, T*, Vec3, Matrix, any known class, T[n].
A field that overlaps an earlier one is reported and left out. --check only reports.
"""
import csv, os, re, sys, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
T = os.path.join(ROOT, "decomp", "types"); OUT = os.path.join(ROOT, "decomp", "include", "mh2", "classes")
PRIM = {"int8_t": 1, "uint8_t": 1, "bool": 1, "char": 1, "int16_t": 2, "uint16_t": 2, "wchar_t": 2, "int32_t": 4, "uint32_t": 4, "float": 4,
        "int64_t": 8, "uint64_t": 8, "double": 8, "Vec2": 8, "Vec3": 12, "Vec4": 16, "Quat": 16, "Matrix": 64}
rd = lambda f: list(csv.DictReader(open(os.path.join(T, f)), delimiter="\t", quoting=csv.QUOTE_NONE))
ident = lambda s: re.sub(r"\W+", "_", s).strip("_")

KW = set("goto delete new class this switch case default do while for if else int char float double short long void bool true false static const enum struct union register auto operator private public template typename namespace using virtual return break continue sizeof signed unsigned volatile try catch throw and or not xor near far".split())

def main():
    cl, order, probs = {}, [], []
    for r in rd("classes.tsv"):
        n = ident(r["class"])
        if n in PRIM: continue               # plain types live in mh2/math.h
        if n in cl:
            o = cl[n]
            for k in ("base", "size", "vtable"):
                if r[k] not in ("", "?", "-") and o[k] in ("", "?", "-"): o[k] = r[k]
                elif r[k] not in ("", "?", "-") and r[k] != o[k]: probs.append("class %s: %s %s vs %s" % (n, k, o[k], r[k]))
            continue
        cl[n] = dict(r); order.append(n)
    fields = collections.defaultdict(dict)
    for r in rd("fields.tsv"):
        n = ident(r["class"])
        if n in PRIM: continue
        if n not in cl: cl[n] = {"class": n, "base": "-", "size": "?", "module": "misc", "vtable": "-", "note": ""}; order.append(n)
        try: off = int(r["offset"], 16)
        except ValueError: probs.append("bad offset %r" % r); continue
        fields[n].setdefault(off, r)
    size, need = {}, collections.defaultdict(set)
    def tsize(t, me):
        t = t.replace("::", "_").replace("const ", "").replace("struct ", "").strip()
        m = re.match(r"^(.*?)\s*((?:\[\w+\])*)$", t); b, dims = m.group(1), re.findall(r"\[(\w+)\]", m.group(2))
        k = 1
        for d in dims: k *= int(d, 0)
        if b.endswith("*"): return 4 * k, b, dims
        if b in PRIM: return PRIM[b] * k, b, dims
        b = ident(b)
        if b in cl and b != me:
            z = layout(b)
            if z: need[me].add(b); return z * k, b, dims
        return None, b, dims
    done, busy, text = {}, set(), {}
    def layout(n):
        if n in done: return done[n]
        if n in busy: return None
        busy.add(n); c = cl[n]
        want = int(c["size"], 16) if re.fullmatch(r"(0x)?[0-9A-Fa-f]+", c["size"]) else None
        base = ident(c["base"]) if c["base"] not in ("", "-", "?") else None
        bs = layout(base) if base in cl and base != n else None
        if bs and want and bs > want: probs.append("%s: base %s is bigger" % (n, base)); bs = None
        pos, body, chk = 0, [], []
        fs = dict(fields[n])
        if bs: pos = bs; need[n].add(base)
        elif base in cl:                      # base size unknown: carry its fields along
            for o, r in fields[base].items(): fs.setdefault(o, r)
        if not bs and (c["vtable"] not in ("", "-", "?") or (base in cl and cl[base]["vtable"] not in ("", "-", "?"))): fs[0] = {"type": "void**", "name": "vtable", "note": ""}
        used = set()
        for o in sorted(fs):
            r = fs[o]
            if bs and o < bs: continue
            z, b, dims = tsize(r["type"], n)
            nm = ident(r["name"]) or "field_%X" % o
            if nm in KW or nm[0].isdigit() or nm in cl: nm = "m_" + nm
            if nm in used: nm = "%s_%X" % (nm, o)
            if z is None: probs.append("%s+%X: type %r unknown or unsized" % (n, o, r["type"])); continue
            if o < pos: probs.append("%s+%X %s overlaps the field before it" % (n, o, nm)); continue
            if want and o + z > want: probs.append("%s+%X %s is past the size %X" % (n, o, nm, want)); continue
            al = 1 if b in ("int8_t", "uint8_t", "bool", "char") else 2 if b in ("int16_t", "uint16_t", "wchar_t") else 4
            if o % al: probs.append("%s+%X %s misaligned" % (n, o, nm)); continue
            if o > pos: body.append("    uint8_t unk_%X[0x%X];" % (pos, o - pos))
            for x in re.findall(r"[A-Za-z_]\w*", b):
                if x in cl and x not in need[n]: need[n].add("*" + x)
            body.append("    %s %s%s;%s" % (b, nm, "".join("[%s]" % d for d in dims), "  // " + r["note"][:90] if r.get("note") else ""))
            chk.append("MH2_OFFSET(%s, %s, 0x%X);" % (n, nm, o)); used.add(nm); pos = o + z
        if want and want > pos: body.append("    uint8_t unk_%X[0x%X];" % (pos, want - pos)); pos = want
        if want: chk.append("MH2_SIZE(%s, 0x%X);" % (n, want))
        done[n] = want
        busy.discard(n)
        text[n] = (bs and base, body, chk, c)
        return want
    for n in order: layout(n)
    unk = set()
    for n in order:
        for r in fields[n].values():
            for x in re.findall(r"([A-Za-z_]\w*)\s*\*", r["type"].replace("::", "_")):
                if x not in PRIM and x not in ("void", "const") and x not in cl: unk.add(x)
    print("%d classes, %d fields, %d problems" % (len(cl), sum(map(len, fields.values())), len(probs)))
    for x in probs[:200]: print("  " + x)
    if "--check" in sys.argv: return
    os.makedirs(OUT, exist_ok=True)
    keep = set()
    fwd = "".join("struct %s;\n" % x for x in sorted(set(cl) | unk))
    L = ["// Generated by tools/autooracle/gentypes.py from decomp/types/. Do not edit.\n#pragma once\n#include \"../types.h\"\n#include \"../math.h\"\n" + fwd]
    open(os.path.join(OUT, "forward.h"), "w").write("".join(L)); keep.add("forward.h")
    for n in order:
        base, body, chk, c = text[n]
        inc = sorted(x for x in need[n] if x[0] != "*")
        s = "// Generated by tools/autooracle/gentypes.py from decomp/types/. Do not edit.\n#pragma once\n#include \"forward.h\"\n" + "".join('#include "%s.h"\n' % x for x in inc)
        s += "\n// %s%s%s\n" % (c["class"], "  vtable 0x" + c["vtable"] if c["vtable"] not in ("", "-", "?") else "", "  " + c["note"] if c.get("note") else "")
        if done[n] is None: s += "// Size not known yet: use through pointers only.\n"
        s += "struct %s%s%s {\n%s\n};\n%s\n" % ("__attribute__((packed)) " if done[n] and done[n] % 4 else "", n, " : " + base if base else "", "\n".join(body), "\n".join(chk))
        open(os.path.join(OUT, n + ".h"), "w").write(s); keep.add(n + ".h")
    open(os.path.join(OUT, "all.h"), "w").write("#pragma once\n" + "".join('#include "%s.h"\n' % n for n in order)); keep.add("all.h")
    flat = {}
    def fl(n):
        if n in flat: return flat[n]
        flat[n] = {}
        base = text[n][0] if n in text else None
        d = dict(fl(base)) if base else {}
        for l in text[n][2]:
            m = re.match(r"MH2_OFFSET\(\w+, (\w+), 0x([0-9A-F]+)\);", l)
            if m: d[int(m.group(2), 16)] = [next(re.match(r"\s*(.+?) %s(\[.*\])?;" % m.group(1), b).group(1, 2) for b in text[n][1] if re.search(r" %s(\[|;)" % m.group(1), b)), m.group(1)]
        flat[n] = d; return d
    import json
    for n in order: fl(n)
    os.makedirs(os.path.join(ROOT, "work", "map"), exist_ok=True)
    json.dump({n: {str(o): [t[0], t[1] or "", nm] for o, (t, nm) in d.items()} for n, d in flat.items()}, open(os.path.join(ROOT, "work", "map", "layout.json"), "w"))
    for f in os.listdir(OUT):
        if f not in keep: os.unlink(os.path.join(OUT, f))
main()
