#!/bin/sh
cd "$(dirname "$0")/../.."
python3 -I tools/read/p.py -s "$@" | sed -E -e 's/lui \w+, 0x[0-9a-f]+ //g' -e 's/ori (\w+), \1, 0x[0-9a-f]+;? ?//g' -e 's/add (\w+), sp, 0x/\1=sp+/g' -e 's/lqc2 vf[45], 0x0\((\w+)\)/<\1>/g' -e 's/sqc2 vf6, 0x0\((\w+)\)/>\1/g' -e 's/\{4.77545e-39\};? ?//g' -e 's/\{6.42848e-39\};? ?//g' -e 's/   ; / /g' -e 's/add v0, v0, -0x1d[ef]0 //' | cut -c1-${W:-300}
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
