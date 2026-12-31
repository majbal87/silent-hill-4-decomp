#!/bin/sh
# ccx.sh <bin dir> file.c [function]: build with another copy of the compiler and show the instructions.
# E.g. tools/compiler/ccx.sh toolchain/patched/bin_nosched x.c f   (its scheduler switched off; tools/compiler/make.py makes the copies)
cd "$(dirname "$0")/../.."
B="$1"; f="$2"; o="${f%.c}.x.obj"
toolchain/wibo/wibo $B/CL.EXE /nologo /c /O2 /GS /Iinclude /Itoolchain/msvc7.0/Include /Fo"$o" "$f" 2>&1 | grep -v "^$(basename $f)$"
if [ -n "$3" ]; then
  xcrun llvm-objdump -d -r --x86-asm-syntax=intel "$o" | awk -v fn="<_$3>:" '$2==fn{p=1} p&&/^$/{p=0} p'
else
  xcrun llvm-objdump -d -r --x86-asm-syntax=intel "$o"
fi
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
