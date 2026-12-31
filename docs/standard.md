# The standard this decompilation is held to

1. **Proven, not plausible.** A function counts only when the original compiler, run on our source, gives the game's exact bytes and every
   call and data address in it is right. A table or variable counts only when its contents are the game's too. "Close" is written down as open, never as done.
2. **Readable.** Exact but raw Ghidra text is a first step, not the end. Finished source has the developers' names, real types and
   structures, and sits in the developers' own files (`src/sh4/game/enemy/en_common.c`). No `param_1`, no bare offsets.
3. **Honest names.** A name from the prototype is a guess until something proves it. Doubts are written next to the function.
4. **The final test is the whole program.** Everything is built and linked together and must give the game's file back, byte for
   byte: `SILENT HILL 4.exe` (`tools/link/final.py`), and for the Xbox version `default.xbe` (`tools/xbox/link/final.py`). How much of it
   comes from the sources is always given beside it.
5. **Libraries are kept apart.** Microsoft's runtime, Direct3D's helper code and other bought-in code are not the game. They are
   decompiled too, but not here: their source lies in the second repository and comes into `libs/` only for a build with it
   (README.md, "Build it with the library source"). The game's own checks do not need it: for the PC they link Microsoft's library
   files, or take these bytes from your copy of the game, as the Xbox check does. The same rule holds for this source: a function counts only
   when its bytes and links are the program's. Eight files that Microsoft built with Intel's compilers cannot be held to that; they stand in a folder
   of their own, are tested by behaviour, and are counted apart. What is Microsoft's own published source and only compiled here is named too.
6. **Repeatable.** One command for each version runs the game's checks again on a clean copy. Tools and notes are enough for a stranger to continue.
7. **No game data in git**, but for the picture at the top of the README. Each person brings their own copy of the game.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
