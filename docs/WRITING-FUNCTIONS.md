# How to write a function

One `.cpp` per work pack, plain C++17, 32- and 64-bit. Every function is a free function with
C linkage, its address in its name, and one annotation line saying where the original takes
its arguments:

```cpp
// Sets how loud the entity is and wakes its sound source.
// @fn 0x00441940 void(ecx,s0,s1:b)
extern "C" void CEntitySound_SetVolume_00441940(CEntitySoundData* self, float volume, bool force)
```

`@fn ADDRESS RETURN(ARGS)`
- ARGS, in the order of the C++ parameters: registers (`ecx`, also `eax edx ebx esi edi` when the
  original really takes an argument there) and stack words `s0 s1 ...`. Add `:b` / `:w` when only a
  byte / 16 bits is read (`bool`, `uint8_t`, `int16_t`). A struct by value of 3 words: `s0:3`.
  Declare every stack word the caller passes, in place, even unused ones (`ret 8` = 2 words).
- RETURN: `void`, `eax`, `al` (bool/char), `ax`, `st0` (float/double), `edxeax` (64-bit).
  Look at the callers before writing `void`: constructors and many others return `self`.

Calling others
- Direct: declare `extern "C" float Name_00441150(CPed* self, int32_t a);` at the top and add
  `// @abi 0x00441150 st0(ecx,s0)` when the arguments are not what the dossier's defaults say.
  Use the prototype the dossier shows if there is one. All that matters to the linker is the address suffix.
- Virtual or through a pointer: always `CallThis<int32_t>(VFUNC(obj, 0x20), obj, a, b)`, `CallStd`, `CallC`
  (`mh2/call.h`). Never call a raw function pointer. The number and width of arguments must match the original.
- Windows or library imports: `extern "C" int32_t imp_GetTickCount();` (name as in the dossier, prefixed `imp_`).
- C library: `#include "mh2/crt.h"`.

Data
- Globals: `extern "C" int32_t g_LevelNumber_0075B72C;` (or an array / struct). Read-only constants
  become literals (`0.3f`), not globals. Vtables: `extern "C" uint8_t vt_CPed_00658A10[];`
- Class fields: include `mh2/classes/CPed.h` and use `self->health`. For a field the header does not
  have: `AT(float, self, 0x1C)`. Never edit the headers; propose fields instead (below).
- `word_t` is for a word that may be a pointer or a number. Never put a pointer in an `int`.
- Vectors: `Vec3` etc. from `mh2/math.h`.

Order matters: stores and calls must happen in the original's order where they can interact.
Do not skip "useless" writes or calls. Do not fix the original's bugs; note them in a comment.
Keep float maths in the original's order; intermediate results are 80-bit there, so use `double`
for a value the original keeps on the FPU stack, and `(float)` where it stores one.

Readable means: real names where the purpose is known, a short comment on what the function does,
loops and conditions as a person would write them. No decompiler names, no `goto` unless
unavoidable, no inline assembly, no pragmas. Mark real doubts with `(?)`.

`// @skip 0xADDR reason` for a function that is copy protection, or that you truly cannot do.
