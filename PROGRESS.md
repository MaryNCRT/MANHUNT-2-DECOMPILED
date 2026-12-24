# PROGRESS.md — Manhunt 2 PC Decomp

Project state. Written so anyone can pick this up with no prior context.

**Last update:** 2026-12-23

**2026-12-23, the big decompile:** the whole program was mapped and rewritten in waves. How it works, in order:

1. `tools/autooracle/analyze.py` reads facts about every function from the exe. The 15,886 tracked
   game entries are really about **11,900 functions**: 2,082 entries are only jumps to a function
   SecuROM moved, and 1,974 are pieces it cut out of one. Tracker counts include those entries, which
   take the status of the function they belong to.
2. Twenty address ranges were read and named, each checked by a second reader:
   `decomp/types/{names,classes,fields}.tsv`. `gentypes.py` turns them into
   `decomp/include/mh2/classes/`. Nobody edits those headers by hand; new facts go in as proposals
   (`proposals.py`).
3. `lift.py` writes the straight-line functions mechanically (`decomp/small/`). Everything else is
   written by hand from packs (`pack.py`), one file per pack, and then checked against the assembly by
   a separate reviewer. Format: `docs/WRITING-FUNCTIONS.md`.
4. The automatic oracle (`docs/AUTO-ORACLE.md`) runs both versions side by side. `integrate.py`
   marks a function `verified` only if it passed in exactly the file as it is now. Evidence:
   `decomp/oracle-results.tsv`. Functions that differ go back for repair.

`verified` here means tested one function at a time in an emulator with made-up inputs. Nothing has
been linked into a running game yet.

**State on 2026-12-23, real functions only:** 11,895 in total.

| Group | Functions | Meaning |
|---|---|---|
| Verified | 3,426 | passed the current oracle with the file exactly as it is now |
| Unverified, last test passed | 6,963 | the file changed after the test (renaming, repairs), so it needs a retest |
| Unverified, tested too little | 914 | no difference seen, but too few cases or blocks reached |
| Unverified, last test differed | 519 | includes functions repaired since, and known limits of the test |
| Unverified, other | 73 | signature, return-type or test errors, first-stage files, and one still to write (`0040CBE3`, part of the DXUT window procedure `0040C290`) |

`decomp/functions.tsv` holds the status per function, `decomp/oracle-results.tsv` the last result.
All 541 files with `@fn` functions compile for 32- and 64-bit; 9 functions declared `void` have a caller that seems to
read `eax`. No function is half-written, so there is no separate branch for unfinished work.

**Next, in this order:**

1. Fix the oracle first: a global that a "wild" case filled but the function only read is not reset before the next
   case (false differences, e.g. `004BDED0`, `005C3060`); clang keeps `float` locals unrounded on the FPU stack.
   Rerun the planted errors after each change.
2. Retest all 541 files with `oracle.py`, then `integrate.py`. This alone should settle most of the 6,963.
3. Repair what still differs, most differences first: ai (89), sound (45), collision (39), containers (39), fx (39),
   lib_other (35), ped (26), render (23), hud (22), animation (21), frontend (21).
4. Reach more blocks in functions tested too little: ai (215), containers (74), lib_other (72), fx (57), entity (54),
   animation (53), ped (52), weapons (43), sound (42), player (36).
5. Then link: 38 called functions, mostly C runtime, have no body under `decomp/` yet.

---

## 0. Where everything is

| Path | What it is |
|---|---|
| `E:\MANHUNT 2 DESCOMP\` | Repo and working tree (remote `MaryNCRT/MANHUNT-2-DESCOMP`). `.gitignore` blocks binaries, assets and analysis output. |
| `MH2GAME\Manhunt 2\` | Retail game install. **Do not modify.** |
| `ORIGINAL\` | Reference copies of the executables (not versioned). |
| `REFERENCE\` | Community repos, shallow clones, read-only (not versioned). See §4. |
| `TOOLS\` | Ghidra 12.1.2, GhidraMCP, REA package (not versioned). |
| `E:\rea-rea-agents-6.3.0` | REA source. |

---

## 1. Status

### Measured (by `tools/tracking.py`, never edited by hand)

<!-- progress:start -->
| Metric (measured by `tools/tracking.py`) | Progress | % | Count |
|---|---|---|---|
| Game code decompiled to readable C/C++ (by bytes) | `███████████████████▉` | **99.9 %** | 15822 of 15,886 functions |
| Game code verified against the original (by bytes) | `█████▏░░░░░░░░░░░░░░` | **26.1 %** | 4735 functions |
| Game functions with a confirmed name | `███████████████████▍` | 97.1 % | 15419 of 15,886 |
| DXUT functions replaced by the port | `░░░░░░░░░░░░░░░░░░░░` | 0.00 % | 0 of 20 identified |

Functions in the executable: 16,720. CRT, DXUT, import thunks and exception funclets are not part of the game-code total.
<!-- progress:end -->

### Per phase

<!-- phases:start -->
| # | Phase | Progress | % | M/E | Basis |
|---|---|---|---|---|---|
| 0 | Binary analysis and mapping | `██████░░░░░░░░░░░░░░` | 30.0 % | E | headers, imports, DRM layout, full boot path (WinMain, DXUT, game init, CApp), file system and path table mapped; most subsystems not mapped |
| 1 | Function inventory and library identification | `██████████████░░░░░░` | 70.0 % | E | SecuROM stubs and pieces folded into their functions; 585 C runtime and 121 exception entries identified; DXUT, CRI, zlib and RenderWare-style code named in the map |
| 2 | Subsystem map (strings, vtables, RTTI) | `███████████████░░░░░` | 75.0 % | E | every function assigned to one of 33 modules; about 11,000 of 11,900 named, 739 classes and 5,700 fields recovered, each range checked by a second reader |
| 3 | Catalog of original limits (docs/LIMITS.md) | `█▏░░░░░░░░░░░░░░░░░░` | 6.00 % | E | 4 limits, 1 bug and 5 fixed buffers found so far |
| 4 | Build skeleton x86 + x64 (CMake), boot with stubs | `░░░░░░░░░░░░░░░░░░░░` | 0.00 % | E | not started |
| 5 | Game data setup from installed folder or ISO | `░░░░░░░░░░░░░░░░░░░░` | 0.00 % | E | not started |
| 6 | Differential test harness (the oracle) | `█████████████████░░░` | 85.0 % | E | automatic oracle needs no hand-written test: runs both versions from the same random state; float tolerance and unreachable inputs are its known gaps |
| 7 | Decompilation: game code readable | `███████████████████▉` | 99.9 % | M | measured by bytes of game code |
| 8 | Decompilation: game code verified | `█████▏░░░░░░░░░░░░░░` | 26.1 % | M | measured by bytes of game code |
| 9 | Original mod support (docs/MODS.md) | `█▏░░░░░░░░░░░░░░░░░░` | 6.00 % | E | plan written; 1 of 18 plugin features located; file hook point and plain-text fallback found; nothing implemented |
| 10 | Improvements: widescreen, FPS, XInput, modern renderer | `░░░░░░░░░░░░░░░░░░░░` | 0.00 % | E | not started |

**M** = measured from `decomp/functions.tsv`. **E** = estimate, kept deliberately conservative, for phases with no countable unit yet (edit `docs/phases.tsv`).
<!-- phases:end -->

**Overall: the decompilation itself is at the measured percentage above (well under
1 %). Nothing compiles. Nothing is playable.**

---

## 2. Verified facts

### The retail executable is SecuROM-protected
`MH2GAME\Manhunt 2\Manhunt2.exe` (9,748,480 B) has `.securom`, `Stext`, `Sdata`…
sections, and `.text` has entropy 7.99: **it is encrypted** and cannot be analyzed
as-is.

**Decision:** the project **does not break or document DRM removal**. The reference
is the unprotected exe the user already had in other installs (the one the whole
modding scene uses):

| Copy | SHA-1 | Notes |
|---|---|---|
| `E:\Manhunt 2 remaster\Manhunt 2\Manhunt2.exe` → `ORIGINAL\Manhunt2_nosecu.exe` | `9a7053ada233b3aeb2433509dbeba9c45b086cbc` | **Reference.** 3,231,744 B, no LAA, unpatched |
| `E:\mh2\game\Manhunt 2\Manhunt2.exe` | `e272e836d3183a5fd5c8713b6c69b61dfba9dc02` | Same + LAA flag + 85 B in `.text` and 14 B in `.rdata` patched by mods |
| `E:\Manhunt 2\Manhunt2.exe` | `8e6bf178637d8a0c869eb5e431b459126006965e` | Patched variant |

Same `TimeDateStamp` (`0x4992F67C`) and same `.text/.rdata/.data` layout as retail:
it is the same build.

### Header
- PE32 i386, GUI, MSVC **8.0 (VS2005)**, ImageBase `0x400000`, entry `0x61C2A1`
- **`LARGE_ADDRESS_AWARE = False`** → source of the 2 GB limit
- `DllCharacteristics = 0` (no ASLR/DEP/NX-compat)
- Sections: `.text` 0x23649A · `.rdata` 0x4CD38 · `.data` 0x11C024 (VS) / 0x59000 (raw:
  ~1.1 MB of BSS, where the static pools will live) · `.rsrc` · `.secu` (SecuROM leftover)
- PDB: `W:\Manhunt2_PC\Assets\DvdRoot\Manhunt2.pdb` — not available. **No symbols.**
- One source path survives: `W:\Manhunt2_PC\Code\src\ai\graph.cpp`

### Ghidra inventory (`OUTPUT\inventory\`)
- **15,407 functions**, 2,141,510 bytes of code, **7,624 strings**
- Size buckets: <16 B: 4,433 · <256 B: 8,975 · <2 KB: 1,934 · ≥2 KB: 65
- 2,577 functions with auto names (`Catch@…`, switch cases, thunks): the rest are `FUN_…`

### Imports
| DLL | Use |
|---|---|
| `d3dx9_35.dll` | Only 6 functions: effects (`D3DXCreateEffectEx`/`Pool`) and matrices. `d3d9` is loaded dynamically |
| `fmodex.dll` (29) + `fmod_event.dll` (14) | Audio: FMOD Ex + Event System |
| `binkw32.dll` (12) | Video |
| `DINPUT8.dll` | Input (DirectInput only, **no XInput**) |
| `WSOCK32.dll` | `send/recv` (debug/network leftovers; to investigate) |
| `ADVAPI32` (services, SIDs, registry) / `VERSION` | Mostly SecuROM leftovers; to confirm |

All of these exist for x64 (D3D9, FMOD Ex, Bink) or can be replaced: nothing blocks
the 64-bit build.

### Windows 10/11 problems found so far
| Problem | Where | Port fix |
|---|---|---|
| Forced to a single CPU core | `0x6154F0`: `SetProcessAffinityMask(GetCurrentProcess(), 1)` | Call removed (`runtime/stubs`) |
| 2 GB address space | PE header, LAA off | x64 build; LAA on the x86 build |
| Any FMOD start-up failure closes the game ("Sound Error"): no audio device, headset unplugged at boot, odd driver | `Audio_Init` 0x4CE4E0 → `FatalError` 0x4CE4B0 | Fall back to no-sound output and keep running |

Limits are catalogued in [docs/LIMITS.md](docs/LIMITS.md).

---

## 3. Decisions

1. **64-bit path:** the same source compiles for x86 and x64. No patching the exe for
   x64. Portability rules are in `CLAUDE.md §2`.
2. **Game data source:** the port is set up from an installed game folder **or** the
   disc ISO, read directly by our own code. The original exe is never needed.
3. **REA:** the source build (`E:\rea-rea-agents-6.3.0`) cannot build its native addon
   on Windows (`build:windows-native` requires Linux + MinGW). We use the npm package
   `rea-agents@6.3.0` in `TOOLS\rea`, which ships `rea-windows-x64.node`.
   `rea doctor --provider ghidra` passes every Ghidra check, including
   `ghidra-native_authority`. Registered as an MCP server in `.mcp.json`.
4. Community mods found in other installs (`Manhunt2.NoTexureLimit.asi`,
   `Mh2Modern.asi`, `Manhunt2.DebugMenu.asi`, `Manhunt2.UM2.asi`…) are **hints for which
   limits exist and where**. Their code is not copied.
5. Repo language is English; `README_es.md` is the Spanish README.
6. **Treemap via BinViz** ([docs/PROGRESS-TREEMAP.md](docs/PROGRESS-TREEMAP.md)):
   `decomp/functions.tsv` stays the source of truth; `tools/generate_treemap.py`
   turns it into BinViz notes and renders `docs/progress/decompilation.svg`.
   `verified` → BinViz *nonmatching*, `readable` → *in-progress*; nothing is ever
   *matched* (byte-identical), so BinViz's headline and the decompilati.onl
   "Matching" badge read 0 % by design. BinViz is built locally with Rust into
   `TOOLS/binviz` (no prebuilt releases exist). No GitHub Action: rendering needs the
   original exe, which never enters the repo.

---

## 4. Community references (`REFERENCE\`, read-only)

| Repo | What it gives us |
|---|---|
| `winterheart/Manhunt2FSBanker` | FSB audio bank format (C++) |
| `spicybung/BLeeds` | Blender I/O for R* Leeds formats: `.mdl`, `.tex`/`.xtx`/`.chk`, anims (GPLv3) |
| `spicybung/Storyland` | Viewer/editor for MDL, TEX, COL2, IMG, LVZ, ANIM… (GPLv3) |
| `spicybung/Allens-MH2-Scripts` | IFP animation importer/exporter |
| `Blackbird88/mh2-affinity` | Single-core affinity fix → located in our exe (§2) |
| `LaurieWired/GhidraMCP` | Alternative Ghidra MCP plugin |

Documentation links (to read when each subsystem comes up):
- MDL format: https://sor3nt.github.io/MH2_MDL_Format_Documentation.html
- Script/level info: https://www.dixmor-hospital.com/mhs/index.php
- Plugin mods: https://www.dixmor-hospital.com/mods/plugin/
- Known PC issues: https://www.pcgamingwiki.com/wiki/Manhunt_2
- Also available if needed: angr, x64dbg

---

## 5. Decompilation log

| Date | Functions | Status | Notes |
|---|---|---|---|
| 2026-10-31 | `WinMain` 0x6155C0, `CountProcessesNamed` 0x615420 → `decomp/core/WinMain.cpp` | readable | Return value of 0x615420 confirmed in the disassembly (Ghidra lost it). Arity of 0x618EB0 unresolved. |
| 2026-10-31 | `MH2_InitGame` 0x6154F0 → `decomp/core/GameInit.cpp` | readable | Call order and `ECX` of every call read from the disassembly. Most callees unnamed. |
| 2026-10-31 | `Audio_Init` 0x4CE4E0, `Audio_TrackPeakMemory` 0x4CDEB0, `FatalError` 0x4CE4B0, sound error text/caption 0x40DC68 / 0x4CE4A0 → `decomp/audio/AudioInit.cpp` | readable | Mirrors FMOD Ex sample start-up; FMOD arguments from the disassembly (Ghidra's were wrong). Found limit L2 (15 MB FMOD pool). 0x4CDEB0 was assumed to be an error handler; it only tracks peak memory. |

| 2026-10-31 | `AlignUp64` 0x60DA60, `CountProcessesNamed` 0x615420 | **verified** | First functions verified by the oracle (`tests/oracle/`): 1,131,072 and 220 cases, 0 divergences, three runs. |

| 2026-11-05 | `GameApp::SetDefaults` 0x4DF5C0, `SetVersionString` 0x424990, `AlwaysTrue` 0x4202E6 → `decomp/core/GameApp.cpp` | **verified** | 156,000 / 240,000 / 1,000 oracle cases, 0 divergences. |
| 2026-11-05 | `GameApp::HandleEvent` 0x4DF660 → `decomp/core/GameApp.cpp` | readable | Jump table decoded by hand. 376,900 oracle cases, 0 divergences, but events 0x15/0x16 untested (callees missing). |
| 2026-11-05 | `GameApp::Initialise` 0x4DF610, `GameApp::Load` 0x4DF450, 0x4DF5B0 → `decomp/core/GameAppInit.cpp` | readable | ECX of every call from the disassembly. Ghidra claimed Load's failure branch never returns; it returns 0. |

| 2026-11-05 | `SetLoadingMessage` 0x4B0570, `Vec4Table_F620::Construct` 0x4B08C0, `ResetGlobals_0076BD80` 0x56EFB0 → `decomp/core/CApp.cpp` | **verified** | 100,000 / 1,260,180 / 113,000 oracle cases, 0 divergences. The last field of the reset block is a byte, not the dword Ghidra showed. |
| 2026-11-05 | `CApp_Init` 0x7D27F0 → `decomp/core/CAppInit.cpp` | readable | Split by SecuROM into jmp-joined pieces; read with `disasm.py follow`. Fails only if 0x5898C0 fails. Ghidra's draft had two calls wrong. |

| 2026-11-05 | `File::ReadLine` 0x53ABE0, `PackedFile::IsEOF` 0x53ACF0, `PackedFile::GetSize` 0x53AD10 → `decomp/io/File.cpp` | **verified** | 13,200,000 / 400,000 oracle cases, 0 divergences. |
| 2026-11-05 | `File_Open` 0x53BD00, `PackedFile::Read` 0x53AD20, `PackedFile::Close` 0x53AE70 → `decomp/io/File.cpp` | readable | The "last raw file" global 0x6A0394 is the `raw` field of the reader at 0x6A0390. Plain files pass through unpacked. Limit L4: one packed file at a time. zlib 1.1.4 identified and marked as library. |

### CApp_Init and the file path table
`CApp_Init` parses the level list with `TextScript_Parse` (0x541F90): UTF-16 files with
a BOM are folded to ASCII, `#` comments outside quotes are blanked, and the text goes to
a token handler. It reads **at most 80,000 bytes** (limit L3) and then writes one byte
past the buffer when a file reaches that size (bug B1).

The game's file names come from a **path table at 0x6A2A48–0x6A318C**: 155 records of
12 bytes `{slot, path A, path B}`, ended by a null slot, for 96 distinct string slots.
The first part holds console-style base paths; a later part overrides 59 slots with PC
paths. `Paths_Init` (0x53CF50, the very first step of `MH2_InitGame`) assigns every
record's path to its slot in order, so the **last record for a slot wins**. The game
calls it with `usePathA = 1`: on PC the level list is
**`global/initscripts/resource23.glg`**, not `LEVELS.txt`. The only special case: a
path A of `"controller_page"` becomes `global/pictures/MH2_controller.tex`.

**Correction (2026-11-05):** the previous commit said the PC game reads
`global/initscripts/LEVELS.txt`. That is path B of the record; PC uses path A. The
installed game confirms it: `global/initscripts/` has `resource23.glg` and no `LEVELS.txt`.

**`.glg` files** are packed text scripts: magic `Z2HM`, a 32-bit unpacked size, then a
zlib stream. See [docs/FORMATS.md](docs/FORMATS.md).

This table is the map of what the game loads: the mod file system hooks here. Path B
names the loose text equivalents (`LEVELS.txt`, `AITYPEDATA.ini`…), so the port can
accept either the original `.glg` or a plain text file in a mod folder.

Fixed buffers seen here: a 32-record pool, a 1 MB buffer and a 48 KB buffer
([docs/LIMITS.md](docs/LIMITS.md)).

### The main game object (`GameApp`, static at 0x79E728)
An application object with an event handler that returns 0/1/2 (error, processed, not
processed) and defaults `"MANHUNT"`, 640×480 and **30** at `+0x18` (frame limit (?)),
the shape of an application skeleton like RenderWare's (?). `Initialise` (event 0x15)
sets the version string to "0.9999"; `Load` loads the language, registers the saved
options ("soundType", "subtitles", "volumeSFX", "widescreen", "antialiasing"…),
prepares the save slots and starts `CApp` ("Initialising CApp"). `0x4202E6` always
returns 1 and jumps back into its thunk's `ret`: relocated by SecuROM, probably an
emptied check.

### Inventory cross-check (2026-10-31)
BinViz found 2,512 functions Ghidra lacked. 748 with strong evidence (pointer tables,
direct calls, address taken) were added; 1,765 without it were left out and listed.
Game functions: 14,929 → 15,677. Details: [docs/INVENTORY.md](docs/INVENTORY.md).

### The oracle
`tests/oracle/` runs the original code in-process: a placeholder exe linked at
0x400000 hands its address range to `oracle.dll`, which maps the hash-checked
original there, binds system imports and traps all others. Details and results in
[docs/METHODOLOGY.md](docs/METHODOLOGY.md).

### Game init sequence (`MH2_InitGame`)
Affinity lock → 0x53ABD0 → block layout 0x60DA80 → multisample probe (2/4/8/16) →
PSP-sized surface setup 0x60D420 (480x272 / 512x320) → main game object at 0x79E728 →
clock start → `Settings_ClampDetailLevel` → `Game_Init_004DF610` → **audio (FMOD)** →
`Game_Init_004DF450` (loads 4 things) → 0x4F8C40 → 0x4C5390 → sub-object vcall.

### Boot sequence (from WinMain)
1. Single-instance check: counts processes named `Manhunt2`, shows a localized
   "already running" box (EN/DE/FR/IT/ES) if more than one.
2. Command line: `-safe` (ignore saved settings), `-stereo` (stereo 3D mode).
3. Registers 11 game callbacks with **DXUT**.
4. `global/pictures/legal_fr.tex` present → French build.
5. Loads settings (or defaults), DXUT init / hotkeys / cursor / window "Manhunt 2".
6. Device creation (`0x40DC80`, a Rockstar-extended DXUTCreateDevice).
7. `MH2_InitGame` (`0x6154F0`): **affinity lock to 1 core**, then subsystem init.
8. DXUT main loop, then shutdown sequence (7 calls), exit code from DXUT.

## 6. Next work

1. Decompile `RawFile_Open` (0x53BCC0) and the raw file class: where file paths reach
   Windows, i.e. where the mod folders get checked
2. Decompile `TextScript_Parse` (0x541F90) and the level list handler (0x546D90)
3. Test in game that a plain-text file in place of a `.glg` loads in the original
   (the code says it should)
2. Identify the rest of DXUT and the 11 game callbacks (render/update entry points)
3. Separate remaining static libraries (STL, zlib?, others)
4. Design and build the differential test harness (`docs/METHODOLOGY.md`)
5. Cross-check PCGamingWiki issues against the binary → table in §2
6. Limits catalog → `docs/LIMITS.md`
7. CMake skeleton x86/x64 → `runtime/`

---

## 7. Reproducing the analysis

```powershell
$env:JAVA_HOME = "C:\Program Files\Microsoft\jdk-21.0.12.8-hotspot"
TOOLS\ghidra_12.1.2_PUBLIC\support\analyzeHeadless.bat OUTPUT\ghidra MH2 `
    -import ORIGINAL\Manhunt2_nosecu.exe -overwrite `
    -scriptPath OUTPUT\tools -postScript ExportInventory.java OUTPUT\inventory
python OUTPUT\tools\peinfo.py ORIGINAL\Manhunt2_nosecu.exe
```

REA:
```powershell
cd TOOLS\rea; npm install rea-agents@6.3.0
```
