#!/usr/bin/env python3
"""Everything known about functions, for whoever decompiles or reviews them.

    work/.venv/bin/python tools/autooracle/show.py ADDR [ADDR ...] [--asm] [--no-c]

Prints ABI facts, callers and callees with their names, Ghidra's draft (from the ignored
work/ folder) and, with --asm, the disassembly with SecuROM's jumps followed.
"""
import json, os, re, struct, sys, csv
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import analyze as A
ROOT = A.ROOT
FULL = os.path.join(ROOT, "work", "ghidra", "full", "Manhunt2_nosecu.exe")

_C = {}
def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    args = [a for a in argv if not a.startswith("--")]
    if not _C: load()
    F, names, protos, idx, code, lines = (_C[k] for k in ("F", "names", "protos", "idx", "code", "lines"))
    dossiers(argv, args, F, names, protos, idx, code, lines)

def load():
    F = {int(k): v for k, v in json.load(open(os.path.join(ROOT, "work", "an", "facts.json"))).items()}
    names = {int(r["addr"], 16): r["name"] for r in csv.DictReader(open(os.path.join(ROOT, "decomp", "functions.tsv")), delimiter="\t") if r["name"]}
    for r in csv.DictReader(open(os.path.join(ROOT, "decomp", "crt.tsv")), delimiter="\t"):
        names.setdefault(int(r["addr"], 16), r["name"])
    p = os.path.join(ROOT, "work", "map", "names.tsv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p), delimiter="\t"):
            if r["name"] != "-": names.setdefault(int(r["addr"], 16), (r["class"].split("::")[-1] + "_" if r["class"] != "-" else "") + r["name"])
    p = os.path.join(ROOT, "work", "map", "protos.tsv"); protos = {}
    if os.path.exists(p):
        for l in open(p):
            t = l.rstrip("\n").split("\t"); protos[int(t[0], 16)] = t[1]
    idx = {int(l.split("\t")[0], 16): l.split("\t") for l in open(os.path.join(FULL, "decompiled.idx")) if l[0] == "0"}
    vts = {int(c["vtable"], 16): "vtable of " + c["class"] for c in json.load(open(os.path.join(ROOT, "work/map/classes.json")))}
    _C.update(F=F, names=names, protos=protos, idx=idx, code=A.Code(), vts=vts, iat=imports(),
              lines=open(os.path.join(FULL, "decompiled.c"), errors="replace").read().split("\n"))

def imports():
    import oracle
    w = oracle.World.__new__(oracle.World); c = A.Code(); w.img = bytes(c.img); w.imports(); return w.iat

def dossiers(argv, args, F, names, protos, idx, code, lines):
    def canon(a):
        n = 0
        while "thunk" in F.get(a, {}) and n < 20:
            a = F[a]["thunk"]; n += 1
        return a
    nm = lambda a: "%08X%s" % (a, "(" + names[a] + ")" if a in names else "")
    for s in args:
        a = int(s, 16); b = canon(a); f = F.get(b)
        if f is None:
            print("== %08X is not a tracked function" % a); continue
        if "piece_of" in f:
            print("== %08X is a piece of %08X" % (a, f["piece_of"])); continue
        print("=" * 20, nm(a), "" if a == b else "-> body at " + nm(b))
        print("size %d, %d instructions, ret N=%d, registers read on entry: %s, stack slots(slot:[access sizes],float): %s" % (
            f["size"], f["n"], f["retn"], ",".join(f["regs"]) or "none", " ".join("s%s:%s%s" % (k, v[0], "f" if v[1] else "") for k, v in f["slots"].items()) or "none"))
        print("callers read eax after %d of %d calls, st0 after %d, pass it on after %d; leaves a float in st0: %s" % (f["eax_used"], f["called"], f["st0_used"], f.get("passed_on", 0), "yes" if f["fret"] else "no"))
        cl = sorted({c for x in {a, b, *f["jumpers"]} for c in F.get(x, f)["callers"]})
        print("callers:", " ".join(nm(c) for c in cl[:12]), "..." if len(cl) > 12 else "")
        for c in dict.fromkeys(canon(x) for x in f["calls"] + f["tails"]):
            g = F.get(c, {})
            print("  calls %s  regs=%s ret N=%s slots=%s %s" % (nm(c), ",".join(g.get("regs", [])), g.get("retn"), ",".join(g.get("slots", {})), protos.get(c, "")))
        if "--no-c" not in argv:
            if b in idx:
                k, n = int(idx[b][2]), int(idx[b][3])
                print("-- Ghidra draft (a lead, not the truth)"); print("\n".join(lines[k - 1:k - 1 + n]))
        if "--asm" in argv:
            print("-- assembly")
            seen, leaders, tails, tables = A.walk(code, b, {k for k, v in F.items() if "piece_of" not in v})
            # follow order: fallthrough first, jumps to moved pieces inline
            done, order, q = set(), [], [b]
            rest = sorted(seen)
            while True:
                if not q:
                    rest = [x for x in rest if x not in done]
                    if not rest: break
                    q = [rest[0]]
                x = q.pop()
                while x in seen and x not in done:
                    i = seen[x]; done.add(x)
                    if i.mnemonic == "nop" and i.size == 1: x += 1; continue
                    if i.mnemonic == "jmp" and i.op_str.startswith("0x"):
                        t = int(i.op_str, 16)
                        if t in seen and t not in done: x = t; continue
                    note = ""
                    for op in i.operands:
                        v = (op.imm if op.type == 2 else op.mem.disp if op.type == 3 else 0) & 0xFFFFFFFF
                        if op.type == 2 and i.mnemonic == "call": note = nm(canon(v))
                        elif op.type == 3 and v in _C["iat"]: note = "import " + _C["iat"][v]
                        elif v in _C["vts"]: note = _C["vts"][v]
                        elif 0x638000 <= v < 0x7A1000:
                            raw = bytes(code.img[v - A.BASE:v - A.BASE + 60]); z = raw.split(b"\0")[0]
                            if len(z) > 3 and all(32 <= ch < 127 or ch in (10, 9, 13) for ch in z): note = repr(z.decode())
                            elif v < 0x685000 and i.mnemonic[0] == "f":
                                d = "qword" in i.op_str
                                note = repr(struct.unpack_from("<d" if d else "<f", raw)[0])
                    order.append("%s%08X  %-7s %s%s" % ("> " if x in leaders else "  ", x, i.mnemonic, i.op_str, "   ; " + note if note else ""))
                    x += i.size
            print("\n".join(order))
            for tb, n in tables.items():
                print("jump table %08X:" % tb, " ".join("%08X" % code.u32(tb + 4 * k) for k in range(n)))
if __name__ == "__main__": main()
