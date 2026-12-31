#!/bin/zsh
# Try a change to shared headers without touching the working copy. Usage: tools/frozen.sh <script.py>
# Copies src, include, names and tools to work/frozen, checks everything there, runs `python3 script.py <root>` on the copy, checks again and
# shows what was lost. If nothing was, run the script on the real tree:  python3 script.py .
set -e; cd "$(dirname "$0")/.."; F=work/frozen; mkdir -p $F/work; for d in src include names tools; do rsync -a --delete $d $F/; done
for d in toolchain original; do [ -e $F/$d ] || ln -s ../../$d $F/$d; done
for d in sh4.exe other-wibo names2.tsv pc ps2; do [ -e $F/work/$d ] || ln -s ../../$d $F/work/$d; done
python3 -I $F/tools/match.py > $F/before.txt || true; python3 "$1" $F; python3 -I $F/tools/match.py > $F/after.txt || true
tail -1 $F/before.txt; tail -1 $F/after.txt
echo "-- lost:"; diff <(grep -oE "^MATCH +0x[0-9a-f]+ \S+" $F/before.txt | sort) <(grep -oE "^MATCH +0x[0-9a-f]+ \S+" $F/after.txt | sort) | grep "^<" | head -20 || true
echo "-- errors:"; grep -E "error C|^BUILD" $F/after.txt | sort | uniq -c | sort -rn | cut -c1-200 | head -20 || true
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
