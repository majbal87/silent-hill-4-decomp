# The tools

All run from the project's folder as `python3 -I tools/<name>.py`; the first lines of each say more. Without the arguments they need they print how they are used; the parts that other tools load do nothing alone. A tool that
needs a file of `work/` makes it or says what makes it.

## The checks and what belongs to them
| Tool | What it does |
|---|---|
| `setup.py` (with `fetch.py`, `needed.txt`) | checks what the project needs, makes `work/sh4.exe` and the prototype's lists; `--xbox` sets up the Xbox version; `--fetch` first loads Microsoft's and GOG's files from the second repository, whose address is in `needed.txt`, or from the folder or address behind it; `--library-source` with it loads `libs/` too; `--check` then runs the checks of the version: for the PC the three checks and ends with 0 when the first two pass and all names are defined; `--ghidra` makes `work/pc`; `--other-wibo` allows a wibo for another system |
| `windows.py` (with `windows_msvcp71.cpp`) | on Windows: starts a tool of this project and gives it what it knows from a Mac; the tools that README.md names go through it by themselves; `--llvm` brings `llvm-objdump.exe` |
| `make_needed.py <folder of a clone of the second repository>` | after a change in `libs/`, the library source: copies it into that clone, writes the lists of the second repository anew and their sums into `needed.txt`. It commits nothing; the two repositories must go out together |
| `match.py` | compares every function with the program and says whether all names are defined (`tools/matched.txt`: the functions that matched before, so that none can vanish unseen. Only `--accept` writes it; a list that is gone, or that lacks a function that matches, is a fault. `tools/blocks.tsv`, made by `make_blocks.py`: the places of tables that nothing in the code points at) |
| `prove_templates.py <file.cpp>` | the same for functions the compiler makes from C++ templates and for its own helpers |
| `link/final.py`, `link/konami.py` | make and compare the whole program. `final.py` also holds each function that the game's linker made one with an identical one against the copy that was kept, because such a function is not in the file it compares: docs/final-link.md, "The tools", also for the other files in `tools/link` |
| `link/defined.py` (with `libnames.txt`) | is every name that the sources use defined, and only once? `match.py` and `final.py` ask it; alone it checks the list of the libraries' names, and `--write` makes that list again |
| `our_names.py` | compares docs/our-names.tsv with the source and the prototype, both ways |
| `file_names.py` | do `include/sys_storage_files.h` and the Xbox's, the names `FILE_x` for the numbers of the data files, still agree with `sf_file_table`? `--write` makes both anew from the tables |
| `same_bytes_calls.py [-v]` | for each call of a function that has the same bytes as others: which of them does the prototype's function of the same name call? Counts, and the calls where it speaks for another one than ours. Evidence, not proof |
| `link/ready.py <files>` | is this file as a whole what Konami's linker got: docs/how-to-make-a-file-ready.md |
| `link/libs.py`, `link/lib_match.py` | the original libraries: are they here and right; do they explain a stretch of the program: docs/libraries.md |
| `package/tools/check.py` (in the folder `package/`) | builds and compares Konami's five small programs beside the game; `package/tools/origin.py` says whose code is in them: package/README.md |
| `link/experiments/` | small tests of LINK.EXE behind the rules in docs/final-link.md |
| `link/room_reach.py` (with `ranges.py`, `room_reach.tsv`) | can any instruction reach the 53 places of the memory that nothing names? docs/final-link.md, "The rooms" |
| `link/own.py` | **a program with your changes in it**: the sources as they are, nothing of the game's put back; says what differs, and keeps the report of the run before (docs/changing-the-game.md) |
| `run-test/edits.py` (with `edits.c`) | runs the functions that were changed after Konami in today's program and in own.py's, one by one: do they do the same? |
| `run-test/build.py` | makes `rooms_watch.exe`, which watches these places while the game runs (Windows or Wine; how to use it: the first lines of `run-test/rooms_watch.c`) |
| `hand-edits.tsv`, `hand_edits.py` | the changes by hand; the search that found the jumps among them (docs/hand-edits.md) |
| `progress.py`, `unwritten.py` | docs/progress.md, with the count of the functions in `src/` that are not in the program; the bytes of the game's code no function of ours covers |
| `reached.py [name]` | which functions something in the program leads to, and who refers to a function or variable; `--now`: today's program with the changes by hand; `--check`: the same looked for in the bytes alone. Needs the original libraries and the objects of `link/konami.py` |
| `plain_forms.py [name]` | puts plain C in the place of each assembly and each stand-in, one at a time, in a copy, and says whether it is needed |
| `file_map.py` | docs/file-map.md |
| `tests/run.py [name]` | small programs that call single functions of the source and check what they give |
| `porting_places.py [part] [-v]` | lists the places somebody meets who moves the game to another system: addresses in 32 bits, structures that change size, Direct3D's calls and states, the functions of Windows, the compiler's specialties (docs/porting.md). Needs clang; `doors` needs match.py's object files and says so when they are not there |
| `review.sh <files>` | the look before a commit: what does not match, inline assembly, leftovers of Ghidra, then the whole program |
| `frozen.sh <script.py>` | tries a change to shared headers on a copy first and shows what it would lose |

## Seeing what differs in a function
| Tool | What it does |
|---|---|
| `asmdiff.py <file.c> <function>` | our instructions and the game's side by side; the best first look. `ALL`: one line for each function |
| `sbs.py`, `sbs_cpp.py`, `cmpfn.py` | other views of the same; `sbs_cpp.py` for C++ (`Class::method`), `cmpfn.py` also for a whole file |
| `frame_places.py <file.c> <function> -s` | differences with stack places neutral, and which of our places is which of the game's |
| `same_code.py <file.c> <function>` | where in the game code equal to ours stands: merged functions |
| `order.py --file <file>` | the order of a file's variables in memory, told from their names |
| `bss.py <object file>` | an object file's variables by section and address |
| `compiler/` | reading copies of the compiler: `make.py` makes them; `dump.py` (order of instructions), `rl.py` (registers), `il.py` (inlining), `ccx.sh` (build with one of them), `slots.py` (the game's stack places), `ties.py` (on what a tie hangs), `exprs.py` and `operands.py` (the order of the two sides of `+` and `*`), `xj.py` and `labels.py` (which equal ends are joined, and which copy stays), `rules.py` (small programs that prove the rules), `stages.py` (the compiler's own code between its stages); `sched.py`, `pack.py`, `model*.py`, `c2tab.py`, `c2ops.py`: the experiments and tables behind the rules |

## Trying forms of a function
| Tool | What it does |
|---|---|
| `variants.py`, `variants_cpp.py`, `variants_aligned.py <template> <function>` | build every combination of `{{a|||b}}` and rank them |
| `mutate.py <file.c> <function>` | every small rewording that means the same |
| `brackets.py`, `float_order.py` | brackets round each assignment; how far the count of temporaries before a float expression is off |
| `vary.py`, `frames.py`, `try_versions.py` | from Python: versions of one function inside its whole file |

## The PS2 prototype
| Tool | What it does |
|---|---|
| `show.py <file.c, function or address>` | everything known: the prototype's listing, Ghidra's text, the game's instructions |
| `ps2_asm.py`, `ps2_lines.py <function>` | the prototype's instructions, plain or with the developers' line numbers |
| `read/ps2.sh`, `read/p.py`, `read/pc.py` | the prototype's code squeezed to one line per source line; Ghidra's text with names filled in |
| `ps2_cop2.py <function>`, `ps2_vu.py <first> <count>` | the vector unit's instructions in a function; its small program |
| `ps2_vars.py <file.c>` | the prototype's variables of a file, unused ones too |
| `ps2_calls.py <function>`, `ps2_const.py <number>` | what a function calls, in order; which functions load a number |
| `callers.py <address>` | who calls it on the PC, and what their PS2 twins call (needs Ghidra's lists) |
| `ps2_symbols.py`, `ps2_elfsyms.py`, `ps2_refs.py`, `ps2_types.py`, `ps2_access.py` | make `work/ps2` and `work/typed`; `setup.py` runs them |
| `ps2_dwarf.py`, `ps2_read.py`, `ps2_dis.py` | shared parts |
| `drivers.py`, `events/` | the levels' events: docs/how-to-do-events.md |
| `pe_info.py <file.exe>` | describes a Windows program file |
| `tables/` | made the big tables of scenes and doors out of the game, once; the sources are the truth now |

## How the names were found (history; needs Ghidra)
Every function has its name in the sources now, and `work/names2.tsv`, which the reading tools use, is made from them. Before that the names were carried over from the prototype by
these, after `setup.py --ghidra`. They overwrite `work/names2.tsv`; delete it afterwards and `setup.py` makes it from the sources again.
1. `match_names.py .` by shared texts, numbers and calls: `work/names.tsv`. `check_names.py .` tests them by offsets inside structures.
2. `align_names.py` lays both programs side by side as two long lists: `work/names2.tsv`.
3. `table_names.py` (tables of functions) and `call_names.py` (order of calls), then `align_names.py` once more.

`missed.py` found the functions Ghidra had not seen. `automatch.py` and `autoverify.py` (with `auto/`) searched for functions whose raw Ghidra text already compiles to the
game's bytes: 3,339 of them. `typed_text.sh` (with `check_types.py`, `check_against_src.py`, `check_header.py`, `past_end.py`, `pc_layout.py`) gives Ghidra's text the
prototype's types: `work/typed2/c` and `pc_types.h`. For `work/typed2`: copy `work/ghidra` to `work/ghidra-typed2`, then with
`TYPED=work/typed2 PROJECT=work/ghidra-typed2` in front run `tools/typed_text.sh prepare`, `tools/typed_text.sh names work/names2.tsv` and `NAMES=work/names2.tsv tools/typed_text.sh`.
`ghidra/` holds the scripts they run inside Ghidra.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
