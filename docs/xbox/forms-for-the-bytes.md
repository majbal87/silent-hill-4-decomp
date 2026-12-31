# What is worded for the bytes in the Xbox tree

A function *matches* when the compiler of 2003 turns our text into the same bytes as the game's program. Often several wordings would do. Sometimes only one does, and it is odd. This page says how many such places there are, what kinds, and which of them others would call a fake match. The full list is [forms-for-the-bytes.tsv](forms-for-the-bytes.tsv). The reason for each stands in the source, in a comment that begins with `MATCH:`, `STAND-IN` or `ORDER:`.

## The answer in short
**All 7,853 functions match. 67 of them rest on a trick:** a form that the bytes need and that nobody would write for themselves. That is 0.9 %. 46 of them hold the trick; 21 only use a small helper that is one. Another 6 have a text that is surely or probably not the developers' ("Stand-ins", below). Counted strictly, with the functions whose form only fills a count (`EilMakeCursedTexture`) or rests on our stand-in for Microsoft's header (`DrawPartPhong` and `DrawPartBlinn`; `DrawPartNoLight` is among the 67 already), it is at least 70.

## Two ways to count
**The list has one line for each function, each helper and each group of variables,** however often the form stands in it. (A *helper* is a macro or a small function that is put into the functions that use it.) Sorted by what each note says:

| Kind | Lines in the list | Fake match? |
|---|---|---|
| **1. Tricks:** needed for the bytes, and nobody would write it so | **52** | **yes**, or hard to defend |
| 2. Ordinary wording, chosen because the others tried give other bytes | 117 | no |
| 3. Odd, but the program itself shows it | 33 | no |
| 4. Stand-ins: for a text that is not known | 18 | six of them, and the two lines for the setters of Direct3D's states, may be counted so; see below |
| 5. Memory that nothing uses | 68: 50 groups of variables, 18 one-line functions | no code that runs. Jet2Decomp has a line of its own, "Other fake layout", 366 |
| 6. Assembly | 18 | no |
| In all | 306 | |

`grep -v '^#' docs/xbox/forms-for-the-bytes.tsv | cut -f1 | sort | uniq -c` counts them again.

**From lines to functions of the program,** for the tricks (`tools/xbox/marks.py` counts this from the list and the source, and names the functions):

| | |
|---|---|
| Lines of the list | 52 |
| of these, functions with a place in the program | 41 |
| of these, helpers | 11 |
| Functions of the program that hold a trick: the 41, and 5 copies of three helpers (`sfFrame30` has three copies, `TextureBecomeDummy` and `pcGsColor` one each) | 46, all match |
| Functions that hold none and use a helper | 21, all match |
| **Matching functions that rest on a trick** | **46 + 21 = 67** |

19 of the 21 need the helper: with its plain form in its place they no longer match. The other two (`pcPrimAdd`, `pcPrimAddVertex`) call `pcGsColor` and match either way.

**The notes in the source,** counted by `tools/xbox/marks.py`. A function can have several notes, so these numbers are others than those of the list:

| | |
|---|---|
| Functions that match | 7,853 of 7,853 |
| Notes `MATCH:`, `STAND-IN`, `ORDER:` | 215, 46, 88 |
| Functions with a note `MATCH:` | 186, 148 of them with a place in the program |
| **Functions with `MATCH:`, `STAND-IN` or `TIE`, each counted once** | **206, 160 of them with a place in the program** |
| Functions of the source that are not in the program; inline functions of headers that nothing uses; one-line helpers | 58; 3; 18 (`tools/xbox/not-in-program.tsv`) |
| Assembly: functions; how often they are put into others; bytes | 18; 1,576 uses in 585 functions; 22,966 bytes, 1.65 % of the game's code (`tools/xbox/asmcount.py`) |

## What others call a fake match
There is no one definition. Three that other projects give:
- **Jet2Decomp** (Jet Set Radio Future, github.com/2Jet2Set/Jet2Decomp) counts stand-ins: "Code that gives the original's bytes but that nobody would have written". It says of its count that it is a lower bound.
- **decomp.dev** (decomp.dev/projects) calls it cheating: "code that technically compiles to the same machine code, but could not be reasonably passed as what the original developers wrote".
- **Voodoo Vince** (github.com/Gmooof2/Voodoo-Vince-Decomp) counts functions that "hold at least one trick kept to steer the compiler toward retail's output": 741 of its 4,276.

By the first two, kind 1 is what they mean, and only kind 1. By the third, which is wider, some of kind 2 would count too: a local variable that is there only because the bytes want it is a trick kept to steer, even if it reads well.

## 1. Tricks: 52
For each of them the plainest text and at least one other were compiled, and neither gives the bytes. Where a further form does, the note at the place says so.

| Sort | Lines | What it is |
|---|---|---|
| An empty `default:` | 14 | `default: ;` in front of a case, at 15 places. See below |
| Locals that nothing uses | 12 | A variable that is declared and never read. Ten of the twelve have a witness: the program's stack has room at that place and no instruction names it. The other two (`ev_water0_peep_draw`, `GameObjGetPos`) make the compiler read a field twice, as the program does; the prototype has a free line there. What the developers had in that room is not known |
| Brackets that mean nothing | 9 | Round a whole right side, a single call or a single term: `x = (a + b);`. The compiler numbers its expressions, and one number more turns the two sides of a sum somewhere behind. Functions: `FirePtcl_Draw`, `Generate_OnePtcl`, `EnemyClCheckJustWallOldType`, `EnemyParticleFlameMove`, `EnemyHyenaControlUpperLowerHalf`, `ev_building0_bd12_elv_exec`, `ev_last0_ls02_toge_exec`, `DrawLens`, `PlayerAnotherWorldNormalObj` |
| The compiler forced | 5 | `__forceinline` where this compiler would call the helper and the program has it in place (`MakeLightFogRate`, `framesAfter`, `slideOver`); `noinline` where it is the other way round (`TextureBecomeDummy`); `__inline` on a function that is never put in place (`pcGsColor`) |
| Small functions made for their effect | 6 | A function round one `memcpy`, one field or one store (`CopyBytes`, `menuTimer`, `lp_set_scale`), a macro with three ways out that all give the same (`XBOX_FILE_BUFFER`), a dot product added up backwards (`sgVector3DotZYX`), a number converted for nothing (`sfFrame30`). In the last and in `lp_set_scale` the program does the useless thing too; only our way to get it is odd |
| Values that nobody reads | 4 | `float r = 0.0f;` where `r` gets its value further down; `ret = 0;` where it is 0 already. In three of the four (`OneSaintMedallion0`, `miscItemIconTexSet_SaintMedallion`, `sgCameraMakeZoomProjectionMatrix`) a starting value for every local gives the same bytes, and some people always write one |
| A second way to the same memory | 1 | `SoundEngine::startTrack` stores one field through a pointer. Written like the lines around it, the compiler sees that the test behind it is never true, and leaves out a branch that the program has |
| Mixed ways | 1 | `EnemyMaphitMovesSetExtendedPolygon` writes three corners through a small function and the fourth plainly |

**The empty `default:`.** The compiler tells three texts apart: no `default:`, one that shares its label with the case (`default: case 0:`), and one with an empty statement of its own. At these 15 places only the third gives the bytes. So most likely something stood there that left no code, perhaps an error message that is switched off in the finished game. The prototype's line numbers fit: in five of the functions three or four lines without code lie between the `switch` and the first statement of the case, where two labels need two (`HitBloodDrop_CalcAll`, `Make_TowerWave_Packet`, `Make_RippleLiquidOnFloor_Packet`, `Make_SmokeAfterSpark_Packet`, `EnemyKillerControlAttack`). What stood there is not known.

**The weakest are the brackets, the values nobody reads and the mixed ways:** 14 lines where neither the program nor the prototype gives a reason, only the bytes.

**What these places do not touch:** what the function does. None of them changes a result; the bytes are the proof of that.

## 2. Ordinary wording: 117
Any of these could stand in a program that nobody ever compared with anything. They are listed because another wording that is just as ordinary was tried and gives other bytes. So the reader should know that the wording was chosen by the bytes, and not known from the developers.

| Sort | Lines | Example |
|---|---|---|
| A value in a local variable, or not | 28 | `chara = eil->chara;` in front of a call |
| Which test, which loop | 23 | `while` and not `for`; `> X - 1` and not `>= X`; `0.0f != x` and not `x != 0.0f` |
| A small function or a macro | 21 | |
| Brackets round a part of a sum or product | 11 | `(a * b) * c`: in C it is the same as `a * b * c`, and people do write it |
| The same line in both branches of a test | 9 | |
| Calculated in place, or a call | 9 | The program has both. So the tree has some functions twice, as `sgVectorCopy` and `sgVectorCopyInline`. How the developers' text told the two apart is not known |
| Order of lines | 7 | |
| Kind of a number, form of a formula | 6 | |
| A `{ }` block round some locals | 3 | |

**Close to the tricks** are four groups. Whoever sorts more strictly moves them over:
- **Five helpers are forced inline** (`vclipw`, `set_additional_map`, `pause_enter`, `MesStr`, `anime_over_time`), because a plain small function gives other bytes. They are not needed for the bytes: a macro with the same lines does as well.
- **Two tests ask for the value of an "and" or an "or":** `(a && b) == 0` in `cam3AFCheck`, `(a || b) != 0` in `rl_telephone_call_exec`. For both another ordinary text gives the same bytes; the notes name it.
- **Three functions have the number first in a test** (`GetDemoID`, `Player3ldkGetEyeRot`, `Player3ldkGetUIWork`). It is a known habit, against writing `=` for `==`. The bytes ask for it in three files, which speaks for a habit of somebody in the team.
- **`EilMakeCursedTexture` has nine variables more than the code needs to work.** The bytes need their number, not these: 27 to 29 have to stand in front of the clouds, and seven that nobody reads (`k1 = 0;` to `k7 = 0;`) do as well as our seven. Without any in their place 212 bytes differ. Two of the nine are in the prototype's list (`tex0`, `cbp`); the other seven are our choice, picked so that each has a use. Its macros `CLOUD_PIECE` and `CURSE_DRAW` are ours too. `CLOUD_PIECE` counts from a corner that is 0.0f: the zero and the macro's brackets are both needed, and the PC's program needs the sum as well. The prototype adds its corner to the spots; its clouds are one picture with fixed corners, not four pieces.

**Why this one is not counted as a trick:** each line of it is one that people write, and each has a use. But seven of its variables are there for the count only. Somebody who counts every form "kept to steer the compiler" counts it.

**Five functions still read like the PS2's vector code** they came from, with variables called `vf10` to `vf20` or one letter, each used for several things: `sgVu0QuatAdjustToNormal` (`sg_vu0_micro.c`), `sgPolygonCollideSphere` and `sgPolygonsCollideSphere` (`sg_polygon.c`), `ClipCorner` and `sgEMRenderViewClipAABB` (`sg_emrender_sub.c`). They match, their comments say what they do, and the PC version has them the same way. They are the places nearest to raw output.

## 3. Shown by the program: 33
These look odd, and the program's instructions show them. Examples: `SoftReset` asks for the options twice, because the program calls the function twice. In `sfPadRead` a store is overwritten by the next line, and the program has both stores. In `sgPolygonCollideSphere` two bare `{ }` blocks stand, because the stack has room for four vectors more and the function has nine: they share places. `UpdateLightVU` copies two vectors into a structure that nobody reads: the program makes the two copies.

## 4. Stand-ins: 18
The bytes are right, or there are none, and what the developers wrote is not known. Six of the eighteen stand for functions of which the program has only a trace: a number, a table, a variable. Those are not among the 7,853. Six others have a text that is surely or probably not the developers', in functions that match: `ktSetFogPower` (a formula where the PC version has a call), `ot_link_sub` (how the loop goes on), `EnemyTexEarthwormMove` (a memcpy where the prototype calls a function), `GameSubwaySceneInit` (one way out gives a result that nobody reads), `DemoEventInitRL060` and `make_static_packet` (empty). They read like ordinary code; whoever counts strictly adds them to kind 1. Four are two sets of names and two structures.

The last two are **the setters of Direct3D's states** (`D3DDevice_SetRenderState` in `xbox_d3d.h`, two macros in `xbox_d3d_sg.h`). They stand for Microsoft's header, which is not here. Known: Microsoft's setter had to take every state, and the numbers in ours are those of the program's own tables. Not known: its form. Ours finds the chip's command by a `switch`, the function by a chain of 30 tests one behind the other, and the bits by naming state after state. `xbox_d3d_sg.h` sets the texture states by macros, `xbox_d3d.h` by a function. Only the bytes of `DrawPartNoLight`, `DrawPartPhong` and `DrawPartBlinn` (`model3_vu1.c`) chose this mixture, and other complete forms give `DrawPartNoLight` too. So these three functions rest on it: with most other forms one or more of them no longer match.

## 5. Memory that nothing uses: 50 groups
The program has room between variables that no instruction names. To put the next variable at its place, the source has a placeholder there. Most are called `unused_` and a number.
- Together about 298,000 bytes, of which 215,040 are one array (`page_vertices`, `sf_message.c`) and 65,600 another (`tmp_mem` and `mem_head`, `sf_memory.c`). The names of these two are not proven either.
- Twelve of the groups hold values, which the judge compares.
- **18 helper functions** exist only to mention such a variable: `static void unused_player(void) { c_anim = 0; }`. Without a mention the compiler gives a variable no place. Nobody calls them, and they are not in the program.
- **Names and order.** Where a file's variables lie depends on their names, on whether they are `static`, and on whether they are written with `= 0`. The notes `ORDER:` mark where this decided something. Where a name is ours, it was sometimes chosen for its place: `rights_quad`, `page_vertices`, `stencil_culling`, the six in `save_main.c`. `tools/xbox/our-names.tsv` says so for each.

## 6. Assembly: 18 functions
No function is hidden in assembly or in bytes. 14 are a few instructions each and are put into their callers: sine, cosine, root, rounding, the larger and the smaller of two numbers. Four are functions of their own: `sgMathAngleRegulateF` (79 bytes), `sgMathAngleRegulateV` (159), `sgQcopy` (41), `SoundStreams::decodeFrame` (209). Most likely the original had assembly there too: the program has just these instructions, and where another form was tried, the note says how many functions or bytes come out differently. [native-port.md](native-port.md), "Assembly for x86", lists all 18 with what a port has to mind.

## How whole this is
- **The kinds are a judgement.** Each of the 215 notes `MATCH:` and the 46 `STAND-IN` was sorted by what it says, and another reader may move some lines between 1 and 2.
- **Places without a note can exist.** Four kinds were searched for by script, and all that was found has a note:
  - every pair of brackets that means nothing: some 450 pairs in `xbox/src`; with all of them taken away 20 functions differ;
  - every `__forceinline` outside the headers for Microsoft's library: eight are left, the five and three named above;
  - every empty `default:`: 15;
  - tests with the number first, or with `X - 1` as the limit: twelve need their form, and all are in part 2. In the others of the source either way gives the bytes.
- **Bare `{ }` blocks were not sorted.** The source has about 220. Nearly half of them change the bytes when they are dissolved and their locals move out, most of these without a note. A block round some locals is ordinary C, but the reader should know that many of them were chosen by where the compiler puts the variables.
- **Not searched by script:** locals and starting values that could go, small functions that could be macros. By one count 106 locals are never read. 88 of them stand under the same name in the prototype's debug data for the same file, so the developers had them too. Of the other 18, eight have a note here, six are constants that lie in the program's data, one more is needed (`sfSdSetAngle` works out a sine and drops it, as the program does), one is a call that the program makes (`xboxLanguageGet`), and two are arrays that the bytes do not ask for (their comments say so).
- **That every function matches says nothing about the wording.** Where several forms give the bytes, which one the developers had is not known. [open-functions.md](open-functions.md) names the functions whose form was hardest to find.
- **Eight functions also depend on the number of names in front of them** ("Ties", [open-functions.md](open-functions.md)). Today all eight match by their own text. That number of names is one of several that fit.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
