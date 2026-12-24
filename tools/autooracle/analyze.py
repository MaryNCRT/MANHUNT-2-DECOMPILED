#!/usr/bin/env python3
"""Static facts about every function of the reference exe, from its machine code.

    work/.venv/bin/python tools/autooracle/analyze.py      -> work/an/facts.json

For each function in decomp/functions.tsv: its instruction ranges (following jumps,
also across the pieces SecuROM moved to .secu), bytes popped by `ret N`, registers read
before they are written (register arguments; VS2005's link-time code generation passes
some arguments in eax/esi/edi/...), stack argument slots with access sizes, whether it
leaves a float in st0, callees, thunk target and constants it compares against. A second
pass asks the callers whether the return value is used. Everything here is a hint for
people and the default ABI for the automatic oracle; nothing in it is game code.
"""
import csv, json, os, struct, sys, collections
import capstone
from capstone import x86 as X

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EXE = os.path.join(ROOT, "ORIGINAL", "Manhunt2_nosecu.exe")
BASE = 0x400000
GP = {}
for full, parts in {"eax": "eax ax al ah", "ecx": "ecx cx cl ch", "edx": "edx dx dl dh", "ebx": "ebx bx bl bh",
                    "esi": "esi si", "edi": "edi di", "ebp": "ebp bp", "esp": "esp sp"}.items():
    for p in parts.split():
        GP[p] = full


def load_image():
    """The exe laid out as in memory (bytearray from BASE)."""
    d = open(EXE, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    size = struct.unpack_from("<I", d, pe + 24 + 56)[0]
    img = bytearray(size)
    img[:0x1000] = d[:0x1000]
    secs = []
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        name = d[o:o + 8].rstrip(b"\0").decode()
        vs, va, rs, ro = struct.unpack_from("<IIII", d, o + 8)
        k = min(vs, rs)
        img[va:va + k] = d[ro:ro + k]
        secs.append((name, BASE + va, vs))
    return img, secs


class Code:
    def __init__(self):
        self.img, self.secs = load_image()
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.cache = {}
        self.code = [(a, a + s) for n, a, s in self.secs if n in (".text", ".secu")]

    def is_code(self, a):
        return any(lo <= a < hi for lo, hi in self.code)

    def ins(self, a):
        i = self.cache.get(a)
        if i is None:
            if len(self.cache) > 20000:      # decoded instructions are big: keep few
                self.cache.clear()
            i = next(self.md.disasm(bytes(self.img[a - BASE:a - BASE + 16]), a, 1), None)
            self.cache[a] = i
        return i

    def u32(self, a):
        return struct.unpack_from("<I", self.img, a - BASE)[0]


def walk(code, start, starts, pieces=()):
    """Instructions reachable from start. Jumps to other function starts are tail calls."""
    seen, todo, tails, tables = {}, [start], set(), {}
    leaders = {start}
    while todo:
        a = todo.pop()
        while a not in seen:
            i = code.ins(a)
            if i is None or not code.is_code(a):
                break
            seen[a] = i
            m = i.mnemonic
            nxt = a + i.size
            if m.startswith("ret") or m in ("int3", "hlt"):
                break
            if m == "jmp" or (m[0] == "j") or m.startswith("loop"):
                op = i.operands[0]
                if op.type == X.X86_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if t in starts and t != start and t not in pieces:
                        tails.add(t)
                    elif code.is_code(t):
                        todo.append(t); leaders.add(t)
                elif op.type == X.X86_OP_MEM and op.mem.index and op.mem.scale == 4 and op.mem.base == 0:
                    tb = op.mem.disp & 0xFFFFFFFF
                    n = 0
                    while n < 1024 and BASE <= tb + 4 * n < BASE + len(code.img) - 4:
                        t = code.u32(tb + 4 * n)
                        if not code.is_code(t) or (t in starts and t != start) or abs(t - a) > 0x20000 or (tb <= t < tb + 4 * n + 4):
                            break
                        todo.append(t); leaders.add(t); n += 1
                    tables[tb] = n
                if m == "jmp":
                    break
                leaders.add(nxt)
            a = nxt
    return seen, leaders, tails, tables


def facts(code, start, starts, pieces=()):
    seen, leaders, tails, tables = walk(code, start, starts, pieces)
    f = {"addr": start, "n": len(seen), "blocks": sorted(l for l in leaders if l in seen), "tails": sorted(tails)}
    rets = {(i.operands[0].imm if i.operands else 0) for i in seen.values() if i.mnemonic.startswith("ret")}
    f["ret"] = sorted(rets)
    first = seen.get(start)
    if first is not None and first.mnemonic == "jmp" and first.operands[0].type == X.X86_OP_IMM:
        f["thunk"] = first.operands[0].imm & 0xFFFFFFFF
    calls, consts, globs, imps = [], set(), set(), set()
    icalls = 0
    fl = 0
    for a in sorted(seen):
        i = seen[a]
        m = i.mnemonic
        if m == "call":
            op = i.operands[0]
            if op.type == X.X86_OP_IMM:
                calls.append(op.imm & 0xFFFFFFFF)
            else:
                icalls += 1
        if m in ("cmp", "sub", "test", "and", "add"):
            for op in i.operands:
                if op.type == X.X86_OP_IMM:
                    consts.add(op.imm & 0xFFFFFFFF)
        for op in i.operands:
            if op.type == X.X86_OP_MEM and op.mem.base == 0:
                d = op.mem.disp & 0xFFFFFFFF
                if BASE < d < BASE + len(code.img):
                    globs.add(d)
            elif op.type == X.X86_OP_IMM and BASE + 0x238000 <= (op.imm & 0xFFFFFFFF) < BASE + len(code.img):
                globs.add(op.imm & 0xFFFFFFFF)
        if m.startswith("f"):
            fl += 1
    f.update(calls=calls, icalls=icalls, consts=sorted(consts)[:64], globs=sorted(globs), fpu=fl,
             tables={hex(k): v for k, v in tables.items()})
    # registers read before written, and stack slots: forward walk with esp depth
    regs, slots = {}, {}
    state = {}
    todo = [(start, 0, frozenset(), None, 0)]
    fdepth_ret = set()
    popped = {}
    while todo:
        a, depth, written, ebp, fd = todo.pop()
        while a in seen:
            key = (a,)
            old = state.get(a)
            if old is not None and old[0] <= written:
                break
            state[a] = (written if old is None else (old[0] & written), depth)
            i = seen[a]
            m = i.mnemonic
            ops = i.operands
            rd, wr = i.regs_access()
            rd = {GP[i.reg_name(r)] for r in rd if i.reg_name(r) in GP}
            wr = {GP[i.reg_name(r)] for r in wr if i.reg_name(r) in GP}
            if m == "xor" and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
                rd = set()
            if m == "push" and ops[0].type == X.X86_OP_REG:
                r = GP.get(i.reg_name(ops[0].reg))
                if r in ("ebx", "esi", "edi", "ebp", "ecx") and r not in written:
                    rd.discard(r)              # saving a register (or push ecx: a 4-byte local)
                    if r == "ecx":
                        popped.setdefault("pushecx", a)
            for r in rd - written - {"esp"}:
                if not (m == "call"):
                    regs.setdefault(r, a)
            for op in ops:
                if op.type == X.X86_OP_MEM and op.mem.base and op.mem.index == 0 or (op.type == X.X86_OP_MEM and op.mem.base):
                    b = GP.get(i.reg_name(op.mem.base))
                    off = None
                    if b == "esp":
                        off = op.mem.disp - depth
                    elif b == "ebp" and ebp is not None:
                        off = op.mem.disp - ebp
                    if off is not None and 4 <= off < 0x100:
                        s = slots.setdefault((off - 4) // 4, [set(), 0])
                        s[0].add(op.size if m != "lea" else 0)
                        s[1] |= m.startswith("f")
            # stack depth
            if m == "push":
                depth += 4
            elif m == "pop":
                depth -= 4
            elif m in ("sub", "add") and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == "esp" and ops[1].type == X.X86_OP_IMM:
                depth += ops[1].imm if m == "sub" else -ops[1].imm
            elif m == "mov" and i.op_str == "ebp, esp":
                ebp = depth
            elif m == "mov" and i.op_str == "esp, ebp" and ebp is not None:
                depth = ebp
            elif m == "leave" and ebp is not None:
                depth = ebp - 4
            elif m == "call":
                written = written | {"eax", "ecx", "edx"}
                op = ops[0]
                if op.type == X.X86_OP_IMM:
                    depth -= RETN.get(op.imm & 0xFFFFFFFF, 0)
                else:
                    depth = depth  # unknown pops of indirect calls: slots after them are leads only
            written = written | wr
            if m.startswith("ret"):
                break
            if m[0] == "j" and ops[0].type == X.X86_OP_IMM:
                t = ops[0].imm & 0xFFFFFFFF
                if t in seen and t not in tails:
                    todo.append((t, depth, written, ebp, fd))
                if m == "jmp":
                    break
            elif m == "jmp":
                for tb, n in tables.items():
                    if ops[0].type == X.X86_OP_MEM and (ops[0].mem.disp & 0xFFFFFFFF) == tb:
                        for k in range(n):
                            todo.append((code.u32(tb + 4 * k), depth, written, ebp, fd))
                break
            a += i.size
    f["regs"] = sorted(regs)
    f["slots"] = {str(k): [sorted(v[0]), bool(v[1])] for k, v in sorted(slots.items())}
    # float return: an instruction leaving st0 loaded just before a ret
    fr = 0
    order = sorted(seen)
    for k, a in enumerate(order):
        if seen[a].mnemonic.startswith("ret"):
            j = k - 1
            while j >= 0 and seen[order[j]].mnemonic in ("pop", "add", "mov", "leave", "lea"):
                j -= 1
            if j >= 0:
                q = seen[order[j]].mnemonic
                if q in ("fld", "fldz", "fld1", "fchs", "fabs", "fsqrt", "fild", "fxch") or (q.startswith("f") and q[1:4] in ("mul", "add", "sub", "div") ) or (q == "fstp" and "st(" in seen[order[j]].op_str):
                    fr += 1
    f["fret"] = fr
    return f, seen


RETN = {}


def pops_too_much(seen, start):
    """True when every return pops registers or locals this code never pushed: it is the rest of
    a function whose beginning lies elsewhere."""
    d, todo, res = {start: 0}, [start], set()
    while todo:
        x = todo.pop()
        i, dep = seen.get(x), d[x]
        if i is None:
            continue
        m, o = i.mnemonic, i.operands
        if m.startswith("ret"):
            res.add(dep)
            continue
        if m in ("push", "pushfd"):
            dep += 4
        elif m in ("pop", "popfd"):
            dep -= 4
        elif m in ("sub", "add") and i.op_str.startswith("esp,") and o[1].type == X.X86_OP_IMM:
            dep += o[1].imm if m == "sub" else -o[1].imm
        elif m in ("leave",) or m == "mov" and i.op_str.startswith("esp,"):
            continue
        elif m == "call" and o[0].type == X.X86_OP_IMM:
            dep -= RETN.get(o[0].imm & 0xFFFFFFFF, 0)
        nxt = [] if m == "jmp" else [x + i.size]
        if m[0] == "j" and o[0].type == X.X86_OP_IMM:
            nxt.append(o[0].imm & 0xFFFFFFFF)
        for y in nxt:
            if y in seen and y not in d:
                d[y] = dep
                todo.append(y)
    return bool(res) and all(r < 0 for r in res)


def _refs(chunk):
    called, imms, js = set(), set(), []
    for a in chunk:
        seen, _, tails, _ = walk(CODE, a, STARTS)
        for i in seen.values():
            for op in i.operands:
                if op.type == X.X86_OP_IMM and (op.imm & 0xFFFFFFFF) in STARTS:
                    if i.mnemonic == "call":
                        called.add(op.imm & 0xFFFFFFFF)
                    elif i.mnemonic[0] != "j":
                        imms.add(op.imm & 0xFFFFFFFF)
        first = seen.get(a)
        js.append((a, first is not None and first.mnemonic == "jmp", tails, pops_too_much(seen, a)))
    return called, imms, js


def find_pieces(code, starts, pool):
    """Tracked starts that are only pieces of another function (SecuROM cut functions up and
    joined the parts with jumps): never called, no pointer to them anywhere, reached only by
    a jump from inside one function. Returns {piece: owner}."""
    called, imms, jumps, words, parts = set(), set(), collections.defaultdict(set), set(), set()
    for n, a, size in code.secs:
        if n in (".rdata", ".data"):
            k = size // 4
            words.update(v for v in struct.unpack_from("<%dI" % k, code.img, a - BASE) if v in starts)
    order = sorted(starts)
    for c, m, js in pool.imap_unordered(_refs, [order[k:k + 100] for k in range(0, len(order), 100)]):
        called |= c
        imms |= m
        for a, thunk, tails, part in js:
            if part:
                parts.add(a)
            for t in tails:
                jumps[t].add((a, thunk))
    own = {}
    for t, js in jumps.items():
        if t in called or t not in parts and (t in imms or t in words or len(js) != 1):
            continue
        a, thunk = min(js, key=lambda x: (x[1], x[0]))
        if not thunk:
            own[t] = a
    for t in parts:                          # SecuROM reaches some through computed jumps: owner unknown
        if t not in called and t not in own and not any(not k for _, k in jumps.get(t, ())):
            own[t] = 0
    for t in list(own):                      # a piece of a piece belongs to the outermost one
        a, n = own[t], 0
        while a in own and n < 50 and own[a] != t:
            a = own[a]
            n += 1
        own[t] = a
    return {t: a for t, a in own.items() if a not in own and not (a == 0 and jumps.get(t))}


def _init(starts, retn):
    global CODE, STARTS
    CODE, STARTS = Code(), starts
    RETN.clear()
    RETN.update(retn)


def _pre(chunk):
    out = []
    for a in chunk:
        seen, _, tails, _ = walk(CODE, a, STARTS)
        out.append((a, {(i.operands[0].imm if i.operands else 0) for i in seen.values() if i.mnemonic.startswith("ret")}, tails))
    return out


def _facts(chunk):
    return [(a, *_one(a)) for a in chunk]


def _one(a):
    f, seen = facts(CODE, a, STARTS)
    f["retn"] = RETN.get(a, 0)
    uses = collections.defaultdict(lambda: [0, 0, 0, 0])
    for ia, i in seen.items():               # is a callee's eax / st0 read right after the call?
        if i.mnemonic != "call" or i.operands[0].type != X.X86_OP_IMM:
            continue
        p = ia + i.size
        u = uses[i.operands[0].imm & 0xFFFFFFFF]
        u[0] += 1
        for _ in range(40):
            j = seen.get(p)
            if j is not None and j.mnemonic == "jmp" and j.operands[0].type == X.X86_OP_IMM:
                p = j.operands[0].imm & 0xFFFFFFFF
                continue
            if j is not None and j.mnemonic == "ret":
                u[3] += 1                    # handed on (or ignored) by a caller that returns at once
                break
            if j is None or j.mnemonic in ("call", "jmp"):
                break
            rd, wr = j.regs_access()
            rn = {GP.get(j.reg_name(r)) for r in rd}
            wn = {GP.get(j.reg_name(r)) for r in wr}
            if "eax" in rn and not (j.mnemonic in ("xor", "sub") and j.op_str in ("eax, eax", "ax, ax", "al, al")):
                u[1] += 1
                break
            if j.mnemonic in ("fstp", "fst", "fcomp", "fcom", "fmul", "fadd", "fsub", "fdiv", "fcompp", "fucompp", "fsubr", "fdivr", "fchs", "fabs", "fistp"):
                u[2] += 1
                break
            if j.mnemonic.startswith("f") or "eax" in wn:
                break
            p += j.size
    return f, dict(uses)


def main():
    import multiprocessing as mp
    jobs = int(os.environ.get("MH2_JOBS", "8"))
    code = Code()
    rows = list(csv.DictReader(open(os.path.join(ROOT, "decomp", "functions.tsv")), delimiter="\t"))
    starts = {int(r["addr"], 16): r for r in rows}
    rows_by = dict(starts)
    mp = mp.get_context("fork")
    old = os.path.join(ROOT, "work", "an", "facts.json")     # ret N of callees from the last run, if any
    known = {int(k): v["retn"] for k, v in json.load(open(old)).items()} if os.path.exists(old) else {}
    pieces, left = {}, dict(starts)
    for _ in range(3):                       # joining pieces can reveal more of them
        with mp.Pool(jobs, _init, (set(left), known)) as pool:
            more = find_pieces(code, left, pool)
        if not more:
            break
        pieces.update(more)
        left = {a: r for a, r in left.items() if a not in more}
    for t in pieces:
        while pieces[t] in pieces:
            pieces[t] = pieces[pieces[t]]
    starts = left
    order = sorted(starts)
    chunks = [order[k:k + 100] for k in range(0, len(order), 100)]
    keys = set(starts)
    with mp.Pool(jobs, _init, (keys, {})) as pool:
        pre = {a: (n, t) for part in pool.imap_unordered(_pre, chunks) for a, n, t in part}
    # ret N of everything (tail calls and thunks take their target's)
    for _ in range(6):
        for a, (n, tails) in pre.items():
            if n:
                RETN[a] = max(n)
            else:
                for t in tails:
                    if t in RETN:
                        RETN[a] = RETN[t]
    out, users = {}, collections.defaultdict(lambda: [0, 0, 0, 0])
    jumpers, callers = collections.defaultdict(set), collections.defaultdict(set)
    with mp.Pool(jobs, _init, (keys, dict(RETN))) as pool:
        for part in pool.imap_unordered(_facts, chunks):
            for a, f, uses in part:
                out[a] = f
                for t in f["tails"]:
                    jumpers[t].add(a)
                for t in f["calls"]:
                    callers[t].add(a)
                for t, u in uses.items():
                    for k in range(4):
                        users[t][k] += u[k]
    for a, f in out.items():
        f["called"], f["eax_used"], f["st0_used"], f["passed_on"] = users.get(a, [0, 0, 0, 0])
        f["callers"] = sorted(callers.get(a, ()))
        f["jumpers"] = sorted(jumpers.get(a, ()))
        r = starts[a]
        f["cat"], f["name"], f["size"] = r["category"], r["name"], int(r["size"])
    for t, a in pieces.items():
        out[t] = {"addr": t, "piece_of": a, "cat": rows_by[t]["category"], "name": rows_by[t]["name"], "size": int(rows_by[t]["size"]),
                  "n": 0, "blocks": [], "tails": [], "ret": [], "calls": [], "icalls": 0, "consts": [], "globs": [], "fpu": 0, "regs": [], "slots": {},
                  "fret": 0, "retn": 0, "called": 0, "eax_used": 0, "st0_used": 0, "passed_on": 0, "callers": [], "jumpers": [a], "tables": {}}
    json.dump({str(k): v for k, v in out.items()}, open(os.path.join(ROOT, "work", "an", "facts.json"), "w"))
    c = collections.Counter(tuple(f["regs"]) for f in out.values() if f["cat"] in ("game", "secu"))
    print(len(out), "functions;", "register arguments:", c.most_common(14))
    print("pieces of other functions", len(pieces))
    print("thunks", sum("thunk" in f for f in out.values()), "with indirect calls", sum(f["icalls"] > 0 for f in out.values()))
    print("float returns", sum(f["fret"] > 0 for f in out.values()))
    print("pieces reached only by jumps", sum(1 for a, f in out.items() if f["jumpers"] and not f["callers"]))


if __name__ == "__main__":
    main()
