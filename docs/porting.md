# Moving the game to another system

For a programmer who wants these sources to run somewhere else, for example on a 64-bit Mac or Linux. What the game is and where things stand:
[START-HERE.md](../START-HERE.md). Nobody here has made such a port. Three trials on the way to one, with the scripts that build them, are in the folder `port/`: [port/README.md](../port/README.md).

**Where the numbers come from.** `python3 -I tools/porting_places.py` counts and lists the places (`-v`: each with file and line). Its part `doors` reads the object files
of `python3 -I tools/match.py` and stays empty until that has run once. Sizes and casts are Apple's clang's answer:
it reads 633 of the 634 files for 32-bit Windows without an error, its warnings switched off, and then all of them again for 64-bit. The other one, `src/pc/resource_cache.cpp`, stops in
Microsoft's own header, line 1286 of `xstring`, where one word (`typename`) is missing; with that word it passes too. Numbers about the game's files are from a
scan of `data/` of the GOG version.

**What was tried on a 64-bit Mac** (Apple's chip): the four programs of `tools/tests/` were built with clang and passed, and 497 of the 634 source files passed the compiler
(`-fsyntax-only`). That took a copy with the assembly of `sh4.h` and `sg_math.h` written as C, the size checks taken out, a `windows.h` of eleven types with `CALLBACK`, `__cdecl` and `__stdcall` empty, `-fms-extensions`, and
function pointers of another type allowed; the tests also want stand-ins for names they do not use. What stops the other 137: 74 ask for headers of Windows and Direct3D that a Mac does not have; 55 hold
addresses as numbers; five use functions or constants of Windows itself (`save_data.cpp`, `timer.c`, `game_common.c`, `adx_file.c`, `sf_filepath.c`); three have inline assembly of their own (`libvu0.c`,
`sg_math_custom.c`, `sf_animecontrol.c`). Sentences marked *(not tried)* are knowledge about the systems, not a test.

**A second trial on the same kind of Mac went further, and it is here: [port/pc-on-mac](../port/README.md).** 622 of the 634 files are compiled and linked to a 64-bit program, and it runs; the other 12 are Windows' side in `src/pc`. A script makes
the changes in a copy of the source, 1,562 places in 130 files: among others the addresses in the tables of numbers, all memory kept in one window of 4 GB, and the assembly written as C. The headers of
Windows and Direct3D are stand-ins, and so is Direct3D itself. A new game was begun in each of the 353 scenes of the game's lists: 348 ran for 1,500 frames, as many as were asked for, and five stopped.
It is a trial and no port: there is no picture, no sound, no gamepad or keyboard, no film and no saving; the program skips the title and begins in the scene; and nobody compared its play with the original's.

**The same source as a 32-bit Windows program, compiled with clang of today: [port/modern-compiler](../port/README.md).** All 634 files, and no change in the source. What was tried with it stands there.

## 1. What depends on 32 bits

First a choice. **On a 32-bit system (Windows, Linux) this section falls away but for one row**, and one can begin with the drawing. The row is "Calculating with addresses":
`0xf0000000` as the end of all memory is right only while the game's memory lies below it, and the highest bit of an address as a mark only below `0x80000000`; whether a
32-bit system other than Windows puts it there was not tried. For 64 bits, one of two ways:
- The words stay 4 bytes, and where an address is kept in one stands a number: a place in the 64 MB of `sf_memorystack.c`, or in a table of functions and events.
- The words grow to 8 bytes (`sfWork`, `McdData`), and every list and copy below is rewritten.

| Kind | How often | Where, and what goes wrong |
|---|---|---|
| **The lists of the scenes** | 19 lists, about 26,000 entries, 5,400 of them addresses | `src/sh4/game/objs/scene_obj_data*.c`. Each entry is a variable of its own, and `game_objset.c` reads them as one row of 32-bit words. An entry with a pointer grows to 16 bytes; `set_sdata` also puts the address of an event through `.si`. **Not only a 64-bit matter:** see "The compiler" |
| **Addresses in tables of numbers** | 971 in 57 files | A 64-bit compiler refuses these files. 208 are functions in message programs, the others the addresses of such programs and of events: `EV_TEXT` and `EV_ITEM` (`game_event.h`), the first word of `_EventDriver.val`, `LockDoor` in `access_data/doorfunc/`. The tool's two lines for them give 208 and 761, so 969. The two that are missing, in a `LockDoor` inside a function of `doorfunc_mz.c`, it counts under "another address as a number": 70 in 16 files there, 68 in 15 on this page |
| **Message programs** | 761 in 13 files, most in `msg_ev_*.c` | Written as `unsigned int[]`, read as `McdData`, a union with a pointer (`message_ctrl_dt.c`). With 8 bytes every second word is skipped, and no compiler warns |
| **A number or a pointer in one word** | `sfWork` (`sys_apps.h`), `McdData` (`game_message.h`) | `sfWork` is the memory of every object (`sfObj.fwork`), and `idata` and `dmy` of what it was placed with. Rows of numbers are copied into it whole: eight `memcpy` in `game_objset.c`, one in `game_get_item.c` |
| **A color table's address as `u32`** ("cbp") | 16 casts in 12 files, and 69 calls of `sf2dGetCBP` in 35 | `sg_texarc.c`: `pcTexSetClut` makes a pointer of it again. Give both a pointer, and `sf2dBase.clut_data.cbp` too |
| **"Is this a pointer?"** | 57 in 13 files | `IS_NULL` (`enemy.h`), `EV_NO_POINTER` (`game_event.h`), `OH_NO_POINTER`, `NEXT_IS_STEP` ask by some bits of the address. In 64 bits a good address can fail. In `en_ghost_common.c` and `en_jinmen.c` a small number may stand in place of a function |
| **Calculating with addresses** | 68 casts in 15 files, 22 more that round up | The ones that count: the file reader and its lists of textures (`sf_fileread.c`, `resource_cache.cpp`; both also take `0xf0000000` as the end of all memory), `en_common.c` (`WL_USED`: the highest bit of an address means "in use"), `sf_message.c` (`EVEN`), `sf_obj.c`, `sf_memorystack.c` |
| **A number becomes a pointer** | 44 in 21 files | Most belong to the rows above. By themselves: `sound_pack.cpp` (DirectSound's memory in a `DWORD`), `message_load.c` (`packid` below 0) |
| **Distances of pointers in an `int`** | 16 in 12 files | Harmless as long as both ends lie in the game's 64 MB |
| **Size checks** | 38, of which 27 fail | `..._size_check` in the headers. They guard the match. Keep those of the next section, drop the others |

`long` is no trouble: it stands in four files, and nowhere does its size matter. Windows' own `DWORD`, `LONG` and `HRESULT` must be 32 bits.

## 2. Which structures must keep their size

426 of 1,291 structures get another size with 64-bit pointers. Only those that lie in a file or in a saved game matter; the lists `FILES` and `SAVED` in the tool hold the 83
we know. clang lays them out the same for 32-bit Windows, 32-bit Linux, 64-bit Mac and
64-bit Linux, apart from the ones named here, which change with 64 bits.

| Structure | Mark | 32 → 64 bits | What to know |
|---|---|---|---|
| `pcFileTexture` (`pc_preload.h`) | **in a file** | 0x70 → 0x78 | The word at 1c takes the address of Direct3D's texture once it is made. The files have 3,829, one behind the other for each color table. The word is 0 in all |
| `pcFileMesh` | **in a file** | 0x5c → 0x70 | Two such words, for index and vertex buffer; 11,283 in the files, as rows |
| `pcFileRoomPart` | **in a file** | 0x80 → 0x98 | Three; 10,332 in the files. (In iwa_teststage.bin and padata.bin 24 have another, older form) |
| `Model`, `Part`, `sgEMDrawBlock`, `sgSVMesh`, `sfMaphitData`, `sgAnmKeys`, `sfSqtHeader`, `LightData` ... | **in a file** | same | They hold offsets, no pointers |
| `SaveData` (`save_data.c`) | **saved** | 0x5a30 → 0x6430 | Because of the next two. `SaveFileData` (`pc_save.h`) has 0x5a30 as a number |
| `_EnforceItemWork` (`gamemain.h`), 32 times | **saved** | 0x80 → 0x90 | `hitdt.check_func`: nothing sets it here |
| `EnemyManageDataOne` (`enemy.h`), 64 times | **saved** | 0x50 → 0x70 | `work[4]` is `sfWork`; only numbers are put in |
| `PlayerFinishData` (`player.h`), 18 times | **saved** | 0x40, `obj` moves | The address of an object goes into the save file; the scene writes a new one before it is used |
| `sfObj`, `SceneObjWork`, `GameObjSetData`, `_EventDriver`, `sfCharacter`, `_PLAYER_WORK`, `EnemyObjCommonWork`, `EileenWork`, `sgTEModel`, `sgAnime` ... | memory only | grow | They may. `sfObj.fwork` has 256 words of `sfWork`, so its room grows with them |

So nothing in a file or a save needs an address: put a 32-bit number there. For the files the simplest is a number of the resource in place of the pointer;
`resource_cache.cpp` then keeps numbers too. It remembers **where** each pointer stands, because the file reader moves files in memory (`pcTextureMove`).

## 3. Direct3D 8

**61 different calls, 750 places: 226 in `src/pc`, 524 in 21 files of `src/sglib` and `src/sh4`.** (The 61: 55 methods, one of which, Release, stands for four kinds of object, `Direct3DCreate8` and two functions of D3DX.) So the seam is not `src/pc`,
but Direct3D's interface itself. What a layer beneath these calls has to do:

| Task | Calls (places) | What of it the game uses |
|---|---|---|
| **States** | SetRenderState 281, SetTextureStageState 206, GetRenderState 25, GetTextureStageState 5 | See below. The Get calls only keep and restore: a copy in memory will do |
| **Shaders** | SetVertexShaderConstant 34, SetVertexShader 21, SetPixelShader 9, SetPixelShaderConstant 8, Create and Delete 23 | 96 constants of four floats; numbers below |
| **Drawing** | DrawPrimitiveUP 14, DrawIndexedPrimitive 12, DrawPrimitive 2, DrawIndexedPrimitiveUP 1; SetTexture, SetStreamSource, SetIndices 5 | Triangle lists, strips and fans, line lists; 16-bit indices. `...UP` takes the points from memory |
| **Textures, buffers** | 21, and 12 times Release; most in `resource_cache.cpp` and `d3d_wrap.c` | The files bring DXT1 (2,268), DXT3 (1,384) and A8R8G8B8 (177), up to 7 levels. The game **reads vertex buffers back** (`model3_vu1.c`: animated textures, faces), so keep a copy in memory |
| **Targets** | Clear 11, SetRenderTarget 9, CopyRects 3 | Three textures as large as the screen (`screen_tex.c`), one for the shadows, squares of 4096 (the pause) and 256, one for Eileen's body and one for the worm's skin. **The screen is read back** by `pcScreenCapture` in 10 files, every frame at least once (`raster.c`: brightness). It is a copy from target to texture |
| **Frame** | BeginScene 2, EndScene 1, Present 4 | `main.c`, `raster.c`, `movie.cpp` |
| **Falls away or is replaced** | IDirect3D8 with 9 methods, Reset, TestCooperativeLevel, the mouse pointer (6), SetGammaRamp 1 | `d3d_device.c`. The gamma is the player's brightness setting (`misc_opt_screen.c`). Without lost devices `screenSaveWork` is needless |

D3DX: `D3DXMatrixTranspose` (10) and `D3DXLoadSurfaceFromResourceA` (1, the mouse pointer).

**The states are set everywhere.** With the macros resolved there are 873 places, 300 of them in `gs_state.c`, a third; then `model3_env.c`, `sf_shadow.c`, `d3d_device.c`,
`model3.c`, `raster.c`, `sf_2d.c`. 34 render states occur; ten of them only ever get one value. What is left:
- Blending: three operations, six factors (`gsSetAlpha`). Depth. Stencil. Culling. Flat or smooth color. Color write: all, without alpha, none.
- **Alpha test** (`gsSetTest` knows seven comparisons) and **fog**: newer interfaces have neither *(not tried)*, so both go into the pixel shader. The vertex shader gives the
  fog's strength (`oFog`), the state its color.
- Texture stages: 0 and 1, the others are always off. Operations: multiply, first, second, `MODULATECOLOR_ADDALPHA`, `MULTIPLYADD` (one highlight in `model3_vu1.c`) and off.
  `ADD` stands only in a case that is never reached.

**Shaders:** 210 vertex and 7 pixel shaders, all version 1.1, as tables in `src/pc/shaders/`, readable with `asm.h`. Vertex shaders use ten instructions (mov add mad mul rcp
rsq dp3 dp4 min max) and three short forms (m4x4 m4x3 m3x3), pixel shaders mov add sub mad mul lrp tex and def. The longest has 90 lines. Bones are found with `c[a0.x + n]`. A
pixel shader is chosen at 21 places: brightness, sharpness, Eileen's curse, and 17 times to fade something. **All else is texture stages**, for which you write a pixel shader
for each combination that occurs.

**Without a vertex shader** nine places in six files draw points that are given in pixels (`D3DFVF_XYZRHW`): `raster.c`, `sf_shadow.c`, `sf_filter_fade.c`,
`sf_filter_noise.c`, `sf_filter_sharp.c`, `en_tex_earthworm.c`. One small shader does for all.

**Four things that go wrong silently:**
- **Depth runs backwards.** 1 is near, 0 is far; the buffer is cleared to 0, and the test is `GREATEREQUAL` (`sgCameraMakeZoomProjectionMatrixD3D` in `sg_camera.c`,
  `gsSetTest`). Format D24S8. OpenGL needs its depth range set to 0..1 for it *(not tried)*.
- **Half a pixel.** In Direct3D 8 the middle of a pixel is at a whole number; from Direct3D 10 on, and in OpenGL, Metal and Vulkan, at .5 *(not tried)*. Only `raster.c`
  corrects for it (`SET_QUAD`); the filters, the shadows and everything through a vertex shader do not. Correct it in the layer, once.
- **The shadows count in the stencil buffer.** `sg_svrender_vd_vu1.c` builds the volumes on the processor and draws them twice, INCR and DECR on `ZFAIL`; both must wrap, not
  stop at the end. `sf_shadow.c` turns the count into a picture, which needs the screen's depth-stencil buffer together with another target. `erode_crack_3ldk.c` uses the
  stencil too.
- **Colors** are multiplied and mixed as they are stored, with no sRGB. `D3DCOLOR` has blue in the lowest byte.

## 4. The other doors

| Door | Where | What the rest of the game sees |
|---|---|---|
| **Sound** | `src/pc/sound/`: DirectSound 8. 60 voices with a buffer each, and the streams, which are packed like ADX, 4 bits a sample | `sound.cpp`: 25 names, used by 7 files. `sound_engine.cpp` can mostly stay (DirectSound's start and the listener are in it); `sound_pack.cpp` and `sound_stream.cpp` need ring buffers that play and tell how far they are, with volume, pan and, for "Dolby", a place |
| **Input** | `src/pc/input.cpp`: DirectInput 8. `drc.dll` reads `input.ini` for it (`KB_name=0x..`), the game writes the file itself | 42 names in 40 files; the menus ask for the mouse directly. The numbers of keys are DirectInput's (`key_codes`) |
| **Films** | `movie_graph.cpp`: DirectShow. The 14 files `movie/m_??.pac` are plain MPEG-1 with sound | `movie.cpp`: `moviePlay`, `movieSetVolume`. The decoder's thread writes into a texture's memory **after** it was unlocked; do not copy that |
| **Files** | `adx_file.c` (overlapped `ReadFile`), `sf_filepath.c`, `sound_pack.cpp` | Paths are `.\data\`, `.\demo\`, `.\sound\`, `.\movie\`: turn the slash. Upper and lower case agree with GOG's files. 60 of 729 names in `sf_filetable.c` belong to the PS2 and are not there |
| **Saving** | `save_file.cpp`: `save\sh4.sav` beside the program | `save_data.cpp`: 6 names that do something, used by 3 files. Each function has the whole file (694 KB) on the stack: some systems give a thread less |
| **Window, clock, registry** | `main.c` | 10 names in 18 files. The registry gives the language, the path of the films and the mark of a crash. The clock is QueryPerformanceCounter, 30 frames a second; motion is counted in frames |
| **Memory** | `sf_memorystack.c`, `game_common.c` | VirtualAlloc: cleared memory, 64 MB in one piece |
| **Threads** | `adx_file.c` | Only for Windows 95 and 98. The game itself has no other |

Outside `src/pc` only five files call Windows itself: `adx_file.c`, `sf_filepath.c`, `sf_memorystack.c`, `game_common.c`, `step.c` (one `PostMessageA`).

## 5. The compiler

- **The lists of the scenes are 26,000 static variables that nobody names,** and only their order in memory makes them a list. clang by itself leaves such
  variables out: of the 259,856 bytes in the twelve files `scene_obj_data*.c` 152 remain, without a warning. So `scene_obj_data.h` marks them `__attribute__((used))` for clang,
  and then Apple's clang gives, for 32-bit Windows, the same bytes in the same order as the compiler of 2002. Another compiler needs a mark of its own *(not tried)*, or macros that
  write an array: the two trials for a 64-bit Mac do that, with clang (`scene_lists` in `port/shared/port64.py`). Three more tables are read past their ends: `labelTable`, `forest_words`, `test_kinds` ([changing-the-game.md](changing-the-game.md), "What can break").
- **Inline assembly** in nine files. In the headers: `ftoi`, `sgSqrt`, `floatExp` (`sh4.h`), sine, cosine, tangent and arc tangent (`sg_math.h`); `ftoi` alone is used in 64
  files, the sine in 56. `libvu0.c` has each function in C beside it, and `sceVu0InitPointers` chooses; its head tells where the two differ. The others: `mem_copy.c`,
  `sg_utility.c` (copying), `sound_stream.cpp` (decoding; the formula stands above it), `sg_math_custom.c`, `sf_animecontrol.c`, `main.c` (cpuid).
- **Rounding.** `ftoi(x)` is x - 0.49 to the **nearest** number, so nearly the next lower one (204 uses); `RoundF` the nearest; a cast cuts off. A cast of a number below 0 to
  `unsigned` or of one too large is not defined in C, and ARM answers otherwise than x86 *(not tried, not counted)*.
- **Plain `char` that holds -1, and reads through a pointer of another type.** Microsoft's compiler takes plain `char` as signed, and the source uses it for small numbers
  that can be -1. clang takes it as unsigned for Linux and Android on ARM (signed for a Mac, Windows and x86 Linux, so the trials above could not meet it). Then -1
  reads as 255, and two loops never end: the one that deals out the hospital's rooms (`GameSceneLinkhs32DoorAssignedScene` in `game_scenelink.c`; `door_num` in
  `gamemain.h`) and the one that finds a free spot for a new drip of a ghost's stain (`outbreak_drip` in `en_ghoststain.c`; `drip_table_copy` in `en_ghost.h`). clang with
  `-funsigned-char` names 17 comparisons in 9 files that change their meaning: these two, and others in `en_anime.c` (`dir` in `enemy.h`), `eileen_event.c`,
  `misc_memo.c`, `misc_itemicon.c`, `ev_3ldk0_etc.c`, `ev_building0_etc.c` and `ev_water0_etc.c`; the Xbox source has the same 17. It sees only some comparisons with a
  constant, so build with signed `char` (`-fsigned-char`) and do not mend the 17 alone *(the build not tried)*. Some lines also read memory as another type than it was
  written as: a float as an `int` in `en_hil.c` (`*(int *)&pm->pos[n][3] == 0`), four letters as one number in `game_dataset.c`. clang and GCC, when they optimize, may
  assume that pointers of different types never name the same memory; `-fno-strict-aliasing` switches that off. All three trials in `port/` are built with it. They were not tried without it, and the places are not counted.
- **x87.** The game calculates on the old floating point unit and keeps intermediate results in its registers. By Microsoft's documentation Direct3D 8 sets that unit to single
  precision unless asked not to, and `d3dStart` does not ask (`D3DCREATE_FPU_PRESERVE`) *(not measured)*. So SSE or ARM come close, but the last digits differ, also in sine
  and cosine.
- **`rand()`** is Microsoft's: 15 bits, `s = s * 214013 + 2531011`, result `s >> 16 & 0x7fff`. `mt_rand` puts that number twice into 32 bits (`sg_math.h`); 74 files draw from
  it. Another `rand` changes the game, and one with 31 bits breaks `mt_rand`. Bring your own. Nobody seeds it.
- **Alignment:** `__declspec(align(16))` at 291 places. clang takes it with `-fms-extensions`. It matters for saved structures and for the SSE functions.
- **Exceptions of Windows** (`__try`): two in `main.c`, around cpuid and around reading the registry; both go with what they guard. `__forceinline`: 59. `#pragma optimize`:
  only for the match.
- **Values never set.** clang suspects 100 places, Microsoft's compiler 110; the known ones are in [changing-the-game.md](changing-the-game.md). They read what the function
  before left on the stack, so another compiler gives another answer. [faults.md](faults.md) lists what the game reads past its tables (search for "behind").
- **`GOG_EDITS`.** What was changed in the program after Konami (demos at 30 frames a second instead of 15, the wide sizes of the picture, hauntings that never came, the
  volumes) stands in the C under `#ifdef GOG_EDITS`, 17 times in 11 files. Define it for a port: without it the source gives the game of 2004, as far as that can be known,
  not the one GOG sells ([hand-edits.md](hand-edits.md#as-c), "As C").

## 6. What nobody needs to port

The game still prepares packets for the PS2's graphics chip, and nothing reads them.

| Files | What to do |
|---|---|
| `sglib/utility/dma/`, `sglib/utility/packet/`, `sglib/sort/OT/`, `sf_ot.c`, `sg_textureload.c`, `sg_statictexture.c` | The DMA calls are empty already, but for the setting up. Take out the rest together with what calls it (`en_packet.c`, `sf_2d.c`, `sg_texmanage.c`, `main.c`): the callers write to `sfOtPacketBufferGet` and read what `sgSpkOpenDGiftag` gives. **`sfOtSotWork` must not return 0:** `misc_frame.c` draws its frames only if it does not |
| `sg_emrender_vu0.c`, `sg_emrender_ot.c` | Leave out; they would crash if the game came there. See-through parts of rooms go through `sg_emrender_vu1.c` |
| `sg_texmanage.c` | Lays out video memory that does not exist. Only the size of the picture is used |
| `en_packet.c` | The packets of `EnemyDrawPre` and `EnemyDrawPost` are dead; the rest brings points to the screen |
| `raster.c`, `sf_frame.c`, `sf_shadow.c` | The frame buffers (`sfFrame`), except `frame_clear_color` |
| `ps2_sys.c`, `kt_libpad.c` (823 lines), `sd/sd_heap.c`, `sd_merge.c`, `sf_als_table`, `d3d_state_names.c`, `frame_time.c` | Empty, never reached, or without effect |
| `sf_overlay.c`, `sd/sd_load.c` | They load nothing, but the game **waits for their answers** (`game_overlay.c`, `sf_sound_data.c`): keep what they return |
| `sd/sd.c` | The queue of commands. **`sdVSync` is alive:** it runs the PC's sound once a frame |

**Looks dead and is not:** the register values `ALPHA_...`, `TEST_...`, `PRIM_...` (`gs_state.c` draws by them); the packet in `sg_emrender_vu1.c`, which reads it back; `pc_scratchpad2`, working memory of five files.

## 7. In which order

Each step can be tested before the next one begins.

| Step | Files | How you see that it is right |
|---|---|---|
| 1. The four tests as native programs | `include/sh4.h`, `include/sg_math.h`; `tools/tests/`; it includes `md5.cpp`, `player_battle_hit.c`, `save_data.c` | They return 0. Then new ones: matrices, quaternions, `sg_intersect.c` |
| 2. A reader for the game's files | `sf_filetable.c`, `sf_fileread.c`, `adx_file.c`, `sf_memorystack.c`; what a part is: `preloadKind` (`preload.c`); the formats: [file-formats.md](file-formats.md) | In `data/` of GOG's version: 681 archives; in them 819 parts with textures (781, and 38 paths that `preloadKind` takes for textures), 451 models, 380 rooms, 132 shadow models, 249 maps of walls, 263 with lights, 1,156 animations, and 897 that `preloadKind` does not know |
| 3. One texture | `sg_texarc.c`, `resource_cache.cpp`, `d3d_wrap.c` | A picture |
| 4. One flat picture | `sf_2d.c`, `gs_state.c`, `d3d_vshader.c` with `vs_2d.h`, `raster.c`; for example `misc_logo.c` | Place, color, half pixels |
| 5. One room | `sglib/renderer/EMrender/`, `sg_camera.c`, `sg_screen.c`, `sf_camera.c`, `vs_room.h` | Depth, fog, see-through parts |
| 6. One character | `sglib/renderer/TErender/`, `sglib/animation/`, `sf_chara.c`, `vs_skin0.h` to `vs_skin4.h`; then `SVrender/` and `sf_shadow.c` | It moves; then the shadow |
| 7. The menu | `common/step.c`, `misc_title.c`, `sf_message.c`, `input.cpp`, `sf_pad2.c`, `game_pad.c`, `save_file.cpp` | Texts, keys; a saved game of the PC version loads |
| 8. The flat | `main.c`, `game_3ldk.c`, `game_objset.c`, `scene_obj_data.h`, `event/3ldk0/`, `room/` | Here the lists and the addresses of section 1 must be right |
| 9. Sound | `src/pc/sound/`, `sys/sound/` | Until then the functions of `sound.cpp` can return 0, "stopped". Events and demos wait for the end of a voice (`StreamIsPlayEnd`); whether all go on then was not followed |
| 10. Films | `movie.cpp`, `movie_graph.cpp` | Until then `moviePlay` returns at once |

## 8. Is it still the same game?

**What can be compared:**
- **Single functions, old and new, with the same input.** `tools/run-test/edits.py` shows how: it loads the program of today under wibo without starting it and calls its
  functions one by one. Whole numbers must agree exactly, floats nearly.
- **Saved games.** The PC version's file must load, and a file written here must be read there. The sum (MD5) only shows that the file is whole. Another size of `SaveData` is
  refused (`saveFileReadGame`); fields that have moved inside it are noticed by nobody but the player.
- **The game's files:** the counts of step 2, and every offset inside its file.
- **The calls of Direct3D.** The same frame in both programs should give the same list of calls, states and constants. There is no recorder here yet, and the old program needs
  Windows (or Wine: it runs there, on a Mac about two starts in three). GOG's own `d3d8.dll` stands between the game and Windows (it holds the names of Direct3D 9): record
  in front of it, for behind it other calls come.
- **The same input played twice.** `rand()` starts the same each time, so the game is repeatable as long as every frame draws the same number of random numbers. How long a
  file takes to load can change that.

**What cannot be compared:** long stretches of play with other floating point, since small differences grow; what hangs on values never set; the picture pixel by pixel. And
what is a mistake of the original stays one: before you call something broken, look into [faults.md](faults.md).

## What was not looked into
What GOG's three DLLs do to picture, sound and input on the way; how fast anything is; other versions of the game's files; systems with the
bytes the other way round.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
