# The standard this decompilation is held to

1. **Proven, not plausible.** A function counts only when the original compiler, run on our source, gives the game's exact bytes and every
   call and data address in it is right. A table or variable counts only when its contents are the game's too. "Close" is written down as open, never as done.
2. **Readable.** Exact but raw Ghidra text is a first step, not the end. Finished source has the developers' names, real types and
   structures, and sits in the developers' own files (`src/sh4/game/enemy/en_common.c`). No `param_1`, no bare offsets.
3. **Honest names.** A name from the prototype is a guess until something proves it. Doubts are written next to the function.
4. **The final test is the whole program.** Everything is built and linked together and must give `SILENT HILL 4.exe` back, byte for
   byte (`tools/link/final.py`). How much of it comes from the sources is always given beside it.
5. **Libraries are kept apart.** Microsoft's runtime, Direct3D's helper code and other bought-in code are not the game: they are
   identified and linked from their originals where possible, not rewritten.
6. **Repeatable.** One command runs the game's checks again on a clean copy. Tools and notes are enough for a stranger to continue.
7. **No game data in git**, but for the picture at the top of the README. Each person brings their own copy of the game.
