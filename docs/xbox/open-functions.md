# The Xbox source: all functions match, and what is not known about the text

**All 7,853 functions give the program's bytes,** each by its own text. `tools/xbox/open.txt`, the list of functions that are known to differ, is empty. Eight functions can come to need help when a shared header changes: see "Ties". Run the judge for today's state: `python3 -I tools/xbox/match.py`.

**What that does not say:** that each text is the developers'. Where several texts give the same bytes, the bytes do not tell which one they had. This page has the functions whose form was hardest to find: which form gives the bytes, what in the program or in the prototype speaks for it, and what stays unknown. [forms-for-the-bytes.md](forms-for-the-bytes.md) has every place that is worded for the bytes.

If a function differs after a change of yours, the tables here show which causes to look for first. `xbox/README.md`, "Seeing what differs", has the tools that are named here.

## Three whose text is partly our choice
| Function | What gives the bytes | What speaks for it | What stays unknown |
|---|---|---|---|
| DrawPartNoLight | not its own text but our header: the setter of Direct3D's states must know all the library's states, not only those that the game sets | `operands.py`: which factor of a product goes first hangs on how many expressions the compiler has numbered in front of it, those of inline functions too. And Microsoft's setter had to know every state | the header's form. Ours stands in for Microsoft's: it is one of several, and the bytes of three functions chose it: this one, DrawPartPhong and DrawPartBlinn |
| EilMakeCursedTexture | the four pieces of the clouds are drawn by a macro, and their places are counted from the picture's corner, which is 0 here. And the function has nine variables more than the code needs to work | the prototype adds its picture's corner to the x and y of the spots, and has it in the fixed corners of its clouds, which are one picture there. The PC's program draws the clouds by the same two macros, with its half pixels in u and v, and needs the sum with the corner too (949 bytes); the rest of its function differs, and it does not need the nine variables | which variables. The bytes need their number, not these: `tex0` and `cbp` are in the prototype's list, the other seven are our choice, and seven that nobody reads do as well |
| PackedFileGetInfo | the table is looked for with a flag (`index = ...; found = 1; break;`), and the answer stands behind the loop (`if (!found) return 0;`) | with the PC's way of rounding, the same text gives the PC program's 288 bytes with the PC's compiler (`tools/xbox/pcbytes.py`). The text without a flag gives the PC's bytes as well; only the Xbox asks for the flag. The developers have the same habit, with the same flag, in `sf_astar.c` (`PushOpenList`, in the prototype) | whether the start and the size are read in the loop or behind it |

**Two other forms of DrawPartNoLight** gave every byte while the header knew only the game's states: the reciprocals in front of a `while`, and both in an array. With the complete setter neither does. They only made good for the gap in the header.

## Forms that the bytes chose
| Kind | Functions |
|---|---|
| **`{ }` blocks.** Where a local lies in the frame shows how far its block reached (`xbox/README.md`, "Where a local lies in the stack frame") | LastPoolSurface_Calc, SmokeRisingPtcl_Calc, ObstPolygon_AddData, Chase_makeCamTgtPos_BehindPlayer_WhenJump, SetAnalogPadForwordVector; MakeData (a block of its own, though not for its place) |
| **The count of expressions in front** (the last two bits of a running number decide). One of many forms was chosen, and each says so in the source | FirePtcl_Draw, draw_one_ptcl, PlayerCandleEffectDraw, DrawLens, PlayerAnotherWorldNormalObj, RoomOutSideDemoMob, sgTERenderLightUpdateByPos, SmokeRisingPtcl_Calc (also a block) |
| **Which equal end of branches stays:** a test of two halves as two tests, a line in both branches | XmvPlayer::open, SoundStreams::applyVolume, RoomOutSideCarDraw_Siren, ev_forest0_fr09_025_exec (and an initialiser of three numbers) |
| **A local's value given at its declaration,** or a declaration where the value is | sgCameraMakeZoomProjectionMatrix (`r = 0.0f`, which nobody reads), ev_hospital0_eil_eye_exec (`wk` in front of `rand_base`), SoundEngine::setListener (`speed`) |
| **Read from the instructions** | GetRect: the second corner takes the size as it came in, as on the PC. CameraEngine_CalcCameraMatrix: the angle is kept in `Vec[3]`. SoundEngine::setListener: the speed is worked out without asking whether time has passed. SoundEngine::exec: the sum of the seconds stands at both places, not in a variable |

## Six whose structure came from another witness
Rewording alone does not lead to these: the text needs another structure, and the prototype's line numbers or the compiler's own steps show which. Five of the six texts are the same function in the PC's program, and with the PC's compiler each gives the PC's bytes too (`tools/xbox/pcbytes.py`); the sixth, pcFileRoomPartGetBuffers, does another thing there.

| Function | What gives the bytes | What speaks for it |
|---|---|---|
| PlayableSubtitleMessageForceSetByTime | the result goes into `ret`, both cases leave the loop with `break`, one `return ret` | the prototype's lines 375, 376 and 382, 383: the value and the jump stand on two lines |
| sfSoundDataLoadSetEndCheck | `default: return 1;` first, `break` at the ends, one `return 0` behind the `switch` | the prototype's lines 315 to 360. Compiler 7.0 gives the same bytes for this text and for another wording; 7.1 does not |
| GameObjGetPos | `if (!obj) return 0;`, the result of GameObjGetExistence in `ret`, and a local for the object's work in the inner block that nothing uses | the prototype's lines 708 to 721, with one free line (713) for the local; in the program `obj` stays in its register behind the first read, so it is read twice |
| ev_water0_peep_draw | the same: a local `wk` in the inner block that nothing uses | `stages.py`; the prototype's lines 842 and 845 with room between |
| sfAllocateList2Allocate | the address of a block's bits as an unsigned number, not as a pointer | `stages.py`: 7.1 moves the fixed part of a pointer sum in front of the loop. The PC tree's detour through `pwl` is not needed: this form gives the PC's bytes too |
| pcFileRoomPartGetBuffers | a small inline function for each of the three buffers, which gives the address of the buffer's pointer from three ways out | `registers.py`: a pointer to a field stays in a register only when it is set in more than one place |

## Five that the compiler's own steps explain
The reading copies of compiler 7.1 (`tools/xbox/compiler`: `order.py`, `weights.py`, `joins.py`) show what had to be there.

| Function | What gives the bytes | What shows it |
|---|---|---|
| SoundPack::setPosition | the time in a `float` of its own (`float ticks = (float)passed;`) | order.py: without it there is one instruction without bytes too few in front of the division |
| SoundPack::setVolume | both branches for six speakers fill in `bins`, and the first has its own `SetMixBinVolumes` and `return 0;` | registers in turn: the first branch has to have two temporaries more, whose instructions are gone because equal ends were joined |
| ev_building0_bd12_elv_exec | the door's new speed is stored in both halves of the test for its sign | joins.py: which copy stays hangs on what is left behind the join |
| ev_forest0_fr09_024_exec | `wk->speeching = 1` stands once, behind the three branches | the prototype's lines 578 to 592 have no third statement in the first two branches; weights.py: with three stores the number 1 gets a register |
| gsSetAlpha | the register is read as bytes through a pointer, and FIX is doubled in a variable of its own | the program has FIX twice, in al and in bl |

## What is known about 7.1's rules
- **Stack places are no tie and no limit of the kind of `docs/stand-ins.md`.** The rule was read from C2.DLL (`tools/xbox/compiler/frame.py`): size, count of mentions, and which locals are alive together. The order of declarations, names and the header's count of names have no part in it. In a frame of more than 128 bytes places with equal counts come out in an order that hangs on how many places there are, and that too is settled by the function's own text.
- **The order of the two sides of `+` and `*` is 7.0's rule,** and here the bytes do have a limit: they show only the last two bits (for a variable three) of a running number. So the function's own wording decides, but one form in four or more gives the right bytes, and the program cannot say which stood there. That is what `docs/stand-ins.md` calls a proven limit: the choice of form, not the match.
- **The names in front of the file** decide only the eight functions known as ties (below).
- **Two exchanged registers** are a question of a few points of priority: `xbox/README.md`, "Registers", and `tools/xbox/compiler/registers.py`. A search with a flag, for example, gives PackedFileGetInfo the nine points that a search without one lacks.
- **The compiler's settings** are `/O2 /arch:SSE` for the game. Tried on 13 files against it: `/G6`, `/GB`, `/GF`, `/Gy-` change nothing; `/G7`, `/Oy-`, `/Ob1`, `/Oa`, `/Ow`, `/Op`, `/GS`, `/O1`, `/Ox`, `/arch:SSE2` and no `/arch` make functions differ that match with it.

## Ties
Their bytes depend on the number of names in front of them in the file, the headers' included, not on their own text (`docs/open-functions.md` says what a tie is). Eight are known, in seven files, each file with a line `// TIE:`: sgEMRenderOtPacketBufferFix, sfOtPacketBufferFix, EventObjConstruct, EnemyTwinsControlEscape, EnemyScratchControlBackAttack, EnemyJinmenControlWild, EnemyJinmenControlApproach4 (the same file as Wild) and EnemyMushControlDead. **All eight match by their own text today, so all 7,853 do.**

That says little for the headers: their number of names is one of several counts that fit. What was measured:
- **Taking unused declarations out of a header can loosen a tie.** Two sets of declarations could each be taken out alone; with both gone EnemyMushControlDead came loose (9 bytes), and Approach4 and BackAttack needed made-up declarations.
- **The five functions of the enemies' files come right together only with some counts.** Measured with `tools/xbox/filler.py` (names in front, 0 to 63) on an earlier tree: only with 5, 6, 9 or 11 names more than that tree had.
- **The five numbers `OBJ_DMY_CAM_...` in `game_objs.h` stand as an enum for this reason,** instead of five `#define`s: an enumerator counts as a name, a `#define` does not. Whether the developers had an enum there is not known.
- **An included file counts as a name too,** even an empty one: one `#include` more in `gamemain.h` loosened EnemyJinmenControlWild. So `sys_storage_files.h` is included by the files that need it and not by `gamemain.h`.

If one comes loose, the judge tries made-up declarations by itself, counts the function as matching and names it in its last lines ("Today only with made-up declarations in front").

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
