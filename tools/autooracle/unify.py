#!/usr/bin/env python3
"""One name per address across decomp/: unify.py [--apply]

Files are written separately, so two of them may call 005C1AF0 by different names. That would not link.
Functions take the name their own file gives them; calls to a jump stub become calls to its target.
Globals and vtables take the name most files use (a longer one wins a tie). Then every declaration
a file repeats after renaming is left alone: they are only prototypes."""
import collections, glob, json, os, re, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
F = {int(k): v for k, v in json.load(open(R + "/work/an/facts.json")).items()}
def canon(a):
    n = 0
    while "thunk" in F.get(a, {}) and n < 20: a = F[a]["thunk"]; n += 1
    return a
TOK = re.compile(r"\b([A-Za-z_]\w*?)_([0-9A-F]{8})\b")
FN = re.compile(r"//\s*@fn\s+0x([0-9A-Fa-f]{8})[^\n]*\n(?:\s*//[^\n]*\n)*\s*extern \"C\"[^;{(]*?\b(\w+)_\1\s*\(", re.I)
src = {p: open(p, encoding="utf-8").read() for p in sorted(glob.glob(R + "/decomp/**/*.cpp", recursive=True))}
# the hand-written files of the first stage name types, functions and globals after one address: read them, never edit them
FIXED = {p for p, t in src.items() if "@fn 0x" not in t}
own, dup, votes = {}, [], collections.defaultdict(collections.Counter)
for p, s in src.items():
    for a, n in FN.findall(s):
        a = int(a, 16)
        if a in own and own[a][1] != p: dup.append((a, own[a][1], p))
        own.setdefault(a, (n, p))
    for n, a in set(TOK.findall(s)): votes[int(a, 16)][n] += 1
name, undefined = {}, collections.Counter()
for a, v in votes.items():
    c = canon(a)
    if c in F and "piece_of" not in F[c]:
        if c in own: name[a] = "%s_%08X" % (own[c][0], c)
        else:
            undefined[c] += sum(v.values()); w = votes.get(c, v) + v
            name[a] = "%s_%08X" % (max(w, key=lambda k: (w[k], len(k), k)), c)
    elif 0x638000 <= a < 0x7A5000:
        vt = [k for k in v if k.startswith("vt_")]
        pick = {k: v[k] for k in v if k.startswith(("g_", "vt_"))}
        if pick: name[a] = "%s_%08X" % (max(pick, key=lambda k: (pick[k], len(k), k)), a)
n = files = 0
for p, s in src.items():
    if p in FIXED: continue
    k = [0]
    def sub(m):
        t = name.get(int(m.group(2), 16))
        if t is None or t == m.group(0): return m.group(0)
        if m.start() >= 2 and s[m.start() - 2:m.start()] == "->" or s[m.start() - 1:m.start()] == ".": return m.group(0)
        k[0] += 1; return t
    t = TOK.sub(sub, s)
    # @abi lines of stubs follow their target
    t = re.sub(r"(//\s*@abi\s+0x)([0-9A-Fa-f]{8})", lambda m: m.group(1) + "%08X" % canon(int(m.group(2), 16)), t)
    if t != s:
        files += 1; n += k[0]
        if "--apply" in sys.argv: open(p, "w", encoding="utf-8").write(t)
print("%d names in %d files %s; %d functions called but not written yet; %d defined twice" % (n, files, "changed" if "--apply" in sys.argv else "would change", len(undefined), len(dup)))
for a, x, y in dup[:20]: print("  twice: %08X %s %s" % (a, os.path.relpath(x, R), os.path.relpath(y, R)))
print("  most wanted:", ", ".join("%08X(%s,%d)" % (a, F[a]["cat"], k) for a, k in undefined.most_common(12)))
