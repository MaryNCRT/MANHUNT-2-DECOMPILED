# The automatic oracle

`tests/oracle/` needs a hand-written test per function. `tools/autooracle/` needs none: it
runs the original function and ours in an emulator (Unicorn) from the same random state and
compares everything they do. This is how functions reach **verified** in bulk.

## What one case does
1. Both sides start with the same registers, stack arguments and memory. Memory is filled
   the first time it is read: pointers, small numbers, floats, and constants the function
   compares against. Both sides see the same values.
2. Calls to other functions are not run. Both sides get the same made-up result, and the
   call is recorded. (If that shows a difference, a second mode runs the original callees.)
3. These must agree: every byte written outside the stack, the order, target and arguments
   of every call, the contents of stack buffers handed to calls, and the return value.

A function is **verified** when at least 40 comparable cases show no difference *and* they
reached at least 90 % of the original's basic blocks. Otherwise it stays `readable`.

## What it cannot see
- Floats may differ by 4 parts in a million (the original keeps 80-bit precision for longer).
- A function's behaviour with the *real* results of its callees, unless the real mode ran.
- Return values are compared only as declared; `check.py` flags a `void` whose callers read eax.
- Blocks no case reached (listed per function as `missed`).
- Inputs on which the original itself crashes are skipped, not counted.

## Files
| File | Use |
|---|---|
| `analyze.py` | facts about every function from its machine code (`work/an/facts.json`) |
| `show.py ADDR --asm` | everything known about a function |
| `check.py FILE` | quick compile and signature check, runs nothing |
| `oracle.py FILE` | the comparison |
| `lift.py` | writes straight-line functions directly from the machine code |
| `rtti.py`, `gentypes.py` | class names from the exe's type information; class headers from `decomp/types/` |
| `pack.py`, `integrate.py` | work packs for agents; results into `decomp/functions.tsv` |

Needs LLVM 20, and `capstone` and `unicorn` in a Python environment.

## Rules added on 2026-12-23 (version 3)

Stricter:
- A rounding difference is accepted only in values the original wrote with FPU instructions. Pointers and integers must be equal.
- The `@abi` line of a callee must have the same arguments as the callee's own `@fn` line, or the result is `abi`, not verified.
- Only results of the current oracle version, for exactly this file content, count (`integrate.py`).

Fairer, without letting errors through:
- **Impossible inputs.** An input is "unreal" when the original touches memory near address 0, uses a misaligned pointer, writes into code or
  constants, or acts differently when the unset part of the stack holds something else. If a function differs only on such inputs, it must reach the
  full bar (40 cases, 90% coverage) on the other inputs alone.
- **Callees that change memory.** In some cases a stubbed callee changes memory that was read before. Agreement counts, a difference does not.
- **Calls that never return** (C++ throws): both sides are compared up to that call.
- **Recursion** is recorded as a call on both sides.
- Blocks that need an object at a negative address (`lea r,[b+k]; test r,r; je`) are not part of the coverage.
- Inputs are aimed at compares that decide about blocks not reached yet.

Seven planted errors (wrong constant, pointer off by 4, missing store, wrong order and so on) are the test of the test: all must be found after each change.
