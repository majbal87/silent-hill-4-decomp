# What is proven, and what is not

The numbers behind the first sentences of [README.md](../README.md). How to run the checks yourself: README.md, "Build it" and "The three checks"; what each of them sees: the end of this page.

- **The functions.** Every function of the game's own code stands in `src/`, and every call and address in them is checked. 7,933 of 7,937 come out with the game's bytes by their own
  text. In six of these some bytes were changed after Konami and are compared with what we think stood there; for one, `sgScreenWindowAspect`, that is 22 of its 23 bytes, so it is not proven
  ([docs/open-functions.md](open-functions.md)). The other four also depend on how many names the headers in front of them declare, which nobody can know any more; the tools put up to 64 meaningless declarations in front of those
  files until the bytes agree, and we count the four as open. The count of today: [docs/progress.md](progress.md).
- **Inline assembly:** 25 small functions (1,978 bytes, 0.13% of the game's code), most likely as in the original. Eight short helpers (`ftoi`, square root, sine and others) are too; the compiler puts them into
  their callers.
- **The tables and variables.** Their contents are proven by building the whole program (`tools/link/final.py`): it comes out equal in every byte. 87.2% of the file is
  built from these sources (86.4% without Microsoft's own library files, see below). 167,996 of these bytes are the 217 compiled shaders, which stand in `src/pc/shaders/` as readable machine code and not as
  the developers' text: without them it is 81.2%. 132 of these bytes (19 numbers, two texts and a small function that removed code left) are put in from
  `tools/link/removed.tsv`, not from `src/`.
- **How the equal file comes about.** Our own link tool makes it. It uses the original linker, but switches off its merging of identical functions, tells it which copy the game kept (4,810 links) and
  rebuilds the header. Left to merge freely, with the original libraries (`tools/link/konami.py`), the linker keeps another copy than Konami's in 110 of 217 places, and what stands behind each moves.
  Compared place by place only about 35% of that file is equal, most of it variables, and about 3% of the game's code. Apart from this shift 99.8% of the bytes of our files are right. Why the choice
  cannot be repeated: [docs/final-link.md](final-link.md#what-still-differs-in-the-complete-link-and-why).
- **Not ours:** Microsoft's libraries and the tables of imported functions, 12%. If you bring Microsoft's own library files they are linked in as Konami did
  (`docs/libraries.md`); if not, their bytes are taken from your copy of the program.
- **Always taken from your copy of the program, 0.9%:** two pictures and the title of a saved game between them, six error texts, the mouse pointer, the icon, version and manifest, a few fields of the header and
  of the debug record, and what was changed after Konami.
- **Not proven:** some bytes of the program were changed by hand after Konami, and what stood there before is partly inference (`docs/hand-edits.md`). The forms in
  `docs/stand-ins.md` (about fifty rows) give the bytes though nobody can say the developers wrote them so. Of functions with the same bytes the linker kept one, so the program shows that one of them is called at a place, not which. The PS2 prototype gives evidence: of 1,487 such calls its function of the same name calls the one we name in 1,316, reaches it through a function in between in 74, and calls another one of the group in 24, ten of them among the empty functions, where it says little (`tools/same_bytes_calls.py`); the others it does not settle.
  And bytes cannot prove what is not in the program: names, comments, and functions the linker removed. 66 functions in `src/` are of that kind: nothing in the program uses them. Most are the prototype's, and
  several are here because they hold a variable, a table or a number that the program has. 18 more, named `unused_...`, are ours and only keep a variable in its place.
- **The names** are mostly the developers' own; those that are ours are listed in [docs/our-names.tsv](our-names.tsv) (for a file whose names are all ours, often only the file), except parameters and other local variables. `python3 -I tools/our_names.py` checks the list against the source and the prototype; [docs/style.md](style.md) says what it cannot know. Names and types come from the debug
  data of a trial version for the PS2 (the E3 prototype) and from the finished program; no leaked source code was used.
- Where the work stands and what is left: `docs/status.md`. What the work is held to: `docs/standard.md`.


## The program
- Built July 28, 2004, with `/O2 /GS`; it records the name `sh4_eu_retail.pdb`. The code is not packed or encrypted. The header was rewritten by some tool, and
  28 places of the code and data were changed by hand after Konami: [docs/hand-edits.md](hand-edits.md) (the tools say 32: they count the new code as well).
- GOG's side: it loads `dshow.dll` in place of a Windows library, and `d3d8.dll`, `dinput8.dll` and `dshow.dll` are dated 2025.
- The prototype has no code for the separate levels, only their names, sizes and line numbers.

## What each check sees
Neither check sees everything. `match.py` does not see the order of the functions in a file, nor tables whose place it cannot find ("place not known"); `final.py` does. The file `final.py` compares leaves out a function
of which the game kept another, identical copy, so it holds each of these (524) against the copy that was kept; `match.py` checks them too. Both take `tools/hand-edits.tsv`, the list of what was changed in the program after Konami, on trust: 28 places, 122 bytes, and four lines of new code. Whoever doubts reads these 32 lines. **Change a source, then run both.** Exit status 0
means that the check found nothing wrong: `match.py` gives it when every function matches (it names the four ties, which count as open all the same), `final.py` when every byte is equal
and every file of `src/` is linked, and both only when every name is defined, and defined once (the line `names: nobody defines 0, defined twice 0`, which is part of the proof).
`match.py` also fails when tools/matched.txt, the list of the functions that matched before, is not there or not whole; only `match.py --accept` writes it. `setup.py --check` gives 0 when these two do. `konami.py` gives 1 today, and its text says why: its figure is a measure and not the proof.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
