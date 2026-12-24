#!/usr/bin/env bash
# Linux twin of ghidra.ps1: runs a Ghidra headless script read-only against
# the analyzed MH2 project.
#   OUTPUT/tools/ghidra.sh CallTree.java 0x61c2a1 3 OUTPUT/tree.txt
#   OUTPUT/tools/ghidra.sh --import    # first time: import + analyze the exe,
#                                      # then dump the inventory to OUTPUT/inventory
#
# Ghidra is found in GHIDRA_HOME, else the newest TOOLS/ghidra_*_PUBLIC.
# Java comes from JAVA_HOME or PATH (Ghidra needs a 64-bit JDK 21+).
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
if [ -z "${GHIDRA_HOME:-}" ]; then
    GHIDRA_HOME=$(ls -d "$root"/TOOLS/ghidra_*_PUBLIC 2>/dev/null | sort -V | tail -1 || true)
fi
headless="${GHIDRA_HOME:-}/support/analyzeHeadless"
[ -x "$headless" ] || { echo "Ghidra not found: set GHIDRA_HOME or unpack it in TOOLS/"; exit 2; }

mkdir -p "$root/OUTPUT/ghidra"
log="$root/OUTPUT/ghidra_script.log"

if [ "${1:-}" = "--import" ]; then
    mkdir -p "$root/OUTPUT/inventory"
    "$headless" "$root/OUTPUT/ghidra" MH2 \
        -import "$root/ORIGINAL/Manhunt2_nosecu.exe" -overwrite \
        -scriptPath "$root/OUTPUT/tools" \
        -postScript ExportInventory.java "$root/OUTPUT/inventory" >"$log" 2>&1
    echo "imported; inventory in OUTPUT/inventory (log: OUTPUT/ghidra_script.log)"
    exit 0
fi

[ $# -ge 1 ] || { sed -n '2,7p' "$0"; exit 2; }
script=$1; shift
"$headless" "$root/OUTPUT/ghidra" MH2 \
    -process Manhunt2_nosecu.exe -noanalysis -readOnly -scriptPath "$root/OUTPUT/tools" \
    -postScript "$script" "$@" >"$log" 2>&1
# Same filter as ghidra.ps1: only the script's own println output.
sed -n 's/^.*\.java> //; T; s/ (GhidraScript)[[:space:]]*$//; p' "$log"
