# Behaviour tests: the original function and ours on the same inputs

For a function that does not match byte for byte the judge (`tools/xbox/match.py`) proves nothing. These tests run both and compare what comes out.
- **The original:** the function's bytes in `original/xbox-us/default.xbe`, at its own address.
- **Ours:** the function from `xbox/src`, built with the project's compiler and settings (7.1, `/O2 /arch:SSE`), put into the same memory beside the original, its links set to the original program's addresses.
- Both run in Unicorn 2.1.4, a processor emulator (made from QEMU). No console file is needed. The game itself does not run here.

**All functions match today, so the game's code needs none of these tests.** They are for a function that you change without wanting to change what it does, and for one that comes loose. "SAME" means: the same on these inputs. It is strong evidence, not a proof. Only equal bytes are a proof.

## To run it
```
python3 -m venv toolchain/unicorn-venv                       # once
toolchain/unicorn-venv/bin/pip install unicorn==2.1.4        # once
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py                      # all tests, some minutes
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py -v --changes DrawLens
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py --cw 27f,37f,7f SoundEngine::exec
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py --source build/try.c SendMeshVU1      # a changed copy of the file
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py --show SendMeshVU1                    # both functions' instructions side by side
toolchain/unicorn-venv/bin/python -I tools/xbox/behave/prove.py                       # are the tests to be trusted? about 12 minutes
```
- The project's scripts run with `python3 -I`, which hides packages installed for the user. The virtual environment's own python with `-I` still finds what is installed in it. `toolchain/` is not in git, so each copy of the project makes its environment once.
- **A new test:** one function in `cases.py`, some lines. `Off` asks the compiler for the places of a structure's fields, `A` gives an address by name, `c.new` gives room filled with junk. Fill with junk what the function writes to, or a missing store does not show.
- **`tools/xbox/behave/`:** `machine.py` (the program in memory, the stops), `ours.py` (our function, built and linked), `behave.py` (running, comparing, counting), `cases.py` (the inputs), `prove.py`.

## The tests that are there
28 tests of 26 functions, those that resisted longest. All came out SAME. *Instructions run* and *jumps both ways* count the original's code: a conditional jump that only ever went one way was tested only on that way.

| Function | Place | Inputs | Instructions run | Jumps both ways |
|---|---|---|---|---|
| `gsSetAlpha` | 0x13550 | 1,100 | 668 of 668 | 15 of 15 |
| `SoundPack::setVolume` | 0x16830 | 3,000 | 279 of 279 | 17 of 17 |
| `SoundPack::setPosition` | 0x16c80 | 2,000 | 74 of 74 | 0 of 0 |
| `pcFileRoomPartGetBuffers` | 0x2b1f0 | 600 | 108 of 108 | 7 of 7 |
| `DrawPart` | 0x30550 | 300 | 36 of 36 | 2 of 2 |
| `PlayableSubtitleMessageForceSetByTime` | 0xd5340 | 2,000 | 38 of 38 | 5 of 5 |
| `ev_water0_peep_draw` | 0xebfb0 | 400 | 15 of 15 | 3 of 3 |
| `GameObjGetPos` | 0x12b190 | 400 | 23 of 23 | 3 of 3 |
| `sfAllocateList2Allocate` | 0x14e8d0 | 1,200 | 53 of 53 | 6 of 6 |
| `PackedFileGetInfo` | 0x164fd0 | 1,500 | 107 of 107 | 10 of 10 |
| `sdGetBgmPage` | 0x167680 | 400 | 14 of 14 | 2 of 2 |
| `sfSoundDataLoadSetEndCheck` | 0x1697d0 | 1,200 | 71 of 71 | 11 of 11 |
| `SoundEngine::setListener` | 0x1cf70 | 3,000 | 364 of 364 | 31 of 31 |
| `SoundEngine::exec` | 0x1be50 | 4,000 | 321 of 321 | 50 of 50 |
| `ev_building0_bd12_elv_exec` | 0xe0560 | 6,000 | 277 of 277 | 22 of 22 |
| `ev_forest0_fr09_024_exec` | 0xe1810 | 4,000 | 189 of 189 | 18 of 18 |
| `ev_forest0_fr09_025_exec` | 0xe1b50 | 6,000 | 315 of 315 | 19 of 19 |
| `RoomOutSideDemoMob` | 0x14c280 | 4,000 | 201 of 201 | 17 of 21 |
| `draw_one_ptcl` | 0x3e950 | 6,000 | 353 of 353 | 24 of 27 |
| `DrawLens` | 0xfbb00 | 300 | 208 of 208 | 2 of 2 |
| `EilMakeCursedTexture` | 0x49e30 | 2,500 | 507 of 510 | 23 of 24 |
| `RoomOutSideCarDraw_Siren` | 0x14b5e0 | 2,500 | 241 of 241 | 16 of 16 |
| `SendMeshVU1` | 0x2bc50 | 2,500 | 446 of 446 | 23 of 23 |
| `DrawPartNoLight` | 0x2f180 | 2,500 | 221 of 221 | 12 of 12 |
| `CameraEngine_CalcCameraMatrix` | 0x1079a0 | 6,000 | 371 of 371 | 20 of 20 |
| `PlayerAnotherWorldNormalObj` | 0x133870 | 8,000 | 642 of 642 | 67 of 67 |
| `SoundEngine::exec`, no `timed` track, as in the game | 0x1be50 | 4,000 | 262 of 321 | 44 of 50 |
| `SoundEngine::setListener`, time passes, no door or lift in the list | 0x1cf70 | 3,000 | 290 of 364 | 20 of 31 |

What a test itself answers instead of running it is said in `tools/xbox/behave/cases.py` at each test, with what the inputs are. Three kinds:
- Microsoft's library (Direct3D, DirectSound, clock, files): always. The calls, their order and their arguments are compared, so for a drawing function the calls are the result.
- **Game functions that would need a loaded game** (models, demos, collisions, menus): in the tests of Jasper's two demos, Henry's frame, the camera, the tenants, the lifts' sounds, the sound streams and the pictures' files. There the test compares which functions are called, in which order and with what.
- All other game functions run in the original program, for both sides.

**The jumps that went one way only** in the first 26 lines cannot go the other way: in `RoomOutSideDemoMob` the first test of a loop over a fixed table and of a number from 1 to 99; in `draw_one_ptcl` whether a distance under 260 is less than 20000; in `EilMakeCursedTexture` whether the sine of an angle from 0 to 180 degrees is negative (with the three instructions behind it).

## What is compared
- The result by the function's type (`eax`, `al`, `edx:eax` or the x87 register); that `ebx`, `esi`, `edi`, `ebp` come back; how many bytes leave the stack; how many x87 registers stay in use.
- **Every byte of the program's memory and of the heap,** 20 MB, after the run. Not the stack below the caller: that is dead.
- Every call into Microsoft's library and to an answered game function, with its arguments; what an argument on the stack points to is compared by its contents.
- One exception, counted and said: a return address of the function itself that a called function finds in a local it never set (744 words in the lifts' test).

## The floating-point setting
- **What the program sets:** 53 bits of precision. The C library's preparation (0x1782b7, in the list of things to call at the start, 0x330214) was run in the emulator with 64 bits set before: afterwards it was 53. By a straight reading of all code sections, only the C library and the mathematics of D3DX load the setting (`fldcw`), Direct3D's own section never does, and nothing loads the SSE setting (`ldmxcsr`).
- **Not known:** what a second thread starts with.
- **`--cw`** runs a test with another setting: 53 bits (27f), 64 (37f), 24 (7f). It matters where a sum is kept in the x87 on one side and stored as a float on the other: with 24 bits the x87 rounds as the store does, and such a difference is hidden.

## Are the tests to be trusted?
`tools/xbox/behave/prove.py` has four parts; its first lines say what each does.
1. **Known answers,** for the original and for ours: 6,500 random numbers after 5 seeds equal the textbook Mersenne Twister (Python's own generator). Seven vector functions on 400 vectors each against exact fractions: sums, differences and scaling always the nearest float, the others within 2.5 times 2^-24 of the size of their terms. Brightness and contrast for steps 1 to 8 as [program-facts.md](program-facts.md) has them. One third comes out with 24, 53 and 64 bits as set.
2. **Changed on purpose:** 21 copies of the source with one thing changed (wrong constant, swapped comparison, border moved, store left out, call left out, two fields exchanged, wrong sign, wrong index). All 21 were reported DIFFERENT, each with the input.
3. **The original against a moved copy of itself:** SAME in all 28 tests. So the tests do not make differences of their own.
4. **Matching functions drawn at random,** ours linked by the harness, on junk: they must be the same. A wrong address in our links would show here. Junk leads many functions into a crash; an input on which neither side comes to its end is counted as unusable.

**They have found real mistakes.** Four functions came out DIFFERENT while they did not match (`SendMeshVU1`, `sdGetBgmPage`, `SoundEngine::setListener`, `SoundEngine::exec`): a length doubled, a field at the PC's place, a test that the Xbox does not have, a quotient kept too exact. With texts that give the program's bytes all four are the SAME. And the last three functions without equal bytes, `PackedFileGetInfo`, `DrawPartNoLight` and `EilMakeCursedTexture`, were the SAME before their bytes were found.

**How sharp the inputs are** (`--changes`): in our function one place after the other is changed (a jump turned round, a border moved, a store left out, a number changed by one, a float constant by a thousandth), and the same inputs have to show it. Over 22 functions 1,878 of 1,999 such changes were noticed. `--changes -v` prints the others. Most have no effect (a store that is written over before anyone reads it, a border at which both ways give the same number, a color that is capped at 255 anyway); some are borders that no input hit exactly, most of them in `CameraEngine_CalcCameraMatrix`, `PlayerAnotherWorldNormalObj` and `draw_one_ptcl`.

## Limits
1. **Inputs are made up,** from the source's structures, the program's tables, borders and random numbers with a fixed seed. They are not states of a played game.
2. **Sine, cosine, arctangent and logarithm of the x87** go through the Mac's own mathematics in Unicorn. Both sides share that error: a comparison holds, an absolute value may be off in the last digits.
3. **`rsqrtss`** (quick reciprocal root) gives an exact root here, the console's processor an estimate. None of the 26 functions has it or `rcpss` itself; functions they call may.
4. **The SSE setting "flush to zero" is not carried out** by this Unicorn (measured). Nothing in the program sets it.
5. **Addresses come from our own sources and the judge's list.** One is read from the original function itself: `crop_vertices` in `DrawPartNoLight` (0xb78610). That test therefore does not prove that place.
6. **An answered function is not tested.** What it would have changed in memory is only what the test writes.
7. **The kernel's names and numbers** play no part: no test reached the kernel.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
