# Where it stands (Dec 23, 2026)

## The three measures
What each command does and how to run it: [README.md](../README.md#the-three-checks), "The three checks".
1. **Functions** (`tools/match.py`): all 7,937 functions in the sources that have an address in the program have its bytes, with every call and address right. Among them four **ties**, functions whose bytes depend on how many declarations the headers in front of them hold, not on their own text. The
   ties count as open even when they come out right ([docs/open-functions.md](open-functions.md)). Today's numbers, in functions and bytes: [docs/progress.md](progress.md).
   The 7,937 stand at fewer places in the program, because its linker kept one copy of functions with the same code. In six of them some bytes were changed by hand after
   Konami and are compared with bytes we put back by inference: d3dListModes, screenSizeApply, GamePlay, optionNScreenSizes, sfCameraInit, and sgScreenWindowAspect,
   where that is 22 of 23 bytes, so it cannot be proven at all ([docs/hand-edits.md](hand-edits.md)).
2. **The careful link** (`tools/link/final.py`) makes `SILENT HILL 4.exe`, equal in all 2,793,472 bytes. All 634 files are ready and linked: 87.2% of the bytes come from
   our sources, 11.7% from Microsoft's own library files ([docs/libraries.md](libraries.md)), 0.2% the linker makes. 0.9% (24,312 bytes) is taken from the original: resources
   (15,691), two pictures and the title between them (8,236), the changes by hand with their new code (237), and what no link can give (148: the unpacking tool's
   header fields, the time, the identifier and the .pdb's path of Konami's link). Without the library files their share is taken as well (13.5%).
   Equal alone proves little, because what does not fit is taken from the original: the shares, and that no file is LOST, are what counts.
   **The contents of the tables are proven here:** match.py compares only those whose place it can find ("place not known" counts the others).
3. **The real link** (`tools/link/konami.py`) links everything the way Konami did, with the same libraries, and lets the linker decide. These come out by themselves at the game's
   address: all variables (668 blocks with values, 351 without, 60 globals); and in the game's order: all members of the libraries and all 144 imports. In the code and
   constants one thing alone differs: **which copy of identical functions the linker keeps.** It keeps the same as Konami's in 107 of 217 places, and each of the others
   moves what stands behind it, so byte by byte only 35% of the file is equal. The choice depends on the list of ALL functions Konami's linker read, the removed ones
   included, and some of those nobody has ([docs/final-link.md](final-link.md#what-still-differs-in-the-complete-link-and-why), "What still differs in the complete link").

**What no check can see:** names and comments, and the 66 functions in `src/` that are not in the program because nothing there uses them. Also which of several functions with the same bytes is called at a place: the
linker kept one of them, so the program shows only that one of them is called; which one rests on the prototype or on our choice. Names rest on the prototype or are ours ([docs/our-names.tsv](our-names.tsv)); all comments are ours.

## What is left
- Four ties: sfOtPacketBufferFix, sgEMRenderOtPacketBufferFix, EnemyTwinsControlEscape, EventObjConstruct. The compiler's rule is known, and with it that what they depend on (how
  many names Konami's headers held, by the remainder of 64) is not in the program: [docs/open-functions.md](open-functions.md). No other function is open.
- Forms that match although nobody can say the developers wrote them so: [docs/stand-ins.md](stand-ins.md). Variables of which only the space they fill is known: the
  `unused_<address>` placeholders.
- In the shared headers every name stands once, in the header of its file ([docs/how-to-do-a-file.md](how-to-do-a-file.md#structures-and-headers), "Structures and headers"). Small open
  questions: [docs/to-settle.md](to-settle.md).
- Many flags, steps and sounds have no name yet and stand as plain numbers: at least 73 flags in the code and the scenes' lists (the tables of the event flags not counted), steps in 124 of the 153 `switch` statements
  over a step, and about 30 sounds.
- Functions that the linker removed and nobody has. What they left is listed: numbers and texts in `tools/link/removed.tsv`, names they asked the libraries for in
  `REMOVED` of `tools/link/libs.py`. Whoever finds one of them (another version of the game, another prototype) can take its line out.

## Where to read on
- [docs/standard.md](standard.md): what "done" means. [docs/how-to-do-a-file.md](how-to-do-a-file.md): the habits of the compiler, by subject. [docs/solved-functions.md](solved-functions.md): how
  the hard functions were solved.
- [docs/final-link.md](final-link.md), [docs/how-to-make-a-file-ready.md](how-to-make-a-file-ready.md): the link. [docs/how-to-do-events.md](how-to-do-events.md): the levels' events. [docs/tools.md](tools.md): all tools.
- [docs/hand-edits.md](hand-edits.md): what somebody changed in the program after Konami. [docs/file-map.md](file-map.md): which file stands where.
- `tools/compiler/`: altered copies of the compiler that print why it orders instructions, assigns registers and inlines functions as it does (they never prove a match).
