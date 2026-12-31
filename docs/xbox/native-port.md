# From this source to a program for today's computers

What stands between `xbox/src` and a native program: what a port has to replace, counted in the source, and what others have done on the same way. It is no plan. The order of work of a port stands in `docs/porting.md`, section 7, for the PC source; much there holds here too (the lists of the scenes, depth, half a pixel, stencil shadows). How the Xbox's sound is made is in [sound.md](sound.md), the files of songs, effects and films in [data-files.md](data-files.md).

**There is no finished port, but a trial:** a script makes a changed copy of this source and builds it as a 64-bit program for a Mac with Apple's chip. All 629 files compile. A new game was begun in each of the 353 scenes of the game's lists, and 348 ran for 1,500 frames; there is no sound, no film and no saved game, and pictures only of single frames, without fog and shadows. How to build it: [port/README.md](../../port/README.md).

The counts below were made in `xbox/src` and `xbox/include` with the commands shown.

## What a port has to replace

### In short
- **Direct3D is the largest part, and it is not in one place.** 33 source files name it: 10 in `xbox/src/pc`, 9 in `sglib/renderer`, and **14 elsewhere.**
- **Sound, films and gamepads are in one place:** `xbox/src/pc`.
- **18 short functions are x86 assembly.** Two headers hold 13 of them, and nearly every file includes one of the two. On Apple silicon none of them can stay.
- **The lists of the scenes come out nearly empty with another compiler, if nothing is done,** on every system and for 32 bits too: in `scene_obj_data_tunnel.c` clang by itself keeps 8 bytes of 1,196, without a warning. Each entry is a static variable that nobody names, and only their order in memory makes them a list. For clang `scene_obj_data.h` therefore marks each entry `__attribute__((used))`, as the PC's header does. The PC's lists come out whole that way (`docs/porting.md`, "The compiler"); a build of the Xbox's with this mark was not tried. The trial above makes arrays of the lists in its own copy of the source. Another compiler needs a mark of its own, or such arrays, in the port's own copy: in this tree the number and order of the variables are what gives the bytes.
- **With 64-bit pointers** 451 of 1,288 structures change their size, and 56 files are refused by the compiler. A program with 32-bit pointers avoids all of that.
- **The byte order is no trouble** on today's processors: they are little-endian, as the Xbox's.

### Who calls the console directly
| Library | Where | How much |
|---|---|---|
| Direct3D | `pc/`: `d3d_device.c`, `d3d_pshader.c`, `d3d_vshader.c`, `d3d_wrap.c`, `disc_error.c`, `gs_state.c`, `movie.cpp`, `movie_graph.cpp`, `screen_tex.c`, `wait_screen.c`. `sglib/renderer/`: 9 files | 57 functions of the library, called at 580 places of the program |
| **Direct3D, elsewhere** | **14 files:** `sglib/texture/EHtexture/sg_texarc.c`; `sh4/game/effect/erode_crack_3ldk.c`; `sh4/game/eileen/eil_sub.c`; `sh4/game/enemy/en_effect.c`; `sh4/game/enemy/texture/en_tex_earthworm.c`, `en_tex_made.c`; `sh4/game/event/home0/ev_home0_demo.c`; `sh4/game/misc/misc_memo.c`; `sh4/sys/apps/sf_message.c`; `sh4/sys/env/raster.c`; `sh4/sys/geometry/sf_shadow.c`; `sh4/sys/raster/sf_2d.c`, `sf_filter_grayscale8.c`; `sh4/sys/storage/sf_fileread.c` | in 261 lines, most of them in `sf_shadow.c` (79), `sf_2d.c` and `en_tex_earthworm.c` (54 each) |
| Microsoft's helpers for pictures (XGRPH) | `sg_emrender_vu1.c`, `specularmapping.c`; elsewhere `sf_message.c` | 4 functions, 6 places |
| D3DX (one matrix function, one that reads a picture) | `sglib/renderer`, `pc/disc_error.c` | 2 functions, 19 places |
| Sound (DSOUND) | `pc/sound/sound_engine.cpp`, `sound_pack.cpp`, `sound_stream.cpp`, `pc/movie_graph.cpp`. **None elsewhere** | 37 functions, 66 places |
| Films (XMV) | `pc/movie_graph.cpp`. **None elsewhere** | 6 functions, 6 places |
| Gamepads (XPP) | `pc/input.cpp`. **None elsewhere** | 8 functions, 10 places |
| **The system: files and memory, elsewhere** | **3 files:** `sh4/sys/sound/adx_file.c` (CreateFileA, ReadFile, GetFileSize, GetOverlappedResult, GetLastError, CloseHandle, XGetDiskSectorSizeA); `sh4/sys/storage/sf_fileread.c` (XGetDiskSectorSizeA); `sh4/sys/apps/sf_memorystack.c` (XPhysicalAlloc, XPhysicalFree) | |

So 25 files outside `pc` call the console: the 9 of `sglib/renderer`, and 16 others, which are the 14 and two more (`sf_fileread.c` stands in both lists). The C library (`rand`, `printf`, `sprintf`, `malloc` and the like) is called all over the game and is no trouble.

```
# Direct3D outside pc and sglib/renderer: 14 files, and the lines in each
grep -rnE '\b(IDirect3D\w+_\w+|D3D(Device|Resource|Surface|VertexBuffer|Texture|Palette|CubeTexture)_\w+|X?SET_(RS|TSS|VS_CONSTANT\w*)|D3D__\w+)\b' xbox/src --include='*.c' --include='*.cpp' | grep -v 'xbox/src/pc/\|sglib/renderer/' | cut -d: -f1 | sort | uniq -c
# the system outside pc: 3 files
grep -rlwE 'XPhysicalAlloc|XPhysicalFree|CreateFileA|ReadFile|CloseHandle|GetFileSize|GetOverlappedResult|XGetDiskSectorSizeA' xbox/src | grep -v xbox/src/pc/
# functions and places by library, read from the program
python3 -I tools/xbox/calls.py --top 0
```
The links in the compiled files give the same 14.

### More of Direct3D than its functions
- **Four words of the library's own memory** are read or written by the game: `D3D__RenderState`, `D3D__TextureState`, `D3D__DirtyFlags`, `D3D__IndexData` (`xbox/include/xbox_d3d.h`, `xbox_d3d_sg.h`). A layer must have them.
- **The shaders are machine code of the Xbox's chip:** 189 vertex shaders in `xbox/src/pc/shaders/vs_*.h`, written readably (`xvs.h` explains them), and two pixel shaders as tables of settings (`d3d_pshader.c`), whose meaning was not worked out. All must be translated. The PC source has 210 vertex and 7 pixel shaders for the same work, in Direct3D's own version 1.1.
  `grep -rhoE '\bXVS\([0-9]+\)' xbox/src/pc/shaders | wc -l`
- **The pictures in the files lie in the chip's own order,** not row by row, with 256 colours each ([data-files.md](data-files.md)).

### Assembly for x86: 18 functions
| Where | Functions | What they use |
|---|---|---|
| `xbox/include/sg_math.h` | 10: `sgMathSinF`, `sgMathCosF`, `sgMathAtan2F`, `sgMathTanF`, `sgMathDivSqrtF`, `itof`, `ftoi4`, `sgMathClampF`, `sgMathMaxF`, `sgMathMinF` | x87 and SSE |
| `xbox/include/sh4.h` | 3: `ftoi`; `sgSqrt`, the bare root inside `sgMathSqrtF`; and `floatExp`, which nothing uses | x87 |
| `xbox/src/sglib/math/sg_math_custom.c` | 2: the angle brought into one turn, for one and for four | SSE and MMX |
| `xbox/src/sglib/utility/misc/sg_utility.c` | 1: `sgQcopy`, copies bytes | `rep movsd` |
| `xbox/src/sh4/sys/geometry/sf_animecontrol.c` | 1: `RoundF` | SSE |
| `xbox/src/pc/sound/sound_stream.cpp` | 1: `SoundStreams::decodeFrame`, unpacks the songs | plain x86 |

`grep -rnE '__asm' xbox/src xbox/include` shows them. All are short and can be written in C. Three need care:
- **`ftoi`** takes 0.49 away and rounds to the nearest whole number. A plain cast gives other numbers.
- **`sgMathDivSqrtF`** uses the processor's quick reciprocal root, which is only right to about 12 bits. Another processor gives slightly other results, so a comparison with the original will not be equal to the last digit.
- **The x87 calculates with 53 bits here** ([behaviour-tests.md](behaviour-tests.md)), other processors with 24 for a `float`.

### What ties the source to 32 bits
Counted with the tool for the PC source, on a copy of the Xbox tree. Apple's clang reads each file for 32-bit and for 64-bit Windows, and the tool lists what it says only the second time:
```
mkdir -p work/xbox/port/tools && cp -R xbox/src xbox/include work/xbox/port/ && cp tools/porting_places.py work/xbox/port/tools/ && ln -s ../../../toolchain work/xbox/port/toolchain
python3 -I work/xbox/port/tools/porting_places.py pointers sizes compiler          # -v: each place with file and line
```

| Kind | How often |
|---|---|
| **Addresses in tables of numbers** (message programs, events, the texts of doors) | 208 functions in 12 files, 762 other addresses in 46 files. 56 files are refused by a 64-bit compiler because of them |
| Structures that change their size | 451 of 1,288 |
| Unions of a number and a pointer | `sfWork`, `McdData`, `sgQsortEasyData` |
| An address made into a number | 70 places in 19 files; 16 more in 12 files for colour tables ("cbp"); 22 in 12 files that round an address up |
| A number made into a pointer | 43 places in 22 files |
| "Is this a pointer at all?", asked by its bits or size | 57 places in 13 files |
| The distance of two pointers kept in an `int` | 15 places in 11 files |

Two of the 762, a `LockDoor` inside a function of `doorfunc_mz.c`, the tool lists under "another address as a number": it prints 760, and 72 places in 20 files where the table has 70 in 19. The tool was made for the PC source. It says NOT COMPLETE and names eleven structures that it does not find here. Nine belong to the PC's own files (`pcFileTexture`, `pcFileMesh`, `pcFileTexArc`, `pcFileTexBlock`, `pcFileMeshTable`, `pcFilePart`, `pcFileDrawBlock`, `pcFileDrawList`, `pcFileRoomModel`), which the Xbox version does not have, because its files are laid out differently; `PackHeader` and `SaveFileData` are the PC's too. The Xbox's own file structures were not checked this way: the next paragraph has what is known of them. And clang refuses some places of this tree for 32 bits too: ten lines of `save_file.cpp`, at its wide-character texts and functions (Apple's clang 21; it says nothing at `itof` in `sg_math.h`). So the numbers are right to a few places, not to the last one.

**Addresses inside the data files.** The PC's files have room for some too; the Xbox does it its own way. The heads of textures, colour tables, vertex and index buffers lie in the files themselves: three words each (`XD3DResource` in `xbox_d3d_sg.h`), room for the library. The game writes the address of the contents into the second word, 32 bits, at 12 places in 3 files: `sg_texarc.c`, `model3_vu1.c`, `sg_emrender_vu1.c`. For what the graphics chip reads it takes the highest bit off (`& 0x7fffffff`), which is right only for the Xbox's own memory.
`grep -rnE 'contents *(\+|&)?=' xbox/src`

**Saved games** hold three kinds of structure that change with 64 bits (`EnemyManageDataOne`, `_EnforceItemWork`, `PlayerFinishData`), and `SaveData` with them. Give those fields a fixed size.

### Little-endian
- The data files hold their numbers with the lowest byte first, and the game uses them as they lie. Nothing in the source turns bytes round: `grep -rniE 'bswap|byteswap|ntohl|htonl' xbox/src xbox/include` finds nothing.
- Some code reads single bytes out of a larger number, for example `gsSetAlpha`. These places were not counted.
- It matters only for a big-endian machine. Apple silicon and PCs are little-endian.

### Not known
- Whether the trial's program (above) plays as the original does. Nobody compared the two.
- How much else of the order of things rests on Microsoft's old compiler and linker, beside the lists of the scenes ("In short"). For the PC tree `docs/porting.md`, "The compiler", names three more tables; here it was not looked at. In the trial's program every function and variable stands somewhere else than in the game, and it runs as far as said above.

## What others have done
From the projects' own pages; what they say of themselves is their account. Nothing of theirs was built or run here.

**Three decompiled Xbox games run as native programs.** Two of them went the same way: the decompiled source stays as it is, or nearly, and native code stands in for every library function that the game calls.
- **Halo 2** (github.com/kirklandsig/halo2-decompiled, GPL 3 or later) is the nearest relative: the same compiler (`cl` 13.10.3077) and the same kit version (5849) as here. "The game and Havok call about 432 SDK functions directly"; its graphics layer answers 89 names. The port is a 32-bit program, built by clang with Microsoft's object layout. The game there also writes to the graphics chip past the library, and the port reads those words. Its own caveat: "Never compared with a console."
- **Halo: Combat Evolved** (github.com/OpenCommunityEdition/OpenCE, AGPL 3 or later) "adds a platform layer that implements the Xbox APIs the game calls": Direct3D 8 on OpenGL 4.5, DirectSound and the gamepads on SDL3. For Android and the web the game is a guest with 32-bit pointers in a 64-bit program. A fork (github.com/OpenH1/goath1) draws with Metal on a Mac.
- The third, **Futurama** (github.com/hiburn8/Futurama-The-Game-The-Recomp), is built from decompiled source as a 64-bit program, on Direct3D 11.

**The library's own memory.** The first comment of OpenCE's `port/linux/src/d3d8_gl.c` says: "The game drives the device through the XDK's inline functions, which keep the "simple" render states in D3D__RenderState and call into this file for everything else." So a layer must hold that memory where the game expects it, here too. This is also the source for the name `D3D__RenderState` in `xbox/include/xbox_d3d.h`.

**Other layers that take the Xbox's Direct3D:**
- xboxrecomp (github.com/sp00nznet/xboxrecomp): Direct3D 8 calls of translated games on Direct3D 11, or OpenGL 3.3 on Linux and macOS. MIT, with parts under the LGPL.
- Cxbx-Reloaded (github.com/Cxbx-Reloaded/Cxbx-Reloaded): an emulator that answers the library's functions, on Direct3D 9. GPL 2.
- xemu (github.com/xemu-project/xemu): emulates the graphics chip itself, below Direct3D.

Whoever takes code from one of them has to follow its licence.

**What makes this game easier:** the PC version of the same game has a Direct3D 8 layer of its own (`src/pc`), and most of the game's code is the same in both. **What makes a Mac harder:** 32 bits, Metal, and the assembly in the source; a 32-bit x86 program does not run on Apple's chips as it is.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
