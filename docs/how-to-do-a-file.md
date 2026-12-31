# How to decompile one source file

For somebody new to the project. Read [README.md](../README.md) and [docs/standard.md](standard.md) first, and set the project up as [README.md](../README.md) says. The first part of this page is
what everybody needs; behind it stand the habits of the compiler, by subject, to look things up in.

## The steps
1. `python3 -I tools/show.py en_common.c` lists the file's functions with their PC addresses. `tools/show.py <name or address>` shows one:
   the developers' types and local variables (no code), Ghidra's text, the game's instructions.
2. Write `src/<the developers' path>/<file>.c`, functions in the prototype's source order. Put `// PC 0x0045cbb0` on the line above each.
   Directly above: a comment between that line and the function's first line makes match.py drop the function from its count without a warning.
3. `python3 -I tools/match.py src/.../file.c` builds it with the original compiler and compares. `-v` shows both versions' bytes.
   Only MATCH counts. It also checks where every call, number, string and switch entry leads.
   It also compares the contents of the variables and tables you fill in: a `DATA` line means wrong values. "Place not known" means that nothing
   shows yet where that data stands: **it is not checked here at all**, only by `tools/link/final.py`.
4. A clash of names ("X is at A, but the game uses B here") means the code or the guessed name is wrong. If it is the name, correct it in
   `names/<your folder>.tsv` (columns pc_address, name, why, separated by tabs).
5. When the functions match, the file as a whole: [docs/how-to-make-a-file-ready.md](how-to-make-a-file-ready.md).

## Five things to do first
- Start from the prototype: its structures, its locals (every one, even for a single use), its order of statements by line numbers, its `static`.
- Write small functions of the developers as functions, even when the game has no call: an inlined one changes the registers far behind it.
- Declare a vector or an array in the block that uses it.
- Test and return as the prototype's branches do: `if (!p) return 0;` and `if (p) { ...; return x; } return 0;` are different code.
- Look at what differs before trying forms (`tools/asmdiff.py`), and count differing instructions, not bytes.

## What differs, and where to look
| You see | Look under |
|---|---|
| a call where ours has the code, or the reverse | Inlining |
| other jumps, tests the other way round, blocks in another order | Tests, branches and returns; Switches; Loops |
| the two sides of a float sum or product exchanged, `fld`/`fstp` against `mov`/`push` | Floats |
| the same instructions, two of them swapped | Two instructions swapped |
| the same instructions, other registers | Registers |
| only `[esp+x]` differs, or the frame's size, or `and esp,-10h`, or a missing `ebp` | The stack |
| functions or variables in another order than the game's | The order of the functions; Variables and tables in memory |
| a constant or a jump that resists for no reason | [docs/hand-edits.md](hand-edits.md): some places were changed after Konami |

## When a function resists
First look in [docs/hand-edits.md](hand-edits.md): a few places of the program were changed by hand later. If that is not it, work on it for a reasonable time, then leave
your closest version in the source (match.py lists it as different, and so does [docs/progress.md](progress.md)) and a note in [docs/open-functions.md](open-functions.md) of where it
differs and what you tried, and go on. Read the notes there before you take up an open function. An honest open function is fine; a bent check
is not. How the hard ones were solved: [docs/solved-functions.md](solved-functions.md).

## Tools
- `python3 -I tools/read/pc.py <address>` beside `tools/read/ps2.sh <name>`: the typed Ghidra text with names and constants filled in, and the
  prototype's code squeezed to one line per source line. With both side by side most of Eileen's functions matched in one to three builds.
- `tools/asmdiff.py <file.c> <function>`: the best first look: our instructions and the game's side by side, links neutral; `ALL` instead of a
  name gives one line per function.
- `tools/frame_places.py <file.c> <function> -s`: differences with stack places neutral, and which of our places is which of the game's.
- `tools/sbs.py <file.c> <function>`: our instructions beside the game's, differences only (`-a` for all).
- `tools/ps2_asm.py <name>`: the prototype's own PS2 instructions. They show the original order of tests and branches: look here before
  trying many variants (it settled sgBoneCalcLocalCoordinate at once after about 30 failed ones).
- `tools/ps2_lines.py <name>`: the prototype's code with the developers' line numbers and called names. Line numbers show the order of the
  statements and which small functions were inlined: sfAstarSearch (731 bytes) matched on the first build that way.
- `tools/vary.py` (from Python) tries versions of one function inside its whole file; `tools/variants.py <template.c> <function>`: builds every
  combination of `{{a|||b}}` alternatives and ranks them.
- `tools/brackets.py <file.c> <function>` tries parentheses on each plain assignment (see the habits). The scope column of
  `work/ps2/functions.tsv` says which functions were `static`: look before writing a file.
- `tools/mutate.py <file.c> <function>` tries every small rewording that means the same (`-2` pairs, `-r50` random sets) and prints those that
  change the number of differing bytes. `tools/float_order.py` shows how far the count of temporaries before a float expression is off.
- **Ties.** Which of two loads comes first, or which of two pointers gets which place on the stack, can depend on how many names are declared
  in front of the function, the headers' included, and not on its text: 64 names more always give the same result again. The rule in full:
  [docs/open-functions.md](open-functions.md); what it does to one function: `tools/compiler/ties.py <file.c> <function>`.
  Test: put one `extern int x;` in front of the function; if the bytes change, no form of the function will settle it. Such a function
  counts as open and is named in [docs/open-functions.md](open-functions.md) (there are four). Filler declarations prove nothing; `// TIE` only tells match.py to
  try them and to say so.
  `tools/match.py --ties <file.c>` still asks the question.
- `tools/sbs_cpp.py` and `tools/variants_cpp.py`: side by side and variants for C++ files.
- `tools/same_code.py <file.c> <function>`: where code equal to ours stands in the game: finds functions the linker merged.
- Events: [docs/how-to-do-events.md](how-to-do-events.md) and `tools/drivers.py <level>`.
- `tools/callers.py <address>`: who calls it on the PC, and what their PS2 twins call. `work/ps2/elf-symbols.txt`: every name in the
  prototype, library code included (made by `tools/ps2_elfsyms.py`).
- The printing copies of the compiler (bin_dump, bin_reg, bin_inl) and bin_nosched are made from the real C2.DLL by
  `python3 -I tools/compiler/make.py`; `logger.c`, `reglog.c` and `inllog.c` say what each line means. They only read; the real compiler alone proves a match.
- All tools, one line each: [docs/tools.md](tools.md).

## Structures and headers
- `work/typed2/pc_types.h` holds the prototype's 1,217 types laid out by Microsoft's rules, sizes and offsets confirmed with the game's compiler;
  `work/typed2/fields-check.tsv` says for each field whether the PC code confirms it. Copy a structure from there into your header, then let your
  matching functions decide. Known to differ: EnemyCollision, sgCamera, sfFrame and about ten more. (Both are made by `tools/typed_text.sh`, which
  needs Ghidra: [docs/tools.md](tools.md). The headers in `include/` have most of these structures already.)
- Take structures from the prototype's listing (`original/ps2-e3-prototype/dwarf2cpp/...`); unnamed ones (`_anon4`) get a name of ours
  ([docs/our-names.tsv](our-names.tsv)). PC structures can differ from the PS2's: the PC code decides. Write offsets in comments.
- **Every name is declared once**, in the header of the file that defines it, and that file includes its header, so the compiler compares the two.
  Need something from elsewhere: `grep -rn '\bname\b' include`, include that header, never repeat the line. A new global function gets its
  declaration in the same step. Every header can be read alone and beside any other, in either order (every pair of the C headers was tried).
- Small functions and macros that several files use stand once too: numbers, vectors, `RAD`, `METER` in `sg_math.h`; parts of a hit shape in
  `sf_collision.h`; `SET_RS`, `pcSetFadeColor` in `pc_d3d.h`; `ARC` and `FILE_x` in `sys_storage_files.h`; event lines in `game_event.h`; pad bits and `SCR_X` in
  `sys_apps.h` and `sys_env.h`. Look there before you write one.
- What a source still declares itself has a reason, written beside it: a `// PC` line above a repeated prototype proves an inline function; a call
  with other arguments than the function takes; data whose type only its own file knows.
- An undeclared function compiles without a warning and changes the code (its result is taken as int): `cl /W3` says C4013.
- When show.py says "raw text identical" (only after `tools/automatch.py` has run), `work/auto/c/<address>.c` already compiles to the
  game's exact bytes. It is ugly, but its statements and their order are right: turn it
  into real source with the developers' names, and check again.

# The habits of this compiler and of Konami's code

Each was seen in a matching function; its name stands with it where it helps. An entry stands under the subject it mostly speaks of, so search the
page for an instruction or a function too.

## Reading the prototype
- **Use every local the prototype lists, even for a single use:** `col = ColLerp(...); f(col);` instead of nesting the call settled ActiveChange (666
  bytes) at once; `int scene = gamew.scene;` can shift every register after it. `id = f(); return id == x;` swaps the operands of `f() == x`.
- **Look in the prototype for a store the PC code lacks** (`tv[2] = 65000.0f;`): it leaves no code but changes the float order before it. When its
  version is hand-written vector instructions, follow them step by step, including a value worked out twice.
- The PS2's `ld`/`sd` mean the source moved 64 bits at once (sgQsortEasy). The prototype's listing leaves out unused parameters.
- A value read twice: tested through one path, used through a pointer local to the block (`p_data` in pc2dSetTex). Copy the prototype's
  nested locals exactly. Locals are read in the order they are used.
- For files whose PS2 code is missing, the prototype's line numbers with instruction counts are a good map (`tools/events/proto.py`).
- Gaps in the prototype's line numbers show whether an `if` stands inside the last `case` or after the switch; a late `push ebp` in one case is the sign.
  `x + ofs` with `int ofs = -4` gives the same `fsub 4.0` as `x - 4.0f` but orders other sums differently.
- **Code of the PS2's vector unit:** its small program is data in the prototype; decode it first (`tools/ps2_vu.py <first> <count>`, `tools/ps2_cop2.py
  <function>`). The PC's C follows it instruction by instruction, one variable per register, the accumulator and the constant 1 included. `x * one` with
  `float one = 1.0f;` differs from `x * 1.0f`: the variable is folded later.
- **A parameter nobody reads is missing from the prototype's listing, but its call shows it:** an argument register set just before the
  `jal` (`move a3, s2`) that the listed parameters do not explain. Declare it and hand it over. In an inline function it changes the
  order of float operands in the caller (LimAngle_makeCamTgtPos: it replaced a copy through a local vector), and a constant handed to it
  makes the function cheaper to put inline (see Inlining).
- The prototype's vector unit code shows the shape of a small vector function: `SUB.xyz vf6, vf0, vf4` with a load and a store is a
  function with a destination and a source. `sgVector3Neg(v, v)` gave the game's order of two sums in three functions of en_effect.c where
  `v[0] = -v[0]` written in place did not.
- A jump to the function's end on a line of its own is `return;`, or the `} else {` in front of a rest that runs to the end: this compiler
  gives the jump over an `else` its own line too. The lines cannot tell the two apart.
- **Did the developers write a `goto` here?** Look with `tools/ps2_lines.py <function>`; any of these shows it:
  - A jump passes code that `break`, `continue`, `}` or `else` would run into: out of a loop and over what follows it (collide_one_main), out of two loops at once
    (EnemyClCheckRepelWall), into the middle of another branch (pad_read, line 942 into 951), or to the loop's last lines (sgEMRenderBlockVU1Draw).
  - **Count the lines between the last statement and the place the jumps lead to.** Every `}` takes one there, and so does a label. Three early ways out and one free line:
    a label, for nested `if`s would need a `}` each (EnemySenseSightOfPlayer, lines 107 to 109).
  - `if (x) {`, `goto end;`, `}`: the next statement stands three lines further, again and again. These developers put braces around a single statement; only a short one
    stands on the line of its `if`.
  - A `nop` in front of a place that is jumped to carries the line of what stands there, often the label itself (sfMaphitSphereSlipOffFromLastPosition, 678).
  - The path that succeeds jumps too, over one call: two labels, `goto end;` `discard:` `EnemyPacketWorkDiscard();` `end:` (six functions of en_effect.c).
  It does not show `do { } while (0)` with `break`: that has the same jumps. Where the prototype is assembly it shows nothing about the PC's C (ot_link_sub needed none).

## The order of the functions, `static`, and what the linker does with them
- Order matters: write functions in source order. The compiler writes them out in rounds, callees first; `static` helpers and small
  functions of the same file may disappear into their callers.
- **`static` as the prototype has it** (scope column of `work/ps2/functions.tsv`), always: it settled seven functions by itself (EilCheckNearEnemy,
  miscMapCalculatePosition, sfMessageGetData...). A static function can take its parameters on the stack too; it then loads them at its very start, where
  a global one loads each where it is first needed. For these the PC differs from the prototype (their code only
  matches without `static`): draw_data_ErodeCrack_MeatCore,
  DrawPart, DrawSortedParts, EilBreath, Eileen, EilSlideMove, EilTurn, EnemyLocalHitTestSphere, ErodeCrack3LDK_DrawData, hittest_capsule, mem_card_code,
  mk_packet_of_one_meat_core, sgModel3UpdateTextures (Model3UpdateTextures), and Decode/EncodeSaveData, Decode/EncodeCommonSaveData with their two pc... copies.
- Functions defined in a header are `__inline` without `static`: the linker keeps the first file's copy among that file's functions. To
  prove one, put `// PC` above a repeated prototype in that file.
- The linker merges identical functions: a call to 0x421a10 can be sgQuatCopy or sgVectorCopy.
- `static` functions match or fail together with their callers: the register of their argument comes from their own body, and an unused one
  is left out. The compiler puts same-file functions inline without being asked, but not everywhere: an inlined copy of a neighbor
  proves both stand in one file (pc2dSetTex).
- A function that takes its parameter from the stack in the game but in a register in ours is not `static` (the DataExtract functions).
- **The linker's copy of a header's inline function** sits at the start of the first file that uses it, even if every use is inlined: its place shows
  that the file used it.
- A static function merged by the linker: put the merged address in the `// PC` line above it.

## Inlining
- **When a function that is not marked inline goes inline** (read from P2\inline.c). Look with
  `python3 -I tools/compiler/il.py <file.c> <caller>`. A caller may grow by twice its size (at least 1000 of the compiler's units); a callee of
  more than 40 units that no longer fits stays a call; `__forceinline` is neither counted nor refused. For a callee not marked inline: its cost
  is its size minus what constant arguments save; below 14 it goes in. Above that the cost is weighed against how often the call's block runs
  (a loop multiplies, every `if` divides): that is why a call three ifs deep stays a call. And last: **a function without side effects that has
  a call or a loop inside is not put inline at a call inside a loop whose arguments the loop does not change** (nor where its result is not
  used). A lone call of a small function that is inline everywhere else is the sign (get_ratio in miscItemBoxDrawBox_BoxToMenu).
- `static` functions may take their arguments in registers. Nested inline functions hit a limit: sgMathAcosF needed `__forceinline`.
- `while` and `for` can change how much is inlined (sgBoneDestruct).
- Use the inline vector functions of `sg_math.h`, never bare declarations: the compiler looks inside a callee even when it still calls
  it, and that changes the caller (it matched two functions that had been stuck).
- An inline function that is too big stays a call; split it into smaller ones and it disappears into the caller, as in the game.
- Calling a one-line wrapper of the same file differs from calling the function below it (sfMaphitSetTarget): the PS2 code shows which.
- When the PS2 code tests the same pointer again and again, there were small inline functions, each with its own test (GameCommonSceneSet).
- An inlined search that reads straight through its pointer makes the compiler drop the caller's later test for 0; with a local copy the
  test stays. A by-value copy or a wrong structure size shows as an unexplained gap in the frame. A `switch` on an unsigned value gives
  `ja`/`jb`, on a signed one `jg`/`jl`.
- A float field handed on with `fld`/`fstp` instead of `mov`/`push`: a small inline function returning float stood there (sgTERenderLightAdd).
- A small function of the developers that was inlined changes the registers far after it: write it out as a function
  (sdGetTrackDataByCharaPos). A small function missing from the program was probably `static`, and then it is inlined where the same function
  without `static` stays a call (McSetAlpha in McLoadMain, 3,846 bytes).
- Inlining has a limit per calling function: small same-file functions go in until it is used up, the rest are called. If the game calls a tiny
  function that ours has inline, an earlier condition of that caller was a small function too (opt_OneItemDraw).
- Calling a `()` function with an argument prevents inlining; the pushed, unused argument shows it. An unexplained table can belong to a
  static function that was dropped. `0.0f` inside a macro with a parameter named `f` is misread by this compiler.
- An inline `bool f(n) { if (n == a || n == b) return true; return false; }` lays out branches differently from the test in place (four functions of
  the sound engine). A result assigned in every branch and tested once at the end merges tails that `if (!f()) g();` in each branch does not.
  `LARGE_INTEGER` for a time differs from `__int64`; `(DWORD)p + x` from `p + x`.
- In functions without optimization only `__forceinline` goes inline. `x++` and then `x` differs from `x + 1` twice.
- Inlining also depends on how deep inside `if`s a call stands: `int ret = 1; if (..) ret = 0; return ret;` went in where the form with two returns
  stayed a call. `movzx` then `cmp eax`: an inline function gave the byte back as an int or enum, through an early `return 0`.
- `if (1) f(obj);` keeps `f` a call where a plain `f(obj);` goes inline; `1 ? f() : 0.0f` as an argument gives `add esp,8; fstp [esp]`. An initialized vector
  in its own block stores its zeros after the pushes of the next call, a clearing function before.
- Two reads of one table field copied to the stack before a call, or registers that rotate after a table lookup: small getter functions stood there
  (RoomOutSideCar). `x = inline_float() * table[g()]` keeps the float call first, written out in one line `g()` comes first.
- **A getter written `return (x);`** has the same code by itself, but inline its float is copied with `fld`/`fstp`: look there when an inlined float is kept
  over a call (EnemyObjCommonHandle). tools/brackets.py skips assignments inside an `if ... else` line; parentheses change nothing in whole-number code.
- **Before believing `__forceinline`, look for a parameter nobody reads that is handed a constant.** A constant argument lowers the cost
  the compiler counts. ev_3ldk0_goto_passageway: without a parameter cost 76 against the limit 74, so it stayed a call and was forced;
  with `(int arg)` and the call `(0)`, as the other caller already had it, cost 71 and it goes in by itself. Marking it `__inline` did not
  put it inline: a marked function of this size is weighed like an unmarked one.
- **The compiler takes what stands behind a loop to run more often than the function** (tools/compiler/il.py prints it as `often`), and
  weighs a call there more lightly. If a small function is inline in ours behind loops but a call in the game, the loops stood in a function
  of their own that was put inline: the calls were weighed before its body came in (Input::update: updateSubRepeat, weighed 68 with the
  joystick's loops in update() itself, 93 with them in a function; the limit is 74). A small helper around the last calls does not help.
- A function declared with empty parentheses and called with an argument needs no cast and stays a call (pcCursorDispOff).

## Tests, branches and returns
- **Equal ends of branches: which are joined, and which copy is kept** (read from C2.DLL; `tools/compiler/rules.py` proves it on small functions).
  Blocks stay in the order written. A jump to a jump goes straight to its end, a jump to the next line vanishes. Joining comes last, when registers and stack places are
  given: equal means equal in those too.
  1. A jump to a label is first compared with the code that runs into that label from above. What is equal there, be it one instruction and in another order
     where that does no harm, is moved to the end and joined; the copy above the label stays.
  2. Then the jumps to one label are compared two by two, backwards from the jump. If one block is equal as a whole, it goes. If both are equal only in
     part, they are joined only when the equal part is longer than 20 bytes.
  3. **Which stays: the first in the label's list of jumps.** The list holds the newest first, so of blocks written one after the other **the last one stays**.
  4. **But every time two labels at the same place become one, or a label in front of another jump is handed on, its jumps go over one by one and the list is
     reversed.** So one label more at the end of the function, and the first copy stays. These make a label: the end of an `if`, of a loop or a `switch`, of
     `do { } while (0)` (so a macro written with it), and of a function that was put inline. Lines without code count, if they had such an end.
  - Look: `tools/compiler/labels.py <file.c> <function>` shows the lists, `tools/compiler/xj.py` what is joined. Compare the last list with the copy the game kept,
    and look **at the end of the function, or behind the `switch`**, for the place the prototype has another small function, an `if` or a macro.
  - What it settled: Cynthia (the prototype's last line calls a small function, CynthiaSaveStatus: with it three plain `return`s are right), Sb03ManequinConstruct (EVENT_FLAG_ON
    is a macro with `do { } while (0)`), miscMapExec (`if (flag) rtv = 2; else rtv = 3;` far below the inner switch, where `? :` stood: the four `goto`s were not needed).
  - Two ways out of one test can also share a block BEFORE registers are given, and only a jump into it does that (`goto`): the sign is a register loaded with 0 in
    front of the test, where the plain form loads it behind (pad_read).
- **The same lines in two places, one copy in the game, and with two copies your registers are wrong?** Do not put a `goto` there yet. The copies are joined last, but registers
  are given before that, and every copy counts. In OptBrightnessHandle the two "back to the default" lines store the constant 4 four times instead of twice; it then beat `rep`
  for ebx by two points (tools/compiler/rl.py: -30 against -32), and the whole function changed. Compare the two priorities, then look for something natural that turns them: here
  the call that both arms of an `if` begin with, its result in a local (`int is_bri = pcOptScreenIsBrightness();`). The call's code is the same either way, but the local is
  one variable more in three blocks the 4 only passes through, and costs it five points.
- `goto next;` with `next: p--; q--;` at the end of a loop's body gives the same bytes as `continue` with the steps in the head, `for (; w >= 0; w--, p--, q--)` (ot_link_sub).
- **An `if (p) free(p);` at the end that no path needs:** one more path leads there, with `p = NULL` at the top. The compiler knows the 0 and sends that jump past the test, so only the test is
  left to see (EnemyBuzzControlDamage: in the prototype that jump leads to the call itself, with p not set yet, a fault the PC mended).
- `if (p) { work; return x; } return 0;` and `if (!p) return 0;` give different code. Try both.
- A result set to 0 and then to 1 inside an `if` (GameObjGetExistence) differs from returning the condition.
- `x >= 0 ? x : -x` differs from `x < 0 ? -x : x`; `if (c) return 1; return 0;` differs from `return c;` (sfListTellFree).
- The same call written in both branches of an `if` leaves only the differing `push` in each.
- Several `if (x) return 0;` lines and a final `return 1;` differ from one combined condition. `if ((a || b) != 0)` differs from `if (a || b)`:
  a macro or small function stood there.
- `if (p) { ...; return x; } return 0;` keeps the saved registers at the top; an early `return 0` moves the saving below it.
- The same statement in both branches differs from once before them (TaskQuit). Two reads through a local array pointer can match where a
  direct index does not (TaskStart).
- `if (!a) return 0; if (!b) return 0;` differs from `if (!a || !b) return 0;`. `wk++` at the end of the body differs from `i++, wk++` in the head.
- `r = f(x); return r;` gives `add esp,4; ret`, `return f(x);` gives `pop ecx; ret`. In small inline functions `if (!p) return 0; return p->x;`
  differs from `return p ? p->x : 0;`.
- An `if` / `else if` chain with a test inside each branch differs from `if (a && b) continue;` lines. An empty inline function in a `case` keeps
  that case in the jump table; a bare `break` does not.
- Reading a global field directly each time lets the compiler drop tests it already knows; a local copy does not (GameMapsetGetTable). The
  same value in two registers: an inline function that takes the global and tests it twice (GameStageInit).
- `f(c ? a : b)` differs from `if (c) f(a); else f(b);`, `x == t[i].v` from `t[i].v == x`. A static function nobody calls is dropped: write its
  caller first. A global in a loop's condition is read again after a call to a function the compiler has not seen.
- A result put into a number and tested in two separate ifs moves a block to the end (adxFileReadExecute). Two ifs with the same body differ
  from one combined condition (sdChangeReverb). Equal stores in both branches are moved in front of the branch, in reverse order.
- `if (x) a = 1; else a = 0;` differs from `a = x != 0`. Clearing an array in a loop differs from `memset`, `&arr[i]` from `p++`. An unsigned
  loop counter lets the compiler count down.
- `if (0 == p)` on the address of a static leaves code, `if (p == 0)` none. A fresh copy of an angle before every fsin or fcos: the expression was
  written out again or came from a macro. Constants gathered at the end of a product: `a * (r * j / 16)` in parentheses.
- `x > 9` differs from `x >= 10`, for enums too (`> MIDDLE` against `>= SERIOUS`). `if (!a) { return 0; } else { ... }` can keep its own early exit,
  a plain early `return 0` is merged with the later ones. Two sums of the same terms are calculated once unless written differently.
- `a > f()` stores `a` before the call, `f() < a` does not. `if (a > x || b > y) continue; break;` differs from `if (a <= x && b <= y) break;`.
- Two `if (flag)` blocks in a row differ from one: the compiler joins them and puts one branch behind the function's end.
  `do {} while (++i < 10)` keeps a loop from being unrolled. A static function takes an argument on the stack when its address is taken.
- `x = c ? 3 : 0` gives `setne/dec/and`, `x = 0; if (c) x = 3;` a jump; `if (x <= 0) a = 0; else a = 1;` differs from `a = x > 0`. A dot product
  whose result goes through a local orders its factors differently. Four assignments of 0 differ from `a = b = c = d = 0`.
- Two ifs with the same body may be merged by the PC compiler (EilBattleHitProcess): if an indexed loop starts at the wrong field, look for them. A store
  that the PS2 shows and nobody reads (`v[2] = 0.0f`) can fix the order of float operands far above it.
- `if (!a) return 0; if (b) return 0; return f(obj);` puts `return 0` before the final jump, the one-line `||` form does not. `end = FLAG(n); if (end == 1)
  {...; rtv = end;}` leaves a store nobody reads. `{ -2 }` with the rest left out differs from writing the zeros.
- When two branches choose between the same two calls, a common local for the choice was there (ev_peep_next_demo_decide).

## Switches
- A `switch` with one case gives `dec eax; jne`, `if (x == 1)` gives `cmp`. A small loop with an `if` body is unrolled, with a `switch` not.
- A `switch` whose cases make the same kind of calls uses other registers from case to case: the cases stood one by one in number order
  and the compiler merged equal ones. A `default` equal to another case must be written out as its own case at the end.
- `switch (type) { case A: case B: return 0; }` puts the early exits at the end (all of en_playerinfo.c).
- `default: ;` directly above `case 0:` differs from `default: case 0:` (two functions where only stack offsets differed). A macro that works on
  its own temporary and assigns at the end swaps registers through the whole function.
- A `case` that sets a variable nobody reads leaves no code but changes how the switch is built (McCheckStart). `p++, i++` differs from `i++, p++`.
- The last `break;` of a `default:` matters, and `break` differs from `return` at the end of equal blocks: they decide which copy the compiler keeps.
  A new variable for the result of an `if` chain (`d = r1 + x`) differs from changing `r1` itself.

## Loops
- A pointer walked through an array (`obj++`) differs from indexing it (sfObjConstruct).
- An assignment inside a loop's condition changes which registers are used (sfAllocateList2Next). Constant loops may be unrolled by 8,
  and then `i <= 31` differs from `i < 32` (InitWork in sf_ot.c).
- Something written out three times may be a `for` loop with a fixed count. Where an array is declared (inside the loop or at the top)
  changes the order of loads; in the prototype's list of locals, names after the loop counter are often the inner ones.
- `while (n > 0) {...}` differs from `do {...} while (n > 0)` in what goes inline, even when the first test disappears. If a small function is
  inline in ours but called in the game, check the loop's form and whether a call at the end is followed by `return`.
- `for (i = 0; ; i++) { if (found) {...; break;} if (end of list) break; }` differs from a loop with the search in its condition. `if (0) {...}` leaves
  `xor eax,eax; test eax,eax; je` in unoptimised code (`#pragma optimize("", off)`, seen in four functions).
- One pointer for a loop over structures: `T *p = &array[i];` at the top of the body, not `array[i].x` everywhere and not `p++`.
- `n = 0; while (!a[n]) { n++; if (n >= 35) break; }` is not unrolled, the same search as a `for` with `break` is.
- A vector handed to a function inside a loop: declared at the top its dead stores stay, inside the loop they vanish. Copying three floats through a
  small inline function differs from three assignments. `for (; ec; ec = nec, p++)` and the `while` with the same steps can differ in stack places.
- `do { ... } while (!a || b != c);` differs from `while (1)` with a `break` at the end, which doubles the loop's head (three functions of event/flags).
  `if (x == 0) A; else if (x == 1) B; else A;` differs from a `switch` with `default`. `wk->p = table[i]; q = wk->p;` gives `lea`, the reverse `add`.

## Values, structures and copies
- **When a value is read from memory again** (read from C2.DLL; `tools/compiler/rules.py`). Every expression gets a name, and the same expression
  is worked out once: `p->x` tested and then used is one read. A new read is made when something in between may have changed it: a call; a store
  through another pointer or into a global (not into another field of the same p, and never for a static whose address is not taken). And when it is
  not the same expression to the compiler: **a pointer set to `&p->x`, where p itself is a global or a static, hides the field**, `*i` right behind `p->x`
  reads again (cam3AFLookAtItem). A parameter of a small inline function mostly does not (it did where that function itself made the call: try).
  A plain copy `r = p` hides nothing. So one read too many in the game: look for such a pointer; one too few: for a local that holds the value.
- A short read into an `int` local and then compared (EnemyObjChara) differs from comparing the field directly.
- `u8 *flag = &q->flag; ...; *flag |= 1;` gives `or byte [mem], 1` where `q->flag |= 1` gives load, or, store (sf2dQuadUseSprite).
- `memset` and copies of small structures are inlined; a structure copy through a small inline function can order the loads differently.
- Subtracting pointers to a 16-byte type is a plain `sar 4`; a byte difference `/ 16` adds rounding.
- `link[n]` and `link + n` keep a later null test; `link += n; *link` loses it. `min > len` differs from `len < min`.
- `{ 0, 0, 0, 0 }` differs from `{ 0 }` for a structure with pointers after its numbers. Enums take 4 bytes on the PC, often 1 on the PS2.
- A PS2 `long` is `unsigned __int64` on the PC: two pushes for a parameter. `movzx` in the caller means an int parameter, `xor` + `mov` a byte.
- `x < sizeof(a) / sizeof(a[0])` jumps unsigned (`jae`), a plain number signed (`jge`). A vector written but never read leaves `and esp,-10h`
  without room in the frame (sfLightAddForShadow). Results stored twice from locals differ from `a = b = expression`.
- `mov eax,[edi]; mov [edi],eax`: an out-pointer held in a local that points into the same structure (DrawPart). Local sgOBB, sgAABB are align(16).
- `sgVec4 a = { x, y, z };` with the fourth left out stores its zero through a register, a written `0.0f` as an immediate. An initializer on the
  declaration puts the call before the filling of the arrays declared after it.
- Flags: `if (FLAG) return 1; return 0;` gives `movzx/shr/and`, `return FLAG != 0;` gives `xor/mov al/shr/and`. `short kind = obj->kind;` gives `mov si` and a
  late `movsx`, an `int` converts at once.
- `i -= 2; p = *(table + i);` keeps the subtraction, `table[i - 2]` folds it. The same last call written in each branch, instead of once after them, moves
  the stack clean-up. `int stage = gamew.stage; return table[stage](x);` differs from indexing with the global. A long `p->next->next...` is no loop.
- `int timer = p->x; if (timer > f() * 5)` reads the field before the call, `p->x > f() * 5` after it. `col >> n & 0xff` into an int gives `and`, into an
  `unsigned char` `movzx`. An expression written twice instead of kept in a local can decide which variable stays in a register through a loop.
- `for (i = 1; ...) table[i] = init;` becomes one store and an overlapping `rep movsd`; a `const` structure without `static` is copied to the stack first.
  An if/else in the first part of a loop stops the compiler from peeling the first round, `? :` does not. `a[0] = a[1] = a[3] = 0.0f; a[2] = 1.0f;` stores
  3, 1, 0, then 2.

## Floats
- **How the two sides of `+` and `*` are ordered** (read from C2.DLL; for whole numbers also `&`, `|`, `^`, `==`, `!=`). Each side gets a number, the
  larger goes first, equal ones keep their order: only then does the order you wrote decide. What counts first is how many registers the side needs, then its size, then
  16 bits made of what is in it, everything above 65535 cut off:
  - a variable: 32 times its number. A function's variables are numbered as the compiler meets them, the parameters first and the last of
    them 1; variables and temporaries take their numbers in blocks of 32 from one row, so one more can move the next by a whole block.
  - a value read at `[p + offset]`: 8 + offset + 256 times the number of p. **Of p only its number mod 8 is left if p is a variable, and mod 4 if it is an
    address the compiler keeps** (`v + 8`, used more than once; its number is its place in the table of distinct expressions).
  - a sum or product: a small number for the operation + its first operand's + 2 times the second's + 4 times the third's. A temporary that is set
    only once counts as what it was set to.
  So an order can turn because of ONE more or less of something far above. **Two sides swapped, and one is read through a pointer: count, before you try forms.**
  `tools/compiler/exprs.py` shows the table and says what adds an entry, `tools/compiler/operands.py` the numbers. It settled AdjustMoveVector_EscapeFromObstacles:
  the game needed two more entries, and a macro's parentheses around its two arguments are two ([docs/solved-functions.md](solved-functions.md)).
- What moves it, from before the rule was known: a local for an intermediate result, or using a variable once more or less (UpdateFParam, sgHermiteCalcBasis).
- Order of a float sum: a field written directly by name somewhere comes after one reached only through a pointer. Putting every write to it into a
  small inline function gave the game's order (misc_LogoDraw, TitleDrawMain).
- Far above, these can fix a sum (they change the numbers of what follows): sgVector3Copy for sgVectorCopy where nobody reads w, sgVector3Set for plain assignments, a dot product put into a local.
- **Parentheses that mean nothing in C change the code:** `x = (0.5f + 0.5f * r);` differs from the same line without them, `(9.0f * a) / b` from
  `9.0f * a / b`, `a->hp = (b->hp);` gives `fld`/`fstp` instead of `mov`. It settled four functions of the particle files.
- **Several wrong operand orders in one function are coupled:** fixing one flips another, so one change at a time fails. What worked for
  EnemyTexEarthwormMove: build the cross product of natural forms at all sensitive spots and sort the builds by the order at each spot. Real statements,
  used local copies, an inline function's parameter and a two-round loop against the lines written out move the order; the textual order of
  factors, dead code and unused locals do not.
- Square root is inline assembly: `sgSqrt` in `include/sh4.h` (EnemyMeasureTargetDistXZ).
- `if (f > 0) return sqrt; return 0;` is sgMathSqrtF. An absolute value is `f >= 0 ? f : -f`.
- `a / x` and `b / x` close together become one `1 / x`.
- `!(f <= 0.0f)` gives `test ah,41h; jnp`; `f > 0.0f` gives `jne`.
- Things that do change float code: the order of a dot product's arguments, `x + (y + z) + d` against `x + y + z + d`, splitting a
  statement in two, a local copy or pointer. Writing the terms in another order often does nothing.
- `if (a < b) {...}` gives `test ah,5; jp`; `if (a >= b) continue;` gives `test ah,1; je`; `if (a > b) continue;` gives `test ah,41h; je`.
- `sgSquareSum3(x, y, z)` differs from `sgVector3Dot(v, v)`: the PS2 code shows which (scalar `mula`/`madd`, or vector instructions). A value
  the PS2 puts in a local before a call should be a local here too: `fld`/`fstp` against `push [mem]`.
- **What is worked out beforehand:** numbers in one row of `*` and `/` (or of `+`), wherever they stand in it: `100.0f * x / 200.0f` is one factor. A pair of parentheses around a
  float, or a local, ends the row; `x + 1.0f - 2.0f` keeps both. In whole numbers parentheses end nothing (`tools/compiler/rules.py`).
- `2.0f * (float)h / 32.0f - 1.0f` folds to one multiply, `2.0f * ((float)h / 32.0f)` does not. `(float)pow(x, 8.0) * 255.0f` multiplies in 32 bits,
  without the cast in 64. A caller that passes more than the function uses: the function has more parameters.
- `d = x * 0.15f; d /= 8; return d;` keeps two multiplications; one expression folds them. A plain pointer can be `__declspec(align(16))`: unused
  bytes in the frame (sfMaphitSphereSlipOff3). `fild` then `fdivp` where ours gives `fidiv`: the divisor was in a `float` local.
- The order of factors in a float product can depend on code after it, even code that leaves nothing: lines without code in the prototype
  are a hint. A search loop with `return i` in a small inline function is not unrolled, with `break` it is.
- `float t = p->x; f(obj, t);` gives `fld`/`fstp`, `f(obj, p->x)` gives `mov`/`push`. A missing declaration compiles silently and looks like a
  wrong function: read the warnings. `memset` of 12 bytes takes a fresh zero register, three assignments reuse one.
- `if (x <= 0) continue;` gives `jnp`, `if (x > 0) {...}` gives `jne`. Two loop variables set on one prototype line: `for (i = 1, p = x; ...)`. A
  local pointer to a global structure instead of the global can stop an inlining (cam3InitState).
- `if (f < min) f = min; else if (f > max) f = max;` differs from sgMathClampF. A call with more parameters than the function has: there was no
  prototype. A tail call that writes two stack slots shows an unused second parameter.
- `5.0f < x` gives `fld const; fcomp st(1)`, `x > 5.0f` gives `fcom [const]`. `100.0f * x / 200.0f` folds, `100.0f * (x / 200.0f)` does not.
  `(float)end > old` converts `end` before the call that gives `old`, `old < (float)end` after it.
- Odd constants show how they were written: 1.0500001 is `1.2f - 0.15f`, 32399.998 is `0.9f * 0.9f * 200.0f * 200.0f`; an angle can be
  `0.6f * 3.1415927f` where RAD(108) is off in the last bit.
- `(n = f()) * g()` with an int local gives `fimul`; a separate `float num = global_int;` gives `fild`/`fstp`, then `fmul`. The PS2's `rsqrt.s a, b` is one
  `a / sqrt(b)`. `x * (1.0f / y)` is not folded, `1.0f / y * x` is; `(x * c) / y` keeps multiply-then-divide, `x * c / y` does not.
- `!(a >= x || a <= -x)` gives `test ah,1; je`, `a < x && a > -x` gives `test ah,5; jp`. An `else if` chain shares its common tail, separate ifs with
  `break` do not. `cr = a; cr += c; cr += b;` keeps that order where one expression does not. `a = f(); p->x = a; g(a);` differs from `p->x = f(); g(p->x);`.
- A vector's dot product through a local (`float d; d = ...; return d;`) orders factors differently from sgVector3Dot; a few places need it, but
  sgVector3Dot itself is right as it stands (the other form loses ten functions).
- `a -= f() * d * K` loads `a` before the call, `d = f() * d; a -= d * K;` after it. An aligned table read with variable indices, `align(16) float t[2][3][4]`,
  gives the `ebp` frame, `sgVec4 t[2][3]` does not. A bone pointer and its vectors declared together in one inner block settled one function.
- A constant off in its last bits: write it as the developers did (`DEG(170.0f) - DEG(90.0f)`). Such an error only shows once the bytes match.
- A dot product in plain float instructions on the PS2, beside lengths in vector unit code, was written out by hand. In calc_inner_cos
  `(v0[0] * v1[0] + ...) / (len(v0) * len(v1))` stores the first length before the second call's argument is pushed, as the game does;
  sgVector3Dot in its place does that only with parentheses around it. It replaced a `volatile`.
- "Code after it that leaves nothing" can be narrow: in sfMaphitSphereSlipOffFromLastPosition only one more inline sgVector3Dot with an
  unused result, behind the product in question, turns its factors; a product written out, or two such lines, do not.

## Two instructions swapped: the order of the instructions
- **Two neighboring instructions swapped?** Look for a hidden copy: `a += x; b += y; c = a; d = b;` differs from `c = a + x; d = b + y;`. The copy leaves
  no instruction but moves its neighbors by one place. It solved MakePacket_tex and MakePacket_capture_tex after hundreds of other versions.
- **A few instructions around a call swapped (`push`, `add esp`)? Try first:** declare the local vector inside the `{ }` block or `case` that uses it. It
  settled three functions of the pickgirl and multi files after about 100 other versions failed.
- **How the compiler orders instructions** (read from its C2.DLL, checked): it rearranges stretches of at most 81 instructions between jumps. Each step takes
  at most one whole-number and one float instruction, highest priority first: the length of the chain that depends on it plus its direct dependents, with
  a large bonus for reading memory; ties go to the one written first. Timings are the Pentium's, so a slow instruction far above can shift a pair far
  below. Tools: toolchain/patched/bin_nosched (a compiler without this step) and bin_dump (prints every choice), read with tools/compiler/dump.py.
- **A pair of parentheses (or a `(float)`) around a float expression is an instruction that leaves no bytes:** it counts among the 81, takes a step, keeps `(-a) + (-b)` as two signs and
  `(x * 1.0f)` as a real copy. That is why parentheses work; one pair anywhere in the 81 instructions before can move a pair.
- One or two instructions out of place: try moving a local array or vector into the loop's or a block's own scope (LastPoolSurface_Calc).
  `x = a; x *= k;` differs from `x = a * k;`, `if (c) x = A / k; else x = B / k;` from `x = (c ? A : B) / k;`, `/ k` from `* (1.0f / k)` in the last bit.
- `mov eax,1` or a `lea` in another place near the end: a float local for an intermediate result in the last block moves it. `push 3`, `xor eax,eax` in
  branches: an inline function with two returns, not `?:`. Stack clean-up that waits across an `if`: both branches held the full calls.
- A swapped pair can need two hidden copies at once, each alone changes nothing. A float local can be `align(16)` too: an unexplained gap whose used
  places are at multiples of 16 (SeCallPosDistance).
- Stores made through an inline function that takes the index stay in source order (`sgPolygonCorner(pol, 3)->node[1]`), written out as `p[3].x`, `p[2].x`
  they are shuffled. Counting differing instruction lines instead of bytes lets a search climb.
- Float and whole-number instructions interleaved one step off: count the steps with tools/compiler/dump.py and look for a parenthesized float expression;
  it can take two pairs at once.

## Registers
- **How the compiler hands out registers** (read from C2.DLL, P2\color.c, checked on six functions). Look with
  `python3 -I tools/compiler/rl.py <file.c> <function>` (`-b` every block with its instructions, `-a` every candidate, `-r N` one round): it
  prints the candidates in the order they are served, each with its priority and register. The rule:
  - Candidates are the variables, and every constant or address the function uses more than once (the 0, the 1, a key number).
  - A block weighs W = 2 to the power of its loop depth. A mention of a variable counts 2. A mention of a constant counts 1 when it is stored
    to memory at an address with an offset or compared with memory (not for 0, not for a push, not register to register), else 0.
  - N = how many different candidates a block mentions. **Priority = sum over the blocks of (mentions) x N x W, minus N x W for every block the
    value lives through without being mentioned.** So what ELSE stands in a block counts, and so does every block in between.
  - They are served by falling priority; at a tie the one declared later first, a variable before a constant. Each takes the first register
    of eax ecx edx esi edi ebx ebp that is free over its whole life (only esi edi ebx ebp if it lives across a call). One whose mentions
    do not outweigh its loads and stores gets none. One that finds no register is cut into pieces, and these are weighed again, each
    with a load or store at every border: a piece with too many ways in or out is given up.
  - **What changes this without changing one instruction** (each settled a function): a zero left out of an initializer (`sgVec4 pos = { x, y,
    z };`) is a mention of the constant 0, a written `0.0f` is not (GamebuildingSceneInit: one point); a small function that reads
    `p->head` at each use instead of once into a local makes one temporary more (RingBufAlloc, MakeItemRing: the prototype's lines showed
    it); `if (a) x = 1; else if (b) x = 1;` is one block more than `if (a || b) x = 1;`; `if (ok) { rest }` and
    `if (!ok) continue;` jump to different labels, and the pieces' reloads stand elsewhere (sfLightGetShadowLightId).
  - **N counts in the block's own favor:** one variable more in ANY block that mentions x raises x, in the function's first block as well. PlayerUISet lacked two points at
    its far end and got them from `opt = miscOptionGetPtr(); if (opt->is_walk)` in its fourth line.
  - When two things fight for a register, read both priorities in rl.py and count what is missing; a difference of one or two points is
    the usual case, and the prototype's lines then show where the source had one block or one mention more.
- **`or byte [x], 4` as load, or, store: which scratch register?** A step behind the allocator splits instructions on memory and takes the next free one in turn: eax ecx edx
  esi edi ebx ebp. A register one too early means the one skipped was taken: at the end of a function edx counts as taken when a value is returned (a result may lie in edx
  and eax). So `cl` where a `void` function gives `dl` proves a `return f();` (GameSubwaySceneInit).
- Swapped registers through a whole function can come from one place (`code = *p++ - '0'` against `c = *p++; code = c - '0'`) or from the
  order of two `int` declarations (sfFilterFocusExec). A frame 16 bytes too small: a large local is `align(16)`.
- **A static function's registers:** it takes its arguments in other registers when a parameter is changed than when the result goes into a new local:
  `int r = v - min;` instead of `v -= min;` settled analog_adjust_center. A block the PC version added may reuse the function's own locals, declared once
  at the top (memo_Select, after about 200 versions with block locals).
- Which parameter or local gets a saved register: the one used most, then the one read first; the order of declarations does not matter.
  `(a && b) == 0` lays out the early exit differently from `!(a && b)`.
- **Starting values that nobody reads count:** a local given a value where it is declared (`int i = 0, u0 = 0;`) changes the order of the two sides of
  +, | and comparisons: the one that got its first value earlier comes first. Try it when a sum or comparison stands the other way round, when `lea`
  stands where the game adds into a register, or when two calls in a comparison come in the other order. Where the value is given matters: in
  miscItemmenuReload `int num = 0;` failed and `num = 0;` as a statement after the declarations matched. It solved seven functions of the menus.
- Which of two values gets ebx and which ebp is decided by their uses inside loops; one more or less swaps them. A static function that is not marked
  inline stays a call three conditions deep outside a loop and goes inline two deep. Arguments of an inline function are bound right to left.
- **A number gets a register of its own by weight; writes to memory weigh most.** Four `x = 0;` in separate branches give 0 a register, nine tests do not;
  the compiler counts before it merges equal ends (GamePlay). A use at top level, in one `if` or an `else` counts, inside two nested `if`s it does not.

## The stack: places, alignment, the frame
- `and esp,-10h` at the start means a local vector aligned to 16 bytes (`sgVec4`). `push ebp; mov ebp,esp` without it: the function touches
  an aligned global. Aligned arrays cannot be parameters.
- **Which floats share a stack place:** the most used first, each into the newest place whose variables are never alive with it; places are numbered
  upward. The same body written twice counts twice (tools/compiler/pack.py).
- **Only the stack places of floats differ?** See in the PS2 code which variables share a register (f20, f21) and give the values to the prototype's
  locals that way: it settled five functions of en_twins.c. `d = -sqrt(..); return d;`, `return -sqrt(..)` and `d = sqrt(..); return -d;` all differ.
- Local variables share a stack place only when their `{ }` scopes are separate. If only stack offsets differ, move declarations.
- A global aligned to 16 bytes gives a function with parameters that uses it an `ebp` frame without `and esp` (sfObjExec: sf_obj_work).
- A tiny function gets `push ebp; mov ebp,esp` when it stores into a 16-byte aligned global at an offset that is a multiple of 8, or goes
  through a local pointer to one.
- No `and esp` though the function has vectors in a structure: they are `sgVec4` or `float[4]`, check which. `(rgba >> 24 & 0xff) >> 1 << 24` gives
  a byte load and `shl 23`. One unit of length is 5 mm: constants such as 60.000004 are `0.3f / 0.005f` (METER in sg_math.h).
- A function that touches a 16-byte aligned global and has `__try` never uses `ebx`: declare gamew with its real type (WinMain went from 860
  wrong bytes to 3). A failure block written out after each check differs from one shared by `||` or `goto` (movieStart).
- An address-taken local array lives as long as its `{ }` block: moving it into its own block often settles the frame (PlayerSESetPan). Local
  sgLine, sgPlane, sgSphere are `align(16)`. `0.0f != x` differs from `x != 0.0f`, `a * b * 60.0f` from `60.0f * (a * b)`. `int fps = f();` and a
  multiplication gives `fimul`. A function expanded everywhere without an address of its own may need `__forceinline`.
- **Where a vector or local is declared matters:** in the block that uses it, results stay in registers; at the top they are stored and read
  back. A local in a block that opens after a pointer was fetched cannot be aliased by it, so loads through the pointer move in front of stores
  to the local (PlayerWeaponAttack). The names of local vectors can decide their order on the stack.
- Only stack slots differ? Look which PS2 register holds a value: the same register often means the developers reused one local
  (EnemyScratchControlPerform, after 30 failed variants). Unused slots and a frame 16 bytes too small: a small local array is a `sgVec4`.
- Which local gets the parameter's stack place can depend on the block it is declared in (ev_panel_exec), not on the order of declarations.
  `if (FLAG) return 0; return 1;` differs from `return FLAG == 0;`. `memcpy` through a local pointer differs from a structure copy.
- An unused local pointer to an aligned global is enough for an `ebp` frame. Two locals on one stack place show the developers' `{ }` blocks; a local
  at an unexpected place can be a second variable of the same name in an inner block. `static float x = 0.0f;` inside a function goes behind the
  file's variables without a value.
- Walk an array parameter through a local copy (`plp = plist; ... plp += 2;`): it frees the parameter's stack place for temporaries (three functions of
  en_effect.c). In the prototype's listing a local `float x[4]` can really be a pointer `float (*x)[4]`. Several flags cleared from the last to the
  first: an array with `a[0] = a[1] = ... = 0`.
- **Missing `ebp` frame:** reading an aligned global through a local pointer gives it (`PlayerExtInfo *p = player_ext_info; return p->status != ..;`).
- A frame 4 bytes too small with equal instructions: two int-to-float temporaries share a slot; the order of independent assignments at the top of the
  loop body decides it (draw_tex: a permutation of four lines took 787 differing bytes to 0). `x * 256 / 16` in a loop becomes a running variable,
  `(x << 8) / 16` shifts each time. `index[0] = 0; ... index[19] = 19;` written out is not a loop.
- ebp kept out of the registers with no frame showing: the function touches a 16-byte aligned global; an unread local set from one is enough (cam3AFCheck).
- Only stack places differ and two of the game's temporaries share one that ours keeps apart: look for a variable the prototype uses twice where ours has
  two (u0, v0 in EilMakeCursedTexture: all 89 bytes). Two vectors never alive together share a place; one used for two jobs sits elsewhere.
- A local aligned to 16 bytes can show only as `and esp,-10h`, with no room in the frame: a vector that is written and never read (its
  first number is enough; its fourth is not), a vector with an initializer nobody uses, or `__declspec(align(16))` on a float
  (EnemyParticleFlameDraw, ev_water0_mz33_186_end). Look whether a function it calls has the same vector and uses it: the line may have
  stayed behind when that function was made (St03GotoMz43SetPlayerPos).

## Variables and tables in memory (static data)
- **Order of a file's variables in memory:** those with a value (`= 0` too) stand in the order written. Those without a value stand before the
  `= 0` ones, in an order that depends only on their NAMES. The rule is known: `tools/order.py` tells the order without the
  compiler, and its first comment has the rule in full. In short:
  - Every name gives a number from 0 to 1023, its **key** (the hash the compiler's first pass makes of an identifier, found in C1.DLL at
    0x106016b6, folded to 10 bits). A file's variables without a value stand by rising key. Two with the same key: the one declared LATER stands
    first (the first declaration counts, an `extern` line in a header too). Type and size play no part.
  - The name that is hashed: for a variable of the file, `static` or not, in C and in C++, the plain name. For a `static` inside a C function
    `?name@?N??function@@9@9`: so the function's name counts, and N, the number of the `{` block it is declared in (1 the function's own block,
    then 2, 3, ... in the order the blocks open). The same static in another block stands at another place.
  - The scene tables (src/sh4/game/objs/scene_obj_data_*.c) name their variables by `__LINE__` (the macros of include/scene_obj_data.h). That does no harm: all of them have values, so they stand in the
    order written, whatever they are called. Lines may be added and taken away there (tried with all twelve files: 1, 37 and 1,000 lines more, one less: data, links and names the same).
  - Behind them, in the order written, everything with `= 0` or `= { 0 }`: statics inside functions too, each where its function stands in the
    file; a table whose values are all zero too (gt_stage_se_data).
  - In a C file a variable without `static` and without a value is not in the block: the linker puts it at the far end of the program, the last
    file's first, and inside one file again by rising key. But one whose type is aligned (`__declspec(align(16))`: gamew, em_render_work, trWork)
    stays in its file's block, by its key. In a C++ file all stay in the block.
  - A `static` that the source mentions gets its place even when no code is left that uses it (dead code, a `static` or inline function nobody
    calls); one never mentioned gets none. A function the linker removes leaves its variables too. So the game's blocks have unused room, and
    a file is not ready before ours has the same: order.py lists it as ROOM, with the prototype's variables whose key and size fit (sd_load.c:
    vsdLoadBinData; sd.c: vsdRpcBuf and five more; sound.c: root_path of sdGetRootPath). They need the prototype's function that uses them.
  - Each stands on its type's line, and anything of 64 bytes or more (array or structure) on a multiple of 8. "N bytes fewer in the game" before such a one means
    the game's block has N bytes more than ours somewhere before it (d3d_device.c: 4 bytes before d3d_device).
  - Not covered: C++ objects with constructors (resource_cache.cpp). Their order follows from the names AND from how many such objects stand in front
    of each in the file (tried with 24 objects; the rule itself is not found). What works: try plain sets of names with the compiler, 0.4 seconds each.
  - A `static` mentioned only in functions the compiler leaves out (static or inline ones nobody calls) gets its place only if the file has another
    variable without a value; alone it gets none. Then write it with `= 0`, or mention it in a function that is not static.
  - Many names at once with the wrong order (libvu0.c's 19 pointers): they share a prefix or an ending we do not know. Trying all of up to four
    letters takes a minute in C, and with 19 names in order there is no chance hit: `pfn_`. With ten names or fewer chance hits come too.
  **Using it.** `SH4_LINK=<you> python3 -I tools/order.py --file src/.../x.c` (after tools/link/ready.py) shows the file's variables in the game's
  order with their keys, which ones break the rule, the likeliest repair, the room the game has that our block lacks, and the prototype's
  variables with their keys. Words after the file name try a change without touching the source (`old=new`, `name+0`, `name-0`, `name+s`,
  `name-s`). `--all` lists every file. `--fit 'a ? b' names...` says which names can stand at the `?`. `-k names...` gives keys.
  **What a wrong order means**, in the order to try (each seen in the game):
  1. The prototype's name and its place: a static of ours at file level that the prototype has inside a function, or the reverse (adx_main.c:
     ParameterStructureDvd in SetupDVDFileSystem and three more; eight names then stood in order).
  2. The block number of a static inside a function: declare it inside the block that uses it (en_playerinfo.c: seven in order once each static
     stood in its `case` block; ev_3ldk0_demowake.c: seven in block 2). A place one or two blocks too early or late: braces the developers had and we do
     not, a macro's `{` included (ev_forest0_etc.c: two EVENT_FLAG_ON, each `do { } while (0)`, stand before bQuake's block).
  3. The out-of-order ones are all at the END of the block and stand as written: they had `= 0` (the `flag`, counters and cursors of the misc
     files; `static char flag = 0;`). A global that other files use and that stands inside the block: certain, it and all behind it had a value.
  4. The variable belongs to another file: its address lies in the neighbor's block (trWork and seqAdxMan are sd_track.c's, not sound.c's). For
     the globals at the end of the program: a later file's come first (radioMan is sf_sound.c's, trackMan sd_track.c's, as in the prototype).
  5. Two with the same key in the other order: swap their declarations (eileen_save.c, save_main.c, misc_option.c). The prototype shows which
     was declared later: its compiler put that one at the LOWER address (work/ps2/elf-symbols.txt).
  6. A variable the prototype does not have: a plain name of ours that fits (`ACC` beside vf10 in sg_emrender_sub.c, `str_color`
     in misc_title.c). With one or two free names many fit by chance: such a name is a guess, not a proof. If no sensible name fits, leave it
     and say so in the file (gs_state.c, five statics of save_main.c).
  How strong the proof is: n names in the game's order have a chance of 1 in n! (30 in misc_itembox.c, 46 in save_main.c). Two names prove
  nothing. Always run match.py after a change: `static` instead of a global can change the code (m_handle_work in message_handle.c).
- A file may begin with PC-only functions the prototype does not have. Every file that includes the math header starts its data with the
  floats 0.49, 1.0, 1.4427: that shows where a file's data begins.
- A `static` variable that is only written lets loads move past the store. Tables of quaternions are `static const sgVec4`: that gives the `ebp`
  frame. `(u64)(u8)x << 32` gives `movzx/cdq`, `(u64)(x & 0xff) << 32` gives `and`.
- Every array or structure of 64 bytes or more stands on an 8-byte line: that shows where a file begins.

## Compiler settings, C++, Direct3D
- The game was built with `/O2 /GS` (match.py's default). A read of a global cookie at the start and a call to 0x575ed6 at the end is the
  /GS check: the function has a local char array.
- One function in the game was built without optimization: `#pragma optimize("", off)` around sgTEModelWorkAllocate.
- C++ files (`.cpp`) are checked too; `// FLAGS /GX` in a file adds compiler settings (exception frames). The toolchain's own Direct3D 8 and
  Windows headers work; Direct3DCreate8 gets the number 220.
- A /GS check in a function without a text buffer: an unused `char` array was declared. A variable set to 1 to end a loop (`while (!end)`)
  differs from `break` or `return`. The order of `case` lines matters.
- Direct3D goes through the C macros of `d3d8.h` (0xc8 SetRenderState, 0xf4 SetTexture, 0xfc SetTextureStageState, 0x120 DrawPrimitiveUP).
- `/GS` also reacts to `char` arrays inside a structure, not to `u8` ones. With `/GX` an `extern "C"` function gets no frame for its objects.
- A function that begins with `mov ebp,[ebx+4]; mov [esp+4],ebp` may need `// FLAGS /Z7` (debug information was on: PhenomShadowMain).
- Functions in the order written, callers before the functions they call, and small ones not inline: global optimization did not come
  from the command line but from a `#pragma optimize` in the source (or each function had its own file). `/O2 /Ob0` alone gives the bytes
  but the compiler's usual order (src/pc/kt_scene.c; [docs/stand-ins.md](stand-ins.md) lists the settings that give both).

## Working method
- Start from the developers' structures and types, not from Ghidra's text: 22 of 25 functions of `sf_2d.c` matched on the first build.
- Functions reached only through tables may be missing from the lists: look in the gaps between addresses.
- Build your file together with others that use the same globals before you believe it: clashing addresses show only then.
- A constant or a jump that resists for no reason may have been changed by hand: [docs/hand-edits.md](hand-edits.md).
- A trick that gives the bytes but cannot be the developers' source (`volatile`, `noinline`, a dead calculation) goes into [docs/stand-ins.md](stand-ins.md).
- asmdiff.py fills in the game's address of a call: a call to our own inline function can look like the game's call to another. Check match.py.
- A function of thousands of bytes: get the instructions right first with offsets ignored, then the frame.
- A float function without a declaration compiles silently and passes doubles. Addresses of data can go into `names/*.tsv` too: match.py then
  checks their contents.
- `tools/vary.py` can say 1.000 while a jump table's last `case` leads elsewhere: only match.py sees it. A fall-through from one case into the next was
  the real source. The order of sgVectorAdd's arguments decides the stack places of its two vectors.
- Three `nop`s in the middle of a function are a hand edit.
- Inline assembly is allowed only where the game's code cannot come from C (hand-written SSE in sgMathAngleRegulateV): say why beside it.
- **A function that is far off can hide a wrong line.** miscMapExec had 255 differing bytes for the layout alone, and among them one jump
  the wrong way round (`if (goto_memo_flag)` for `if (!goto_memo_flag)`): when a stubborn function comes close at last, read what still
  differs against the prototype before calling the rest "the same".

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
