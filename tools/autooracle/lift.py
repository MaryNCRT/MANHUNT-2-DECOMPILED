#!/usr/bin/env python3
"""Writes C++ for straight-line functions (no branches) directly from their machine code.

Getters, setters, constructors of small objects, forwarding wrappers, static initialisers:
thousands of functions whose code says everything there is to say. Works on our own symbolic
model of the instructions; no decompiler output is involved. Anything it does not fully
understand is left for a person or agent. The oracle checks the result like any other code.

    lift.py ADDR ...                 print
    lift.py --all OUTDIR             write every function it can do, grouped by module (work/map/names.tsv)
"""
import csv, json, os, re, struct, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import oracle as O, analyze as A
from capstone import x86 as X
R32 = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")
class No(Exception): pass

class V:                                     # value: op tree
    __slots__ = ("k", "a", "ty")
    def __init__(s, k, a=(), ty="w"): s.k, s.a, s.ty = k, a, ty

def const(n): return V("c", (n & 0xFFFFFFFF,))

class Lift:
    def __init__(self, w, names, fields):
        self.w, self.names, self.fields = w, names, fields
    def fname(self, a):
        n = self.names.get(a)
        return "%s_%08X" % (n, a) if n else "Sub_%08X" % a

    def run(self, addr):
        w = self.w; a = w.canon(addr); f = w.facts[a]
        if len(f["blocks"]) != 1 and not (len(f["blocks"]) == 2 and f["tails"]): raise No("branches")
        ret, spec = w.abi_of(a)
        self.spec = spec; self.st = []; self.nt = 0; self.ptrs = set(); self.ext = {}; self.data = {}; self.tty = {}
        reg = {r: V("bad", (r,)) for r in R32}
        for r, _ in spec:
            if r in reg: reg[r] = V("p", (r,))
        if a not in ():
            for r in ("ebx", "esi", "edi", "ebp"):
                if reg[r].k == "bad": reg[r] = V("saved", (r,))
        stack = {}                           # offset from entry esp -> V
        sp = 0; fp = []; flags = None; low = {}
        for i, (r, m) in enumerate((x for x in spec if x[0] not in O.REGS)): stack[4 + 4 * int(r[1:])] = V("p", (r,), "u8" if m == 1 else "u16" if m == 2 else "w")
        x = a; n = 0
        def getr(name, size=4):
            full = A.GP[name]
            if full == "esp": raise No("esp")
            v = reg[full]
            if size == 4:
                if full in low: raise No("partial")
                if v.k == "bad": raise No("undefined " + full)
                return v
            if name in ("ah", "bh", "ch", "dh"): raise No("high byte")
            if full in low and low[full][1] >= size: v = low[full][0]
            elif full in low or v.k == "bad": raise No("partial")
            return V("cast", ("uint8_t" if size == 1 else "uint16_t", v), "u8" if size == 1 else "u16")
        def setr(name, v, size=4):
            full = A.GP[name]
            if full == "esp": raise No("esp")
            if size == 4: reg[full] = v; low.pop(full, None)
            else:
                if name in ("ah", "bh", "ch", "dh"): raise No("high byte")
                if reg[full].k == "c" and reg[full].a[0] == 0 and full not in low: reg[full] = V("zx", (v,)); return
                low[full] = (v, size)
        def ea(op):
            m = op.mem; i = ins
            if m.segment: raise No("segment")
            if m.base and i.reg_name(m.base) == "esp":
                if m.index: raise No("esp index")
                return ("stack", m.disp - (-sp) if False else m.disp + sp)
            base = getr(i.reg_name(m.base)) if m.base else None
            t = None
            if m.index:
                t = getr(i.reg_name(m.index))
                if m.scale > 1: t = V("*", (t, const(m.scale)))
            d = m.disp
            if base is None and t is None: return ("mem", V("g", (d & 0xFFFFFFFF,)), 0)
            if 0x638000 <= (d & 0xFFFFFFFF) < 0x7A1000:
                off = base if t is None else t if base is None else V("+", (base, t))
                return ("mem", V("+", (V("g", (d & 0xFFFFFFFF,)), off)), 0)
            if base is None: base, t = t, None; raise No("odd address")
            return ("mem", base if t is None else V("+p", (base, t)), d)
        def temp(v, ty):
            self.nt += 1; self.st.append(["let", self.nt, v, ty]); self.tty[self.nt] = ty
            return V("t", (self.nt,), ty)
        def load(op, ty=None):
            e = ea(op); size = op.size
            if e[0] == "stack":
                if e[1] not in stack: raise No("stack read %d" % e[1])
                v = stack[e[1]]
                if ty == "f": return V("asf", (v,), "f") if v.ty != "f" else v
                if size < 4: return V("cast", ("uint8_t" if size == 1 else "uint16_t", v), "u8")
                return v
            ty = ty or {4: "w", 2: "u16", 1: "u8"}.get(size)
            if ty is None: raise No("size")
            return temp(V("load", (e[1], e[2], ty)), ty)
        def store(op, v, ty=None):
            e = ea(op)
            if e[0] == "stack":
                if op.size != 4: raise No("small stack store")
                stack[e[1]] = V("rnd", (v,), "f") if ty == "f" and v.k[0] == "f" and v.k[1:] in ("+", "-", "*", "/") else v; return
            self.st.append(["store", e[1], e[2], ty or {4: "w", 2: "u16", 1: "u8"}.get(op.size) or self.no("size"), v])
        def rd(op, ty=None):
            if op.type == X.X86_OP_REG: return getr(ins.reg_name(op.reg), op.size)
            if op.type == X.X86_OP_IMM: return const(op.imm)
            return load(op, ty)
        def wr(op, v):
            if op.type == X.X86_OP_REG: setr(ins.reg_name(op.reg), v, op.size)
            else: store(op, v)
        def call(target, indirect, tail):
            nonlocal sp
            if indirect:
                fn = target
                # callee-pops count is unknown for indirect calls: only tail jumps are unambiguous
                raise No("indirect call")
            t = w.canon(target)
            if t not in w.facts or "piece_of" in w.facts[t]: raise No("odd callee")
            if t in w.vararg: raise No("vararg")
            nm = next((k for k, v in w.crt.items() if v == t), None)
            r, sp2 = w.abi_of(t)
            if w.facts[t]["cat"] == "import": raise No("import")
            args = []
            for q, m in sp2:
                if q in O.REGS:
                    if m: raise No("sub")
                    args.append(getr(q))
                else:
                    o = sp + 4 * int(q[1:]) + (4 if tail else 0)
                    if o not in stack: raise No("missing arg")
                    v = stack[o]; args.append(V("cast", ({1: "uint8_t", 2: "uint16_t"}[m], v), "u8") if m else v)
            if tail:
                want = w.facts[t]["retn"]
                if want != f["retn"]: raise No("tail pops")
            need = w.facts[t]["eax_used"] or r == "st0"
            self.nt += 1; k = self.nt
            self.st.append(["call", k, t, nm, args, r, [m for _, m in sp2]]); self.tty[k] = "f" if r == "st0" else "w"
            for q in ("eax", "ecx", "edx"): reg[q] = V("bad", (q,)); low.pop(q, None)
            v = V("t", (k,), self.tty[k])
            if r == "st0": fp.append(v)
            elif r == "al": low["eax"] = (v, 1)
            elif r == "ax": low["eax"] = (v, 2)
            elif r == "eax": reg["eax"] = v
            sp += w.facts[t]["retn"]
        done = False
        while n < 60:
            n += 1; ins = w.code.ins(x)
            if ins is None: raise No("bytes")
            m, o = ins.mnemonic, ins.operands; nx = x + ins.size
            if m == "nop" or (m == "lea" and ins.op_str in ("esp, [esp]", "ecx, [ecx]", "ebx, [ebx]")): x = nx; continue
            if m == "mov" and ins.op_str in ("edi, edi",): x = nx; continue
            if m == "push":
                q = o[0]; v = None
                if q.type == X.X86_OP_REG:
                    full = ins.reg_name(q.reg); v = reg[full] if full in reg and full not in low else None
                    if v is None: raise No("push")
                else: v = rd(q)
                sp -= 4; stack[sp] = v
            elif m == "pop":
                full = ins.reg_name(o[0].reg); reg[full] = stack.get(sp, V("bad", ("s",))); low.pop(full, None); sp += 4
            elif m in ("add", "sub") and o[0].type == X.X86_OP_REG and ins.reg_name(o[0].reg) == "esp": sp += o[1].imm if m == "add" else -o[1].imm
            elif m == "mov":
                if o[0].type == X.X86_OP_MEM and o[0].size < 4 and o[1].type == X.X86_OP_IMM: store(o[0], const(o[1].imm & (0xFF if o[0].size == 1 else 0xFFFF)))
                else: wr(o[0], rd(o[1]))
            elif m in ("movzx", "movsx"):
                v = rd(o[1]); b = o[1].size
                if v.ty not in ("u8", "u16") or v.k == "p": v = V("cast", ("uint8_t" if b == 1 else "uint16_t", v), "u8")
                if m == "movsx": v = V("cast", ("int8_t" if b == 1 else "int16_t", v), "i")
                setr(ins.reg_name(o[0].reg), v if o[0].size == 2 else V("zx" if m == "movzx" else "sx", (v,)), o[0].size)
            elif m == "lea":
                e = ea(o[1])
                if e[0] == "stack": raise No("address of a local")
                b, d = e[1], e[2]
                mm = o[1].mem
                if mm.index and not (0x638000 <= (mm.disp & 0xFFFFFFFF) < 0x7A1000):
                    b = V("+", (getr(ins.reg_name(mm.base)), b.a[1])) if mm.base else b
                    setr(ins.reg_name(o[0].reg), V("+", (b, const(d))) if d else b)
                else: setr(ins.reg_name(o[0].reg), V("off", (b, d)) if d else b)
            elif m == "xor" and o[0].type == o[1].type == X.X86_OP_REG and o[0].reg == o[1].reg: setr(ins.reg_name(o[0].reg), const(0), o[0].size)
            elif m in ("add", "sub", "and", "or", "xor", "imul") and len(o) == 2:
                l = rd(o[0]); r = rd(o[1]); op_ = {"add": "+", "sub": "-", "and": "&", "or": "|", "xor": "^", "imul": "*"}[m]
                if m == "add" and r.k == "c" and l.k in ("p", "t", "off") and o[0].type == X.X86_OP_REG:
                    d = r.a[0] - (1 << 32) if r.a[0] >> 31 else r.a[0]; v = V("off", (l, d))
                elif m == "or" and r.k == "c" and r.a[0] == 0xFFFFFFFF: v = r
                elif m == "and" and r.k == "c" and r.a[0] == 0: v = r
                else: v = V(op_, (l, r), l.ty)
                wr(o[0], v); flags = None
            elif m == "imul" and len(o) == 3: setr(ins.reg_name(o[0].reg), V("*", (rd(o[1]), rd(o[2]))))
            elif m in ("shl", "shr", "sar") and o[1].type == X.X86_OP_IMM:
                l = rd(o[0])
                if o[0].size != 4: raise No("small shift")
                wr(o[0], V({"shl": "<<", "shr": ">>", "sar": ">>s"}[m], (l, const(o[1].imm))))
            elif m in ("inc", "dec"): l = rd(o[0]); wr(o[0], V("+" if m == "inc" else "-", (l, const(1)), l.ty))
            elif m in ("neg", "not"): l = rd(o[0]); wr(o[0], V("neg" if m == "neg" else "~", (l,), l.ty)); flags = None
            elif m in ("cmp", "test"):
                l = rd(o[0]); r = rd(o[1])
                if m == "test":
                    if o[0].type == o[1].type == X.X86_OP_REG and o[0].reg == o[1].reg: r = const(0)
                    else: l, r = V("&", (l, r), l.ty), const(0)
                flags = (l, r, o[0].size)
            elif m.startswith("set"):
                if flags is None: raise No("flags")
                op_ = {"sete": "==", "setne": "!=", "setl": "<s", "setg": ">s", "setle": "<=s", "setge": ">=s", "setb": "<u", "seta": ">u", "setae": ">=u", "setbe": "<=u"}.get(m)
                if not op_ or (flags[2] != 4 and op_ not in ("==", "!=")): raise No(m)
                wr(o[0], V("cmp", (op_, flags[0], flags[1]), "b"))
            elif m in ("fld", "fild") and o[0].type == X.X86_OP_MEM:
                if m == "fild":
                    if o[0].size != 4: raise No("fild")
                    v = V("i2f", (rd(o[0]),), "f")
                elif o[0].size == 4: v = load(o[0], "f")
                elif o[0].size == 8 and not o[0].mem.base and not o[0].mem.index and (o[0].mem.disp & 0xFFFFFFFF) < 0x685000: v = V("d", (struct.unpack_from("<d", w.img, o[0].mem.disp - O.BASE)[0],), "f")
                else: raise No("fld")
                fp.append(v)
            elif m in ("fldz", "fld1"): fp.append(V("d", (0.0 if m == "fldz" else 1.0,), "f"))
            elif m in ("fst", "fstp") and o[0].type == X.X86_OP_MEM:
                if o[0].size != 4 or not fp: raise No("fst")
                v = fp.pop() if m == "fstp" else fp[-1]; store(o[0], v, "f")
            elif m in ("fadd", "fsub", "fmul", "fdiv", "fsubr", "fdivr") and len(o) == 1 and o[0].type == X.X86_OP_MEM and fp:
                if o[0].size == 4: r = load(o[0], "f")
                elif not o[0].mem.base and not o[0].mem.index and (o[0].mem.disp & 0xFFFFFFFF) < 0x685000: r = V("d", (struct.unpack_from("<d", w.img, o[0].mem.disp - O.BASE)[0],), "f")
                else: raise No("double")
                l = fp.pop(); op_ = {"a": "+", "s": "-", "m": "*", "d": "/"}[m[1]]
                fp.append(V("f" + op_, (r, l) if m.endswith("r") else (l, r), "f"))
            elif m in ("fchs", "fabs") and fp: fp.append(V("f" + m[1:], (fp.pop(),), "f"))
            elif m == "call":
                if o[0].type != X.X86_OP_IMM: raise No("indirect call")
                call(o[0].imm & 0xFFFFFFFF, False, False)
            elif m == "jmp" and o[0].type == X.X86_OP_IMM:
                t = o[0].imm & 0xFFFFFFFF
                if t in w.starts:
                    if sp != 0: raise No("tail with stack")
                    call(t, False, True); done = True; tail = True; break
                nx = t
            elif m == "ret":
                if sp != 0: raise No("stack at ret %d" % sp)
                done = True; break
            else: raise No(m + " " + ins.op_str)
            x = nx
        if not done: raise No("too long")
        for r in ("ebx", "esi", "edi", "ebp"):
            if reg[r].k != "saved" and not (reg[r].k == "p" and reg[r].a[0] == r): raise No("clobbers " + r)
        rv, kind = None, "void"
        if ret == "st0" or fp:
            if len(fp) != 1: raise No("float return")
            rv, kind = fp[0], "st0"
        elif "eax" in low: rv, kind = low["eax"][0], "al" if low["eax"][1] == 1 else "ax"
        elif reg["eax"].k not in ("bad", "saved"): rv, kind = reg["eax"], "eax"
        elif f["eax_used"]: raise No("return value unknown")
        if kind not in ("void", "st0") and not f["eax_used"] and self.leftover(rv, f): rv, kind = None, "void"
        return self.emit(a, kind, rv)

    def members(self, body, c):
        """AT(type, self, off) -> self->field where the class header has that field with that width."""
        lay = self.w.layout[c]
        W = {"word_t": 4, "uint8_t*": 4, "void*": 4, "float": 4, "uint16_t": 2, "uint8_t": 1}
        P = {"int32_t": 4, "uint32_t": 4, "float": 4, "int16_t": 2, "uint16_t": 2, "int8_t": 1, "uint8_t": 1, "bool": 1, "char": 1}
        hit = [0]
        def look(ty, off):
            f = lay.get(str(int(off, 16)))
            if not f or f[1]: return None
            t, _, nm = f; ptr = t.endswith("*")
            if (4 if ptr else P.get(t)) != W[ty] or (ty == "float") != (t == "float"): return None
            hit[0] += 1; return t, "self->" + nm, ptr
        def st(m):
            f = look(m.group(1), m.group(2))
            if not f: return m.group(0)
            t, x, ptr = f; v = m.group(3); ty = m.group(1)
            if t == "bool" and v not in ("0", "1") and not re.search(r"[=<>!]", v): return "    *(uint8_t*)&%s = %s;" % (x, v)     # copied as a byte: may hold more than 0 or 1
            if ptr: v = "nullptr" if v == "0" else "(%s)(%s)" % (t, v) if ty == "word_t" else "(%s)%s" % (t, v if re.fullmatch(r"\w+", v) else "(%s)" % v)
            elif ty != "float" and not re.fullmatch(r"-?\w+", v) or (t == "bool" and v not in ("0", "1")) or (ty == "uint8_t*"): v = "(%s)(word_t)(%s)" % (t, v) if ty == "uint8_t*" else "(%s)(%s)" % (t, v)
            return "    %s = %s;" % (x, v)
        def ld(m):
            f = look(m.group(1), m.group(2))
            if not f: return m.group(0)
            t, x, ptr = f; ty = m.group(1)
            if ptr: return "((word_t)%s)" % x if ty == "word_t" else "((uint8_t*)%s)" % x
            if ty == "float" or t == ty: return x
            return "((%s)%s)" % (ty, x) if ty != "uint8_t*" else "((uint8_t*)(uintptr_t)%s)" % x
        k = body.index("\n{") if "\n{" in body else len(body)
        head, rest = body[:k], body[k:]
        rest = re.sub(r"(?m)^    AT\(([\w*]+), self, 0x([0-9A-F]+)\) = (.*);$", st, rest)
        rest = re.sub(r"AT\(([\w*]+), self, 0x([0-9A-F]+)\)", ld, rest)
        rest = re.sub(r"return \(\((\w+)\)(self->\w+)\);", r"return (\1)\2;", rest)
        return head.replace("void* self", c + "* self") + rest

    def leftover(self, rv, f):
        """Nobody reads eax: is its last value just a by-product of the work (so: void)?"""
        while rv.k in ("cast", "zx", "sx"): rv = rv.a[-1]
        if rv.k == "p" and rv.a[0] == "ecx": return False
        used = [v for s in self.st for v in ([s[2]] if s[0] == "let" else [s[1], s[4]] if s[0] == "store" else s[4])]
        if rv.k == "t":
            if any(has(v, rv.a[0]) for v in used): return True
            return any(s[0] == "call" and s[1] == rv.a[0] for s in self.st) and not f["passed_on"] and f["called"] > 0
        if rv.k in ("p", "c"): return any(q.k == rv.k and q.a == rv.a for v in used for q in walkv(v))
        return any(q is rv for v in used for q in walkv(v))

    def no(self, m): raise No(m)

    def emit(self, a, kind, rv):
        st = self.st
        # which temps/params are used as addresses
        def base(v):
            while v.k in ("off", "+p"): v = v.a[0]
            return v
        def scan(v, ptr=False):
            if not isinstance(v, V): return
            if ptr and v.k in ("p", "t"): self.ptrs.add((v.k, v.a[0]))
            if v.k == "load": scan(v.a[0], True); return
            if v.k in ("off",): scan(v.a[0], True); return
            if v.k == "+p": scan(v.a[0], True); scan(v.a[1]); return
            for q in v.a: scan(q)
        uses = collections.Counter()
        def count(v):
            if not isinstance(v, V): return
            if v.k == "t": uses[v.a[0]] += 1
            for q in v.a: count(q)
        def vals(s): return [s[2]] if s[0] == "let" else [s[1], s[4]] if s[0] == "store" else list(s[4])
        for s in st:
            if s[0] == "store": scan(s[1], True); scan(s[4])
            else:
                for v in vals(s): scan(v)
            if s[0] == "call" and s[4] and self.w.abi_of(s[2])[1] and self.w.abi_of(s[2])[1][0][0] == "ecx": scan(s[4][0], True)
            for v in vals(s): count(v)
        if rv is not None: scan(rv); count(rv)
        inline = {}
        lines = []
        P = {}
        pn = 0
        for r, m in self.spec:
            if r == "ecx": P[r] = "self"; self.ptrs.add(("p", r))
            else: pn += 1; P[r] = "a%d" % pn
        def isptr(v): return (v.k in ("p", "t") and (v.k, v.a[0]) in self.ptrs) or v.k in ("off", "+p", "g")
        def E(v, want=None):
            """expression text; want: 'w' word, 'p' pointer, 'f' float"""
            k = v.k
            if k == "c":
                n = v.a[0]
                if want == "p" and n == 0: return "nullptr"
                if 0x638000 <= n < 0x7A1000: return G(n) if want == "p" else "(word_t)" + G(n)
                if want == "f": raise No("float constant")
                if self.w.code.is_code(n) and n in self.w.facts: self.fnref(n); return "(word_t)&" + self.fname(self.w.canon(n))
                return str(n) if n < 256 else str(n - (1 << 32)) if n > 0xFFFFFF00 else "0x%X" % n
            if k == "g": return G(v.a[0]) if want == "p" else "(word_t)" + G(v.a[0])
            if k == "p":
                t = P[v.a[0]]
                if v.ty == "f" : return t
                if want == "f": raise No("float param as word")
                if want == "p" and ("p", v.a[0]) not in self.ptrs: return "(uint8_t*)" + t
                return t if want == "p" or ("p", v.a[0]) not in self.ptrs else "(word_t)" + t
            if k == "asf":
                q = v.a[0]
                if q.k == "p": self.fparam.add(q.a[0]); return P[q.a[0]]
                if q.k == "c": return repr(struct.unpack("<f", struct.pack("<I", q.a[0]))[0]) + "f"
                if q.k == "t" and q.ty != "f": raise No("word used as float")
                return E(q, "f")
            if k == "t":
                t = inline.get(v.a[0]) or "v%d" % v.a[0]
                p = ("t", v.a[0]) in self.ptrs
                if want == "p" and not p: return "(uint8_t*)" + t
                if want != "p" and p and v.ty == "w": return "(word_t)" + t
                return t
            if k == "off": s = "%s %s 0x%X" % (E(v.a[0], "p"), "+" if v.a[1] >= 0 else "-", abs(v.a[1])); return "(" + s + ")" if want == "p" else "(word_t)(" + s + ")"
            if k == "+p": s = "(%s + %s)" % (E(v.a[0], "p"), E(v.a[1])); return s if want == "p" else "(word_t)" + s
            if k == "zx": return E(v.a[0])
            if k == "sx": return "(int32_t)" + E(v.a[0])
            if k == "cast": return "(%s)%s" % (v.a[0], par(E(v.a[1])))
            if k == "load":
                b, d, ty = v.a
                return mem(b, d, ("p" if want == "p" else ty))
            if k == "rnd": return "(float)" + E(v.a[0], "f")
            if k == "d": return ("%r" % v.a[0]) + ("f" if struct.unpack("<f", struct.pack("<f", v.a[0]))[0] == v.a[0] else "")
            if k == "i2f": return "(float)(int32_t)" + par(E(v.a[0]))
            if k in ("f+", "f-", "f*", "f/"): return "(%s %s %s)" % (E(v.a[0], "f"), k[1], E(v.a[1], "f"))
            if k == "fchs": return "-" + par(E(v.a[0], "f"))
            if k == "fabs": raise No("fabs")
            if k == "neg": return "(0 - %s)" % E(v.a[0])
            if k == "~": return "~" + par(E(v.a[0]))
            if k == "cmp":
                o = v.a[0]; c = "(int32_t)" if o.endswith("s") else "(uint32_t)" if o.endswith("u") else ""
                return "(%s%s %s %s%s)" % (c, E(v.a[1]), o.rstrip("su"), c, E(v.a[2]))
            if k == ">>s": return "(word_t)((int32_t)%s >> %d)" % (par(E(v.a[0])), v.a[1].a[0])
            if k in ("+", "-", "*", "&", "|", "^", "<<", ">>"):
                if k == "+" and v.a[0].k == "g":
                    s = "(%s + %s)" % (G(v.a[0].a[0]), E(v.a[1])); return s if want == "p" else "(word_t)" + s
                s = "(%s %s %s)" % (E(v.a[0]), k, E(v.a[1])); return "(uint8_t*)" + s if want == "p" else s
            raise No("expr " + k)
        def par(s): return s if re.fullmatch(r"[\w.]+|\(.*\)", s) and s.count("(") <= 1 else "(" + s + ")"
        T = {"w": "word_t", "u8": "uint8_t", "u16": "uint16_t", "f": "float", "p": "uint8_t*"}
        def G(n):
            nm = ("vt_%s_%08X" % (re.sub(r"\W+", "_", self.w.vts[n]), n)) if n in self.w.vts else "g_%08X" % n
            self.data[n] = nm; return nm
        def mem(b, d, ty):
            if b.k == "g" and not d: return "AT(%s, %s, 0)" % (T[ty], G(b.a[0]))
            return "AT(%s, %s, 0x%X)" % (T[ty], E(b, "p"), d) if d >= 0 else "AT(%s, %s, -0x%X)" % (T[ty], E(b, "p"), -d)
        self.fparam = set()
        self.fnref = lambda n: self.ext.setdefault(self.w.canon(n), "void %s();" % self.fname(self.w.canon(n))) if self.w.canon(n) not in self.ext else None
        # float params must be known before printing: find 'asf' of params
        def fl(v):
            if not isinstance(v, V): return
            if v.k == "asf" and v.a[0].k == "p": self.fparam.add(v.a[0].a[0])
            for q in v.a: fl(q)
        for s in st:
            for v in vals(s): fl(v)
        if rv is not None: fl(rv)
        if any(("p", q) in self.ptrs for q in self.fparam): raise No("float and pointer")
        def usedw(v):
            if not isinstance(v, V): return
            if v.k == "p" and v.a[0] in self.fparam: raise No("float param as word")
            for q in ((), v.a)[v.k != "asf" or v.a[0].k != "p"]: usedw(q)
        for s in st:
            for v in vals(s): usedw(v)
        if rv is not None: usedw(rv)
        # a load may move down to its single use only if nothing with an effect lies between it and
        # the place where that use finally lands (the use may itself be moved on)
        final, movable = {}, {}
        for i in range(len(st) - 1, -1, -1):
            final[i] = i
            if st[i][0] not in ("let", "call"): continue
            k = st[i][1]; us = [j for j in range(i + 1, len(st)) if any(has(v, k) for v in vals(st[j]))]
            end = final[us[0]] if us else len(st)
            movable[k] = uses[k] == 1 and not any(st[j][0] != "let" for j in range(i + 1, end))
            if st[i][0] == "let" and movable[k]: final[i] = end
            elif st[i][0] == "call" and movable[k] and end == i + 1: final[i] = end
        for i, s in enumerate(st):
            if s[0] == "let":
                k = s[1]; ptr = ("t", k) in self.ptrs
                txt = E(s[2], "p" if ptr else None)
                # inline when used once and nothing with an effect comes before that use
                if uses[k] == 0: continue
                if movable[k]: inline[k] = txt; continue
                lines.append("    %s v%d = %s;" % (T["p" if ptr else s[3]], k, txt))
            elif s[0] == "store":
                _, b, d, ty, v = s
                if ty == "f": val = E(v, "f")
                elif isptr(v) and v.k != "g" and ty == "w": ty = "p"; val = E(v, "p")
                elif ty == "w" and v.k in ("g",) or (v.k == "c" and 0x638000 <= v.a[0] < 0x7A1000 and ty == "w"): ty = "p"; val = E(v, "p")
                else: val = E(v)
                if v.ty == "f" and ty != "f": raise No("float as word")
                lines.append("    %s = %s;" % (mem(b, d, ty), val))
            else:
                _, k, t, nm, args, r, ms = s
                out, tys = [], []
                sig = self.w.abi_of(t)[1]
                for (q, m), v in zip(sig, args):
                    if v.k == "saved" or v.k == "bad": raise No("odd argument")
                    p = (q == "ecx") or (isptr(v) and not m)
                    if v.ty == "f": out.append(E(v, "f")); tys.append("float")
                    elif v.k == "p" and v.a[0] in self.fparam: out.append(P[v.a[0]]); tys.append("float")
                    else: out.append(E(v, "p" if p else None)); tys.append({1: "uint8_t", 2: "uint16_t"}.get(m) or ("void*" if p else "word_t"))
                if nm:
                    if nm == "atexit" and args[0].k == "c" and self.w.canon(args[0].a[0]) in self.w.facts:
                        h = self.w.canon(args[0].a[0])
                        self.ext.setdefault(h, "void %s();" % self.fname(h)); c = "atexit(%s)" % self.fname(h)
                    elif nm in ("free", "malloc"):
                        c = "%s(%s)" % (nm, E(args[0], "p" if nm == "free" else None))
                        if nm == "malloc" and uses[k]: self.ptrs.add(("t", k)); c = "(uint8_t*)" + c
                    else: raise No("crt call")
                    self.crt = True
                    if uses[k]:
                        if nm == "atexit": c = "(word_t)" + c
                        lines.append("    %s v%d = %s;" % ("uint8_t*" if nm == "malloc" else "word_t", k, c))
                    else: lines.append("    %s;" % c)
                    continue
                ptr = ("t", k) in self.ptrs
                rt = "float" if r == "st0" else {"al": "uint8_t", "ax": "uint16_t"}.get(r) or ("void" if not uses[k] else "uint8_t*" if ptr else "word_t")
                decl = "%s %s(%s);" % (rt, self.fname(t), ", ".join(tys))
                if self.ext.get(t, decl) != decl: raise No("two shapes of one callee")
                self.ext[t] = decl
                c = "%s(%s)" % (self.fname(t), ", ".join(out))
                if t == a: raise No("recursion")
                rest = [j for j in range(i + 1, len(st)) if any(has(v, k) for v in vals(st[j]))]
                if not uses[k]: lines.append("    %s;" % c)
                elif movable[k] and final[i] != i: inline[k] = c
                else: lines.append("    %s v%d = %s;" % (rt, k, c))
        rt = "void"
        if kind != "void":
            if kind == "st0": rt = "float"; txt = E(rv, "f")
            elif kind in ("al", "ax"): rt = "uint8_t" if kind == "al" else "uint16_t"; txt = E(rv)
            elif isptr(rv) or (rv.k == "c" and 0x638000 <= rv.a[0] < 0x7A1000): rt = "void*"; txt = E(rv, "p")
            else: rt = "word_t"; txt = E(rv)
            lines.append("    return %s;" % (txt[1:-1] if txt.startswith("(") and txt.endswith(")") and balanced(txt[1:-1]) else txt))
        ps = []
        for r, m in self.spec:
            t = "void*" if r == "ecx" else "float" if r in self.fparam else "uint8_t*" if ("p", r) in self.ptrs else {1: "uint8_t", 2: "uint16_t"}.get(m, "word_t")
            ps.append("%s %s" % (t, P[r]))
        ann = "// @fn 0x%08X %s(%s)" % (a, kind, ",".join(r + {0: "", 1: ":b", 2: ":w"}[m] for r, m in self.spec))
        body = "%s\nextern \"C\" %s %s(%s)\n{\n%s\n}\n" % (ann, rt, self.fname(a), ", ".join(ps), "\n".join(lines)) if lines else "%s\nextern \"C\" %s %s(%s) {}\n" % (ann, rt, self.fname(a), ", ".join(ps))
        # self is void*: byte arithmetic needs a byte pointer
        body = re.sub(r"\(self ([+-])", r"((uint8_t*)self \1", body)
        body = re.sub(r"return self ([+-])", r"return (uint8_t*)self \1", body)
        body = re.sub(r"AT\(uint8_t\*, (.*)\) = self;", r"AT(void*, \1) = self;", body)
        if a in self.ext: raise No("refers to itself")
        c = self.fields.get(a)
        if c and "void* self" in body: body = self.members(body, c)
        abis = ["// @abi 0x%08X %s(%s)" % (t, self.w.abi_of(t)[0], ",".join(r + {0: "", 1: ":b", 2: ":w"}[m] for r, m in self.w.abi_of(t)[1])) for t in self.ext]
        return body, self.ext, self.data, abis

def walkv(v):
    if isinstance(v, V):
        yield v
        for q in v.a: yield from walkv(q)
def has(v, k):
    return isinstance(v, V) and ((v.k == "t" and v.a[0] == k) or any(has(q, k) for q in v.a))
def balanced(s):
    d = 0
    for ch in s:
        d += (ch == "(") - (ch == ")")
        if d < 0: return False
    return d == 0

def main():
    w = O.World(); O.load_abis(w); w.abi = {a: v for a, v in w.abi.items() if a in w.owned}; names, mods, classof = {}, {}, {}
    lp = os.path.join(O.ROOT, "work/map/layout.json"); w.layout = json.load(open(lp)) if os.path.exists(lp) else {}
    w.vts = {int(c["vtable"], 16): c["class"] for c in json.load(open(os.path.join(O.ROOT, "work/map/classes.json"))) if not c["class"].startswith(".")}
    p = os.path.join(O.ROOT, "work/map/names.tsv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p), delimiter="\t"):
            a = int(r["addr"], 16); mods[a] = r["module"]
            c = re.sub(r"\W+", "_", r["class"]).strip("_")
            if c in w.layout: classof[a] = c
            if r["name"] != "-": names[a] = (r["class"].split("::")[-1] + "_" if r["class"] != "-" else "") + r["name"]
    L = Lift(w, names, classof)
    if sys.argv[1] != "--all":
        for s in sys.argv[1:]:
            try:
                b, e, d, ab = L.run(int(s, 16)); print("\n".join(ab)); print("\n".join(e.values())); print(b)
            except No as x: print(s, "NO", x)
        return
    out = sys.argv[2]; why = collections.Counter(); files = collections.defaultdict(list)
    done = {int(r["addr"], 16) for r in csv.DictReader(open(os.path.join(O.ROOT, "decomp/functions.tsv")), delimiter="\t") if r["status"] not in ("todo", "") and not r["file"].startswith("decomp/small/")}
    order = [a for _, a in json.load(open(os.path.join(O.ROOT, "work/map/order.json")))]
    for a in order:
        f = w.facts[a]
        if a in done or "piece_of" in f or f["n"] > 40 or f["cat"] not in ("game", "secu") or 0x616000 <= a < 0x6324E0: continue
        try: files[mods.get(a, "misc")].append((a, L.run(a)))
        except No as x: why[str(x).split(" ")[0] if "missing" not in str(x) else str(x)] += 1
        except (KeyError, ValueError, OverflowError) as x: why["error " + repr(x)[:40]] += 1
    os.makedirs(out, exist_ok=True); n = 0
    for mod, fs in files.items():
        groups = []                          # each: ext, data, abis, bodies, own
        for a, (b, e, d, abis) in fs:
            for g in groups[-4:] if len(groups) > 4 else groups:
                if len(g["body"]) < 60 and all(g["ext"].get(t, x) == x and t not in g["own"] for t, x in e.items()) and a not in g["ext"] and not any(re.search("_%08X\\b" % q, x) for q in e for x in g["body"] if q in g["own"]): break
            else:
                g = {"ext": {}, "data": {}, "ab": {}, "body": [], "own": set(), "first": a}; groups.append(g)
            g["ext"].update(e); g["data"].update(d); g["body"].append(b); g["own"].add(a); n += 1
            for x in abis: g["ab"][x] = 1
        for g in groups:
            src = "\n".join(g["body"])
            cls = sorted({c for c in w.layout if re.search(r"\b%s\* self" % c, src)})
            s = "// Small straight-line functions of the %s code: getters, setters, wrappers.\n// Written by tools/autooracle/lift.py from the machine code.\n#include \"mh2/types.h\"\n#include \"mh2/crt.h\"\n%s\n" % (mod, "".join('#include "mh2/classes/%s.h"\n' % c for c in cls))
            s += "extern \"C\" {\n" + "".join(x + "\n" for x in g["ext"].values()) + "".join("extern uint8_t %s[];\n" % g["data"][k] for k in sorted(g["data"])) + "}\n" + "\n".join(g["ab"]) + "\n\n" + src
            d = os.path.join(out, mod); os.makedirs(d, exist_ok=True)
            open(os.path.join(d, "Small_%08X.cpp" % g["first"]), "w").write(s)
    print("written", n, "not done:", why.most_common(30))
main()
