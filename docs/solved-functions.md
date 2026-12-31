# Functions that resisted, and what settled them

For whoever meets the same trouble. The rules drawn from these cases stand in [docs/how-to-do-a-file.md](how-to-do-a-file.md), by subject; the forms of which nobody can say that the
developers wrote them so stand in [docs/stand-ins.md](stand-ins.md).

## One missing thing gave the whole function
| Function | What it was |
|---|---|
| EilCheckNearEnemy (eil_battle.c), sfMessageGetData (sf_message.c), sfSoundDataEntrySceneEnemy (sf_sound_data.c), GameObjSetCreate1 (game_objset.c) | `static`, as the prototype has it. A static function that keeps its parameters on the stack loads them at its very start. For the first, measurements seemed to show that the source must use a variable twice more: false. Check the scope first |
| EilBattleHitProcess (eil_battle.c) | two separate ifs with the same body, as the PS2 lines show; the PC compiler merges them |
| Camera3ldkAFCheckItemInSight (game_camera_3ldk.c) | the prototype's `tv[2] = 65000.0f;`, a store nobody reads: it changes the order of the products before it |
| EnemyClCheckTargetSpace (en_collision.c), sfMaphitSphereSlipOff2 and 3 (sf_maphit_sp.c), EnemyCheckCharaClipPos (en_common.c) | a plain pointer declared `__declspec(align(16))`. The sign: a 4-byte variable at a multiple of 16 with unused bytes ABOVE it. Unused bytes at the bottom of the frame are only padding |
| SeCallPosDistance (sf_sound.c) | the same with four float locals |
| sf2dQuadMakePkt (sf_2d.c), ktOBBIntersect (kt_intersect.c), SetAnalogPadForwordVector (game_camera_another.c) | parentheses around one float expression |
| GamebuildingSceneInit (game_building.c) | `sgVec4 pos = { x, y, z };` with the fourth value left out instead of `0.0f` |
| misc_LogoDraw (misc_logo.c), TitleDrawMain (misc_title.c) | every write to a field through a small inline function: a field named directly somewhere comes later in a sum |
| EilMakeCursedTexture (eil_sub.c), its last 89 bytes | the spots take their texture corner into the SAME `u0`, `v0` as the clouds: one expression, one temporary |
| MakeItemRing (misc_itembox.c) | RingBufAlloc reads `mng->free_head` at each use, as the prototype's lines show, instead of once into a local |

## Several things at once
- **EnemyHyenaControlUpperLowerHalf (en_hyena.c).** Parentheses in three lines, two of which have nothing to do with the difference: the compiler reorders
  stretches of at most 81 instructions, invisible ones counted, and ours ended two instructions later. Found by putting two more instructions in above and
  then looking for what adds two that leave no bytes.
- **ev_building0_bd12_elv_set_floor and ..._posinit (ev_building0_etc.c).** The corners of a polygon are reached through a small inline function that takes the
  corner's number (`sgPolygonCorner(pol, 3)->node[1]`, name ours). Stores the compiler cannot tell apart stay in the order written; with `p[3].x`
  and `p[2].x` written out it knows they are different and shuffles them. `volatile` on the pointer's target shows quickly whether this is the cause.
- **EnemyObjCommonHandle, EnemyCheckCharaClipPos (en_common.c).** Getters written `return (x);`; inline, the float is then copied with fld/fstp.
- **EnemyCalcIntersectionLineAndPerpendicular (en_math.c).** The PC follows the prototype's vector instructions step by step, the line worked out twice.
- **sgVu0QuatAdjustToNormal (sg_vu0_micro.c), ktVu0ApplyQuat and ktVu0QuatVectorRotTrans (kt_vu0.c).** The C is the vector unit's program written out, one group of
  statements for each instruction, a local for each register, the accumulator as a vector of its own, "times one" with a VARIABLE that holds 1, the
  unit's branches as `goto`. About 250 other orders had failed before the program was decoded: `python3 -I tools/ps2_vu.py 307 60`,
  `python3 -I tools/ps2_cop2.py ktVu0ApplyQuat`. One slip of the game itself: the unit adds the sign of src's w (instruction 316), the PC adds `c[0] + 1.0f`.
- **draw_one_ptcl (game_tex_fog.c).** Only stack places differed: the tests against the walls with the same body twice, as in the prototype, and two more
  variables for the place on the screen. Then a number was off in its last bit (`1.0f / (1.3f * 200.0f)`, not `/ METER(1.3f)`).
- **sfMaphitMovesCreateCylinder (sf_maphit_moves.c).** Two hidden copies, each useless alone: the angle brought into range in place, and the last corner's tag found
  through the number just written.
- **sfLightGetShadowLightId (sf_light.c).** Two of five tests inside its sorts are `if (active) { ... }`, not `if (!active) continue;`. The instructions are the same,
  but the jumps go to different labels, and where a value that lost its register is reloaded depends on those. All 32 combinations were built.
- **Four that matched with a stand-in and got the prototype's form once the compiler's rules were known** (the rules: [docs/how-to-do-a-file.md](how-to-do-a-file.md), "Tests, branches and
  returns" and "Registers"). In each the odd place was not where the difference showed:
  - miscMapExec (misc_map.c): four `goto`s in the inner switch, because the compiler kept another copy of a loop. The list of jumps at the outer switch's end stood the
    other way round. What turned it was an `if` whose end lies there and vanishes late: the last case has `if (goto_memo_flag) rtv = 2; else rtv = 3;` (prototype, 4100 to
    4104), where ours had `? :`. (Before, 255 differing bytes had hidden a wrong test, `goto_memo_flag` the wrong way round.)
  - PlayerUISet (player_another_ui.c): two `||` lines split in two, for two points of priority. The points came from the fourth line, with the options' pointer in
    a local: one variable more in the block where shoot_last is set.
  - Cynthia (cynthia.c): an `else` for a `return`. The prototype ends with a call of the small CynthiaSaveStatus, which is empty and so is easily left out.
  - Sb03ManequinConstruct (ev_subway0_etc.c): the same line written twice. EVENT_FLAG_ON is a macro with `do { } while (0)`.
- **Still with a stand-in, or odd but proven:** miscItemBoxDrawBox_BoxToMenu, cam3AFCheck, cam3AFLookAtItem, pad_read, GameSubwaySceneInit and others: [docs/stand-ins.md](stand-ins.md).
- **Changed by hand after Konami** (GamePlay, and thirteen others): [docs/hand-edits.md](hand-edits.md). When a constant or a jump resists for no reason, look there.

## AdjustMoveVector_EscapeFromObstacles (game_camera_another_engine.c): two entries more in a table
What differed was 16 of 1,866 bytes: in `L_DirDotVal` and `R_DirDotVal` the game adds the z product before the x product, ours x before z.
- **What looked right, and was false.** That about 71 more local variables were needed, so that a large switched-off block of code had stood there; and that `XZHitDist`
  was a parameter only the PC has. The prototype hands it over as well (adjustMoveVectorByBgObstacle loads it into f12 just before the call, f13 is MinMvLen) and does not
  read it either; its listing leaves out what is not read. So it says nothing about a change on the PC.
- **What decides.** z is `L_AngDir[2] * MvVec[2]`. MvVec is a pointer used often, so the compiler keeps the address `MvVec + 8`, and of its number only the remainder by 4
  enters the comparison ([docs/how-to-do-a-file.md](how-to-do-a-file.md#floats), "Floats"). Its number is its place in the table of distinct expressions: 41 in ours, remainder 1; z comes first only at
  remainder 3. Tested by leaving numbers unused inside the compiler: of 0 to 8, exactly 2 and 6 give the game's bytes. (The 71 variables worked by another way:
  they pushed the number of `L_AngDir[0]` over 255, where the 16 bits run over.)
- **What that says about the source.** `MvVec + 8` comes up for the first time in `sgVectorCopy(MvVec, sg_vector_zero)`, so the 35 lines down to there have two entries more
  than ours had (or 6, 10 ... more, or 2 less), and entries that leave no instruction. Some 150 wordings of these lines were built. A single change that adds two: the two
  sides of the angle difference in parentheses, as a macro gives them: `sgMathAngleRegulateF((a) - (b))`. With that macro at all five places of the file where an angle
  difference is taken, all 39 functions of the file have the game's bytes. A macro with parentheses around the whole as well, or around `a - b` as one, breaks ObstPolygon_AddData or adds a wrong
  number; an inline function in its place changes 99 lines.
- **What is not certain:** the macro and its name are ours. Any two of these in parentheses do it too: `pObst->InvadeDist` in one of its two tests, the difference as a whole, the
  function's result. [docs/stand-ins.md](stand-ins.md) has the row.

## Where the stack places of EilMakeCursedTexture's clouds come from
Worth keeping, because the prototype draws the clouds in another way. Proven by the bytes (each shorter form was built and differs): six float variables of the function filled
for each of the four pieces; the place going through x, y first (the game's `mov` copies of w1 and h1 are the rest of a chain of two copies);
px, py assigned before pw, ph (a leaf the compiler met later goes in front in a sum); the counter 0, 1 multiplied by 32 (with `x += 32` the loop's fixed values
are worked out later); u0, v0 used again for the spots. Not known: the names of the six, and whether functions or macros did it ([docs/stand-ins.md](stand-ins.md)).

## src/pc/resource_cache.cpp: functions made from templates
- match.py finds the 12 functions with a plain name; everything else (70 places of code, 27 tables and strings, among them exception tables, tables of virtual
  functions and the start-up list) is proven by `python3 -I tools/prove_templates.py src/pc/resource_cache.cpp --range 415f20 41783e`, which follows every
  call and address from those 12. The same tool covers src/pc/movie_graph.cpp. It was tested with wrong sources: it fails.
- The library part is Microsoft's, from `toolchain/msvc7.0/Include` (`<map>`, `<xtree>`, `<xstring>`, `<stdexcept>`), unchanged but for one thing:
  `std::_String_base::_Xlen` and `_Xran` are empty and known to the compiler in Konami's build (see the comment in the source).
- **How the compiler orders functions made from templates** (small tests; useful for any C++ file). At the end of the file it makes those that are needed, in
  rounds: first those the file's own functions use, then those these use; inside a round class by class, in the class's order of declaration. A
  function is written out at once if everything it calls is written already; otherwise it waits. When no round is left, the waiting ones and the
  file's own functions are written in sweeps, each in list order those whose callees were all written before the sweep began. So what the
  source calls first, and through how many small functions, decides the order. From that: `it++`, not `++it`, in ResourceList (with `++it` the map's
  `_Inc` comes before `_Dec`), and ResourceList's functions defined inside the class.
- **The order of the six lists in memory** follows from their names and from how many objects with constructors stand in front of each; the rule itself is
  not found. Of 720 plain sets of names one gives the game's order: fileTexMap, fileIbMap, fileVbMap, lastingTexMap, lastingIbMap, lastingVbMap. They are ours. Another
  such object, or another order of definition, needs new names.
- Which of its identical functions the linker keeps differs from the game in a few places and depends on the whole program: [docs/final-link.md](final-link.md#resource_cachecpp-the-piece-kept-and-the-piece-dropped), "resource_cache.cpp".

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
