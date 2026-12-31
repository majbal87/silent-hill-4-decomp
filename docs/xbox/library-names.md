# Names for Microsoft's library functions in the Xbox program

The program holds nearly no names. This page says where the names of the kernel's and the library's functions come from, how they were checked, and what is not known about them. `tools/xbox/libnames.txt` has the names that the game's source uses, with how each is known; `python3 -I tools/xbox/libnames.py` finds them all anew and writes `work/xbox/libnames.tsv` (404 rows, 395 addresses). That list is not there after a build: only this tool makes it, and it fetches the two open projects named below from the web.

**No file of Microsoft's Xbox kit was used for this:** no header, no library, no symbol list.

## In short
1. **The kernel's names** in `tools/xbox/kernel.py` are the same in three public lists, all 98.
2. **107 of the game's 108 call targets in D3D, DSOUND, XMV and XPP have a name:**

   | Section | Targets | Named | By the program's own list (`.XTLID`) | By byte patterns |
   |---|---|---|---|---|
   | D3D | 57 | 56 | 14 | 55 |
   | DSOUND | 37 | 37 | 37 | 36 |
   | XMV | 6 | 6 | 6 | 0 |
   | XPP | 8 | 8 | 8 | 7 |
   | D3DX | 2 | 2 | 2 | 0 |
   | XGRPH | 4 | 4 | 4 | 4 |
   | Microsoft's code inside `.text` | 47 | 22 | 22 | 5 |

3. **The two ways agree.** 86 addresses are named by both, and at all 86 the name is the same (ten are spelled a little differently). That the two are independent of each other is not shown: nobody says how the first table was made.
4. **The one target without a name** is 0x1818a0 in D3D. It returns 1 and takes one argument off the stack. It is called once, at 0x123f3.

## The kernel
The names of the 98 imports were compared, number by number, with three lists: nxdk's `lib/xboxkrnl/xboxkrnl.exe.def`, the page "Kernel" of xboxdevwiki.net, and Cxbx-Reloaded's `src/core/kernel/exports/KernelThunk.cpp`. None differs, and the 11 imports that are variables are variables in all three. `python3 -I tools/xbox/libnames.py --kernel` repeats the check against nxdk's list. Three of the imports are `fastcall`: `KfRaiseIrql` (160), `KfLowerIrql` (161), `ObfDereferenceObject` (250).

## `.XTLID`, the program's own list of numbers
- The section holds 157 pairs of two 4-byte numbers. The first is (0, 5849), the kit's build number. The other 156 are a number and an address, for 155 different addresses.
- **An open table turns the numbers into names:** `src/xtlid.xml` of the project XboxDev/xtlid (MIT licence), 1,624 numbers in 12 libraries. How it was made the project does not say.
- **Against this program:** all 156 numbers are in the table, and all 156 addresses lie in the section of the library that the table names. Four names fit what the instructions show: 0x172251 `XGetLanguage` (reads the console's setting 7), 0x1b39bc `IDirectSound_SetI3DL2Listener` (copies twelve values), 0x1b3427 `IDirectSound_CommitDeferredSettings`, 0x1b2f14 `IDirectSoundBuffer_SetFormat`.
- 15 of the addresses are data, by their names (`DirectSoundDefaultMixBins_Stereo`, `D3D__Device` ...).

## Byte patterns
- **XbSymbolDatabase** of the project Cxbx-Reloaded (MIT licence, commit 20eced5) is a set of byte patterns for known library functions, with a small program that tries them. On this file it gives 292 functions, 38 variables and 6 offsets. It has no patterns for XMV, D3DX and the C runtime.
- **The arguments that it states were held against the instructions:** the stack bytes they need against the number in the function's `ret`. 275 fit, 3 do not (`XCalculateSignatureBegin` 0x173be0, `CMcpxStream_Flush` 0x1b6111, `CDirectSound_DoWork` 0x1b1045), 14 cannot be told. So read the instructions before you trust its argument lists.
- **Not checked:** whether a pattern can hit a wrong function of the same shape. Of the 56 named D3D targets 13 are named by both ways, one by `.XTLID` alone, and 42 rest on the patterns alone, plus the check of the arguments.

## Not known
1. How `xtlid.xml` was made, and who writes the section `.XTLID` and why.
2. The name of 0x1818a0.
3. 25 of the 47 call targets in Microsoft's code inside `.text` have no name from these two sources. They lie from 0x17245d to 0x1791e0. How the C runtime's functions got their names: `libs/README.md`, "Names".

## Links
- https://github.com/XboxDev/nxdk , https://xboxdevwiki.net/Kernel , https://github.com/Cxbx-Reloaded/Cxbx-Reloaded
- https://github.com/Cxbx-Reloaded/XbSymbolDatabase , https://github.com/XboxDev/xtlid

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
