#!/bin/sh
# Makes the typed text work/typed/c from work/typed/pc_types.json, on the project copy work/ghidra-typed (never on work/ghidra).
# Usage: tools/typed_text.sh prepare   once: untyped control text and the PC-side measurements (needs a fresh copy of work/ghidra)
#        tools/typed_text.sh names <names table>   once, for another names table than work/names.tsv: gives its names
#        tools/typed_text.sh           apply types, take wrong pointer types back (up to 6 rounds), export.
#                                      Runs check_types.py and check_against_src.py itself (remove src-check.tsv, untype.tsv and
#                                      leave.txt to start afresh); NAMES=<names table> in front of the command for another table
# TYPED=<folder> and PROJECT=<project copy> in front of the command choose other places than work/typed and work/ghidra-typed.
P=$(cd "$(dirname "$0")/.." && pwd); T=$P/${TYPED:-work/typed}; W=$P/${PROJECT:-work/ghidra-typed}; mkdir -p "$T"
eval "$(python3 -I -c 'import sys,shlex; sys.path.insert(0,sys.argv[1]); from setup import ghidra; h,e=ghidra(); print("HEAD="+shlex.quote(h)+"; export MAXMEM=5G JAVA_HOME="+shlex.quote(e.get("JAVA_HOME","")))' "$P/tools")"; [ -n "$HEAD" ] || exit 1
G() { L=$1; shift; "$HEAD" "$W" sh4 -process sh4.exe -noanalysis -max-cpu 2 -scriptPath "$P/tools/ghidra" "$@" > "$L" 2>&1; grep -E 'TRACE|SIZE|TYPES|UNTYPED|NOT FOUND|FAILED|EXPORT|ERROR' "$L" | cut -c1-200; }
if [ "$1" = names ]; then G "$T/names.log" -postScript ApplyNames.java "$2"; grep NAMED "$T/names.log"; exit; fi
if [ "$1" = prepare ]; then
  for f in ps2_types.json ps2-access.tsv; do [ -e "$T/$f" ] || cp "$P/work/typed/$f" "$T/"; done   # tools/setup.py makes these
  G "$T/prepare.log" -readOnly -postScript TracePointers.java "$T/pc-access.tsv" -postScript CallCleanup.java "$T/pc-calls.tsv" -postScript ExportAll.java "$T/control"; exit
fi
[ -e "$T/src-check.tsv" ] || { nice python3 -I "$P/tools/check_types.py" ${NAMES:+"$P/$NAMES"} > /dev/null; nice python3 -I "$P/tools/check_against_src.py" | head -2; }
touch "$T/untype.tsv" "$T/leave.txt"; sum() { cat "$1" | wc -l; }; old=x
for i in 1 2 3 4 5 6; do
  n=$(sum "$T/untype.tsv"); m=$(sum "$T/leave.txt")
  [ "$m" = "$old" ] || nice python3 -I "$P/tools/check_types.py" ${NAMES:+"$P/$NAMES"} | cut -c1-600
  old=$m; nice python3 -I "$P/tools/check_header.py" | cut -c1-300
  G "$T/apply.log" -postScript ApplyTypes.java "$T/pc_types.json" -postScript FixPointers.java "$T/untype.tsv" -postScript ExportAll.java "$T"
  nice python3 -I "$P/tools/past_end.py" | cut -c1-300 | grep -E '^(signatures|to untype|no variable)'
  [ "$(sum "$T/untype.tsv")" = "$n" ] && [ "$(sum "$T/leave.txt")" = "$m" ] && break
done
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
