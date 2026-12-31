#!/bin/zsh
# The check of changed files before they are committed. Usage: tools/review.sh <file.c> ...
# At the end the whole program (tools/link/final.py): match.py does not see a wrong value in a table whose place it cannot find.
# Exit status: 0 when both checks give 0, else 1; 2 without a file name.
[ $# -gt 0 ] || { echo 'usage: tools/review.sh <file.c> ...'; exit 2; }
cd "$(dirname "$0")/.."
python3 -I tools/match.py "$@" | grep -vE "^MATCH" | cut -c1-170; m=${pipestatus[1]}
echo "-- inline assembly, pragmas, raw bytes, leftover Ghidra names, casts to raw offsets:"
grep -nE "__asm|_emit|naked|#pragma|param_[0-9]|FUN_[0-9a-f]{8}|DAT_[0-9a-f]{8}|\(char ?\*\)[a-z_]+ ?\+ ?0x" "$@" | cut -c1-150 | head -12
echo "-- comment lines / all lines:"; for f in "$@"; do printf "%s %s/%s\n" ${f:t} $(grep -cE "/\*|//" $f) $(wc -l < $f); done | head -30
echo "-- the whole program:"; python3 -I tools/link/final.py | grep -E "LOST|ELSEWHERE|NAMES|BUT|EQUAL|DIFFER|FAILED|^built|ready" | cut -c1-200; f=${pipestatus[1]}
exit $(( m || f ))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
