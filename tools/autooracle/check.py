#!/usr/bin/env python3
"""Fast local check of decompiled files before they go to the oracle (compiles, runs nothing).

    work/.venv/bin/python tools/autooracle/check.py FILE.cpp [...] [--pack PACK]

Compiles for 32-bit (as the oracle does) and 64-bit, and compares every `// @fn` and
`// @abi` line with what the machine code shows. --pack also demands that every function
listed in that work pack is present. Exit 0 = ready for the oracle.
"""
import csv, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import oracle as O

def sig(abi):
    regs = {r for r, _ in abi[1] if r in O.REGS}
    st = [int(r[1:]) for r, _ in abi[1] if r not in O.REGS]
    return regs, st

def main():
    av = sys.argv[1:]
    pack = av[av.index("--pack") + 1] if "--pack" in av else None
    files = [a for a in av if a.endswith((".cpp", ".cc"))]
    w = O.World(); bad = 0; have = set()
    O.load_abis(w)
    def err(p, m, warn=False):
        nonlocal bad
        print("%s %s: %s" % ("note " if warn else "ERROR", os.path.relpath(p, O.ROOT), m)); bad += not warn
    for p in files:
        p = os.path.abspath(p); src = open(p, encoding="utf-8").read()
        for pat, why in ((r"\b(__asm|asm\s*\(|asm\s+volatile)", "inline assembly"), (r"#\s*pragma\s+(GCC|clang|warning)", "warning pragma"),
                         (r"MH2_ORACLE", "test-only code"), (r"\bFUN_[0-9a-f]{8}|\bDAT_[0-9a-f]{8}|\bundefined[1248]?\b|\bparam_\d|\bin_ECX|\b[a-z]{1,3}Var\d+\b|\blocal_[0-9a-f]+\b", "raw decompiler names")):
            m = re.search(pat, src)
            if m: err(p, "%s is not allowed (%r)" % (why, m.group(0)))
        w.local = {}
        fns, abis = O.annotations(p)
        w.local = {w.canon(a): v for a, v in abis.items()}
        o = O.Obj(p, w)
        if o.err: err(p, "32-bit compile failed:\n" + o.err[:3000]); continue
        r = subprocess.run([O.CLANG, "-target", "x86_64-unknown-linux-gnu", "-std=c++17", "-fsyntax-only", "-ffreestanding", "-fno-builtin", "-fms-extensions",
                            "-Wno-everything", "-Werror=int-to-pointer-cast", "-Werror=pointer-to-int-cast", "-Werror=void-pointer-to-int-cast", "-Werror=int-to-void-pointer-cast", "-I", os.path.join(O.ROOT, "decomp/include"), p], capture_output=True, text=True)
        if r.returncode: err(p, "64-bit compile failed (keep pointers in pointer types or uintptr_t):\n" + r.stderr[:2500])
        o.unknown = {s for s in o.unknown if not re.match(r"_*(asan|ubsan)_", s)}      # the test build's own helpers
        if o.unknown: err(p, "symbols without an address suffix: " + ", ".join(sorted(o.unknown)[:10]))
        own = {a for a, _, _ in fns}
        for a, ln, _ in fns:
            c = w.canon(a); have |= {a, c}
            f = w.facts.get(c)
            if f is None or "piece_of" in f: err(p, "line %d: %08X is not a function" % (ln, a)); continue
            if not any(re.search("_%08X$" % a, s) for s in o.syms): err(p, "line %d: no extern \"C\" function named *_%08X" % (ln, a))
        lim = src.split("\n")
        for a, abi in abis.items():
            c = w.canon(a); f = w.facts.get(c)
            if f is None: err(p, "%08X in @abi is not a function" % a); continue
            regs, st = sig(abi); mine = a in own; k = "@fn" if mine else "@abi"
            miss = {r for r in f["regs"] if r in O.REGS and r not in ("ebp", "esp")} - regs
            if miss: err(p, "%s %08X: the code reads %s before writing it, but it is not declared (if it is only saved or overwritten, ignore this note)" % (k, a, ",".join(sorted(miss))), True)
            if f["retn"] and (max(st) + 1 if st else 0) > f["retn"] // 4: err(p, "%s %08X: declares %d stack words but the function pops %d" % (k, a, max(st) + 1, f["retn"] // 4))
            ms = [int(s) for s in f["slots"] if int(s) not in st]
            if ms: err(p, "%s %08X: reads stack slot(s) %s that are not declared" % (k, a, ms), True)
            if abi[0] == "void" and f["eax_used"] * 10 > f["called"]: err(p, "%s %08X: declared void but %d of %d callers read eax" % (k, a, f["eax_used"], f["called"]), not mine)
            if abi[0] not in ("void", "eax", "al", "ax", "st0", "edxeax"): err(p, "%s %08X: return kind %r" % (k, a, abi[0]))
            if f["st0_used"] and abi[0] != "st0": err(p, "%s %08X: callers use a float result" % (k, a), True)
            if not mine and c in w.abi and sig(w.abi[c]) != sig(abi): err(p, "@abi %08X disagrees with its own file (%s)" % (a, w.abi[c]))
        for key in o.ext:                    # every callee needs a known ABI
            if key[0] == "fn":
                c = w.canon(key[1])
                if c not in w.facts: err(p, "calls %08X, which is not a function" % key[1])
    if pack:
        want = re.findall(r"^FUNCTION ([0-9A-F]{8})", open(pack).read(), re.M)
        skipped = set(re.findall(r"//\s*@skip\s+0x([0-9A-Fa-f]{8})\s+\S+", "\n".join(open(f).read() for f in files)))
        skipped = {s.upper() for s in skipped}
        m = [x for x in want if int(x, 16) not in have and x not in skipped]
        if m: print("ERROR missing from the pack: " + " ".join(m)); bad += 1
        print("%d of %d functions of the pack present, %d skipped" % (len([x for x in want if int(x, 16) in have]), len(want), len(skipped)))
    print("OK" if not bad else "%d errors" % bad)
    sys.exit(bool(bad))
main()
