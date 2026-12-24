#!/usr/bin/env bash
# Builds and runs the oracle on Linux: the same sources as build.ps1, compiled
# for 32-bit Windows with Zig's bundled Clang + MinGW headers, run under Wine.
#   tests/oracle/build.sh            # build + run all tests
#   tests/oracle/build.sh AlignUp64  # build + run tests whose name contains the filter
#
# Needs: zig (0.13 or newer) and a wine that runs 32-bit programs (system Wine,
# or Proton's files/bin/wine). Override with ZIG=/path/to/zig WINE=/path/to/wine.
# Tests run in their own prefix, build/oracle/wineprefix, never your default one.
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
out="$root/build/oracle"
mkdir -p "$out"

ZIG=${ZIG:-zig}
WINE=${WINE:-wine}
command -v "$ZIG" >/dev/null || { echo "zig not found (set ZIG=)"; exit 2; }
command -v "$WINE" >/dev/null || { echo "wine not found (set WINE=)"; exit 2; }

sources=(
    tests/oracle/main.cpp
    tests/oracle/pe_image.cpp
    tests/oracle/test_core.cpp
    tests/oracle/test_gameapp.cpp
    tests/oracle/stubs_gameapp.cpp
    tests/oracle/test_capp.cpp
    tests/oracle/test_file.cpp
    tests/oracle/stubs_file.cpp
    decomp/io/File.cpp
    decomp/core/CApp.cpp
    decomp/core/ProcessCheck.cpp
    decomp/core/GameApp.cpp
)

cd "$root"
# oracle.dll: the loader, the runner and the tests, at 0x10000000 like build.ps1.
# Zig links libc++ statically, so Wine needs no MinGW runtime DLLs.
"$ZIG" c++ -target x86-windows-gnu -std=c++17 -O2 -D_CRT_SECURE_NO_WARNINGS -Wno-invalid-offsetof \
    -shared "${sources[@]}" -o "$out/oracle.dll" \
    -Wl,--image-base=0x10000000 \
    -lbcrypt -lpsapi -lshell32

# oracle_host.exe: CRT-free placeholder linked at 0x00400000, fixed (no relocs).
# Zig's c++ driver always pulls in the MinGW start-up code, so compile only and
# link with Zig's bundled lld-link, the same flags as build.ps1.
zigdir=$(dirname "$(readlink -f "$(command -v "$ZIG")")")
"$ZIG" dlltool -m i386 -d "$zigdir/lib/libc/mingw/lib32/kernel32.def" -l "$out/kernel32.lib" -k
"$ZIG" c++ -target x86-windows-gnu -Os -fno-stack-protector -c tests/oracle/host.cpp -o "$out/host.obj"
"$ZIG" lld-link -nologo -out:"$out/oracle_host.exe" "$out/host.obj" "$out/kernel32.lib" \
    -base:0x400000 -fixed -dynamicbase:no -nodefaultlib -entry:HostEntry -subsystem:console -opt:noref

export WINEPREFIX="$out/wineprefix" WINEDEBUG=${WINEDEBUG:--all}
cd "$out"
exec "$WINE" ./oracle_host.exe "$root/ORIGINAL/Manhunt2_nosecu.exe" "${1:-}"
