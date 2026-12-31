# How comments and names are written here

The code is proven by its bytes; comments and the names that are not the developers' are not. So accuracy comes first: a false comment is worse than none.
[docs/our-names.tsv](our-names.tsv) lists the names that are ours. `python3 -I tools/our_names.py` compares it both ways with the source and with every name in the program file of the PS2 prototype, and ends with
status 1 when a name is missing, listed wrongly or gone from the source.
- **It covers** the functions, macros, constants, types, the variables outside functions, the static ones inside, and the fields of structures in `src/` and `include/`; also the names of the `.c` and `.cpp` files.
- **It does not cover** parameters and other local variables, the names of the headers (ours; the prototype names only misc_option.h of them), a `#define` without a value, and `package/`. Names that the source repeats
  from Microsoft's, Sony's and other libraries are not in it either.
- **What the tool cannot know.** The prototype's debug data has no macros and no typedefs: such a name counts as ours unless it is known in another way, even if the developers had it too. Of about 140 fields it
  cannot tell whose name they have (`--unsure` lists them). And it compares names: whether a developers' name stands on the right thing it does not see.
- **Columns:** the name (a field as `Structure.field`), its file, what it is, how sure its meaning is, and the reason or a remark; no remark: the name says what the code shows. How sure: `meaning known`, `guess`, or
  `from the code`: named after what the code does, and not looked at again when the row was added.
- **A row for a whole file** is one of two kinds. `file, all ours`: every function, macro, constant, type and variable that the file defines is ours, and only those with a remark have a row of their own (the fields
  of its structures are not told apart there). `file, mixed`: it has names of both, ours have rows of their own, and the remark says what else is ours, often the file's own name.

One unit of length is 5 mm (`METER()` in sg_math.h), y points down, the game runs at 30 frames a second.

## When is a file good?
When a stranger could take it over: the file tells what this part does in the game, who calls it, what it changes, what the numbers mean, and what one must know before changing something.

## Writing
1. **Read the function before you write about it.** Never make a new comment out of an old one; the old one may be half true. If a comment speaks of another function or file, read that too. Test every "only",
   "never", "always", "nobody", every number and every unit. What you cannot show from the code, leave out or call a guess.
2. **The head of a file** says what this is in the game, then how the file works: where it is entered, the main structure, the order of things. Three to twelve lines.
3. **A comment above a function** says what it does, what it returns, and what surprises. Whole sentences: "Returns 1 if ...", not "1: ...". A function whose name says it all gets none.
4. **Inside a function** a line before a step, where a reader would get stuck: the reason, the condition, the rule of the game. Name the sub steps at their `case`. Cover the comment with your hand: if nothing
   is missing, delete it.
5. **Plain programmer's English.** frame (not picture), pixel (not dot), hit, attack, damage (not blow, wound, harm), at random (not by lot), again (not anew). Say who "he" and "it" are at least once in each
   comment; in menus write "the player" for the person at the keyboard. One fact to a sentence. The game's own words stay (Henry, ghost, Buzz).
6. **Do not write evenly.** Nothing where the code is plain, a paragraph where it is hard. A comment on every line is as bad as none.
7. **Numbers that stand for a thing get a name:** states, kinds, flags, sounds, bones, messages. First look whether the name exists (grep the value and the headers). One value, one name, in the header of its
   owner, or in the .c file if only that uses it. In headers **always `#define`, never a new enum or a new declaration** (see "The bytes"). Tuning numbers (speeds, times, chances) stay numbers;
   lengths become `METER(1.5f)` and angles `RAD(30.0f)` where the check still passes. If you do not know what a number means, leave it and say so.
   Chances: `sgMathRandI() % n` with n divisible by 3 never gives 2, 5, 8 ... (tools/tests/random.c), so `% 3 == 0` comes in half of the cases, not in a third. Do not write the chance that the line seems to say.
8. **Names of ours** ([docs/our-names.tsv](our-names.tsv)) must say what the thing is or does. Rename them if they do not. The developers' names are never changed, not even the odd ones; where one misleads, say what it really is.
9. **"Ours"**: do not mark a name as ours in the source; the list does that. Add a remark only where the meaning is a guess, or where a reader would be misled.
10. **Notes about our own work** (registers, the linker, the prototype's lines, where a variable lies in memory, addresses of tables) go to [docs/evidence.md](evidence.md), under the file's heading. In the source
    only a tag stays, if somebody could otherwise "tidy" the line: `MATCH:` the bytes need this form; `ORDER:` do not rename or move this variable; `STAND-IN` ([docs/stand-ins.md](stand-ins.md)). What is only history leaves no tag.
11. **Mistakes of the developers** get `BUG (original):` and say what goes wrong and whether the player notices. Only with evidence. Where the same lines stand twice, a branch is empty or code is never
    reached, say just that ("never reached", "both branches are the same"), so that nobody takes it for our mistake. "As in the original" alone tells a reader nothing. Enter each fault
    in [docs/faults.md](faults.md): file, function, what happens, what a player would notice, how it is known.
12. **Layout.** One empty line between functions (one-liners of a kind may stay together), one after the declarations, one between the steps of a long body. Lines up to about 150 columns. `/* fall through */`
    wherever one case runs into the next. One form of divider: `/* ---------------------------------------------------------------- what follows */`.

**Where comments go wrong most easily:**
- **Fields of a structure.** Before you say what a field means, search all of src/ for who sets it and who reads it. "Set when ..." needs every place that sets it; many fields are read by nobody, and that is
  what a reader needs to know. The same field can mean something else in room 302 (another function fills it).
- **What another file undoes.** A comment can be right for its line and still mislead, because another place overwrites the value, clears the flag or drops the target in the next frame. Where
  one rule is decided in several places, name them all once.
- **"Not used", "never plays", "nobody".** playerw[1] looks like an unused second player; it is Eileen. Search the whole source, also by pointer.
- **Little numbers of one's own** ("up to 40%"): calculate all cases or do not give one.
- **Which scene something stands in.** In src/sh4/game/objs/scene_obj_data_*.c a line `LIST(name, n)` or `LIST_FIRST(name, n)` begins scene n itself; only the later scenes have `SCENE(n)`. Who searches for SCENE
  alone misses the first scene of every list, and calls true things false.
- **A call that nobody followed, a caller that nobody looked at.** If a comment rests on what a called function does, read that
  function, also in another file; if it says what something is for, look at everything that calls it.
- **A sentence copied into sister files.** The ghosts' files are built alike, so one wrong sentence can stand in five of them. Whoever finds a false comment searches for its wording in
  all files at once. A sample can miss this: check files that are built alike in full.
- **Dead code looks alive.** If a branch cannot be reached, say so at the branch, or a reader will build on it.

## The bytes
- **Free:** comments, empty lines, `#define` names, names of fields, parameters and locals that are ours.
- **Can break the program:** names and order of static and global variables; the number of declarations (four functions depend on it); order of functions; parentheses that look needless; `goto`; anything in
  [docs/stand-ins.md](stand-ins.md). Leave them.
- **Never touch:** the `// PC 0x...` line (nothing may stand between it and the function), `// TIE:`, `// PC-EDITED`, `// FLAGS`, `#define NO_PC_FLOATS`, `#pragma`, tools/, names/.
- After each file: `python3 -I tools/match.py <file>`; every function must match as before, "0 variables wrong". Before you share a change: the whole `match.py` and `tools/link/final.py`. A comment is not covered by any check: read the code twice.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
