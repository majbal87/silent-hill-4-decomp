# Facts read out of the Xbox program

Read from `original/xbox-us/default.xbe`: 3,334,144 bytes, built June 29, 2004, SHA-1 `b1de953b8a85c99a60442ab9c3e0a5e60c8823f9`. (Another SHA-1 has been published for the American program, `151ec7a5...`. Why the two differ is not known.)

Nothing was run for this page. It is read from bytes and instructions, and each point says how it was found and how sure it is. Addresses are the Xbox program's own unless "PC" stands before them. The PC program is `work/sh4.exe`. All functions named here by address are in `xbox/src`: `grep -rn "XBOX 0x001577b0" xbox/src`, for example, finds the last drawing step. What all this means in play: [xbox-against-pc.md](xbox-against-pc.md). The scripts are listed at the end.

## The results in short

1. **It is darker by its own settings.** The step tables differ from the PC's, and the start values pick steps that darken.
   At the start values the last drawing step multiplies the picture by about 0.75 (where its alpha is full) and then takes 8 of 255 away. Read from the instructions, not seen on a screen.
2. **The random number is a real Mersenne Twister.** The PC's fault is not there. But the seed comes from a clock function that is empty.
3. **The echo follows the stage, not the room.** One call sets it. Only four of twelve stored settings can ever be chosen: one for the flat, one for the forest, one for the past flat (equal to the flat's), one for everything else.
4. **Rear speakers get** effects placed in the world, the level music, songs and films, and voices very faintly. Effects without a place never reach them.
5. **No sign of whole-program optimisation.** 349 functions of at most 8 bytes are still there, and 294 of them are called, 3,705 times in all.
6. **The data files have the PC's names** but for 13: the English texts are `_e` instead of `_b`, the common texts have no `_eu`, and there is one file more.
   Films are `.xmv`, sound banks `.xwb`.
7. **The developers left a source file on the disc:** `data/xbox_sf_files.c`, the table of data files. It equals the table in the program.
8. **The language comes from the console:** Japanese, Korean, or English for every other setting. The options menu can change it (`change_language` in `misc_option.c`).

## 1. Kernel functions it imports

- **98 imports.** The table stands at 0x1fc680 and ends with a zero at 0x1fc808. Every entry is a number (ordinal) with the top bit set. The file holds no names.
- **How found:** read the table; then looked for every use of each slot in all code sections. *Sure* for numbers and uses.
- **The names are those of the public list of Xbox kernel ordinals.** All 98 are the same in three public lists ([library-names.md](library-names.md)).
  One check the file allows: the 11 entries that the list calls variables are only read, never called. Of the 87 others, 83 are called directly and 4 are only loaded into a register (46, 182, 196, 217). That fits.
- `python3 -I tools/xbox/kernel.py` prints the table. `-v` adds every place of use.

| Number | Name | Number | Name |
|---|---|---|---|
| 1 | AvGetSavedDataAddress | 180 | MmQueryAllocationSize |
| 2 | AvSendTVEncoderOption | 182 | MmSetAddressProtect |
| 3 | AvSetDisplayMode | 184 | NtAllocateVirtualMemory |
| 4 | AvSetSavedDataAddress | 187 | NtClose |
| 8 | DbgPrint | 190 | NtCreateFile |
| 15 | ExAllocatePoolWithTag | 196 | NtDeviceIoControlFile |
| 16 | ExEventObjectType (variable) | 198 | NtFlushBuffersFile |
| 17 | ExFreePool | 199 | NtFreeVirtualMemory |
| 23 | ExQueryPoolBlockSize | 200 | NtFsControlFile |
| 24 | ExQueryNonVolatileSetting | 202 | NtOpenFile |
| 40 | HalDiskCachePartitionCount (variable) | 203 | NtOpenSymbolicLinkObject |
| 44 | HalGetInterruptVector | 207 | NtQueryDirectoryFile |
| 46 | HalReadWritePCISpace | 211 | NtQueryInformationFile |
| 47 | HalRegisterShutdownNotification | 215 | NtQuerySymbolicLinkObject |
| 49 | HalReturnToFirmware | 217 | NtQueryVirtualMemory |
| 67 | IoCreateSymbolicLink | 218 | NtQueryVolumeInformationFile |
| 69 | IoDeleteSymbolicLink | 219 | NtReadFile |
| 95 | KeBugCheck | 225 | NtSetEvent |
| 97 | KeCancelTimer | 226 | NtSetInformationFile |
| 98 | KeConnectInterrupt | 233 | NtWaitForSingleObject |
| 99 | KeDelayExecutionThread | 234 | NtWaitForSingleObjectEx |
| 100 | KeDisconnectInterrupt | 236 | NtWriteFile |
| 107 | KeInitializeDpc | 246 | ObReferenceObjectByHandle |
| 109 | KeInitializeInterrupt | 250 | ObfDereferenceObject |
| 113 | KeInitializeTimerEx | 255 | PsCreateSystemThreadEx |
| 119 | KeInsertQueueDpc | 258 | PsTerminateSystemThread |
| 128 | KeQuerySystemTime | 269 | RtlCompareMemoryUlong |
| 129 | KeRaiseIrqlToDpcLevel | 277 | RtlEnterCriticalSection |
| 137 | KeRemoveQueueDpc | 279 | RtlEqualString |
| 139 | KeRestoreFloatingPointState | 289 | RtlInitAnsiString |
| 142 | KeSaveFloatingPointState | 291 | RtlInitializeCriticalSection |
| 145 | KeSetEvent | 294 | RtlLeaveCriticalSection |
| 149 | KeSetTimer | 301 | RtlNtStatusToDosError |
| 151 | KeStallExecutionProcessor | 302 | RtlRaiseException |
| 153 | KeSynchronizeExecution | 312 | RtlUnwind |
| 159 | KeWaitForSingleObject | 322 | XboxHardwareInfo (variable) |
| 160 | KfRaiseIrql | 323 | XboxHDKey (variable) |
| 161 | KfLowerIrql | 324 | XboxKrnlVersion (variable) |
| 164 | LaunchDataPage (variable) | 325 | XboxSignatureKey (variable) |
| 165 | MmAllocateContiguousMemory | 326 | XeImageFileName (variable) |
| 166 | MmAllocateContiguousMemoryEx | 327 | XeLoadSection |
| 168 | MmClaimGpuInstanceMemory | 328 | XeUnloadSection |
| 171 | MmFreeContiguousMemory | 335 | XcSHAInit |
| 173 | MmGetPhysicalAddress | 336 | XcSHAUpdate |
| 175 | MmLockUnlockBufferPages | 337 | XcSHAFinal |
| 176 | MmLockUnlockPhysicalPage | 340 | XcHMAC |
| 178 | MmPersistContiguousMemory | 354 | XboxAlternateSignatureKeys (variable) |
| 179 | MmQueryAddressProtect | 356 | HalBootSMCVideoMode (variable) |
| | | 357 | IdexChannelObject (variable) |
| | | 360 | HalInitiateShutdown |

- **The game's own code uses none of them directly.** The lowest use in `.text` is at 0x1722db, inside Microsoft's code (see 6, "Where the game's code ends").

## 2. The readable texts

**How found:** `tools/xbox/texts.py` lists every run of at least 5 printable characters that ends with a zero byte, in both programs, and compares the lists as text.
Much of what it finds is no text (pictures of letters, tables), so it also counts the texts that hold a word. Japanese texts are looked for in the data sections.
*Sure* for what is listed; a text shorter than 5 characters is missed (the folder `d:\` for example).

| | Xbox | PC | in both |
|---|---|---|---|
| different texts | 3,195 | 2,341 | 1,610 |
| of these with a word in them | 1,117 | 1,457 | 970 |
| Japanese | 23 | 25 | 22 |

The lists are in `work/xbox/texts-*.tsv`.

### Data files
- **Folders.** Xbox: `d:\data\`, `d:\demo\`, `d:\movie\`. PC: `.\data\`, `.\demo\`, `.\sound\`, `.\movie\`. The Xbox has no sound folder; its sound files lie in `movie`.
- **The table of data files** (`sf_file_table`: name, size, a number) stands at 0x32b220 with **730 entries**; the PC's has 729. `tools/xbox/filetable.py` compares them.
  - 717 names stand in both, in the same order, with the same third number.
  - Only Xbox, 13 names: twelve English files `message_..._e.bin` and `message_common.bin`.
  - Only PC, 12 names: eleven `message_..._b.bin` and `message_common_eu.bin`. (That `_b` means British English is a guess.)
  - So eleven `_e` files answer to a `_b` file. The twelfth, `message_pasthome0_e.bin`, has no PC counterpart: the PC's table has the past flat's texts in five languages, without English.
  - Sizes: of the 657 `.bin` names in both, 137 have the same size in both tables, 226 are larger on the Xbox, 294 larger on the PC. Sum: Xbox 929 MB, PC 1,181 MB.
  - 670 of the 730 names are files in the disc's `data` folder, all with exactly the table's size. The 60 others are 52 `.adx` and 8 `.sfd` names with size 0, leftovers from the PS2.
  - On the disc but in no table: `message_pasthome0_k.bin`.
- **A source file on the disc.** `original/xbox-us/data/xbox_sf_files.c` is the developers' C source of this table: `sfFileTable sf_file_table[]`, 730 entries.
  Names, sizes and third numbers equal the program's table, entry for entry. It includes `sf_types.h`, `sf_global.h`, `sf_fileread.h`, and its comment calls the third number the "sf_als.c index".
  Beside it lies `checksize.exe`, a Windows program whose texts hold the same lines, so it probably wrote this file. *Sure* for the file and its equality.
- **Films.** Xbox: `m_00.xmv` to `m_13.xmv` (14 names). PC: `m_00.pac` to `m_13.pac`.
  Both also hold the PS2's names `\MV\M_....SFD`; the Xbox has 14 of them, the PC 12 (`M_048` and `M_OP` are only on the Xbox).
- **Sound.** Xbox: `sound.xwb`, `seq0.xwb` to `seq6.xwb` without 3, and `dsstdfx.bin`. PC: `sound.pac`, `seq0.pac` to `seq6.pac` without 3.
  `dsstdfx.bin` is passed to a DirectSound function at start (0x1b220). It holds the programs of the sound chip's effects, the echo among them ([sound.md](sound.md)).
  The `.sh4` and `.sdb` names (`rl.sh4`, `bgm.sh4`, `rl.sdb` ...) and 52 `.adx` names are the same in both.
- **Saving.** Xbox: `sh4_save_`, `.dat`, `sh4_common.dat`, `saveimage.xbx`. PC: `save\`, `sh4.sav`, `input.ini`. Both hold the PS2-time name `sh4dv000.sav` (Xbox with `host0:` before it).

### Messages, names, languages
- **Debug and error messages are nearly all shared.** They name functions of the developers: `sgAnimeBuildBonesRelation`, `sgAnimeSetPlayData`, `sfOtPacketBufferFix`,
  `sgTexManageAllocate`, `sgDmaBufferSet`, `sgGifPkCloseVif1Drecrt`, `sdSysPlaySeq`, `SeCallPosDistance`, `sdSetMVol`, `sdEntryOperate`, `sdTrgPlay`, `StreamQueueingReady`.
  The PC has the same ones. No name of a source file (`.c`, `.cpp`, `.h`) stands in either program.
- **Only Xbox, from the game:** `chk = %d`, `cdrom0:\MODULE\IOPRP280.IMG` (a PS2 leftover), `\hButton Settings`, `\hSets button settings.`
- **Only Xbox, from Microsoft's code:** hard disk and save paths (`\Device\Harddisk0\...`, `SaveMeta.xbx`, `TitleMeta.xbx` ...), the C runtime's error texts, Direct3D's debug texts,
  and the path `e:\jiang\sh4_xbox\bin\xbox\sh4_xbox_retail.pdb`.
- **Only PC:** names of keys and actions (`CameraDown`, `MoveForward` ...), the registry path and `Install Language` with six language names (`English`, `Japanese`, `French`, `German`,
  `Italian`, `Spanish`), `CheckSpec.dll`, 103 names of Direct3D states (`D3DRS_...`, `D3DTSS_...`), Windows function names, error texts in several languages,
  the line `D3DX8 Shader Assembler Version 0.91` 216 times (the Xbox program has not one), five C++ type names, and `c:\usr\work\SH4_WIN32\exe\sh4_eu_retail.pdb`.
- **Language names: none on the Xbox.** Languages show only as letters in file names: `e f g i j s k`. Fonts: `fontdata.bin`, `fontdata_ex.bin`, `fontdata_kr.bin`, in both.
- **Japanese texts are shared:** a test menu for the hauntings and the memory card's actions. One differs only by a byte before it.

### How the language is chosen
- At the start (0x126060, the Xbox's `miscOptionWorkColdInit`) the options' language comes from 0x16200.
  That asks Microsoft's code at 0x172251, which reads the console's setting number 7 through kernel import 24. This is `XGetLanguage`.
- The answer is turned into the game's number: 2 (Japanese) gives 0, 7 (Korean) gives 6, everything else gives 1 (English).
- Loading saved options (0x1260a0) keeps the language that is already set. *Sure* for the instructions.

## 3. Brightness and contrast

**How found:** the PC's byte rows are not in the Xbox program. The functions that read them are: `OptBrightnessToSystem` and `OptContrastToSystem` stand at 0x1229a0 and 0x1229c0,
right where the PC's order puts them, with the same instructions but other table addresses. They read 0x20b228 and 0x20b234. *Sure.*

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Brightness, PC | 74 | 78 | 7C | 80 | 84 | 88 | 8C | 90 |
| Brightness, Xbox | 6C | 70 | 74 | 78 | 7C | 80 | 84 | 88 |
| Contrast, PC | 50 | 60 | 70 | 80 | 90 | A0 | B0 | C0 |
| Contrast, Xbox | 20 | 30 | 40 | 50 | 60 | 70 | 80 | 90 |

- The whole rows with their unused first byte: Xbox `7C 6C 70 74 78 7C 80 84 88` and `60 20 30 40 50 60 70 80 90`. Each stands once.
- **80 leaves the picture as it is** in both programs. On the PC that is step 4. On the Xbox it is step 6 for brightness and step 7 for contrast.

**Start values.** The PC's `def_option` is at PC 0x5c5af4. The Xbox's is at 0x20b25c, 32 bytes.
Found through 0x126060, which copies it twice and stands where `miscOptionWorkColdInit` belongs: after `opt_FadeIn` (found byte for byte at 0x125e70) and in the PC's order. *Sure.*

| Option | PC | Xbox |
|---|---|---|
| brightness | step 4 = 80 | **step 5 = 7C** |
| contrast | step 5 = 90 | **step 5 = 60** |
| sound | 2 | 1 |
| head motion, gauge, icon, vibration | 2, 1, 1, 1 | the same |
| volumes, subtitles, blood, noise | 10, 10, 1, 0, 1 | the same |
| language | 1 | 1, then replaced from the console |
| shadows, gamma, resolution | 1, 1.0, 1 | not there (bytes are 0) |

- The Xbox's "default" button on the brightness screen sets the same: step 5 and 5, values 7C and 60 (0x12312a). *Sure.*

**What the values do in the last drawing step** (0x1577b0, the Xbox's `DrawToDisp`; it stands between two functions found byte for byte, in the PC's order).
The PC uses a pixel shader. The Xbox draws rectangles the PlayStation 2 way, and a layer of its own turns them into Direct3D states. Read from the instructions:

1. The picture is drawn over itself, multiplied by the contrast value. A colour value is doubled and capped at 255 (0x15f810), so 80 means 1.0.
2. If contrast is above 80, the picture is added once more, multiplied by twice the part above 80.
3. If brightness is not 80, a plain rectangle is added or taken away: twice the distance from 80, of 255.

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Xbox contrast multiplies by | 0.25 | 0.38 | 0.50 | 0.63 | **0.75** | 0.88 | 1.00 | 1.13 |
| Xbox brightness adds, of 255 | −40 | −32 | −24 | −16 | **−8** | 0 | +8 | +16 |

- **So at the start values a picture is multiplied by 0.75, then 8 of 255 is taken away.** The multiplying goes by the alpha stored with each point of the picture; these figures hold where it is full, and where it is less the picture darkens less ([drawing.md](drawing.md), section 3).
- **How sure:** the tables, the start values and the order of the three steps are sure. The meaning of the blend numbers is that of the public tables in [drawing.md](drawing.md), section 2. One anchor inside the program: the pause picture is drawn with the value 80 in all channels (0x157a50), which must leave it unchanged.
- **It is not made up for before this step:** the rooms have the same light data as on the PC, and figures are about 7 % brighter. How dark it looks on a screen is not known.

## 4. The random number

**The Xbox program has the Mersenne Twister.** The bytes `DF B0 08 99` stand three times, all in one function, 0x277f0. The PC program has none.
**How found:** `sgMathSrand` is found byte for byte at 0x277b0. The next function is the generator. *Sure.*

```
000277f0  mov eax, dword ptr [0x2a2ef4]        ; numbers left
000277f5  dec eax
000277fc  jne 0x278b8                          ; some left: take the next
00027802  mov eax, 0xb156b8                    ; the 624 words
00027808  mov dword ptr [0x2a2ef4], 0x270      ; 624
00027829  and edi, 0x7ffffffe
0002783a  and ecx, 0x9908b0df
00027842  xor edi, dword ptr [eax + 0x634]     ; 397 words on
...
000278c2  shr eax, 0xb
000278c9  and edx, 0xff3a58ad
000278cf  shl edx, 0x7
000278d6  and eax, 0xffffdf8c
000278db  shl eax, 0xf
000278e5  shr eax, 0x12
```

- 0x27900 is `sgMathRandI`: it calls the generator and shifts right by one. It is a real function here, called at 184 places in 105 functions.
  0x27910 (`sgMathRandF`) is called at 577 places, 0x27970 (`sgMathRandFs`) at 95.
- **The PC's fault is not here.** The PC builds its number from the C library's 15-bit `rand()` (`include/sg_math.h`, line 81 on).
- **But the seed is not a clock.** `sgMathSrand` is called once (0x33dff) with two values that a clock function should have filled in. That function, 0x73670, is empty:
  it returns 0 and writes nothing. So the seed is whatever lay on the stack. Whether that is the same at every start was not determined. The PC has the same empty clock.

## 5. Microsoft's library functions the game calls

**How found:** `tools/xbox/calls.py` reads `.text` instruction by instruction and keeps every direct call or jump into a library section. A search of the raw bytes gives the same 689 places plus 4 that are no instructions.
Calls through a pointer are not seen. The game also writes Direct3D's state memory directly at some places (seen in 0x12e90 and 0x15f8b0), which is no call. *Sure* for the counts.

| Section | Different functions called | Places | Game functions that call |
|---|---|---|---|
| D3D | 57 | 580 | 78 |
| D3DX | 2 | 19 | 10 |
| XGRPH | 4 | 6 | 4 |
| DSOUND | 37 | 66 | 29 |
| XMV | 6 | 6 | 4 |
| XPP | 8 | 10 | 6 |
| DOLBY | 0 | 0 | 0 |
| Microsoft's code inside `.text` | 47 | 531 | 238 |

- **Names:** the file has none. The section `.XTLID` holds 156 pairs of a number and an address: Microsoft's own list of the library functions this program uses.
  All 37 DSOUND, all 6 XMV, all 8 XPP, all 4 XGRPH, both D3DX and 14 of the 57 D3D functions carry such a number. An open table turns the numbers into names. The names the project uses, and how each is known: `tools/xbox/libnames.txt` and [library-names.md](library-names.md).
- **All callers of DSOUND and XMV lie between 0x163d0 and 0x1f900,** at the start of `.text`. This is the Xbox's own layer, where the PC has `src/pc/`.
- **Most calls into DSOUND:**

| Game function | Calls | What it is |
|---|---|---|
| 0x17330 | 11 | starts an effect at a place in the world (the PC's `SoundPack::start3D`, by order and arguments) |
| 0x1b220 | 7 | sets DirectSound up at the start |
| 0x16830 | 6 | sets a voice's volume and its speakers (the PC's `SoundPack::setVolume`, with one argument more) |
| 0x163d0, 0x17210, 0x17570, 0x1d2f0 | 4 each | makes the voices; starts a plain effect (the PC's `SoundPack::start`, by order); starts level music (`startSeq`); places the listener (the three DSOUND functions beside the listener's other setters, then the one that applies deferred settings) |

- **Most calls into D3D:** 0x13550 (95 calls, one target: it turns PlayStation 2 blend settings into states), 0x2e020 (49), 0x2c320 (42), 0x15b340 (34), 0x123b0 (32).

### The room echo
- **The function is DSOUND 0x1b39bc.** It copies twelve 4-byte values into the listener (0x1b379d). This is `IDirectSound_SetI3DL2Listener`. *Sure* that it sets twelve values.
- **Three places call it:**
  - 0x1b220, once at the start: setting 0.
  - 0x1b390, on a reset: setting 0.
  - 0x1cf00, the Xbox's `SoundEngine::setReverbStage`: the setting for the stage.
- **How often:** 0x1cf00 is called from 0x193f0 with the stage number, and that from the sound's step function 0x1be50 on every call, unless a flag is set. It does nothing if the stage has not changed.
  So a new setting is sent only when the stage changes. It is sent as "deferred". The listener's update comes right after it (0x19450, then 0x1cf70) and calls the function that applies deferred settings (0x1b3427); whether it does so on every path was not read.
- **Which setting:** a table of twelve settings stands at 0x2a1ab8, 48 bytes each (found by `tools/xbox/i3dl2.py`). The code takes setting 1, 3 or 8 for those stage numbers and **setting 0 for every other stage**.
  Stage 1 is the flat, 3 the forest, 8 the past flat (`include/gamemain.h`). Settings 2, 4 to 7 and 9 to 11 are never used.
- **So the echo does not change from room to room.** *Sure* for the code path; how it sounds is not known. Where the settings come from: [sound.md](sound.md), section 1.
- **It goes only to effects with a place,** and to none if the console is set to mono (`SoundPack::start3D`, `SoundEngine::is3D`).

| Setting | Used for | room | room HF | rolloff | decay s | decay HF | reflections | refl. delay | reverb | reverb delay | diffusion | density | HF ref. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | all other stages | −2000 | 0 | 1 | 1.49 | 1 | −2000 | 0.007 | 441 | 0.011 | 60 | 100 | 5000 |
| 1 | flat | −1000 | −454 | 0 | 0.4 | 0.83 | −1500 | 0.002 | 65 | 0.003 | 100 | 100 | 5000 |
| 3 | forest | −1000 | −3300 | 0 | 1.49 | 0.54 | −4000 | 0.162 | −3000 | 0.088 | 79 | 100 | 5000 |
| 8 | past flat | as setting 1 | | | | | | | | | | | |

- The PC keeps the same plan: its `reverb_by_stage` has twelve rows, and rows 1, 3 and 8 are the ones that differ.
- At the start the same function also sets two listener values: 0.7 and 0.5. By their place in the listener's memory these are the rolloff factor and the Doppler factor. *Fairly sure.*

### Which speakers
Read from the lists of speaker numbers the game hands to DirectSound. The meaning of the numbers ([sound.md](sound.md), section 3): 0 front left, 1 front right, 2 centre, 3 subwoofer, 4 rear left, 5 rear right,
6 to 9 the four "3D" outputs front and rear, 10 the echo.
- **Effects at a place** (0x17330): outputs 6, 7, 8, 9, 2, 3 and 10, all at full level. DirectSound's 3D code then spreads them front and rear. Of the lists seen, this is the only one with the echo's output.
- **Other voices** (0x16830) depend on a mode value in the sound object:
  - mode 0: plain volume, no list.
  - mode 1: front left and right only.
  - other: six speakers. A sound in the middle goes to the centre only. A sound to one side goes to front left and right only.
    **Level music** (0x17570, the PC's `startSeq`: voices 100 to 105) goes to front left and right at full level, to the centre 20 dB lower, to both rear speakers 14 dB lower, not to the subwoofer.
- **The mode** comes from the console's own sound setting, asked once at the start (`SoundEngine::openDevice`, `start`). Songs, voices and films are shared out to six speakers by kind (`SoundStreams::applyVolume`, `spreadOf`; `XmvPlayer::start`).
- The voices are first made at 44,100 samples a second, 16 bits, one channel (0x163d0). Each start then sets the format of its own sound, with a rate handed in by the caller (0x1b2f14, judged by its arguments); what rates the sounds have was not read.

## 6. How it was built

`python3 -I tools/xbox/header.py` prints the header.
- **Made from** `e:\jiang\sh4_xbox\bin\xbox\sh4_xbox_retail.exe`; the debug file was `sh4_xbox_retail.pdb` in the same folder.
- **Times:** the Xbox file 2004-06-29 13:51:37 UTC, the Windows file it was made from 13:51:00, the certificate 2004-07-07 19:48:09.
- **Libraries:** XAPILIB, D3D8, D3DX8, XGRAPHC, DSOUND, XBOXKRNL, LIBCMT, XMV, all 1.0.5849, all marked approved, none a debug build. `.XTLID` begins with the number 5849 too.
- **Certificate:** title id 4B4E001F, region 3 (North America and Japan), version 1, disc 0.
- **Compiler settings:** `tools/xbox/find.py`'s best result came with Visual C++ 7.1, `/O2 /arch:SSE`, 16-byte alignment of our vectors off: 2,746 functions of the PC source byte for byte. More: [toolchain.md](toolchain.md).
- **Where the game's code ends:** at 0x172250. The last function `find.py` found is `ktSetAtmosphereAmbient` at 0x1721d0. From 0x172251 on, functions no longer begin on 16-byte lines,
  the first kernel import is used at 0x1722db, and `.XTLID`'s lowest address in `.text` is 0x172251. So `.text` is game code from 0x11000 to 0x172250 and Microsoft's (XAPI, C runtime) after it, but for four small functions of the game: 64 bytes from 0x17f100 to 0x17f15a, the start and end code of the two global objects `sound_engine` and `player`.

### Whole-program optimisation (`/GL`)
**No sign of it was found.** What would count as a sign, and what was seen:

| A sign would be | Seen |
|---|---|
| Tiny functions of one file missing because they were put into callers in other files | No. 349 game functions have at most 8 bytes; 294 are called, at 3,705 places. `EnemyNowStage` (6 bytes) is called at 97 places in 75 functions all over the code |
| Functions that other files call taking arguments in registers | Not seen. One static function does (`OptBrightnessCanceled`, 0x122fe0, argument in `esi`), but our own build with 7.1 and no `/GL` does the same |
| Functions not in the order of their files | No: the PC's order holds |
| Thousands of functions differing from a file-by-file build | No: 2,746 are equal byte for byte, call sites included |
| Library names ending in `LTCG` in the header (the kit had such builds) | No: the plain names |

- **How sure:** fairly sure there is no `/GL`. The first row is the strongest test. Arguments in registers and missing arguments were not searched for across the whole program.

## Not known
1. **How the echo sounds,** and whether settings 2, 4 to 7 and 9 to 11 are leftovers of a plan for more.
2. **Whether the random seed differs from start to start.**
3. **Why this file's SHA-1 differs** from the published one.

## The scripts

All in `tools/xbox/`, all read only, run with `python3 -I`. Each begins with a comment that says what it does.

| Script | What it prints |
|---|---|
| `kernel.py` | the kernel imports and where each is used |
| `texts.py` | the texts of both programs and what stands on one side only (writes `work/xbox/texts-*.tsv`) |
| `filetable.py` | the table of data files: Xbox program, PC program, the source file on the disc, the disc's files |
| `calls.py` | calls from game code into Microsoft's sections; `--to <address>` lists the callers of any address; `--section DSOUND` lists the targets (writes `work/xbox/calls.tsv`) |
| `refs.py` | where an address is named in code or data, and in which function |
| `i3dl2.py` | echo settings in the data (`--pc` for the PC program) |
| `header.py` | the header: times, libraries, certificate, sections, `.XTLID` |
| `peek.py` | a piece of either program as bytes and text |

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
