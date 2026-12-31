# Places changed by hand in the finished program

**The count.** 28 places, 122 bytes, in 14 functions and one import name. A place is one unbroken run of changed bytes, one line of `tools/hand-edits.tsv`; the list
of screen sizes alone is 12 of them. Five of the places are jumps to new code that was written into spare bytes behind the game's code and between the libraries'
functions; that new code is not counted here. It stands in four more lines of the table (0x5816e1, 0x581f31, 0x5a9350, 0x5b6290; 75 bytes, and 30 behind the end of the
code section): with the original libraries the linker shows what was there, its own filler (`cc`), and behind the last code nothing (zeros). In 9 places Konami's bytes are certain, because what stands around them leaves no choice. In 19, in six
functions and the import name, they are **inferred**: the old bytes are lost and ours stand in the table.

**What that means for the proof.** The six functions with inferred bytes are compared, in those bytes, with what our own source gives: d3dListModes (2 of 280 bytes),
screenSizeApply (48 of 284), sgScreenWindowAspect (22 of 23), GamePlay (3 of 176), optionNScreenSizes (7 of 96), sfCameraInit (5 of 221). Everything else in them is
the game's. sgScreenWindowAspect is all but one byte ours, so it proves nothing: only its length and its callers speak for it. [docs/progress.md](progress.md) names the six
beside the total.

Somebody (GOG or a fixer; not known who) changed the program after Konami had built it. The jumps were found with `tools/hand_edits.py`, which sees
only jumps into unused space. The bytes changed in place were found by comparing: every function has been compared, and a change that no compiler would make shows as a
function that resists. A changed number, in the code or in the data, does not show: the source takes it over. So there may be more (two are suspected, see the end of this page).

| Where | Goes to | What it does |
|---|---|---|
| 0x41d600 sgScreenWindowAspect (whole function; only its last `ret` is Konami's) | 0x5a9350 | returns 0.78125, or 0.5825 for a wide display (byte at 0x1091af0 is 2 or more) |
| 0x55bdb1 in sfCameraInit (src/sh4/sys/geometry/sf_camera.c) | 0x5a9360 | zoom ratio 1.0, or 0.75 for a wide display; the original was probably `push 1.0f` |
| 0x402e6c in d3dReset, 0x402cd0 (src/pc/d3d_device.c) | 0x5816e1, spare bytes behind a library function | calls 0x55ffe0 (sfShadowInit, the original call) and then sfCameraInit, and goes back |
| 0x52e20a in Player3ldkGetUIWork, 0x52e0b0 (src/sh4/game/player/player_3ldk_ui.c) | 0x5b6290, the unused end of the code | the mouse's vertical movement is first multiplied by 1 or -1, chosen by the option `cam_reverse` (byte at 0x1091ae6), and then by 0x5c5bc8 (-1/24), as Konami's code did |
| 0x52234f in OptBrightnessHandle, 0x521f90 (src/sh4/game/misc/misc_opt_screen.c) | 0x581f31, spare bytes behind a library function | "Default" on the brightness screen: the brightness still gets 4, but the contrast that follows now gets 5 instead of 4, which is its real starting value |

**How they are checked.** `tools/hand-edits.tsv` lists every changed place with Konami's bytes and today's. tools/match.py puts Konami's back before it
compares, so such a function is proven like any other; it stands in the source as Konami wrote it, under `// PC-EDITED 0x...`, and match.py says how
many bytes were put back. Where the table says "inferred", the old bytes are lost and ours are the likely ones: there the match proves the rest of the
function, not those bytes. For sgScreenWindowAspect that is the whole function but its length.

## Changed in place

`tools/hand_edits.py` cannot see these; they were found because the functions resisted there and nowhere else. The functions stand in the source as
Konami wrote them.

| Where | What was changed |
|---|---|
| 0x41464b in checkSpec (src/pc/main.c) | `if (!dll)` jumps always (`jmp`, `nop`): the check of the PC never runs, cpu_class and video_memory stay 0 |
| 0x414bbe in WinMain (src/pc/main.c) | the jump of `if (safe_mode == 1)` is always taken: the crash message and "safe graphics" never appear |
| 0x4025e0, 0x4025ea, 0x4025f9 in d3dListModes (src/pc/d3d_device.c) | the largest screen widths are 3840, 3840 and 3904; probably 1024, 1280 and 1600 before (each differs in one byte only) |
| data of screenSizeApply, 0x4148e0 | the list of screen sizes goes up to 3840x2160. Konami's own are gone from the program; they stand (as texts) in the game's file `data/message_common_eu.org.bin`: 400x300, 640x480, 800x600, 1024x768, 1280x960, 1600x1200 |
| 0x524fd0, optionNScreenSizes (src/sh4/game/misc/misc_option.c) | the first 7 bytes are now `return 6`; Konami's code still follows, never reached |
| 0x40904b, SoundPack::setVolume (src/pc/sound/sound_pack.cpp) | a jump (`75 43`) was taken out (`90 90`): the volume is lowered to about a fifth always, not only when the output is set to 3D |
| 0x40b59c, SoundStreams::applyVolume (src/pc/sound/sound_stream.cpp) | the same (`75 41`) for music and voices |
| 0x4efa25, GamePlay (src/sh4/game/gamemain/game.c) | three `nop`s where `sete al` stood (`0f 94 c0`; inferred: the bytes around it, `xor eax,eax; cmp ecx,edi; ...; mov [pcFrameSkip],eax`, are those of `pcFrameSkip = !pcFrameSkip`). pcFrameSkip now always gets 0, so no frame of a demo is skipped, whatever pcFrameSkipEnable says |
| 0x547e54, PhenomUpdate (src/sh4/game/room/phenom_control.c) | `or eax, ecx` became `mov eax, ecx`: repairs the missing hauntings, see below |
| 0x5d3d48, the name of an imported library | `ole32.dll` became `dshow.dll` (same length): the program now gets those six functions from a file GOG adds, inferred from the functions, which are ole32's |

## As C

The sources above are Konami's. So that a program built from them does not have the old faults again, each change also stands in the C, under `#ifdef GOG_EDITS`. Only
`tools/link/own.py` sets it ([docs/changing-the-game.md](changing-the-game.md)); the proven build never does, and is the same byte for byte. **How it is known that the C does what the
changed program does:** `python3 -I tools/run-test/edits.py` runs both, function by function, and Konami's version beside them, which must answer otherwise.

| Places | Function | As C |
|---|---|---|
| 1 to 3 | d3dListModes, src/pc/d3d_device.c | the widest mode is 3840 (3904 with much memory, which cannot happen any more: place 7) |
| 4 | d3dReset, src/pc/d3d_device.c | calls sfCameraInit after sfShadowInit |
| 5 | SoundPack::setVolume, src/pc/sound/sound_pack.cpp | always `volumeLower(volume)` |
| 6 | SoundStreams::applyVolume, src/pc/sound/sound_stream.cpp | the same |
| 7 | checkSpec, src/pc/main.c | `return 1` right after CheckSpec.dll is loaded. So nothing calls soundOff and SoundEngine::turnOff any more, and the linker leaves them out |
| 8 to 19 | screenSizeApply, src/pc/main.c | the six sizes, width and height; the same bytes as today's program |
| 20 | WinMain, src/pc/main.c | the branch that asks about safe graphics is left out |
| 21 | sgScreenWindowAspect, src/sglib/camera/sg_screen.c | 0.5825 for the sizes 2 to 5, else 0.78125 |
| 22 | GamePlay, src/sh4/game/gamemain/game.c | `pcFrameSkip = 0` |
| 23 | OptBrightnessHandle, src/sh4/game/misc/misc_opt_screen.c | `CONTRAST_DEFAULT` is 5 |
| 24 | optionNScreenSizes, src/sh4/game/misc/misc_option.c | `return 6`; the same bytes as today's program |
| 25 | Player3ldkGetUIWork, src/sh4/game/player/player_3ldk_ui.c | times -1 if `cam_reverse` is set: the option Konami had for the stick |
| 26 | PhenomUpdate, src/sh4/game/room/phenom_control.c | `(rand() >> 1) % PHENOM_MAX` |
| 27 | sfCameraInit, src/sh4/sys/geometry/sf_camera.c | zoom 0.75 for the sizes 2 to 5, else 1 |
| 28 | the name ole32.dll in the table of imports | not C: which file a function of Windows comes from is not in the source but in the import library. own.py links with a copy of ole32.lib that says dshow.dll |

**One more thing is later than Konami, in the resources:** the manifest names Windows settings of 2016 (`dpiAwareness`, PerMonitor). It keeps Windows from enlarging the picture. It is taken from
your copy of the game with the other resources, so it is in every program built here.

## The missing hauntings

PhenomUpdate chooses the next haunting of the flat with a random number modulo 15. Konami's random number on the PC is made of one 15-bit value
twice, `(r << 17 | r) >> 1`, and modulo 15 that can only give 0, 1, 3, 4, 6, 7, 9, 10, 12 and 13 (checked for all 32,768 values). So the
superintendent at the front door (5), the dolls (8), the shoes (11) and the sink (14) could never start on the PC; number 2, the right window, never starts by
itself anyway. The changed instruction leaves only `r >> 1`, which gives all 15. GOG's notes for its version of March 2025 say that missing
hauntings were restored, so this edit is probably theirs or taken over by them; that is an inference.

Only suspected: the right stick is read from lRx/lRy (0x407251, 0x407b2d) where Konami may have had lZ/lRz.

**What follows from the skipped check of the PC (0x41464b), read in the code, not tried:**
- cpu_class stays 0: real-time shadows are off at the first start, no echo in rooms.
- Nothing calls soundOff any more. On a computer without a sound device (no speakers or headphones that Windows knows, some remote desktops) DirectSoundCreate8 fails, direct_sound and
  listener stay NULL while sound_on is 1, and the program calls through them: with 3D sound in the first frame (SoundEngine::setListener), with mono or stereo at the first sound. It should
  crash there. Konami's program asked CheckSoundDevice first and would have run without sound.

Also only suspected: the size of the picture at the start. d3d_width and d3d_height are 1024 and 768 in the data (0x5d524c, 0x5d5250), and settingsInit writes the same two again
(0x414173, 0x41417d), while screen_size starts as 1. In Konami's list size 1 is 640x480, in the changed list it is 1024x768. So the four numbers fit the changed list and not Konami's: either they were
changed too, or Konami's program started with 1024x768 while its menu said 640x480. Such a change leaves no trace in the code around it, and the game's ReadMe names no start size. Another copy of
the program of 2004 would settle it. In the sources the numbers stand as they are in the program.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
