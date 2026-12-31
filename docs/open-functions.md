# Open functions

What is known about the functions that are not right as the source stands. The list itself, with today's numbers, is made by a tool: [docs/progress.md](progress.md).
How the others were solved: [docs/solved-functions.md](solved-functions.md).

## Ties: four functions whose bytes depend on the headers, not on their own text

These four count as open. Their source is very likely right; that cannot be shown, and it is known why (point 1 of the rule measured
with 47 small declarations, points 2 and 3 read from C2.DLL, point 4 seen in the four functions; the whole predicts all 64 real builds of each of them correctly).
`python3 -I tools/compiler/ties.py <file.c> <function>` shows all of it for one function.

**The rule**
1. The compiler's first pass numbers every NAME of a file, from the first line of the first header on; the number is the name's **key**. One for each variable, typedef,
   tag, member, enumerator, label, local variable, function and string; a function's declaration also one for each parameter's type (`void` too) and one for each
   parameter's name (`f(int, int)` is 3, `f(int a, int b)` 5). `#define`, `#pragma` and a declaration that repeats an earlier variable count nothing.
2. The register allocator puts the constants and addresses a function uses into 64 lists: a number by its value mod 64, a name by its key mod 64. They have
   the numbers 1, 2, 3 ... in the order the function mentions them.
3. Those not worth a register give their number back, list 0 first and list 63 last. Then the function's variables get theirs: each takes the one given back last.
4. Where two things are equal otherwise, these numbers decide: of two loads the one with the smaller number comes first; of two variables on the stack they
   decide which gets which place.

So of a key only the remainder mod 64 matters, and of that only where it falls among the constants. That is why 64 names more always give the same result again. A wording
could settle a tie only if it mentioned other constants or made more variables in front of the two in question; but the constants stand in the game's instructions,
and the variables and the order of the lines are the prototype's.

**What the game's bytes say**
| Function | File | What differs | What must have been, mod 64 | Share |
|---|---|---|---|---|
| sfOtPacketBufferFix (0x553bf0) | src/sh4/sys/apps/sf_ot.c | the game loads `single_buffer_top`, then `size` (40 of 70 bytes) | the key of the string "Error:SingleBuffer Capacity Over" was 49 to 63 (ours: 56) | 23% |
| sgEMRenderOtPacketBufferFix (0x422de0) | src/sglib/renderer/EMrender/sg_emrender_ot.c | the same two loads, here `size` first (32 of 61 bytes) | the key of the same string in this file was 1 to 48 (ours: 54) | 74% |
| EnemyTwinsControlEscape (0x4c84d0) | src/sh4/game/enemy/twins/en_twins.c | `ew` and `pos` exchange their places on the stack (4 of 940 bytes) | a condition on the keys of `fs_run` and `EnemyEDAnimeIsEndSoon` together | 72% |
| EventObjConstruct (0x4d0530) | src/sh4/game/event/event_obj.c | `soeve` has the other of two places on the stack (4 bytes) | a condition on the keys of `evdrv_def_getitem` and `MsgCommon_QustionGetFinisherEnforce` together | 61% |

"Share": of all possible keys, how many give the game's bytes. (If `pkbuff` had a key of exactly 0 mod 64, the first two would need the string at 0.)

**What the other functions of the four files add.** Each file was built with 0 to 63 names more in front. Only one other function depends on them:
EnemyTwinsControlWander, right for 37 of the 64. All others give the game's bytes every time and so say nothing. Left with our own headers, in names more than they
hold today: sf_ot.c 0 to 7 or 57 to 63; sg_emrender_ot.c 11 to 25 or 27 to 58; en_twins.c 8 to 15 or 18 to 32; event_obj.c 12 to 59. No number is in all four, so
one thing missing from a header they share cannot be the answer for all.

**Why the number cannot be known**
- The program holds no key and no count. All it shows is the order above, and that is a range of 15 to 48 of 64 for each file.
- The count is a sum over everything in front. Our headers put 2,194 names in front of sf_ot.c's own text, 3,414 in front of sg_emrender_ot.c's, 15,653 in front of
  en_twins.c's and about 91,000 in front of event_obj.c's (Windows' headers). One name more or less can turn the result.
- The prototype's debug data cannot give it: for a source file it lists the types, variables and functions that file itself uses and defines (12 types for sf_ot.c), not what its
  headers held besides, nor how a prototype was written. The names of parameters alone, which a header may leave out, are about 450, 790 and 3,800 of the
  names in front of the first three.
- So any of the numbers left can be had by adding or leaving out lines nobody can check. A "right" header would prove nothing, and a wrong one would look the same.

**What follows**
- Each of the four files has a line `// TIE: <function>`. tools/match.py (and the link tools) then tries 1 to 64 filler declarations in front of the file, so that a change
  of a header does not upset the match, and names the four apart: right with the right filler, not by their own text alone.
- Filler declarations, or keeping a declaration only because of them (sf_ot.c has two), prove nothing: any file can be brought into its window that way.
- Only the developers' own headers would settle them.
- What was tried on sfOtPacketBufferFix before the rule was known (22 other wordings, each with 14 to 24 amounts of filler; none right for all) fits the rule.

## Not provable

sgScreenWindowAspect (0x41d600, src/sglib/camera/sg_screen.c): 22 of its 23 bytes were overwritten after Konami. What we compare it with is what our own source
gives, so it matches itself. Its length and what the callers do with the result are all the evidence there is ([docs/hand-edits.md](hand-edits.md)).

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
