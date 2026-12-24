#!/usr/bin/env python3
"""Automatic oracle: runs an original function and our C++ side by side in an emulator.

    .venv/bin/python tools/autooracle/oracle.py decomp/x/File.cpp [...] [--only ADDR] [--cases N] [--json OUT]

No test is written per function. Each case starts both versions from the same random
state, and any memory they read gets a value the first time it is read, the same value in
both. Afterwards these must agree: every byte written outside the stack, the order, targets
and arguments of every call, and the return value. Calls to other functions are not run
("stub" mode): both sides get the same made-up result, so each function is tested alone.
If that shows a difference, "real" mode runs the original callees instead; the function
passes if either mode has no divergence. The share of the original's basic blocks the
cases reached is recorded: a pass only counts as verified above the coverage bar.
See docs/AUTO-ORACLE.md.
"""
import argparse, csv, hashlib, json, math, os, random, re, struct, subprocess, sys, tempfile, time
import multiprocessing as mp

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import analyze as A
from unicorn import *
from unicorn.x86_const import *

VERSION = 3                                  # raise when the test gets stricter: older passes stop counting
CLANG = os.environ.get("MH2_CLANG", "/usr/lib/llvm-20/bin/clang++")
FLAGS = ("-target i686-pc-windows-msvc -std=c++17 -O1 -c -ffreestanding -fno-builtin -mno-sse -mno-sse2 -mno-mmx "
         "-fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-strict-aliasing -fwrapv -ffp-contract=off "
         # the game does read near address 0 when a pointer is null; keep our own null checks
         "-fno-delete-null-pointer-checks "
         "-fno-vectorize -fno-slp-vectorize -fms-extensions -DMH2_ORACLE -w "
         # separate globals may be neighbours in the original, and it indexes across them
         "-mllvm -disable-basic-aa "
         # address sanitizer's red zones only (no checks): they tell how big each stack buffer is
         "-fsanitize=address,bool -fsanitize-trap=bool -fno-sanitize-address-use-after-scope -fsanitize-address-use-after-return=never "
         "-mllvm -asan-instrument-reads=0 -mllvm -asan-instrument-writes=0 -mllvm -asan-instrument-atomics=0 "
         "-mllvm -asan-instrument-byval=0 -mllvm -asan-globals=0 "
         "-mllvm -asan-mapping-offset=0x78000000").split()
SHADOW = 0x78000000 + (0x0F000000 >> 3)
BASE = 0x400000
OURS, TRAP, STACK, STACK_SIZE = 0x10000000, 0x0E000000, 0x0F000000, 0x100000
IMPT = 0x0D000000
HEAP, HEAP_END = 0x20000000, 0x70000000
LOW_END = 0x100000
TOP = 0xFFF00000
SENT = TRAP + 0xFFF00
RETS_KEEP = TRAP + 0xDFE00     # ret, then the slot is free again
RETS = TRAP + 0xE0000          # ret N stubs
FRETS = TRAP + 0xE8000         # fld [slot]; ret N
FSLOT = TRAP + 0xDFFF0
DRET = TRAP + 0xDFF00
SP0 = STACK + 0xF0000
COVER_BAR = 0.90
MIN_CASES = 40
REGS = {"eax": UC_X86_REG_EAX, "ecx": UC_X86_REG_ECX, "edx": UC_X86_REG_EDX, "ebx": UC_X86_REG_EBX,
        "esi": UC_X86_REG_ESI, "edi": UC_X86_REG_EDI, "ebp": UC_X86_REG_EBP, "esp": UC_X86_REG_ESP}

# maths and 64-bit helpers of our side, computed here (the original runs its own copies)
def _i64(v):
    v &= (1 << 64) - 1
    return v - (1 << 64) if v >> 63 else v


def _tdiv(a, b):
    q = abs(a) // abs(b)
    return -q if (a < 0) != (b < 0) else q


PYF = {n: (getattr(math, n), 1) for n in ("sin", "cos", "tan", "sqrt", "exp", "log", "log10", "fabs", "acos", "asin", "atan")}
PYF.update(floor=(lambda x: float(math.floor(x)), 1), ceil=(lambda x: float(math.ceil(x)), 1),
           pow=(math.pow, 2), atan2=(math.atan2, 2), fmod=(math.fmod, 2))
PYI = {"_allmul": lambda a, b: a * b, "_alldiv": lambda a, b: _tdiv(_i64(a), _i64(b)), "_aulldiv": lambda a, b: a // b,
       "_allrem": lambda a, b: _i64(a) - _i64(b) * _tdiv(_i64(a), _i64(b)), "_aullrem": lambda a, b: a % b}
BLOCK = ("memcpy", "memmove", "memset")        # done here for both sides, so odd lengths cost nothing
CRT_FLAGS = [(0x7A1000, 0x7A1010), (0x79E77C, 0x79E804)]      # CPU and locale switches the C library reads
ATAN2 = (0x62383C, 0x623895, 0x6238B8, 0x61A184)     # reached from _CIatan2 and _CIfmod through a table
CRT_DATA = (0x6DC000, 0x6DDB90)


# ---------------------------------------------------------------- static data shared by all tests
def import_name(n):
    """A C identifier for an import: _BinkOpen@8 -> BinkOpen, ?stop@Channel@FMOD@@... -> FMOD_Channel_stop"""
    if n[0] == "?":
        p = n[1:].split("@@")[0].split("@")
        return "_".join(reversed(p)) if p[0][0] != "?" else re.sub(r"\W+", "_", n)
    m = re.match(r"^_(\w+)@\d+$", n)
    return m.group(1) if m else re.sub(r"\W", "_", n)


class World:
    def __init__(self):
        self.code = A.Code()
        self.img = bytes(self.code.img)
        self.facts = {int(k): v for k, v in json.load(open(os.path.join(ROOT, "work", "an", "facts.json"))).items()} \
            if os.path.exists(os.path.join(ROOT, "work", "an", "facts.json")) else make_facts()
        self.starts = {a for a, f in self.facts.items() if "piece_of" not in f}
        self.data = next((a, a + s) for n, a, s in self.code.secs if n == ".data")
        self.run_addrs, self.vararg, crtabi = set(), {}, {}
        self.crt = {}                      # name -> address, from decomp/crt.tsv
        p = os.path.join(ROOT, "decomp", "crt.tsv")
        if os.path.exists(p):
            for r in csv.DictReader(open(p), delimiter="\t"):
                self.crt[r["name"]] = int(r["addr"], 16)
                a = [] if r["args"] == "-" else r["args"].split(",")
                v = [x for x in a if x[:3] in ("fmt", "ptr")]
                crtabi[int(r["addr"], 16)] = (r["ret"], [(x, 0) for x in a if x not in v])
                if v:
                    self.vararg[int(r["addr"], 16)] = (v[0][:3], int(v[0][3:]))
                if r["kind"] == "run":
                    self.run_addrs.add(int(r["addr"], 16))
        self.blocks = {self.crt[n]: n for n in BLOCK if n in self.crt}
        self.abi = {}
        self.local = {}
        self.crtabi = crtabi
        self.canon_cache = {}
        self.imports()
        self.imgtrap = bytearray(self.img)
        for a in self.starts:
            f = self.facts[a]
            if a in self.run_addrs or f["cat"] == "import" and f["n"] == 1 or "thunk" in f:
                continue
            if self.in_run(a):
                continue
            self.imgtrap[a - BASE] = 0xCC
        self.imgtrap = bytes(self.imgtrap)

    def in_run(self, a):
        """Helpers inside the pure library functions (never patched)."""
        if not hasattr(self, "_run"):
            todo, seen = list(self.run_addrs) + [x for x in ATAN2 if x in self.facts], set()
            while todo:
                x = todo.pop()
                if x in seen or x not in self.facts or x in self.crtabi and x not in self.run_addrs:
                    continue
                seen.add(x)
                todo += self.facts[x]["calls"] + self.facts[x]["tails"]
            self._run = seen
        return a in self._run

    def helpers(self):
        """Every instruction of the pure library functions and of the import jumps."""
        if not hasattr(self, "_help"):
            self.in_run(0)
            self._help = {a for a, f in self.facts.items() if f["cat"] == "import" and f.get("n") == 1}
            for a in self._run:
                self._help |= set(A.walk(self.code, a, self.starts)[0])
        return self._help

    def canon(self, a):
        c = self.canon_cache.get(a)
        if c is None:
            c, n = a, 0
            while c in self.facts and "thunk" in self.facts[c] and n < 20:
                c = self.facts[c]["thunk"]
                n += 1
            self.canon_cache[a] = c
        return c

    def imports(self):
        d = self.img
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        rva = struct.unpack_from("<I", d, pe + 24 + 96 + 8)[0]
        self.iat = {}                      # slot address -> name
        args = {}
        p = os.path.join(ROOT, "decomp", "imports.tsv")
        if os.path.exists(p):
            for r in csv.DictReader(open(p), delimiter="\t"):
                args[import_name(r["name"])] = (r["conv"], int(r["words"]))
        self.imp_abi = args
        o = rva
        while True:
            oft, _, _, name, ft = struct.unpack_from("<IIIII", d, o)
            if not name:
                break
            dll = d[name:d.index(b"\0", name)].decode()
            k = 0
            while True:
                v = struct.unpack_from("<I", d, (oft or ft) + 4 * k)[0]
                if not v:
                    break
                if v >> 31:
                    n = "%s#%d" % (dll.lower().split(".")[0], v & 0xFFFF)
                else:
                    n = d[v + 2:d.index(b"\0", v + 2)].decode()
                self.iat[BASE + ft + 4 * k] = import_name(n)
                k += 1
            o += 20
        self.imp_list = sorted(set(self.iat.values()))
        self.imp_addr = {n: IMPT + 16 * i for i, n in enumerate(self.imp_list)}

    def default_abi(self, a):
        f = self.facts.get(a)
        if f is None:
            return ("eax", [])
        regs = [r for r in ("ecx", "edx", "eax", "esi", "edi") if r in f["regs"]]
        n = f["retn"] // 4
        if n == 0 and f["slots"]:
            n = max(int(k) for k in f["slots"]) + 1
            n = min(n, 16)
        args = [(r, 0) for r in regs]
        for i in range(n):
            sizes = f["slots"].get(str(i), [[4], False])[0]
            args.append(("s%d" % i, 1 if sizes == [1] else 2 if sizes == [2] else 0))
        return ("st0" if f["fret"] and (f["st0_used"] or not f["eax_used"]) else "eax", args)

    def abi_of(self, a):
        a = self.canon(a)
        return self.crtabi.get(a) or self.local.get(a) or self.abi.get(a) or self.default_abi(a)


def make_facts():
    sys.stderr.write("facts.json missing: running analyze.py\n")
    os.makedirs(os.path.join(ROOT, "work", "an"), exist_ok=True)
    A.main()
    return {int(k): v for k, v in json.load(open(os.path.join(ROOT, "work", "an", "facts.json"))).items()}


ANNOT = re.compile(r"^\s*//\s*@(fn|abi)\s+0x([0-9A-Fa-f]{8})\s+(\w+)\s*\(([^)]*)\)(.*)$")


def parse_args(s):
    out = []
    for t in s.replace(" ", "").split(","):
        if not t or t == "...":
            continue
        n, _, sz = t.partition(":")
        k = {"b": 1, "w": 2, "": 0}.get(sz)
        if k is None:                       # s2:3 = three words by value starting at s2
            i = int(n[1:])
            out += [("s%d" % (i + j), 0) for j in range(int(sz))]
        else:
            out.append((n, k))
    return out


def annotations(path):
    fns, abis = [], {}
    for n, line in enumerate(open(path, encoding="utf-8", errors="replace"), 1):
        m = ANNOT.match(line)
        if m:
            a = int(m.group(2), 16)
            abi = (m.group(3), parse_args(m.group(4)))
            abis[a] = abi
            if m.group(1) == "fn":
                inl = [int(x, 16) for x in re.findall(r"inline=([0-9A-Fa-fx,]+)", m.group(5)) for x in x.split(",")]
                fns.append((a, n, inl))
    return fns, abis


# ---------------------------------------------------------------- our side: compile and load a COFF object
CACHE = {}


def compile_one(path):
    fd, out = tempfile.mkstemp(suffix=".obj")
    os.close(fd)
    # every decompiled function becomes `weak`: the compiler may then not look inside it when another
    # function of the same file calls it, so the call stays a call the oracle can see
    src = re.sub(r'(//\s*@fn\s[^\n]*\n(?:\s*//[^\n]*\n)*\s*extern "C" )', r"\1__attribute__((weak)) ", open(path, encoding="utf-8").read())
    r = subprocess.run([CLANG, *FLAGS, "-I", os.path.join(ROOT, "decomp", "include"), "-I", os.path.dirname(path), "-x", "c++", "-", "-o", out],
                       input='#line 1 "%s"\n' % os.path.relpath(path, ROOT) + src, capture_output=True, text=True)
    d = b""
    if os.path.exists(out):                  # clang removes it when it fails
        d = open(out, "rb").read()
        os.unlink(out)
    return (r.stderr or "failed") if r.returncode else None, d


class Obj:
    def __init__(self, path, world):
        self.image, self.syms, self.fix, self.err = b"", {}, [], None
        if CACHE and path in CACHE:          # compiled once by the parent
            self.err, d = CACHE[path]
        else:
            self.err, d = compile_one(path)
        if self.err:
            return
        self.own = set(re.findall(r'//\s*@fn\s[^\n]*\n(?:\s*//[^\n]*\n)*\s*extern "C" [^({]*?(\w+)\s*\(', open(path, encoding="utf-8").read()))
        self.load(d, world)

    def load(self, d, w):
        _, ns, _, sp, nsym, _, _ = struct.unpack_from("<HHIIIHH", d, 0)
        strt = sp + 18 * nsym
        secs, addr = [], OURS
        img = bytearray()
        for i in range(ns):
            o = 20 + 40 * i
            nm = d[o:o + 8].rstrip(b"\0").decode("latin1")
            vs, va, rs, ro, rel, _, nrel, _, ch = struct.unpack_from("<IIIIIIHHI", d, o + 8)
            keep = not (ch & 0x02000800) and not nm.startswith(".debug") and nm not in (".llvm_addrsig",)
            while len(img) % 16:
                img.append(0)
            base = OURS + len(img)
            if keep:
                img += (d[ro:ro + rs] if not ch & 0x80 else b"\0" * rs)
            secs.append((base, rel, nrel, keep))
        syms, i, weak = [], 0, []
        table = [None] * nsym
        while i < nsym:
            o = sp + 18 * i
            raw = d[o:o + 8]
            if raw[:4] == b"\0\0\0\0":
                k = strt + struct.unpack_from("<I", raw, 4)[0]
                nm = d[k:d.index(b"\0", k)].decode("latin1")
            else:
                nm = raw.rstrip(b"\0").decode("latin1")
            val, sec, typ, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            table[i] = (nm, val, sec, cls)
            if sec > 0:
                self.syms.setdefault(nm, secs[sec - 1][0] + val)
            elif cls == 105 and aux:         # weak: its body sits under another symbol
                weak.append((nm, struct.unpack_from("<I", d, o + 18)[0]))
            i += 1 + aux
        for nm, k in weak:
            if table[k] and table[k][2] > 0:
                self.syms[nm] = secs[table[k][2] - 1][0] + table[k][1]
        self.ext = {}
        self.unknown = set()
        self.traps = {}
        ntrap = 0
        for base, rel, nrel, keep in secs:
            if not keep:
                continue
            for k in range(nrel):
                off, si, t = struct.unpack_from("<IIH", d, rel + 10 * k)
                nm, val, sec, cls = table[si]
                p = base - OURS + off
                cur = struct.unpack_from("<I", img, p)[0]
                fnsym = re.match(r"_?(\w+_[0-9A-Fa-f]{8})$", nm.replace(".weak.", "").replace(".default", ""))
                if sec > 0 and not (fnsym and fnsym.group(1) in self.own):
                    target = secs[sec - 1][0] + val
                    v = target
                else:
                    nm = "_" + fnsym.group(1) if fnsym else nm
                    if nm in self.syms and not (fnsym and fnsym.group(1) in self.own):
                        v = self.syms[nm]
                    else:
                        key, orig = self.resolve(nm, w)
                        if t == 20 or key[0] in ("icall", "imp", "py"):
                            if key[0] == "crt" and orig in w.run_addrs and orig not in w.blocks:
                                v = orig
                            else:
                                if key not in self.ext:
                                    self.ext[key] = TRAP + 16 * ntrap
                                    self.traps[TRAP + 16 * ntrap] = key
                                    ntrap += 1
                                v = self.ext[key]
                        else:
                            v = orig or 0
                if t == 6:
                    struct.pack_into("<I", img, p, (cur + v) & 0xFFFFFFFF)
                elif t == 20:
                    struct.pack_into("<I", img, p, (cur + v - (base + off + 4)) & 0xFFFFFFFF)
                elif t == 7:
                    struct.pack_into("<I", img, p, (cur + v - OURS) & 0xFFFFFFFF)
        self.image = bytes(img)

    def resolve(self, nm, w):
        s = nm[1:] if nm.startswith("_") else nm
        if s.startswith("__asan_mem"):
            s = s[7:]
        if s.startswith("oracle_icall"):
            return ("icall", s[12:]), None
        if s.startswith("imp_"):
            return ("imp", s[4:]), w.imp_addr.get(s[4:])
        if s.endswith("asan_handle_no_return"):
            return ("nop", s), None
        if s in ("_fltused", "fltused"):
            return ("abs", s), 0
        if s in PYF or s in PYI:
            return ("py", s), None
        if s.strip("_") == "chkstk":
            return ("chkstk", s), None
        if s in w.crt:
            return ("crt", s), w.crt[s]
        m = re.search(r"_([0-9A-Fa-f]{8})$", s)
        if m:
            a = int(m.group(1), 16)
            if a in w.facts and w.facts[a]["cat"] == "import":   # an import's jump stub
                i = w.code.ins(a)
                if i.mnemonic == "jmp" and i.operands[0].type == 3 and i.operands[0].mem.disp in w.iat:
                    n = w.iat[i.operands[0].mem.disp]
                    return ("imp", n), w.imp_addr[n]
            return ("fn", a), a
        self.unknown.add(s)
        return ("unknown", s), 0


# ---------------------------------------------------------------- one case
class Fault(Exception):
    pass


def h32(*k):
    return int.from_bytes(hashlib.blake2b(repr(k).encode(), digest_size=8).digest(), "little")


FLOATS = [0.0, 1.0, -1.0, 0.5, 2.0, -0.5, 0.25, 10.0, 100.0, -3.0, 0.1, 3.1415927, 1.5707964, 0.001, 255.0, 60.0, -100.0]


class Runner:
    def __init__(self, world, obj, addr, inline=()):
        self.w, self.obj, self.addr = world, obj, addr
        self.body = world.canon(addr)
        f = self.f = world.facts[self.body]
        self.abi = world.abi_of(addr)
        seen, leaders, tails, _ = A.walk(world.code, self.body, world.starts, set(inline))
        self.seen = self.insns = seen
        self.isreal, self.boolpar = False, ()
        self.isours, self.fvals, self.dlow, self.dhigh = False, set(), set(), set()
        self.blocks = {l for l in leaders if l in seen}
        self.blocks -= self.never(seen)
        self.inline = {world.canon(x) for x in inline} | set(inline)
        cs = [c for c in f["consts"]]
        self.pool = sorted({(c + d) & 0xFFFFFFFF for c in cs for d in (-1, 0, 1)}) or [0, 1]
        # values that reach a switch or range test: undo the adds and offsets before the compare
        adds, cmps = {0}, set()
        for i in seen.values():
            o = i.operands
            if i.mnemonic in ("add", "sub") and o[1].type == 2 and o[0].type == 1:
                v = o[1].imm if i.mnemonic == "add" else -o[1].imm
                adds.add(-v if abs(v) < 0x10000 else 0)
            elif i.mnemonic == "lea" and abs(o[1].mem.disp) < 0x10000 and i.reg_name(o[1].mem.base or 0) not in ("esp", "ebp"):
                adds.add(-o[1].mem.disp)
            elif i.mnemonic in ("inc", "dec"):
                adds.add(-1 if i.mnemonic == "inc" else 1)
            elif i.mnemonic == "cmp" and o[1].type == 2 and 1 < o[1].imm < 0x200:
                cmps.add(o[1].imm)
        self.combos = sorted({(k + a) & 0xFFFFFFFF for c in cmps for k in range(min(c + 2, 64)) for a in list(adds)[:8]}) or self.pool
        self.steps = sorted({abs(o[1].imm) for i in seen.values() for o in [i.operands]
                             if i.mnemonic in ("add", "sub") and o[1].type == 2 and i.reg_name(o[0].reg) != "esp" and 0 < abs(o[1].imm) < 0x4000}
                            | {o[1].mem.disp for i in seen.values() if i.mnemonic == "lea" for o in [i.operands] if 0 < o[1].mem.disp < 0x4000}) or [4]
        self.strs = [g for g in f["globs"] + f["consts"] if 0x638000 <= g < 0x684D00 and 32 <= world.img[g - BASE] < 127]
        self.fpool = list(FLOATS)
        for g in f["globs"]:
            if 0x638000 <= g < 0x684D00:
                v = struct.unpack_from("<f", world.img, g - BASE)[0]
                if v == v and 1e-6 < abs(v) < 1e7:
                    self.fpool += [v, v * 1.01, v * 0.99]
        self.uc, self.maxcalls = {}, 700
        self.isfloat = {}
        self.insn_kind, self.first, self.within, self.aims, self.seenops = {}, {}, {}, {}, []
        self.guards = self.guard_map()
        self.junk, self.unreal_in, self.pushed = False, False, set()
        self.selfarg = any(r == "ecx" for r, _ in self.abi[1])
        self.selfcall = any(i.mnemonic == "call" and i.operands[0].type == 2 and world.canon(i.operands[0].imm) == self.body for i in seen.values())

    def never(self, seen):
        """Blocks behind `lea r, [b + k]; test r, r; je`: they need an object at address -k."""
        order, out = sorted(seen), set()
        jumps = [(i.operands[0].imm, a) for a, i in seen.items() if i.mnemonic[0] == "j" and i.operands and i.operands[0].type == 2]
        for n, a in enumerate(order):
            i = seen[a]
            if i.mnemonic != "je" or i.operands[0].type != 2:
                continue
            t, r = i.operands[0].imm, None
            for b in reversed(order[max(0, n - 40):n]):
                j = seen[b]
                o = j.operands
                if j.mnemonic == "call" and r is not None and i.reg_name(r) in ("esi", "edi", "ebx", "ebp"):
                    continue
                if j.mnemonic in ("call", "ret") or j.mnemonic[0] == "j":
                    break
                if r is None:
                    if j.mnemonic in ("test", "cmp"):
                        if j.mnemonic == "cmp" or o[0].type != 1 or o[1].type != 1 or o[0].reg != o[1].reg or o[0].size != 4:
                            break
                        r = o[0].reg
                elif o and o[0].type == 1 and o[0].reg == r and j.mnemonic not in ("push", "test", "cmp"):
                    if (j.mnemonic == "lea" and o[1].mem.base and not o[1].mem.index and 0 < o[1].mem.disp < 0x4000
                            and j.reg_name(o[1].mem.base) not in ("esp", "ebp")):
                        before = [x for x in order if x < t]
                        if sum(x == t for x, _ in jumps) == 1 and before and seen[before[-1]].mnemonic in ("jmp", "ret"):
                            out.add(t)
                    break
        return out

    def guard_map(self):
        """conditional jump -> (compare before it, blocks it leads to)"""
        out, prev = {}, None
        for a in sorted(self.seen):
            i = self.seen[a]
            if i.mnemonic in ("cmp", "test"):
                prev = i
            elif i.mnemonic[0] == "j" and i.mnemonic != "jmp" and i.operands and i.operands[0].type == 2 and prev is not None and a - prev.address < 40:
                out[a] = (prev, (i.operands[0].imm, a + i.size))
            elif i.mnemonic == "call":
                prev = None
        return out

    def take_aim(self, covered, every=False):
        """Watch the compares that decide about blocks not reached yet."""
        self.aims, self.seenops = {}, []
        for i, to in self.guards.values():
            if every or any(t in self.blocks and t not in covered for t in to):
                self.aims[i.address] = i

    def aim(self, uc, i):
        """Both sides of a watched compare, as they are right now."""
        v = []
        for o in i.operands:
            if o.type == 1:
                r = i.reg_name(o.reg)
                full = {"al": "eax", "cl": "ecx", "dl": "edx", "bl": "ebx", "ax": "eax", "cx": "ecx", "dx": "edx", "bx": "ebx", "si": "esi", "di": "edi", "bp": "ebp"}.get(r, r)
                if full not in REGS:
                    return
                x = uc.reg_read(REGS[full])
            elif o.type == 2:
                x = o.imm
            else:
                m = o.mem
                a = m.disp + (uc.reg_read(REGS[i.reg_name(m.base)]) if m.base else 0) + (uc.reg_read(REGS[i.reg_name(m.index)]) * m.scale if m.index else 0)
                try:
                    x = int.from_bytes(uc.mem_read(a & 0xFFFFFFFF, o.size), "little")
                except UcError:
                    return
            v.append(x & ((1 << 8 * o.size) - 1))
        if len(v) == 2 and len(self.seenops) < 40:
            self.seenops.append((i.mnemonic, v[0], v[1], i.operands[0].size))

    def aimed(self, sites, rnd):
        """An input value that would turn a watched compare the other way: {site: value} or None."""
        if not self.seenops:
            return None
        mn, x, y, size = rnd.choice(self.seenops)
        full = (1 << 8 * size) - 1
        if mn == "test":
            want = [0, 1, y, ~y & full, full] if x != y or x else [1, 2, 0xFFFFFFFF & full]
            goals = [(x, w) for w in want]
        else:
            goals = [(x, y + d) for d in (0, 1, -1)] + [(y, x + d) for d in (0, 1, -1)]
            if size == 4 and rnd.random() < 0.7:         # a range: its end a few whole elements after its start
                k = rnd.randrange(4) * rnd.choice(self.steps)
                goals = [(y, x + k), (x, y + k), (y, x - k), (x, y - k)]
        have, want = rnd.choice(goals)
        near = []
        for key, sz, k in sites:
            v = self.known((key,))
            if v is None:
                continue
            for m in (0xFFFFFFFF, 0xFFFF, 0xFF):
                if m <= full and v & m == have & m or m == full and v & m == have:
                    near.append((key, v & ~m & 0xFFFFFFFF | want & m))
                    break
            else:
                d = (have - v) & 0xFFFFFFFF
                if size == 4 and (d < 0x4000 or d > 0xFFFFC000):
                    near.append((key, (want - d) & 0xFFFFFFFF))
        if not near:
            return None
        key, v = rnd.choice(near)
        return {("m", key) if isinstance(key, int) else key: v}

    # -- machine
    def machine(self, real):
        uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.mem_map(0, LOW_END, UC_PROT_READ | UC_PROT_WRITE)
        uc.mem_map(BASE, 0x3DA000, UC_PROT_ALL)
        uc.mem_map(IMPT, 0x10000, UC_PROT_ALL)
        uc.mem_map(TRAP, 0x100000, UC_PROT_ALL)
        uc.mem_map(STACK, STACK_SIZE, UC_PROT_READ | UC_PROT_WRITE)
        uc.mem_map(OURS, max(0x100000, (len(self.obj.image) + 0xFFFF) & ~0xFFFF), UC_PROT_ALL)
        uc.mem_map(SHADOW, 0x20000, UC_PROT_READ | UC_PROT_WRITE)
        uc.mem_map(HEAP, HEAP_END - HEAP, UC_PROT_READ | UC_PROT_WRITE)
        uc.mem_map(TOP, 0x100000 - 0x1000, UC_PROT_READ | UC_PROT_WRITE)
        img = bytearray(self.w.img if real else self.w.imgtrap)
        if True:
            for x, (_, _) in self.w.crtabi.items():
                if x not in self.w.run_addrs or x in self.w.blocks:
                    img[x - BASE] = 0xCC
        for x in {self.body, self.addr} | self.inline:
            img[x - BASE] = self.w.img[x - BASE]
        for slot, n in self.w.iat.items():
            struct.pack_into("<I", img, slot - BASE, self.w.imp_addr[n])
        self.pristine = bytes(img)
        uc.mem_write(BASE, bytes(img))
        uc.mem_write(IMPT, b"\xCC" * 0x10000)
        uc.mem_write(TRAP, b"\xCC" * 0x100000)
        for n in range(0, 256):
            uc.mem_write(RETS + 4 * n, b"\xC2" + struct.pack("<H", 4 * n))
            uc.mem_write(RETS_KEEP, b"\xC3")
            uc.mem_write(DRET, b"\xDD\x05" + struct.pack("<I", FSLOT) + b"\xC3")
            uc.mem_write(FRETS + 16 * n, b"\xD9\x05" + struct.pack("<I", FSLOT) + b"\xC2" + struct.pack("<H", 4 * n))
        uc.mem_write(OURS, self.obj.image)
        uc.hook_add(UC_HOOK_MEM_READ, self.on_read)
        uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write)
        uc.hook_add(UC_HOOK_INTR, self.on_intr)
        uc.hook_add(UC_HOOK_BLOCK, self.on_block, begin=BASE + 0x1000, end=0x7DA000)
        for i, _ in self.guards.values():
            uc.hook_add(UC_HOOK_CODE, self.on_guard, begin=i.address, end=i.address)
        return uc

    def on_guard(self, uc, a, size, _):
        i = self.aims.get(a)
        if i is not None and not self.isours:
            self.aim(uc, i)

    def on_intr(self, uc, no, _):
        self.stop = ("int", no)
        uc.emu_stop()

    def on_block(self, uc, a, size, _):
        w = self.within.get((a, size))
        if w is None:                        # the emulator runs on into a block that is also a jump target
            w = self.within[a, size] = [a] + [b for b in self.blocks if a < b < a + size]
        self.cov.update(w)
        if a not in self.insns and a not in self.w.starts and not self.isreal and a not in self.w.helpers():
            self.xpage = True                # a made-up function pointer led into the middle of real code
            uc.emu_stop()

    # -- memory: undefined bytes get their value when first read
    def region(self, a):
        if STACK <= a < STACK + STACK_SIZE:
            return "stack"
        if HEAP <= a < HEAP_END or a < LOW_END or a >= TOP:
            return "heap"
        lo, hi = self.w.data
        if lo <= a < hi:
            return "data"
        return None

    def odd(self, a, size, write):
        """An address no real run uses: near 0, misaligned, or a write into code or constants."""
        if a < 0x10000 or a >= TOP or a & 3 and size == 4 or write and BASE <= a < 0x684D00:
            self.unreal_in = True

    def on_write(self, uc, acc, a, size, val, _):
        d = self.defined
        if not self.isours:
            if self.selfarg and (self.argvals.get(("arg", "ecx"), HEAP) >= TOP or self.argvals.get(("arg", "ecx"), HEAP) < 0x10000):
                self.unreal_in = True
            if STACK <= a < STACK + STACK_SIZE:
                if size == 4 and acc and self.byte_at(uc.reg_read(UC_X86_REG_EIP)) == 0x51:
                    self.pushed.add(a)       # `push ecx` is how MSVC reserves one local
                else:
                    self.pushed -= set(range(a - 3, a + size))
            else:
                self.odd(a, size, True)
        if size >= 4 and acc and not self.isours:
            k = self.kind_at(uc.reg_read(UC_X86_REG_EIP))
            if k == "f" and size == 4:
                self.fvals.add(val & 0xFFFFFFFF)
            elif k == "F" and size == 8:
                self.dlow.add(val & 0xFFFFFFFF)
                self.dhigh.add(val >> 32 & 0xFFFFFFFF)
        if a & 3 and (a & 0xFFF) > 0xFF8 or (a & 0xFFF) < 4 and a & 3:
            self.xpage = True                # split accesses at a page edge are not emulated reliably
        if STACK <= a < STACK + STACK_SIZE:
            sd, sw = self.sdef, self.sw
            for i in range(a, a + size):
                sd.add(i)
                sw.add(i)
            return
        if SHADOW <= a < SHADOW + 0x20000:
            return
        if OURS <= a < OURS + 0x1000000 or TRAP <= a < TRAP + 0x100000:
            self.ourswrite = True
            return
        for i in range(a, a + size):
            d.add(i)
        if a & 3 and size == 4:
            self.unal.add(a)
        w = self.written
        for i in range(a & ~3, a + size, 4):
            if i not in w:
                # a partial write to an undefined word: give the rest its value now
                self.need(uc, i, 4, a, size)
                w.add(i)

    def need(self, uc, a, size, wa, ws):
        for i in range(a, a + size):
            if not (wa <= i < wa + ws) and i not in self.defined:
                self.fill(uc, a, size, "d")
                return

    def byte_at(self, eip):
        b = self.first.get(eip)
        if b is None:
            try:
                b = self.first[eip] = self.cur.mem_read(eip, 1)[0]
            except UcError:
                b = 0
        return b

    def kind_at(self, eip):
        k = self.insn_kind.get(eip)
        if k is None:
            try:
                b = bytes(self.cur.mem_read(eip, 4))
            except UcError:
                return "d"
            i = 0
            while b[i] in (0x66, 0xF3, 0xF2, 0x64, 0x2E, 0x3E) and i < 2:
                i += 1
            if b[i] in (0xD8, 0xD9):
                k = "f"
            elif b[i] in (0xDC, 0xDD):
                k = "F"
            elif b[0] in (0xF3, 0xF2) and b[1] == 0x0F:
                k = "f" if b[0] == 0xF3 else "F"
            else:
                k = "d"
            self.insn_kind[eip] = k
        return k

    def on_read(self, uc, acc, a, size, val, _):
        if a & 3 and ((a & 0xFFF) > 0xFF8 or (a & 0xFFF) < 4):
            self.xpage = True
        if STACK <= a < STACK + STACK_SIZE:
            if a in self.sdef or a >= SP0 + 0x400:
                return
            self.stack_fill(uc, a, size)
            return
        if not self.isours:
            self.odd(a, size, False)
        d = self.defined
        for i in range(a, a + size):
            if i not in d:
                break
        else:
            return
        r = self.region(a)
        if r is None:
            return
        k = self.kind_at(uc.reg_read(UC_X86_REG_EIP)) if size >= 4 else "d"
        self.fill(uc, a, size, k)

    def fill(self, uc, a, size, k):
        r = self.region(a)
        if r is None:
            return
        off = a - BASE
        if r == "data" and any(lo <= a < hi for lo, hi in CRT_FLAGS):
            for i in range(a, a + size):
                self.defined.add(i)
            return
        if r == "data" and (not self.wild or CRT_DATA[0] <= a < CRT_DATA[1]):
            w0 = a & ~3
            n = ((a + size + 3) & ~3) - w0
            if any(self.w.img[w0 - BASE:w0 - BASE + n]):
                for i in range(a, a + size):
                    self.defined.add(i)
                return
        f = self.fills
        if any(i not in f for i in range(a, a + size)):
            v = self.value(("m", a), size, k)
            for i in range(size):
                f.setdefault(a + i, v[i])
            self.sites.append((a, size, k))
        cur = bytearray(uc.mem_read(a, size))
        for i in range(size):
            if a + i not in self.defined:
                cur[i] = f[a + i]
                self.defined.add(a + i)
        uc.mem_write(a, bytes(cur))

    def stack_fill(self, uc, a, size):
        """Stack bytes nobody wrote: zero, or a stubbed callee's output if it was handed a pointer here."""
        best = None
        for p, tag in self.outs.items():
            if p <= a < p + 0x400 and (best is None or p > best[0]):
                best = (p, tag)
        v = (b"\x5B" if self.junk else b"\0") * size
        if best:
            k = self.kind_at(uc.reg_read(UC_X86_REG_EIP)) if size >= 4 else "d"
            key = ("o", best[1], a - best[0])
            f = self.fills
            if any((key[1], key[2] + i) not in f for i in range(size)):
                x = self.value(key, size, k)
                for i in range(size):
                    f.setdefault((key[1], key[2] + i), x[i])
                self.sites.append((key, size, k))
            v = bytes(f[(key[1], key[2] + i)] for i in range(size))
        cur = bytearray(uc.mem_read(a, size))
        for i in range(size):
            if a + i not in self.sdef:
                cur[i] = v[i]
                self.sdef.add(a + i)
        uc.mem_write(a, bytes(cur))

    def value(self, key, size, k):
        """A plausible value: pointer, small number, float, constant the function compares with..."""
        ov = self.over.get(key)
        if ov is not None:
            return (ov & ((1 << 64) - 1)).to_bytes(8, "little")[:size] if size <= 8 else (ov & 0xFFFFFFFF).to_bytes(4, "little") * (size // 4 + 1)
        h = h32(self.seed, key)
        sel, x = h % 100, h >> 8
        if k == "f" and size == 4:
            return struct.pack("<f", self.flt(sel, x))
        if k == "F" and size == 8:
            return struct.pack("<d", self.flt(sel, x))
        if size == 1:
            v = x % 3 if sel < 45 else 0 if sel < 55 else self.pool[x % len(self.pool)] if sel < 80 else x
            return bytes([v & 255])
        if size == 2:
            v = x % 5 if sel < 45 else 0 if sel < 55 else self.pool[x % len(self.pool)] if sel < 80 else x
            return struct.pack("<H", v & 0xFFFF)
        if size == 4:
            p = self.ptrw
            if self.zeros and x % 100 < 85:
                return b"\0\0\0\0"
            if self.tiny and x % 100 < 55:
                v = (x >> 8) % 11
            elif sel < p:
                v = self.ptr(x)
            elif sel < p + 12:
                v = 0
            elif sel < p + 28:
                v = x % 9
            elif sel < p + 34:
                v = self.pool[x % len(self.pool)]
            elif sel < p + 42:
                v = self.combos[x % len(self.combos)]
            elif sel < p + 54:
                v = struct.unpack("<I", struct.pack("<f", self.flt(x % 100, x >> 8)))[0]
            elif sel < p + 57:
                v = 0xFFFFFFFF
            elif sel < p + 61:
                v = -(x % 1000) if x & 1024 else (x >> 11) | 0x40000000
            else:
                v = x % 300
            if self.nozero and not v:
                v = 1 + x % 7
            return struct.pack("<I", v & 0xFFFFFFFF)
        out = b""
        while len(out) < size:
            out += self.value((key, len(out)), 4, k)
        return out[:size]

    def ptr(self, x):
        return HEAP + 0x8000 + (x % 0x4FF0) * 0x10000

    def flt(self, sel, x):
        if sel < 45:
            return self.fpool[x % len(self.fpool)]
        return ((x % 200001) - 100000) / (1000.0 if sel < 80 else 37.0)

    # -- running one side
    def run(self, uc, ours, real):
        self.cur = uc
        self.isreal, self.isours = real, ours
        if not ours:
            self.fvals, self.dlow, self.dhigh = set(), set(), set()
            self.unreal_in, self.pushed = False, set()
        self.stop = None
        self.defined, self.sdef, self.written = set(), set(), set()
        if ours:
            self.unal = set()
        self.outs, self.cov, self.ourswrite = {}, set(), False
        self.sw = set()
        if ours:
            uc.mem_write(SHADOW, b"\0" * 0x20000)
            self.bufs = {}
        uc.mem_write(STACK + 0x80000, b"\0" * 0x70400)
        ret, args = self.abi
        for r in ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"):
            uc.reg_write(REGS[r], self.argv(("arg", r)))
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPCW, 0x27F)
        uc.reg_write(UC_X86_REG_FPSW, 0)
        uc.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        sp = SP0
        if ours:
            vals = [self.argv(("arg", r)) for r, _ in args]
            self.boolargs(args)
            vals = [self.argv(("arg", r)) for r, _ in args]
            vals = [v & (0xFF if m == 1 else 0xFFFF if m == 2 else 0xFFFFFFFF) for v, (_, m) in zip(vals, args)]
            uc.mem_write(sp, struct.pack("<I%dI" % len(vals), SENT, *vals))
            n = len(vals)
            entry = self.entry
            for r in ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"):
                uc.reg_write(REGS[r], 0x5A5A0000)
        else:
            slots = [int(r[1:]) for r, _ in args if r[0] == "s" and r[1:].isdigit()]
            n = max(slots) + 1 if slots else 0
            n = max(n, self.f["retn"] // 4)
            uc.mem_write(sp, struct.pack("<I%dI" % n, SENT, *[self.argv(("arg", "s%d" % i)) for i in range(n)]))
            entry = self.body
        for i in range(sp, sp + 4 + 4 * n):
            self.sdef.add(i)
            self.sw.add(i)
        uc.reg_write(UC_X86_REG_ESP, sp)
        events, budget, pc = [], self.maxcalls, entry
        pending = []                        # real mode: ours calling an original function
        t0 = time.time()
        if self.selfcall and not ours and not real:      # from the second time on, its entry is a call like any other
            try:
                uc.emu_start(entry, SENT, count=1)
            except UcError:
                return events, "fault"
            if self.stop is None:
                pc = uc.reg_read(UC_X86_REG_EIP)
                uc.mem_write(entry, b"\xCC")
                uc.ctl_remove_cache(entry, entry + 16)
                try:
                    return self.go(uc, events, budget, pc, ours, real, pending, t0)
                finally:
                    uc.mem_write(entry, self.w.img[entry - BASE:entry - BASE + 1])
                    uc.ctl_remove_cache(entry, entry + 16)
        return self.go(uc, events, budget, pc, ours, real, pending, t0)

    def go(self, uc, events, budget, pc, ours, real, pending, t0):
        while True:
            self.stop = None
            try:
                uc.emu_start(pc, SENT, timeout=400000, count=150000 if real or self.maxcalls > 1000 else 20000)
            except UcError as e:
                eip = uc.reg_read(UC_X86_REG_EIP)
                if e.errno in (UC_ERR_FETCH_PROT, UC_ERR_FETCH_UNMAPPED) or (self.region(eip) and self.stop is None and e.errno != UC_ERR_READ_UNMAPPED and e.errno != UC_ERR_WRITE_UNMAPPED):
                    pc = self.event(uc, events, ("ptr", eip), ours, real, pending)
                    if pc is None:
                        return events, "unsupported"
                    budget -= 1
                    if budget < 0:
                        return events, "budget"
                    continue
                return events, "fault"
            eip = uc.reg_read(UC_X86_REG_EIP)
            if self.stop is None:
                if eip == SENT:
                    return events, "ok"
                return events, "budget"
            if self.stop[1] != 3:
                return events, "fault"
            t = eip - 1
            budget -= 1
            if budget < 0 or time.time() - t0 > (3 if self.maxcalls < 1000 else 12):
                return events, "budget"
            if t == SENT - 16:              # return from an original callee run on our behalf
                pc = self.unreal(uc, pending)
                continue
            if IMPT <= t < IMPT + 0x10000:
                key = ("imp", self.w.imp_list[(t - IMPT) // 16])
            elif TRAP <= t < TRAP + 0xD0000:
                key = self.obj.traps.get(t & ~15)
                if key is None:
                    return events, "fault"
            elif BASE <= t < 0x7DA000 and t in self.w.starts:
                key = ("fn", t)
            elif BASE <= t < 0x7DA000 and not ours and not real and events and self.w.img[t - BASE] == 0xCC and self.w.img[t - BASE - 5] == 0xE8:
                return events, "noret"       # the call before it never returns (a throw)
            else:
                return events, "fault"
            uc.reg_write(UC_X86_REG_EIP, t)
            self.faulted = False
            pc = self.event(uc, events, key, ours, real, pending)
            if pc is None:
                return events, "fault" if self.faulted else "unsupported"

    def argv(self, key):
        v = self.argvals.get(key)
        if v is None:
            s = key[1]
            k = "f" if s[0] == "s" and s[1:].isdigit() and self.f["slots"].get(s[1:], [0, False])[1] else "d"
            v = struct.unpack("<I", self.value(key, 4, k))[0]
            if k == "d" and key not in self.over and s in ("ecx", "esi", "edi", "eax") and h32(self.seed, "p", s) % 100 < 80:
                v = self.ptr(h32(self.seed, "q", s) >> 8)
            self.argvals[key] = v
            self.sites.append((key, 4, k))
        return v

    def boolargs(self, args):
        """Our `bool` parameters only ever hold 0 or 1."""
        for i in self.boolpar:
            if i < len(args):
                k = ("arg", args[i][0])
                v = self.argv(k)
                self.argvals[k] = v & ~0xFF | (v & 0xFF != 0)

    def words(self, uc, sp, n):
        b = uc.mem_read(sp, 4 * n)
        return list(struct.unpack("<%dI" % n, b))

    def event(self, uc, ev, key, ours, real, pending):
        """A call out of the function: note target and arguments, hand back a made-up result."""
        sp = uc.reg_read(UC_X86_REG_ESP)
        kind = key[0]
        conv_n, isf, q = None, False, False
        masks = None
        if kind == "icall":                  # ours: call through a pointer
            fn, conv, n, sizes, wp = self.words(uc, sp + 4, 5)
            if n > 64:
                return None
            w = self.words(uc, wp, n) if n else []
            masks = [(sizes >> (2 * i)) & 3 if i < 16 else 0 for i in range(n)]
            isf, q = key[1] == "_f", key[1] == "_q"
            tgt = self.target(fn)
            retpop = 0
            conv_n = (conv, n, isf, q)
            args = [(v & (0xFF if m == 1 else 0xFFFF if m == 2 else 0xFFFFFFFF)) for v, m in zip(w, masks)]
            if real and BASE <= fn < 0x7DA000:
                return self.toreal(uc, pending, fn, None, conv, w)
        elif kind == "ptr" or (kind == "fn" and not ours and self.hint(len(ev)) is not None and self.isicall(uc, sp)):
            a = key[1]
            tgt = self.target(a)
            if ours:
                return None                  # ours must use CallThis/CallStd/CallC
            hint = self.hint(len(ev))
            if hint is None:
                ev.append((tgt, [], None, None))
                return None
            conv, n, isf, q = hint[3]
            masks = hint[2]
            ns = n - 1 if conv == 2 else n
            args = self.words(uc, sp + 4, ns) if ns else []
            if conv == 2:
                args = [uc.reg_read(UC_X86_REG_ECX)] + args
            retpop = 0 if conv == 0 else ns
        elif kind == "nop":
            return RETS
        elif kind == "chkstk":               # reserve eax bytes and return
            n = uc.reg_read(UC_X86_REG_EAX)
            if n > 0x40000:
                return None
            uc.mem_write(sp - n, struct.pack("<I", self.words(uc, sp, 1)[0]))
            for i in range(sp - n, sp - n + 4):
                self.sdef.add(i)
            uc.reg_write(UC_X86_REG_ESP, sp - n)
            return RETS_KEEP
        elif kind == "py":
            nm = key[1]
            if nm in PYF:
                f, k = PYF[nm]
                v = struct.unpack("<%dd" % k, uc.mem_read(sp + 4, 8 * k))
                try:
                    x = f(*v)
                except (ValueError, OverflowError, ZeroDivisionError):
                    return None
                uc.mem_write(FSLOT, struct.pack("<d", x))
                return DRET
            x, y = struct.unpack("<QQ", uc.mem_read(sp + 4, 16))
            if y == 0 and nm != "_allmul":
                return None
            x = PYI[nm](x, y)
            uc.reg_write(UC_X86_REG_EAX, x & 0xFFFFFFFF)
            uc.reg_write(UC_X86_REG_EDX, (x >> 32) & 0xFFFFFFFF)
            return RETS + 16
        elif kind == "imp":
            nm = key[1]
            tgt = ("imp", nm)
            c = self.w.imp_abi.get(nm)
            if c is None:
                return None
            args = self.words(uc, sp + 4, c[1]) if c[1] else []
            retpop = c[1] if c[0] == "std" and not ours else 0
        elif kind in ("fn", "crt"):
            a = key[1] if kind == "fn" else self.w.crt[key[1]]
            a = self.w.canon(a)
            if a in self.w.blocks:
                d, v, k = self.words(uc, sp + 4, 3)
                uc.reg_write(UC_X86_REG_EAX, d)
                if k > 0x1000:
                    ev.append((("fn", a), [d, v & 0xFF if self.w.blocks[a] == "memset" else v, k], None, None))
                else:
                    try:
                        self.block(uc, self.w.blocks[a], d, v, k)
                    except UcError:
                        self.faulted = True
                        return None
                return RETS
            if ours and a in self.w.run_addrs:
                return a
            tgt = ("fn", a)
            ret, spec = self.w.abi_of(a)
            va = self.w.vararg.get(a)
            if va:
                try:
                    s = bytes(uc.mem_read(self.words(uc, sp + 4 + 4 * va[1], 1)[0], 200)).split(b"\0")[0].decode("latin1")
                except UcError:
                    s = ""
                n = 0
                for m in re.finditer(r"%([-+ #0]*)(\*|\d*)(?:\.(\*|\d*))?(?:h|l|ll|I64|w)?([a-zA-Z%])", s):
                    if m.group(4) != "%":
                        n += (2 if m.group(4) in "feEgG" and va[0] == "fmt" else 1) + (m.group(2) == "*" and va[0] == "fmt") + (m.group(3) == "*")
                spec = spec + [("s%d" % (len(spec) + i), 0) for i in range(min(n, 24))]
            isf, q = ret == "st0", ret == "edxeax"
            masks = [m for _, m in spec]
            if ours:
                args = self.words(uc, sp + 4, len(spec)) if spec else []
                retpop = 0
                if real and not va:
                    return self.toreal(uc, pending, a, spec, None, args)
            else:
                args = []
                for r, _ in spec:
                    args.append(uc.reg_read(REGS[r]) if r in REGS else self.words(uc, sp + 4 + 4 * int(r[1:]), 1)[0])
                retpop = self.w.facts[a]["retn"] // 4 if a in self.w.facts else 0
        else:
            self.bad = "unknown symbol %s" % (key[1],)
            return None
        n = len(ev)
        ev.append((tgt, args, masks, conv_n))
        for i, v in enumerate(args):
            if STACK <= v < STACK + STACK_SIZE and not (masks and i < len(masks) and masks[i]):
                self.outs[v] = (n, i)
                if not ours and v in self.pushed and (self.bufs.get((n, i)) or [0])[:4] == [None] * 4:
                    for k in range(v, v + 4):        # a reserved slot, not a value: ours left it unset too
                        self.sdef.discard(k)
                        self.sw.discard(k)
                self.stackbuf(uc, ours, n, i, v)
        if self.mut and not real:
            self.mutate(uc, n, ours)
        rk = ("r", n)
        if isf:
            v = self.rets.get(rk)
            if v is None:
                v = self.rets[rk] = self.value(rk, 4, "f")
                self.sites.append((rk, 4, "f"))
            uc.mem_write(FSLOT, bytes(v))
            return FRETS + 16 * retpop
        v = self.rets.get(rk)
        if v is None:
            v = self.rets[rk] = self.value(rk, 4, "d")
            self.sites.append((rk, 4, "d"))
        x = struct.unpack("<I", v)[0]
        if tgt[0] == "fn" and tgt[1] in self.w.bools:
            x = x & ~0xFF | (x & 0xFF != 0)
        uc.reg_write(UC_X86_REG_EAX, x)
        if q:
            uc.reg_write(UC_X86_REG_EDX, h32(self.seed, rk, "hi") % 3)
        return RETS + 4 * retpop

    def mutate(self, uc, n, ours):
        """A stubbed callee may change memory the caller has read: the same change for both sides."""
        if ours:
            m = self.muts[n] = []
            for key, size, k in self.sites[:80]:
                if isinstance(key, int) and size == 4 and not key & 3 and (("mu", n, key) in self.over or h32(self.seed, "mu", n, key) % 100 < 12):
                    m.append((key, self.value(("mu", n, key), 4, k)[:4], k))
        for a, v, k in self.muts.get(n, ()):
            self.changed["mu", n, a] = int.from_bytes(v, "little")
            if ours:
                self.sites.append((("mu", n, a), 4, k))
            for i in range(a, a + 4):
                self.defined.add(i)
            uc.mem_write(a, v)

    def stackbuf(self, uc, ours, n, i, v):
        """Contents of a stack buffer passed to a call; its size is known from our side's red zones."""
        if ours:
            sh = bytes(uc.mem_read(SHADOW + ((v - STACK) >> 3), 0x40))
            size = -(v & 7)
            for b in sh:
                if b == 0:
                    size += 8
                    continue
                size += b if b < 8 else 0
                break
            if size >= 0x1F0 or v >= SP0:
                return
        elif (n, i) in self.bufs:
            size = len(self.bufs[n, i])
        else:
            return
        sw = self.sw
        raw = uc.mem_read(v, size)
        c = [raw[k] if v + k in sw else None for k in range(size)]
        if ours:
            self.bufs[n, i] = c
            return
        u = self.bufs[n, i]
        for k in range(0, size, 4):
            o, w = c[k:k + 4], u[k:k + 4]
            if len(o) == 4 and None not in o and bytes(o) == struct.pack("<I", SENT):
                continue                     # a slot the original reserved with a push: never set
            if len(o) == 4 and None not in o and None not in w:
                if not self.eqv(int.from_bytes(bytes(o), "little"), int.from_bytes(bytes(w), "little")):
                    self.bufdiff.append((n, i, k, bytes(o).hex(), bytes(w).hex()))
            elif any(x is not None and y is not None and x != y for x, y in zip(o, w)):
                self.bufdiff.append((n, i, k, str(o), str(w)))
            elif all(x is None for x in o) and None not in w:
                self.bufdiff.append((n, i, k, "nothing", bytes(w).hex()))
            elif all(x is None for x in w) and None not in o:
                self.unwritten.add((n, i, k))

    def block(self, uc, name, d, v, k):
        if name == "memset":
            data = bytes([v & 0xFF]) * k
        else:
            for a in range(v, v + k, 4):
                self.on_read(uc, 0, a, min(4, v + k - a), 0, None)
            data = bytes(uc.mem_read(v, k)) if k else b""
        for a in range(d, d + k, 4):
            self.on_write(uc, 0, a, min(4, d + k - a), 0, None)
        if k:
            uc.mem_write(d, data)

    def isicall(self, uc, sp):
        ra = self.words(uc, sp, 1)[0]
        try:
            b = bytes(uc.mem_read(ra - 5, 1))
        except UcError:
            return True
        return b != b"\xE8" or ra not in self.seen

    def hint(self, i):
        o = self.ours_ev
        return o[i] if o is not None and i < len(o) and o[i][3] else None

    def target(self, a):
        if BASE <= a < 0x7DA000:
            return ("fn", self.w.canon(a))
        for n, x in ((n, x) for n, x in self.w.imp_addr.items() if x == a):
            return ("imp", n)
        return ("ptr", a)

    def toreal(self, uc, pending, a, spec, conv, args):
        sp = uc.reg_read(UC_X86_REG_ESP)
        saved = {r: uc.reg_read(REGS[r]) for r in ("ebx", "esi", "edi", "ebp")}
        pending.append((sp, saved))
        st = {}
        if spec is None:
            if conv == 2:
                uc.reg_write(UC_X86_REG_ECX, args[0])
                args = args[1:]
            st = dict(enumerate(args))
        else:
            for (r, _), v in zip(spec, args):
                if r in REGS:
                    uc.reg_write(REGS[r], v)
                else:
                    st[int(r[1:])] = v
        n = max(st) + 1 if st else 0
        nsp = sp - 4 - 4 * n
        uc.mem_write(nsp, struct.pack("<I%dI" % n, SENT - 16, *[st.get(i, 0) for i in range(n)]))
        for i in range(nsp, sp):
            self.sdef.add(i)
        uc.reg_write(UC_X86_REG_ESP, nsp)
        return a

    def unreal(self, uc, pending):
        sp, saved = pending.pop()
        for r, v in saved.items():
            uc.reg_write(REGS[r], v)
        uc.reg_write(UC_X86_REG_ESP, sp)
        return RETS

    # -- comparing
    def eqv(self, o, u, mask=0):
        """original value o, our value u"""
        if mask == 1:
            return (o ^ u) & 0xFF == 0
        if mask == 2:
            return (o ^ u) & 0xFFFF == 0
        if o == u:
            return True
        so, su = STACK <= o < STACK + STACK_SIZE, STACK <= u < STACK + STACK_SIZE
        if so or su:
            return so and su
        if OURS <= u < OURS + len(self.obj.image) and BASE <= o < 0x7DA000:
            i = u - OURS
            e = self.obj.image.find(b"\0", i)
            s = self.obj.image[i:e + 1] if e >= 0 else b""
            return len(s) > 0 and self.w.img[o - BASE:o - BASE + len(s)] == s
        if BASE <= o < 0x7DA000 and BASE <= u < 0x7DA000 and self.w.canon(o) == self.w.canon(u):
            return True
        # rounding may differ only in what the original computed on the FPU; anything else is exact
        if o in self.dlow or o in self.dhigh and abs(o - u) <= 16:
            self.inexact = True
            return True
        if o not in self.fvals:
            return False
        a, b = struct.unpack("<ff", struct.pack("<II", o, u))
        if a != a and b != b:
            return True
        if a != a or b != b or abs(a) < 1e-30 and abs(b) < 1e-30 and (o < 0x800000 or u < 0x800000):
            return abs(a) < 1e-7 and abs(b) < 1e-7 and (o & 0x7F800000 or u & 0x7F800000) and a == a and b == b
        if abs(a) > 1e30 or abs(b) > 1e30:
            return a == b or abs(a - b) <= 4e-6 * abs(a)
        ok = abs(a - b) <= 4e-6 * max(abs(a), abs(b)) or (max(abs(a), abs(b)) < 1e-6)
        if ok:
            self.inexact = True
        return ok

    def case(self, seed, over, real):
        """None = nothing learned; else (divergence text or '', coverage)."""
        rnd = random.Random(seed)
        self.seed, self.over = seed, over
        self.ptrw = rnd.choice((25, 35, 35, 45))
        self.nozero = rnd.random() < 0.08
        self.zeros = over["zeros"] if "zeros" in over else rnd.random() < 0.05
        self.mut = over["mut"] if "mut" in over else rnd.random() < 0.06         # callees change memory
        self.muts = {}
        self.tiny = over["tiny"] if "tiny" in over else rnd.random() < 0.25      # small numbers: loops that end
        self.wild = over["wild"] if "wild" in over else rnd.random() < 0.3
        self.fills, self.sites, self.argvals, self.rets, self.changed = {}, [], {}, {}, {}
        self.ours_ev = None
        self.bufdiff = []
        self.xpage = False
        if real not in self.uc:
            self.uc[real] = self.machine(real)
        uc = self.uc[real]
        e1, s1 = self.run(uc, True, real)
        if s1 == "fault" and self.notbool(uc):
            return None, set()               # a `bool` held neither 0 nor 1: not a real input
        r1 = self.result(uc)
        m1 = self.snapshot(uc)
        self.ours_ev = e1
        self.budgets += s1 == "budget"
        if self.ourswrite:
            uc.mem_write(OURS, self.obj.image)
        e2, s2 = self.run(uc, False, real)
        r2 = self.result(uc)
        m2 = self.snapshot(uc)
        cov = self.cov & self.blocks
        for n in range(max(len(e1), len(e2))):
            if s2 == "noret" and n >= len(e2):
                break
            if n >= len(e1) or n >= len(e2):
                if s1 != "ok" and s2 != "ok" and (s1 in ("budget",) or s2 in ("budget",)):
                    return None, cov
                if s2 == "fault" and n >= len(e2):
                    return None, cov         # the original crashes on this input: nothing to compare
                who, x = ("original", e2[n]) if n >= len(e1) else ("ours", e1[n])
                if n >= len(e1) and s1 == "fault" and s2 == "fault" or s1 == "unsupported":
                    break
                return "call %d: only the %s calls %s (ours ended %s, original %s)" % (n, who, self.tname(x[0]), s1, s2), cov
            (t1, a1, k1, c1), (t2, a2, k2, c2) = e1[n], e2[n]
            if t1 != t2:
                return "call %d: original calls %s, ours %s" % (n, self.tname(t2), self.tname(t1)), cov
            for i, (u, o) in enumerate(zip(a1, a2)):
                m = (k1 or k2 or [])
                if not self.eqv(o, u, m[i] if i < len(m) else 0):
                    return "call %d to %s, argument %d: original %#x, ours %#x" % (n, self.tname(t1), i, o, u), cov
        if self.bufdiff:
            n, i, k, o, u = self.bufdiff[0]
            return "call %d to %s, buffer argument %d at +%#x: original %s, ours %s" % (n, self.tname(e2[n][0]), i, k, o, u), cov
        if s1 == "unsupported" or s2 == "unsupported":
            return None, cov
        if s2 == "noret":                    # equal up to the call that never returns
            return "", cov
        if s2 == "fault":
            return None, cov
        if s1 != s2:
            if "budget" in (s1, s2):
                return None, cov
            return "original ended %s, ours %s" % (s2, s1), cov
        if s1 != "ok":
            return None, cov
        ret = self.abi[0]
        if ret in ("eax", "edxeax") and not self.eqv(r2[0], r1[0]):
            return "returned %#x, ours %#x" % (r2[0], r1[0]), cov
        if ret == "al" and (r1[0] ^ r2[0]) & 0xFF:
            return "returned al=%#x, ours %#x" % (r2[0] & 0xFF, r1[0] & 0xFF), cov
        if ret == "ax" and (r1[0] ^ r2[0]) & 0xFFFF:
            return "returned ax=%#x, ours %#x" % (r2[0] & 0xFFFF, r1[0] & 0xFFFF), cov
        if ret == "edxeax" and r1[1] != r2[1]:
            return "returned edx=%#x, ours %#x" % (r2[1], r1[1]), cov
        if ret == "st0":
            a, b = r2[2], r1[2]
            if not (a == b or a != a and b != b or abs(a - b) <= 4e-6 * max(abs(a), abs(b)) or max(abs(a), abs(b)) < 1e-6):
                return "returned %r, ours %r" % (a, b), cov
        for a in sorted(set(m1) | set(m2)):
            if a < 4:                        # fs:[0], the exception chain
                continue
            u, o = m1.get(a), m2.get(a)
            if u is None:
                u = self.initial(a)
            if o is None:
                o = self.initial(a)
            if u is None or o is None:
                return "memory %#x: only the %s writes it (%s)" % (a, "original" if u is None else "ours", hex(o if u is None else u)), cov
            if not self.eqv(o, u) and not self.unaligned_ok(a, m1, m2):
                return "memory %#x: original %#x, ours %#x" % (a, o, u), cov
        return "", cov

    def garbage(self, seed, over, real):
        """Does the original itself act differently when the unset stack holds something else?"""
        uc = self.uc[real]
        def once():
            e, s = self.run(uc, False, real)
            ret = self.abi[0]
            r = self.result(uc)
            keep = {"eax": r[0], "al": r[0] & 0xFF, "ax": r[0] & 0xFFFF, "edxeax": r[:2], "st0": repr(r[2])}.get(ret)
            return [(x[0], x[1]) for x in e], s, keep, self.snapshot(uc)
        bad = self.unreal_in
        a = once()
        self.junk = True
        try:
            b = once()
        finally:
            self.junk = False
        self.unreal_in = bad
        return a != b

    def notbool(self, uc):
        eip = uc.reg_read(UC_X86_REG_EIP)
        return OURS <= eip < OURS + len(self.obj.image) and bytes(uc.mem_read(eip, 3)).lstrip(b"\x67")[:2] in (b"\x0f\x0b", b"\x0f\xb9")

    def unaligned_ok(self, a, m1, m2):
        """A float stored at an odd address spans two words: compare it as the float it is."""
        def at(m, b):
            q = b""
            for w in (b & ~3, (b & ~3) + 4):
                v = m.get(w)
                v = self.initial(w) if v is None else v
                if v is None:
                    return None
                q += struct.pack("<I", v)
            return struct.unpack_from("<I", q, b & 3)[0]
        left = {a + i for i in range(4) if (m1.get(a, 0) ^ m2.get(a, 0)) >> (8 * i) & 0xFF}
        for b in range(a - 3, a + 4):
            if b in self.unal:
                o, u = at(m2, b), at(m1, b)
                if o is not None and u is not None and self.eqv(o, u):
                    left -= set(range(b, b + 4))
        return not left

    def initial(self, a):
        f = self.fills
        if all(a + i in f for i in range(4)):
            return int.from_bytes(bytes(f[a + i] for i in range(4)), "little")
        lo, hi = self.w.data
        if lo <= a < hi and not self.wild and any(self.w.img[a - BASE:a - BASE + 4]):
            return struct.unpack_from("<I", self.w.img, a - BASE)[0]
        return None

    def tname(self, t):
        if t[0] == "fn":
            return "0x%08X" % t[1]
        return "%s %s" % (t[0], hex(t[1]) if isinstance(t[1], int) else t[1])

    def result(self, uc):
        st = uc.reg_read(UC_X86_REG_ST0)
        try:
            man, ex = st
            f = 0.0 if man == 0 else (-1 if ex & 0x8000 else 1) * man * 2.0 ** ((ex & 0x7FFF) - 16383 - 63)
            if (ex & 0x7FFF) == 0x7FFF:
                f = float("nan") if man << 1 & 0xFFFFFFFFFFFFFFFF else float("inf") * (-1 if ex & 0x8000 else 1)
        except (TypeError, OverflowError):
            f = 0.0
        return uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX), f

    def snapshot(self, uc):
        out = {}
        for a in self.written:
            try:
                out[a] = struct.unpack("<I", uc.mem_read(a, 4))[0]
            except UcError:
                continue
        for a in self.written:               # put the image back
            if BASE <= a < 0x7D9000:
                uc.mem_write(a, self.pristine[a - BASE:a - BASE + 4])
        return out

    def test(self, cases, limit):
        res = {"addr": "%08x" % self.addr, "blocks": len(self.blocks)}
        for nm in ("_" + self.name, self.name):
            if nm in self.obj.syms:
                self.entry = self.obj.syms[nm]
                break
        else:
            res.update(status="nosymbol", why="no function named *_%08X in the object" % self.addr)
            return res
        if self.abi[0] == "void" and self.f["eax_used"] * 10 > len(self.f["callers"]) and self.w.facts[self.addr]["eax_used"] >= 0:
            res["warn"] = "declared void, but %d callers read eax" % self.f["eax_used"]
        best = None
        for real in (False, True):
            r = self.campaign(cases, limit * (0.5 if real else 1), real)
            r["mode"] = "real" if real else "stub"
            if best is None or (not r["div"] and best["div"] and r["valid"] >= MIN_CASES and r["cov"] >= COVER_BAR):
                best = r
            if not r["div"]:
                break
        res.update(best)
        cov = res["cov"]
        ok = not res["div"]
        if "warn" in res:
            res["status"] = "retcheck"
        elif not ok:
            res["status"] = "diverges"
        elif res["valid"] >= min(MIN_CASES, cases) and cov >= COVER_BAR:
            res["status"] = "verified"
        else:
            res["status"] = "lowcover"
        return res

    def keep(self):
        """The values this case read, with what they were."""
        out = []
        for key, size, k in self.sites[:200]:
            if isinstance(key, int):
                v = self.fills.get(key), self.fills.get(key + 1), self.fills.get(key + 2), self.fills.get(key + 3)
                self.vals[key] = None if None in v else int.from_bytes(bytes(v), "little")
            elif key[0] == "arg":
                self.vals[key] = self.argvals.get(key)
            elif key[0] == "r":
                self.vals[key] = int.from_bytes(bytes(self.rets[key][:4]), "little") if key in self.rets else None
            elif key[0] == "mu":
                self.vals[key] = self.changed.get(key)
            elif key[0] == "o":
                v = [self.fills.get((key[1], key[2] + i)) for i in range(4)]
                self.vals[key] = None if None in v else int.from_bytes(bytes(v), "little")
            out.append((key, size, k))
        return out

    def known(self, site):
        return self.vals.get(site[0])

    def campaign(self, cases, limit, real):
        t0 = time.time()
        covered, corpus, valid, div, tried = set(), [], 0, [], 0
        nreread = 0
        soft, junk, clean, nclean = [], [], set(), 0   # differences on inputs no real run has; then only the others count
        self.inexact = False
        self.budgets = 0
        self.unwritten = set()
        self.bad, self.vals = None, {}
        rnd = random.Random(self.addr)
        while tried < cases * 20 and time.time() - t0 < limit:
            full = len(clean if soft else covered) >= len(self.blocks)
            if (nclean if soft else valid) >= cases and (full or tried >= cases * 14):
                break
            tried += 1
            if tried > 15 and valid * 5 < tried and self.budgets * 2 > tried and self.maxcalls < 1000:
                self.maxcalls, limit = 5000, limit * 4       # a long fixed loop
            if corpus and rnd.random() < (0.3 if full else 0.75):
                seed, over, sites = corpus[-1 - int(len(corpus) * rnd.random() ** 2)]
                over = dict(over)
                if "wild" in over or rnd.random() < 0.3:
                    over["wild"] = rnd.random() < 0.6
                hit = None
                few = tried > 12 and valid * 4 < tried
                if (few or tried > 60 and not full) and rnd.random() < 0.6:
                    done = clean if soft else covered
                    self.take_aim(done, few)
                    if self.aims:            # once more as it was, watching; then with the compare turned
                        self.case(seed, over, real)
                        known = self.keep()
                        hit = self.aimed(known, rnd)
                    self.aims = {}
                    if hit:
                        over.update(hit)
                for _ in range(0 if hit else rnd.choice((1, 1, 1, 2, 3))):
                    if sites:
                        key, size, k = sites[int(len(sites) * rnd.random() ** 2)]     # what is read first decides most
                        kk = ("m", key) if isinstance(key, int) else key
                        c = rnd.random()
                        if k in "fF" and size in (4, 8):
                            fv = rnd.choice(self.fpool) * rnd.choice((1, 1, -1, 1.5))
                            over[kk] = int.from_bytes(struct.pack("<f" if size == 4 else "<d", fv), "little")
                        elif c < 0.06 and self.strs:
                            over[kk] = rnd.choice(self.strs)
                        elif c < 0.18 and len(sites) > 1:     # the end of a range that starts at another value
                            b = self.known(sites[int(len(sites) * rnd.random() ** 3)])
                            if b is not None:
                                over[kk] = (b + rnd.randrange(4) * rnd.choice(self.steps)) & 0xFFFFFFFF
                        elif c < 0.3:
                            over[kk] = rnd.choice(self.pool)
                        elif c < 0.55:
                            over[kk] = rnd.choice(self.combos)
                        elif c < 0.6:
                            over[kk] = 0
                        elif c < 0.75:
                            over[kk] = rnd.randrange(12)
                        elif c < 0.9:
                            over[kk] = self.ptr(rnd.getrandbits(30))
                        elif c < 0.95:
                            over[kk] = -rnd.randrange(1, 400) & 0xFFFFFFFF
                        else:
                            over[kk] = rnd.getrandbits(32)
            else:
                seed, over = rnd.getrandbits(48), {}
                if not full and rnd.random() < 0.25:
                    over[rnd.choice(("zeros", "mut"))] = True
                if valid * 4 < tried and rnd.random() < 0.5:
                    over["tiny"] = True
            r, cov = self.case(seed, over, real)
            if self.xpage and r:
                r = None
            if self.bad:
                div.append(self.bad)
                break
            if r is None:
                if cov - covered:
                    corpus.append((seed, over, self.keep()))
                continue
            if r and self.mut:               # may only be a different, harmless order: such a case can help, not harm
                nreread += 1
                continue
            if r and (self.unreal_in or self.garbage(seed, over, real)):
                soft.append(r)
                junk += [] if self.unreal_in else [r]
                continue
            if r:
                div.append(r)
                if len(div) >= 3:
                    break
                continue
            valid += 1
            if not self.unreal_in:
                nclean += 1
                if cov - clean:
                    clean |= cov
                    if not cov - covered:
                        corpus.append((seed, over, self.keep()))
            if valid < 40 and tried > 12 and valid * 4 < tried and cov:
                corpus.append((seed, over, self.keep()))
            if cov - covered:
                covered |= cov
                corpus.append((seed, over, self.keep()))
        if len(junk) > 3 + nclean // 2:      # too often to put down to leftovers on the stack
            div += junk
        if soft and not div:
            covered, valid = clean, nclean
        return {"valid": valid, "tried": tried, "div": div[:3], "soft": len(soft), "reread": nreread, **({"softwhy": soft[0]} if soft else {}), "cov": round(len(covered) / max(1, len(self.blocks)), 3),
                "missed": ["%08x" % b for b in sorted(self.blocks - covered)][:12], "inexact": self.inexact, "unwritten": ["call %d arg %d +%#x" % x for x in sorted(self.unwritten)][:6],
                "secs": round(time.time() - t0, 2)}


# ---------------------------------------------------------------- driver
W = None


def all_sources():
    out = []
    for d, _, fs in os.walk(os.path.join(ROOT, "decomp")):
        out += [os.path.join(d, f) for f in fs if f.endswith((".cpp", ".h"))]
    return sorted(out)


def load_abis(w, extra=()):
    prio = {}
    for p in [*all_sources(), *extra]:
        fns, abis = annotations(p)
        own = {a for a, _, _ in fns}
        for a, v in abis.items():
            c = w.canon(a)
            if a in own or c not in prio:
                w.abi[c] = v
                if a in own:
                    prio[c] = 1
    w.owned = set(prio)
    for a in w.owned:                        # ends in an indirect tail jump: `ret N` comes from what it takes
        f = w.facts.get(a)
        if f and not f.get("ret", 1) and not f.get("tails") and not f["retn"] and any(r == "ecx" for r, _ in w.abi[a][1]):
            f["retn"] = 4 * len([1 for r, _ in w.abi[a][1] if r[0] == "s" and r[1:].isdigit()])
    w.bools = set()                          # functions declared `bool`: their made-up result is 0 or 1
    for p in [*all_sources(), *extra]:
        for a in re.findall(r'^(?:extern "C" +)?bool +\w*?_([0-9A-F]{8})\(', open(p, encoding="utf-8").read(), re.M):
            w.bools.add(w.canon(int(a, 16)))



OBJ = {}
LONG = float(os.environ.get("MH2_LONG", "0"))


def job(t):
    path, addr, inline, cases, limit = t
    try:
        if path not in OBJ:
            OBJ.clear()
            OBJ[path] = Obj(path, W)
            W.local = {W.canon(a): v for a, v in annotations(path)[1].items()}
        o = OBJ[path]
        rel = os.path.relpath(path, ROOT)
        if o.err:
            return {"addr": "%08x" % addr, "file": rel, "status": "nocompile", "why": o.err[-600:]}
        names = [n for n in o.syms if re.search(r"_%08X$" % addr, n, re.I)]
        r = Runner(W, o, addr, inline)
        r.name = names[0] if names else "?"
        m = re.search(r'extern "C" [^;{(]*_%08X\(([^{;]*)\)\s*\{' % addr, open(path, encoding="utf-8").read(), re.I)
        if m:
            r.boolpar = [i for i, x in enumerate(m.group(1).split(",")) if re.match(r"\s*(const\s+)?bool\s+\w+\s*$", x)]
        res = r.test(cases, limit)
        if res["status"] == "lowcover" and res["valid"] < MIN_CASES and LONG:
            res = r.test(cases, limit * LONG)            # few runs came to an end: give it more time
        if o.unknown:
            res["unknown"] = sorted(o.unknown)[:8]
        if res["status"] == "verified":      # the case above trusts our @abi of each callee: it must be the callee's own
            f = W.facts[W.canon(addr)]
            for c in sorted({W.canon(x) for x in f["calls"] + f["tails"]}):
                if c in W.local and c in W.owned and c not in W.crtabi and sorted(W.local[c][1]) != sorted(W.abi[c][1]):
                    res.update(status="abi", why="@abi of %08X here says (%s), its own file says (%s)" % (c, *[",".join(r + {0: "", 1: ":b", 2: ":w"}.get(m, ":%s" % m) for r, m in v[1]) for v in (W.local[c], W.abi[c])]))
        res["file"], res["oracle"] = rel, VERSION
        res["sha"] = hashlib.sha1(open(path, "rb").read()).hexdigest()[:12]
        res["name"] = r.name.lstrip("_")
        return res
    except Exception as e:
        import traceback
        return {"addr": "%08x" % addr, "file": os.path.relpath(path, ROOT), "status": "error", "why": traceback.format_exc()[-700:]}


def main():
    global W
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("--only", action="append", default=[])
    ap.add_argument("--cases", type=int, default=150)
    ap.add_argument("--limit", type=float, default=12, help="seconds per function and mode")
    ap.add_argument("--json")
    ap.add_argument("--jobs", type=int, default=int(os.environ.get("MH2_JOBS", "4")))
    ap.add_argument("--list", help="file with one source path per line")
    ap.add_argument("-q", action="store_true")
    a = ap.parse_args()
    W = World()
    files = list(a.files)
    if a.list:
        files += [l.strip() for l in open(a.list) if l.strip()]
    files = [os.path.abspath(f) for f in files]
    load_abis(W, files)
    only = {int(x, 16) for x in a.only}
    todo = []
    for p in files:
        for addr, _, inl in annotations(p)[0]:
            if (not only or addr in only) and addr in W.facts:
                todo.append((p, addr, inl, a.cases, a.limit))
    shard = os.environ.get("MH2_SHARD")
    if shard:
        k, n = map(int, shard.split("/"))
        todo = [t for i, t in enumerate(todo) if i % n == k]
    out = []
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        used = sorted({t[0] for t in todo})
        CACHE.update(zip(used, ex.map(compile_one, used)))
    # an emulator holds a lot of memory: a fresh process every few functions gives it back
    with mp.get_context("fork").Pool(max(1, a.jobs), maxtasksperchild=6) as pool:
        for r in pool.imap_unordered(job, todo, chunksize=1):
            out.append(r)
            if not a.q or r["status"] not in ("verified",):
                print(r["addr"], r["status"], "cov=%s valid=%s mode=%s" % (r.get("cov"), r.get("valid"), r.get("mode")),
                      "; ".join(r.get("div") or []) or r.get("warn") or r.get("why") or "", flush=True)
    if a.json:
        os.makedirs(os.path.dirname(os.path.abspath(a.json)), exist_ok=True)
        json.dump(out, open(a.json, "w"), indent=0)
    import collections
    print("TOTAL", len(out), dict(collections.Counter(r["status"] for r in out)))


if __name__ == "__main__":
    main()
