# The Xbox's sound as this game uses it: what public sources say

For `original/xbox-us/default.xbe` and the files in `original/xbox-us/movie/`. For this page nothing of Microsoft's kit was fetched or read.

Each point says how it is known:
- **page**: a public page says it (read in December 2026); the quoted words are on it. Links stand at the end, by number. For the hobby projects among them that does not mean that the project is right.
- **run here**: a command shows it on the program or the disc's files. Most are in `python3 -I tools/xbox/sound_checks.py`, which only reads.
- **not checked**: there are two such points, both marked.

## Results in short

1. **The twelve echo settings are the I3DL2 standard's example presets, one for each stage, in stage order.** Eight are exact copies. The three the code really uses for a stage (flat, forest, past flat) are the standard's Room and Forest with two levels changed. Setting 0, used for every other stage, is the developers' own.
2. **`dsstdfx.bin` is a DirectSound effects image:** programs for the sound chip's effects processor, with a table that says where each effect's code, state and delay memory lie. This disc's holds 9 effects. The game loads it at start and tells DirectSound that effect 3 is the echo and effect 4 the second special one.
3. **The speaker numbers:** 0 to 5 are the six speakers, 6 to 9 the four outputs of 3D sound, 10 the send to the echo. **The game takes its speaker mode from the console's audio setting** (mono, stereo, surround); the cable plugged in also counts. Section 3.
4. **`tools/xbox/sound.py` reads the wave banks and Xbox ADPCM the way the open decoders do.** Two weak spots, both harmless on this disc. In the films the time value of a picture is most likely the gap *before* it, not how long it stays. Section 4.
5. **Dolby Digital 5.1 was coded inside the console, by a second processor in the sound chip, with a program DirectSound loads.** A game did not code anything. It only had to put sound on the six speaker outputs or use 3D voices. This game does both, and switches to six speakers when the console's setting has the surround bit. Plain effects never go to the rear speakers. Section 3.

## 1. The twelve echo settings

**How compared (run here):** `sound_checks.py presets`. The standard's table is typed into the script from the standard's own header `3DL2HELP.H`, which is printed in the guideline, pages 23 and 24 [1]. The game's table is read from 0x2a1ab8.

| Setting | Stage (`include/gamemain.h`) | What it is |
|---|---|---|
| 0 | dummy; **used for every stage but 1, 3, 8** | the developers' own. Nearest is Hallway, but 6 of 12 values differ: room −2000 (−1000), room HF 0 (−300), rolloff 1 (0), decay HF 1 (0.59), reflections −2000 (−1219), diffusion 60 (100) |
| 1 | flat; **used** | **Room, changed:** reflections −1500 (standard −1646), reverb 65 (standard 53) |
| 2 | subway | Hallway, exact |
| 3 | forest; **used** | **Forest, changed:** reflections −4000 (standard −2560), reverb −3000 (standard −613). Both far quieter |
| 4 | water prison | Stone room, exact |
| 5 | building | City, exact |
| 6 | home | Hallway, exact |
| 7 | hospital | Padded cell, exact |
| 8 | past home; **used** | the same as setting 1 |
| 9 | last | Arena, exact |
| 10 | tunnel | Sewer pipe, exact |
| 11 | spiral | Quarry, exact |

- **So the table was a plan with one preset for each stage.** Only 0, 1, 3 and 8 can be reached by the code ([program-facts.md](program-facts.md), part 5), and just these were changed; the rest are untouched copies. *Sure* for the numbers.
- The values −1500 / 65 and −4000 / −3000 stand in none of the four public tables compared here for these fields. So they are the developers' own, as far as public tables show.
- **The library's built-in setting** at 0x1cddc0 (in the DSOUND section) equals the standard's Generic. (Run here.)
- **Public tables disagree about three presets.** The standard [1] and FAudio [4] and OpenMPT [5] give City a reverb of **−2217** and Sewer pipe a reverb delay of **0.021**. Wine's `dsound.h` [2] and mingw-w64's [3] give **+2217** and **0.011**. The game has −2217 and 0.021: it follows the standard. Wine's "Default" is also not the standard's (Wine: the Generic values; standard: −10000, 0, 0, 1.00, 0.50, −10000, 0.020, −10000, 0.040, 100, 100, 5000).
- The order of the twelve values in `tools/xbox/i3dl2.py` is that of the open headers [2] [6].

## 2. `movie/dsstdfx.bin`

**What public sources say (pages):**
- The sound chip has two programmable processors. The first, "GP", is "intended for general-purpose audio processing (programmable audio effects for example)". "DirectSound allows to load custom GP DSP code for a filter / effects chain." [7]
- The open emulator Cxbx-Reloaded handles the function that loads such a file (`CDirectSound_DownloadEffectsImage`; there is also `XAudioDownloadEffectsImage(pszImageName, pImageLoc, dwFlags, ppImageDesc)`). Its comments: "This function is relative to DSP for Interactive 3-D Audio Level 2 (I3DL2)"; "ImageBuffer header starts from offset ox800 and ends in offset 0x817. actual DSP code segment starts from offset 0x818"; "ImageDesc is appended after code segments"; "The dsp image is encrypted". [6]
- The description at the end of the file, as Cxbx declares it: a count of effects, "the total amount of space required by effects that use scratch space for delay lines", then for each effect the code, state, Y-memory and scratch segments. [6] Cxbx's comment gives these sizes in 4-byte words. In this disc's file the code and state sizes are bytes: each part begins where the one before it ends. The delay memory is taken as bytes too; its addresses step by the same numbers, but no page says the unit.
- Two small hobby projects that rebuild single Xbox games describe the file by name. One: "The first effect in the XDK DirectSound effects image, `dsstdfx.bin`, is the I3DL2 listener reverb. It reads mixbin 10 (`DSMIXBIN_I3DL2`) and adds its output into bins 6..9." [14] Another, for a different game: "GunValkyrie's image: 20 effects", and its tool "decrypts the image (dsstdfx.bin) the way the game's DirectSound does while downloading it". [15] **How far to trust these:** they are texts of small projects about other games, so they count as hints. They agree with each other and with Cxbx. Both put the echo first in their games' files (effect 0); on this disc it would be effect 3.
- No page of Microsoft's that describes the file was found.

**What this disc's file holds (run here, `sound_checks.py fx`):** it fits Cxbx's layout exactly.
- 18,608 bytes. The first 0x800 are zero. Head at 0x800. Code from 0x818: 2,020 words, random-looking (7.93 bits a byte), so encrypted, as Cxbx says. State: 2,022 words, plain, every word a 24-bit number.
- Table at 0x4740: **9 effects**, 393,216 bytes of delay memory in all. After the table: 8 bytes for each effect (Cxbx: "additional two DWORDs data for each effect ... which I have no idea what they are for").
- Effect 3 is by far the largest: 4,844 bytes of code, 380,000 bytes of delay memory. That is the echo. Effects 1, 5, 6, 7, 8 are five small ones of equal size with 2,560 bytes of delay memory each. Effects 0 and 2 are of equal size and tiny. (Equal in size only: their bytes differ, and so do those of the five small ones.) Effect 4 has no delay memory. That effect 3 is the echo is a conclusion from its size and from the 3 that the game passes; the code was not read.
- **What the game does with it (run here, `python3 -I tools/xbox/dis.py 0x1b220 0x170`):** at start, right after `DirectSoundCreate` and `DirectSoundUseFullHRTF`, it calls 0x1b1e87 with the path of `dsstdfx.bin`, a pair of numbers **3 and 4**, 0 and 0. 0x1b1e87 is `XAudioDownloadEffectsImage` (`tools/xbox/libnames.txt`). The 3 points at the echo effect found above.
- **Not checked:** the pair is probably "index of the I3DL2 reverb" and "index of the crosstalk effect"; no public page says so. If right, effect 4 is the crosstalk effect. One hint for it: in GunValkyrie's file the echo is effect 0 and crosstalk effect 1 [15], also side by side in that order.
- **So without this file loaded the echo of section 1 has no program to run on.** The file's name is the usual one, but its content seems to be built for each game: GunValkyrie's has 20 effects [15].

## 3. Mixbins and speaker numbers

**Public sources (pages):**
- Cxbx's header: `XDSMIXBIN_FRONT_LEFT 0`, `FRONT_RIGHT 1`, `FRONT_CENTER 2`, `LOW_FREQUENCY 3`, `BACK_LEFT 4`, `BACK_RIGHT 5`. A voice holds up to 8 pairs of mixbin number and volume; Cxbx fills unused ones with volume −10000. [6]
- Cxbx's default for a 3D buffer that names no mixbins: bins **6, 8, 7, 9, 10**, in that order. For a plain one: bins 0 and 1. [6]
- Hobby projects: "front 0/1, rear 4/5 and the 3D pairs (6/8 left, 7/9 right) keep their sides" and "bins 10 and up, 10 being the I3DL2 reverb send" [16]; "3D buffers created without mixbins now get DirectSound's default ones (... 3D bins 6, 8, 7, 9 and the I3DL2 send)" [15]; the echo "reads mixbin 10 ... and adds its output into bins 6..9" [14].
- The chip itself: 32 bins; each voice has "8 target bins, each with controllable volume". After the effects, six channels go on: front left, centre, front right, rear left, rear right, LFE (the wiki marks four of these "citation needed"). [7]

**What the numbers mean here** ([program-facts.md](program-facts.md), part 5):
- 0 front left, 1 front right, 2 centre, 3 subwoofer, 4 rear left, 5 rear right [6].
- 6 to 9 the four 3D outputs front and rear, 10 the echo, by several sources that agree [6] [14] [15] [16]. That 6 and 8 are left, 7 and 9 right, only one hobby project says [16]: likely, not shown.
- **Placed effects** (0x17330). Run here (`dis.py 0x17330 0x240`): the list has 7 pairs in this order: **6, 8, 7, 9, 2, 10, 3**, all at volume 0. The first four and the 10 are exactly DirectSound's own default for a 3D voice [6]; the game adds the centre (2) and the subwoofer (3).
- **Level music** (0x16830, branch for the value 4). Run here: front left and right get the volume asked for; the centre gets it times 0.1 (constant at 0x1fcb48), that is −20 dB; both rear speakers times 0.2 (0x1fcb44), −14 dB; the subwoofer −10000 (silent).
- **Open:** what level DirectSound's 3D code gives the centre and subwoofer entries of the placed-effect list. No public page that was read says. A hint, run here: `DirectSoundUseFullHRTF` (0x1b0ead) calls a function that the signature sets name `CHRTFSource_SetFullHRTF5Channel`, and a `CFullHRTFSource_GetCenterVolume` stands beside it. So the 3D code of this build seems to work out a centre level of its own. A further hint, from one other game: in GunValkyrie the effects file itself passes bins 6 to 9 on to the speakers, the front two also to the centre and all four to the subwoofer [15]. Whether this disc's file does that is not known.

**Who sets the speaker mode** (run here):
- 0x1d5b0 calls 0x173db3 (`XGetAudioFlags`), stores the answer as the first field of the sound object, and goes on to the set-up 0x1b220. (`dis.py 0x1d5b0 0x10`)
  - The answer is not the bare setting. `XGetAudioFlags` (`dis.py 0x173db3 0x40`) reads the console's setting number 9, then asks `XGetAVPack` (0x1754c6) which cable is plugged in. Cable 3: the answer is always 1, mono. Cable 6: the upper bits (Dolby Digital, DTS) are cleared, the surround bit stays. Any other cable: the setting as it is. Not checked: 3 is probably the aerial (RF) adapter, 6 the standard cable.
- 0x1b390 reads that field: **bit 0 set: mode 0. Else bit 1 set: mode 2. Else mode 1.** (`dis.py 0x1b390 0x150`, at 0x1b44b.) The mode goes down through 0x16720 and 0x165c0 to 0x163d0, which stores it at +0x2cd4 (followed by the order of the arguments).
- The console's audio setting, by the wiki: "0x00000000 = Stereo, 0x00000001 = Mono, 0x00000002 = Surround, 0x00010000 = Enable AC3, 0x00020000 = Enable DTS" [9]. Cxbx has the same values for the speaker configuration [6].
- **So: mono console, plain volume; stereo console, front left and right only; surround console, six speakers.** The game tests the surround bit, not the Dolby Digital bit. "Six speakers" is true of the level music and the films. A plain effect names all six, but goes to the centre only when it is in the middle, else to front left and right; the others get −10000 (0x16afc to 0x16c66). Placed effects do not look at the mode.
- **Films too** (0x1f5b0, `dis.py 0x1f5b0 0x120`): it asks the same setting. With the surround bit the film's sound goes to six speakers: front left and right full, centre −1400 (−14 dB), subwoofer and both rear −2000 (−20 dB). Without it: front left and right only. The list is handed to 0x1cee0f (`XMVDecoder_EnableAudioStream`).
- **Songs and voices** are shared out by kind: `SoundStreams::applyVolume`, `spreadOf` (`xbox/src/pc/sound/sound_stream.cpp`); [xbox-against-pc.md](xbox-against-pc.md), "Sound".

## 4. The formats

### XWB, the wave bank of this kit (version 1)
**The open reader (page):** vgmstream's `xwb.c` lists this very game: "Project Gotham Racing 2 (Xbox)-v01, Silent Hill 4 (Xbox)-v01". For version 1 it reads: count at 0x0c, name at 0x10, entries from 0x50, 0x14 bytes each, data right after the entries; an entry is format word, offset, size, loop start, loop length; format word: bit 0 codec (0 PCM, 1 Xbox ADPCM), bits 1 to 3 channels, bits 4 to 30 rate, bit 31 "bits per sample" (0 means 8-bit, 1 means 16-bit); loop values are in bytes; an entry loops when the loop length is above 0. [10] (vgmstream reads the name from 0x11. On this disc it begins at 0x10: "sound", "seq0".)

**The game's own loader agrees (run here, `python3 -I tools/xbox/dis.py 0x165c0 0x130`):** 0x165c0 reads 0x50 bytes, then checks that the first 4 are `WBND` (0x444e4257), that the number at 4 is 1, and that the number at 0x0c equals a count handed in by its caller; then it reads 20 bytes for each entry. The caller 0x1b390 hands in 0x163 = 355, the number of entries in `sound.xwb`. So the game reads the bank itself, with the layout vgmstream gives.

**What an exact reader needs:** exactly that. **`sound.py` does all of it the same way.** (Run here, `sound_checks.py xwb`: in all 7 banks there are no bytes between entries and none after the last; every size and loop value is a whole number of blocks.)

### Xbox ADPCM
**Public descriptions (pages), and where they disagree:**
- Format code 0x0069; blocks of 36 bytes for one channel, 72 for two; head of 4 bytes a channel (first sample, step number, one empty byte); then 4 bytes for each channel in turn, low half-byte first; "Aside from what was mentioned, there are no known differences to IMA ADPCM"; step and index tables as in IMA ADPCM. [8]
- **How many samples a block: sources disagree.** The wiki: "there will be 65 samples / channel output per block" [8]. vgmstream: "outputs an even number of samples per frame (skips last nibble) ... unlike MS-IMA must skip the last nibble" [11]. FFmpeg decodes 65 and then drops one (`frame->nb_samples--`) [13]. Cxbx: "Number of samples per encoded block. It must be 64." [6] The emulator xemu: `#define ADPCM_SAMPLES_PER_BLOCK 64 // FIXME: Should be 65? Check interpolation` [12].
- **The step formula: sources disagree.** vgmstream and xemu add shifted steps ("Original IMA expansion, using shift+ADDs") [11] [12]. FFmpeg multiplies: `diff = ((2 * delta + 1) * step) >> shift` [13]. The two round differently.

**Settled here for this disc (run here, `sound_checks.py xwb`):** decoded against the PC's uncompressed copy of the same sounds, **64 a block fits and 65 does not**: ten entries give 15.4 to 53.3 dB with 64, and −2.7 to −3.8 dB with 65. The add formula fits as well or better everywhere (first loop of `seq0`: 53.3 dB against 46.2 dB). Over all 378 ADPCM entries at 64 a block the multiply formula is nowhere better by more than 0.05 dB, and the add formula is better by more than that in 41. (Eleven entries fit only after a shift of 3 to 48 samples, [data-files.md](data-files.md).) `sound.py` uses 64 and the add formula. What the console's chip does with the last half-byte when it plays is not shown by this; the test shows what the encoder meant.

**Weak spots in `sound.py` (no wrong result on this disc):**
1. It ignores bit 31 for PCM entries and always reads them as 16-bit. All 5 PCM entries here have bit 31 set, so nothing is wrong now. An 8-bit entry would be misread.
2. It clamps a step number above 88 instead of reporting it (FFmpeg treats that as an error [13]). No block here has one, and the fourth head byte is 0 in all 282,274 channel heads.

### XMV
**The open reader (page):** FFmpeg's `xmv.c` [17].
- Head: next packet size, this packet size, largest packet size, "xobX", version (it knows 2 and 4), width, height, length in ms, **number of sound streams as 16 bits, then 2 bytes "Unknown (padding?)"**; for each stream 12 bytes: format tag, channels, rate, bits, flags. Flags 1, 2 and 4 mean a 5.1 sound split over three ADPCM streams.
- Packet: 4 bytes size of the next packet; 8 bytes video head (low 23 bits size, next 8 bits number of pictures, top bit "extra data follows"; **the second 4 bytes are read and not used**); 4 bytes for each sound stream (low 23 bits size). Video size "keeps you 4 bytes short for every audio track", so FFmpeg takes 4 bytes a track off the video size. Sound data follows the video data.
- Picture: 4 bytes head, low 17 bits (size / 4 − 1), high 15 bits a time value. FFmpeg adds it to a running clock **before** stamping the picture: `video->last_pts = frame_timestamp + video->pts`.
- The picture coder is WMV2, with two changes: the 4 extra bytes hold the WMV2 settings in another bit order, and "Contrary to normal WMV2 video, the bit stream in XMV's WMV2 is little-endian" (every 4 bytes swapped).

**What an exact reader needs:** the above, plus a WMV2 decoder. Whether FFmpeg's WMV2 decoder gives the same pixels as the console's XMV library is not said on any page that was read.

**`films.py` against this:**
- The packet walk is the same as FFmpeg's. No counting error.
- **The picture's time value.** `films.py` calls it "how long the picture stays". By FFmpeg it is the gap before the picture. Run here (`sound_checks.py xmv`): **the first picture of all 14 films has the value 0**, which fits "gap before" and not "stays 0 ms". The disc does not prove it: in 13 of the 14 films the times add up to exactly the length of the sound, so by this reading the last picture would come just as the sound ends. Totals and rates are the same either way.
- Weak spot: it reads the count of sound streams as 32 bits. The two extra bytes are 0 in all 14 films, so nothing is wrong now.
- Its "video data" bytes include the picture heads, the 4 bytes a track that FFmpeg takes off, and padding (FFmpeg's note: "The video data has (always?) lots of padding"). So the picture data rates in [data-files.md](data-files.md) are upper bounds, but nearly exact: 0.3 to 0.6 % of the picture data in each film is padding.
- **Run here:** the word FFmpeg skips (second 4 bytes of the video head) is **the packet's length in milliseconds**. In all 1,024 packets of the 14 films it equals the length of the packet's sound within 1 ms.

## 5. Dolby Digital 5.1

**How it worked (pages):**
- Coded in the console while the game runs. Brian Schmidt, then "the Xbox Audio Program Manager": "the Dolby Digital 5.1 encoder is inside the Xbox itself"; "we decided to add an entire second programmable DSP, fully dedicated to the new low-latency Dolby algorithm"; in "what would eventually be called the MCPx chip, manufactured by nVidia"; "we got the total latency--encoding plus decoding-- down to about 45ms". [18]
- The wiki names the parts: "EP: A programmable DSP, it is intended for audio encoding (5.1 AC3 encoding for example)". The first processor hands on six channels; "The EP then AC3 encodes the audio data" (marked citation needed) and sends it to the digital output. "The EP code is loaded by DirectSound. The EP is not programmable using DirectSound APIs." [7]
- Dolby's name for it: "the Dolby Interactive Content Encoder enables real-time Dolby Digital encoding in game", in "a dedicated digital signaling processing unit within the Xbox Media Communications Processor". [19]
- The user's side: the console's audio setting has the bits Surround, Enable AC3, Enable DTS [9]. The optical output needs a better cable: "TOSLINK requires either of the two" (Advanced AV Pack or High Definition AV Pack) [20]. In the dashboard: "As soon as digital output is activated, its three submenu items also become active" [21].
- A hobby project's reading of DirectSound: the speaker setting is used "only to choose the encoder chip's program: the Dolby Digital encoder, a mono mix or a stereo mix"; "The Xbox gives 5.1 only through Dolby Digital." [15] (One source of the weak kind; see section 2.)

**What a game had to do (pages):** no coding of its own. Schmidt: "We did not want Digital Surround Sound to be an optional feature" and "We didn't want developers having to learn new ways of doing things" [18]. A game placed its sound: on the six speaker bins, or as 3D voices. Example from the source of another Xbox game, Jedi Academy, as it stands in a public repository: a film's four sound tracks are put on `DSMIXBIN_FRONT_LEFT` and `FRONT_RIGHT`, `FRONT_CENTER`, `LOW_FREQUENCY`, `BACK_LEFT` and `BACK_RIGHT` [22].

**In this program (run here):**
- A section `DOLBY` of 29,036 bytes. All 7,259 of its 4-byte words are 24-bit numbers, as words of this chip's processors are [7], and only the DSOUND library points at it (0x1bb597; the code at 0x1bb3c8 to 0x1bb42c holds six more addresses inside the section, which fits [15]: the loader picks one of six parts by the speaker setting). The game never calls into it. This fits "the encoder's program, loaded by DirectSound". (`sound_checks.py dolby`)
- What the game itself does for 5.1 is in section 3: it asks the console's setting once and, with the surround bit, sends level music and films to six speaker bins with its own levels; placed effects go through DirectSound's 3D code.

## Not known

1. **Whether the changed values of settings 1, 3 and 8 are Konami's own.** They are in no public table compared here; the kit's own table was not looked at.
2. **Which effect is which in `dsstdfx.bin`,** beyond effect 3 being the echo. The code is encrypted. The meaning of the pair 3, 4 is not checked. That effect 3 is the echo is itself a conclusion, not read from the code.
3. **What DirectSound's 3D code does with the centre and subwoofer entries** of the placed-effect list.
4. **What the console's chip plays from the 64th half-byte of an ADPCM block.** Public sources disagree (64 or 65 samples); the disc's data fits 64.
5. **Whether an open WMV2 decoder gives the console's exact pixels.**
6. **How the dashboard's choices map to the setting's bits** (for example whether "Dolby Digital" always sets the surround bit too). One hobby project says the answer for surround with Dolby Digital is 0x00010002 [23]; not confirmed elsewhere.

## Links

1. IASIG, "Interactive 3D Audio Rendering Guidelines Level 2.0", revision 1.0a, September 20, 1999 (archived copy of the publisher's file): https://web.archive.org/web/20060512015900/http://www.iasig.org/pubs/3dl2v1a.pdf
2. Wine, `include/dsound.h`: https://github.com/wine-mirror/wine/blob/master/include/dsound.h
3. mingw-w64, `dsound.h`: https://github.com/mingw-w64/mingw-w64/blob/master/mingw-w64-headers/include/dsound.h
4. FAudio, `include/FAudioFX.h`: https://github.com/FNA-XNA/FAudio/blob/master/include/FAudioFX.h
5. OpenMPT, `sounddsp/Reverb.cpp`: https://github.com/OpenMPT/openmpt/blob/master/sounddsp/Reverb.cpp
6. Cxbx-Reloaded (open Xbox emulator), folder `src/core/hle/DSOUND`: `DirectSound/DirectSound.cpp`, `DirectSound/DirectSound.hpp`, `DirectSound/DirectSoundInline.hpp`, `XbDSoundTypes.h`: https://github.com/Cxbx-Reloaded/Cxbx-Reloaded/tree/master/src/core/hle/DSOUND
7. Xbox dev wiki, APU: https://xboxdevwiki.net/APU
8. Xbox dev wiki, Xbox ADPCM: https://xboxdevwiki.net/Xbox_ADPCM
9. Xbox dev wiki, EEPROM: https://xboxdevwiki.net/EEPROM (also MCPX: https://xboxdevwiki.net/MCPX)
10. vgmstream, `src/meta/xwb.c`: https://github.com/vgmstream/vgmstream/blob/master/src/meta/xwb.c
11. vgmstream, `src/coding/ima_decoder.c`: https://github.com/vgmstream/vgmstream/blob/master/src/coding/ima_decoder.c
12. xemu (open Xbox emulator), `hw/xbox/mcpx/apu/apu_regs.h` and `hw/xbox/mcpx/apu/vp/adpcm.h`: https://github.com/xemu-project/xemu/tree/master/hw/xbox/mcpx/apu
13. FFmpeg, `libavcodec/adpcm.c`: https://github.com/FFmpeg/FFmpeg/blob/master/libavcodec/adpcm.c
14. Hobby project, pull request: https://github.com/sp00nznet/xboxrecomp/pull/412
15. Hobby project, pull requests: https://github.com/wootbeer/gvrecomp/pull/14 and https://github.com/wootbeer/gvrecomp/pull/15
16. Hobby project, pull request: https://github.com/sp00nznet/xboxrecomp/pull/218
17. FFmpeg, `libavformat/xmv.c`: https://github.com/FFmpeg/FFmpeg/blob/master/libavformat/xmv.c (short format page: https://wiki.multimedia.cx/index.php/XMV)
18. Brian Schmidt, "The Road to Dolby Digital 5.1 on the OG Xbox": https://www.gamesoundcon.com/post/the-road-to-dolby-digital-5-1-onthe-og-xbox
19. Game Developer, "Dolby invades Xbox": https://gamedeveloper.com/game-platforms/dolby-invades-xbox-
20. Wikipedia, Xbox technical specifications: https://en.wikipedia.org/wiki/Xbox_technical_specifications
21. Tom's Hardware, Xbox audio settings: https://www.tomshardware.com/reviews/modding-xbox-ultimate-multimedia-center,807-11.html
22. Jedi Academy source in a public repository, `code/client/BinkVideo.cpp`: https://github.com/jedis/jediacademy/blob/master/code/client/BinkVideo.cpp
23. Hobby project, pull request: https://github.com/NoRain211/doa2u-re/pull/22
