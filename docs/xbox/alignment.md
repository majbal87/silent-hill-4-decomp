# 16-byte alignment in the Xbox program

The PC source asks for 16-byte alignment (`__declspec(align(16))`) in 10 lines of `include/` and 281 lines of `src/`. The Xbox source began as a copy of it with all of them taken out. This page says which of them the Xbox program really has, and how that is known. The result is in `xbox/`; today's aligned places: `grep -rnE 'align\(16\)' xbox/src xbox/include`.

**The counts on this page were measured on that copy,** in which 4,494 functions matched and 7,300 had a known place. They show how much each choice wins or loses. All 7,853 functions match now (`xbox/README.md`).

## The answer
**The Xbox program aligns almost nothing. The two vector types are plain float arrays there.** What it does align:

| What | In the tree | How sure |
|---|---|---|
| `sgBone`, the whole structure (0x70 bytes) | `include/sg_bone.h` | sure |
| `sfCldPart` (0xc0 bytes) | `include/sf_collision.h` | sure |
| `sfCldObject`, and it is 0x40 bytes, not the PC's 0x50: it has no gap at 0x1c | `include/sf_collision.h` | sure |
| `EnClPlayerPart` (0x60 bytes) | `src/sh4/game/enemy/en_collision.c` | one function shows the PC's size; aligned or padded otherwise cannot be told apart |
| the first list of each scene file (`LIST_FIRST`) | `include/scene_obj_data.h` | nearly sure: 11 of 11 |
| the local `t` of `ktVu0ApplyMatrixXYZ1` and `XYZ0` | `src/sglib/renderer/TErender/kt_vu0.c` | sure |
| the local `r` of `sceVu0RotMatrixX`, `Y`, `Z` | `src/pc/libvu0.c` | sure |
| the camera's matrix, `sgMat4 m` of the macro `CAMERA_START`, in three sound functions | `src/pc/sound/sound_engine.cpp` | sure |
| the tables of doors of eight scene files, the four rails of the wheelchairs | `scene_door_*.c`, `rail_data.c` | they match so |
| the memory of all objects, `sf_obj_work` | `include/sys_apps.h`, `src/sh4/sys/apps/sf_obj.c` | the bytes cannot tell; the game needs it. The characters lie in it, and `sfCharacterDraw` draws none that does not begin on a 16-byte line ([first-run.md](first-run.md), "The moved program") |

`python3 -I tools/xbox/apply_alignment.py` puts the first seven into a tree that lacks them.

**Not aligned on the Xbox:**
- `sgVec4` and `sgMat4` (`include/sg_math.h`). Sure.
- Every one of the 168 aligned locals of the PC's `src/`. Sure for every function that exists in the Xbox program.
- Every structure with vector fields other than `sgBone`: 90 of 188 are proven not aligned, 98 show no effect either way.
- `sfPathPoint` (`include/sys_apps.h`). Sure.

**The counts** (functions that match, of 7,300):

| Tree | Match | Bytes | Addresses that clash |
|---|---|---|---|
| nothing aligned | 4,494 | 418,972 | 144 |
| with the first seven rows of the answer | 5,005 | 481,021 | 27 |

The answer wins 511 functions and loses none.

## How it is known
### 1. Stack frames: the Xbox program aligns 13 of them, the PC 1,367
A function with an aligned local begins `push ebp; mov ebp, esp; and esp, -10h`. Counted in the game's code of both programs:

| | Xbox | PC |
|---|---|---|
| `and esp, -10h` after `push ebp; mov ebp, esp` | 13 | 1,367 |
| `and esp, -8` | 3 | 28 |

So nearly no local is aligned. All 13 are known:

| Xbox address | Function | The aligned local |
|---|---|---|
| 0x11a50 | `sceVu0ApplyMatrix` (libvu0.c) | its temporary vector |
| 0x12000, 0x120b0, 0x12160 | `sceVu0RotMatrixZ`, `X`, `Y` | `sgMat4 r` |
| 0x2c8a0, 0x2c990 | `ktVu0ApplyMatrixXYZ1`, `XYZ0` | `sgVec4 t` |
| 0x462c0, 0x46530, 0x466c0 | `EilCheckNearEnemy`, `EilBattleNearFrontCheck`, `EilBattleStraightFrontCheck` | `sfCldObject cld_obj`, through the type |
| 0x14b5e0 | `RoomOutSideCarDraw_Siren` | `sgBone base_bone`, through the type |
| 0x1d5d0, 0x1daf0, 0x1e8d0 | `SoundEngine::setEffectVolume`, `setEffectVolumeCtl`, `playEffect` | `sgMat4 m` of the macro `CAMERA_START` |

- **The two library groups.** With the local aligned, `ktVu0ApplyMatrixXYZ1` goes from 189 differing bytes to 9, and those 9 are one call that is another matter (a call through a pointer on the PC, a direct call on the Xbox). `sceVu0RotMatrix` matches only when the three `RotMatrix` functions have the aligned local.
- **The PC's own aligned locals,** 168 in `src/`: 142 of them stand in functions whose place in the Xbox program was known at the count, and none of these functions aligns its frame. Since all 13 aligned frames of the whole program are accounted for, the other 26 cannot be aligned either, wherever their functions are.

### 2. Variables: plain vectors do not stand on 16-byte lines
The judge learns the Xbox address of a variable from matching code that points at it. Of the PC source's plain `sgVec4` variables with a known address, 23 do not stand on a multiple of 16 and 7 do. A quarter by chance would be 7.5. Examples: `sg_matrix_unit` at 0x2a2f08, `sg_vector_unit_x` at 0x2a2f6c, `sg_vector_zero` at 0xb160c8. An aligned type could never stand off the line, so the two types are not aligned.

### 3. Trials: put alignment back, and count
`tools/xbox/align_trial.py` builds a copy of the tree with chosen places put back and judges it. Against the copy with nothing aligned (4,494):

| Put back | Match | Wins | Loses |
|---|---|---|---|
| everything, as the PC has it | 3,953 | 190 | 731 |
| the 10 lines of `include/` | 3,976 | 198 | 716 |
| the 281 lines of `src/` | 4,479 | 3 | 18 |
| `sgVec4` alone | 4,020 | 219 | 693 |
| `sgMat4` alone | 4,350 | 1 | 145 |
| vectors aligned only as fields of structures, all 189 structures | 4,200 | 249 | 543 |
| the same, only the structures of the library sglib (24) | 4,815 | 374 | 53 |
| the same, only the game's structures | 4,041 | 7 | 460 |

- The wins of the aligned types are structure layouts. The losses are stack frames and other structure layouts. So the layouts have to be sorted out structure by structure.
- **Of the library's 24 structures, each left out in turn** (on the 261 files where alignment changes anything): leaving out `sgBone` loses 374 functions. Leaving out `sgLight` wins 48, `Light` 5, `sgIKHandle` 3, `sgEMPointLight` 2, `sgCamera` 1; so these are not aligned. The other 18 change nothing.
- **Each of the other 188 structures alone, on top of the result:** none wins a single function. 90 lose (the largest: `EileenWork` 79, `sgLight` 64, `DemoCamera` 51, `DemoWork` 40, `_GAME_WORK` 35). 98 change nothing.

### 4. Sizes that the Xbox code states itself
Six files of the Xbox program (`sys/geometry/collision`) are built without optimisation, so their code is plain to read:
- `sfCldObjectConstruct` (0x15c540) clears 0x40 bytes: `push 0x40`. The PC's structure is 0x50.
- `sfCldPartConstruct` (0x15cd60) clears 0xc0 bytes. The fields end at 0xb4, so the structure is rounded up to a multiple of 16.
- `sfCldObjectSetNParts` (0x15c560) and `sfCldRemoveObject` (0x15c9e0) read `stay_node` at 0x1c, `parts` at 0x20, `n_parts` at 0x38. On the PC they are at 0x20, 0x24, 0x3c. So the PC's field `pad1c` is not there.

### 5. The player's structure as the cross-check
`tools/xbox/align_fields.py` compares, instruction by instruction, our offsets into a global structure with the Xbox program's. For `playerw` (`_PLAYER_WORK`), over four files:
- With only `sgBone` aligned: the fields up to the first `sfCldObject` agree. The object itself stands at 0x1c0 on the Xbox, a 16-byte line; ours at 0x1bc. The fields between the two objects agree again, so the Xbox's object is as long as ours without the 4 bytes of the gap: 0x40. The fields behind the second object are 4 bytes off.
- With `sfCldObject` aligned and 0x40 bytes long: all 42 different references agree.
- The pointer behind the player's `sfCharacter` stands at 0x1b0 on the Xbox. The field before the character ends at 0xb4, so the character begins at 0xc0 and is 0xf0 long. That needs `sgBone` to be aligned, not only padded to 0x70: padded alone would give 0x1a4.

## Place by place
### The 10 lines of the PC's `include/`
| What | On the Xbox | Evidence |
|---|---|---|
| `sgVec4` (`sg_math.h`) | not aligned | sections 1, 2, 3 |
| `sgMat4` (`sg_math.h`) | not aligned | the same; 18 functions with a local `sgMat4` match without an aligned frame |
| `sfCldPart` (`sf_collision.h`) | aligned | 0xc0 bytes in `sfCldPartConstruct` |
| `sfCldObject` (`sf_collision.h`) | aligned, 0x40 bytes | sections 4 and 5; three aligned frames; wins 81 functions, loses none |
| `LIST_FIRST` (`scene_obj_data.h`) | aligned | the first list of 11 scene files stands on a 16-byte line in all 11. The second lists of four of these files do not, so by chance this is one in four for each file |
| `sfPathPoint` (`sys_apps.h`) | not aligned | loses 10 functions (`en_search.c` 8, `eil_path.c` 2), wins none |
| field `chara` of `PhenomObj` (`game_room.h`) | not needed | alone it wins 2 functions; with `sgBone` aligned the same two match without it, and it changes nothing more |
| union `Q` (`sg_renderer.h`) | cannot be told | changes no function. A function with a local `Q`, or a structure that holds one behind an odd offset, would decide it |
| `sf_obj_work` (`sys_apps.h`) | cannot be told; aligned in the tree | stands at 0xdc9140, on a line; one variable is one chance in four. The tree asks for the line because `sfCharacterDraw` needs it |
| `pc_scratchpad2` (`ps2_sys.h`) | cannot be told | stands at 0xfb52c0, on a line; the same |

### The 281 lines of the PC's `src/`
| Kind | Lines | On the Xbox |
|---|---|---|
| locals of functions | 168 | not aligned (section 1) |
| types | 6 | `EnClPlayerPart` in `en_collision.c`: the PC's size, wins `EnemyCollisionWorkInit`. `sgPlaneA` and `sgSphereA` there: not aligned, each loses 1. The other three (`en_collision.c`, `game_demo.c`, `3d.c`): no effect |
| fields of structures | 26 | not aligned where it shows: in `game_demo.c` (loses 49), `ev_home0_etc.c` (7), `ev_water0_okimono.c` (3), `eil_path.c` (2), `en_collision.c` (1), `player_battle_hit.c` (1). The other 20 change nothing, among them the 12 of `save_data.c` |
| variables of files, and statics in functions | 81 | most prove nothing. Proven not aligned, because they stand off the line: 4 of the 5 of `ladder.c`, `damage_size` (`en_kabe_boss.c`), `sd_pos` (`ev_3ldk0_etc.c`), `vu0_gs_env` (`sg_emrender_vu0.c`), `GroupW` (`erode_crack_3ldk.c`) |

**Variables that stand on a line** prove little. The tables of `en_cell.c` (9) and `en_hil.c` (8) follow each other without a gap and are multiples of 16 long, so each file is one observation, not many; those of `game_anotherworld.c` (10) and `rail_data.c` (3) are multiples of 16 long too. One observation is one chance in four.

## Not known
1. **The 98 structures and 20 fields without effect.** Either their vectors stand on multiples of 16 anyway, or nothing in the program reads behind them. They are not aligned here.
2. **`sgBone`: aligned as a whole, or by its fields?** The code is the same either way. The source writes it as a whole.
3. **Why.** A guess, not checked: the developers aligned where the PS2 code needed it (Sony's and Konami's vector libraries, the bones, the collision parts) and left the game's own vectors plain. On the PC every vector is aligned.
4. **`AllocateCodedSaveData` asks for 0x5a30 bytes on the Xbox, the PC's size,** and our structure has 0x53d4 (`save_data.c` says what is known). Likely the Xbox passes a fixed number.

**When two functions disagree on where a variable is,** the judge calls the one that it reads later different, whichever is wrong. So count clashes, not only matches, when you try a structure's layout.

## The tools
All run from the project's folder with `python3 -I`; each says more in its first lines. The first four work on a tree without the alignment, in `work/xbox/align-base`, as `tools/xbox/make_tree.py` wrote it from the PC source. That tree is not in this repository, so the counts cannot be repeated from it alone; the tools show how they were made.
- `tools/xbox/align_trial.py`: `places` lists the 291 lines; `structs` the 189 structures; `run <name> <selectors>` builds and judges a copy; `cmp <name> [<other>]` says what it wins and loses by file. `ALIGN_FILES=<list>` judges some files only.
- `tools/xbox/align_places.py`: every line with its kind, and the frame or address the Xbox program shows.
- `tools/xbox/align_each.py`: every structure alone, on the files that use it.
- `tools/xbox/align_fields.py`: our offsets into a global structure against the Xbox program's.
- `tools/xbox/apply_alignment.py [--tree <tree>] [--dry]`: puts the result into a tree. Run twice it changes nothing.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
