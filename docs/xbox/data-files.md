# The data files: Xbox disc against the PC (GOG) game

Everything here was read from two sets of files, one of each version. Nothing was played. What the differences mean in play: [xbox-against-pc.md](xbox-against-pc.md).

- **Xbox** is `original/xbox-us/`: 725 files taken from an image of the American disc.
- **PC** is `original/gog-v7/`: GOG's version, 1,141 files.
- Scripts are in `tools/xbox/`; each says at its top what it reads and how. Tables are in `work/xbox/`. Run any of them with `python3 -I`.

## The answers in short

1. **The songs, voices and cutscene sound are the same bytes.** All 12 `demo/*.sh4` and all 17 `demo/*.sdb` are byte-equal on both sides. They hold 696 sound streams, 278.6 minutes.
2. **Rooms, animation, collision, lights and shadow shapes are the same bytes.** 130 of the 670 shared `data/*.bin` are byte-equal as whole files. Inside the other 540, only four kinds of part differ: pictures, models of characters and things, texts, and the font.
3. **The PC's pictures are a lossy copy of the Xbox's, at the same size.** The Xbox stores 2,885 palette pictures uncompressed (8 bits a pixel plus a table of 256 colours). The PC stores the same pictures, same width and height in all 3,805 cases, but 96 % of them DXT-compressed. Decoded and laid over each other they differ by a typical 1.7 to 3 steps of 255 per colour value (medians for the two DXT kinds). The 155 pictures the PC left uncompressed are pixel-for-pixel the Xbox's, but for one.
4. **The models are the same shapes.** Every point's place, normal, texture coordinates and weights are equal, bit for bit, in all 1,003,211 points. Only the four numbers that name a point's bones differ, and the PC cuts some meshes into pieces.
5. **Level music has the same rate on both: 11,025 Hz, two channels.** The Xbox's is compressed 4:1 (Xbox ADPCM), the PC's is not. Sound effects: the same at 22,050 Hz, one channel.
6. **Films: 14 on each side, 640 x 480, 30 pictures a second, same lengths.** Xbox: WMV2 picture with uncompressed sound. PC: MPEG-1 picture with compressed sound.
7. **`data/checksize.exe` is a Konami build tool** left on the disc. It writes the game's table of file names and sizes; its output, `xbox_sf_files.c`, a C source file, lies beside it.

## 1. File by file

Script: `tools/xbox/files.py`. Table: `work/xbox/files.tsv` (one line a file, both sizes, both SHA-256, result).
How a pair is made: same path, capitals ignored; or a known other name for the same thing (film `m_NN.xmv` with `m_NN.pac`, `seqN.xwb` with `sound/seqN.pac`, `sound.xwb` with `sound/sound.pac`, `default.xbe` with `SILENT HILL 4.exe`). "Equal" means same size and same SHA-256 of the whole file.

| Where | On both | Byte-equal | Same size, other bytes | Other size | Xbox only | PC only |
|---|---|---|---|---|---|---|
| `data/` (same name) | 670 | 130 | 12 | 528 | 3 | 19 |
| `demo/` (same name) | 29 | 29 | 0 | 0 | 0 | 0 |
| films, other name | 14 | 0 | 0 | 14 | 0 | 0 |
| sound banks, other name | 7 | 0 | 0 | 7 | 0 | 0 |
| the program, other name | 1 | 0 | 0 | 1 | 0 | 0 |
| other | 0 | | | | 1 (`movie/dsstdfx.bin`) | 401 |
| **all** | **721** | **159** | **12** | **550** | **4** | **420** |

- The 22 pairs "by other name" are other file formats. They can never be byte-equal; sections 3 and 4 compare what is inside.
- **Xbox only:** `data/checksize.exe`, `data/xbox_sf_files.c` (section 5), `data/message_pasthome0_k.bin` (0 bytes), `movie/dsstdfx.bin` (18,608 bytes; the programs of the sound chip's effects, [sound.md](sound.md), section 2).
- **PC only in `data/`:** 12 English text files `message_*_b.bin`, `message_common0.bin`, `message_common_eu.bin` and two copies of it (`_eu_1` is byte-equal to it, `_eu.org` is not), and three pictures `snap_*_e3.bin`.
- **PC only elsewhere (401):** GOG's and Windows' own files: `tmp/` 214, `__redist/` 158, `app/` 3, `commonappdata/` 1, 25 at the top.
- The 12 "same size, other bytes" are all text files (`message_*`), 1 to 34,658 bytes apart.
- Of the 528 `data/` files of other size, the PC's is larger in 298 and smaller in 230. `data/` in all: Xbox 930,991,649 bytes, PC 1,186,706,934.

## 2. What differs inside the `.bin` files

Script: `tools/xbox/parts.py`. Table: `work/xbox/parts.tsv`.
A `.bin` file is a container: a count, then offsets, then the parts (PC source: `preloadFile` in `src/pc/preload.c`). All 670 shared files open as containers on both sides, with the same number of parts, 4,309 in all. The kind of a part is told from its first words the way the PC's `preloadKind` does. A part is "equal" when its bytes, padding included, are the same.

| Kind of part | Equal | Not equal | Xbox bytes | PC bytes |
|---|---|---|---|---|
| models of rooms | 380 | 0 | 309,627,648 | the same |
| animation | 1,156 | 0 | 13,911,168 | the same |
| collision (maphit) | 249 | 0 | 7,720,832 | the same |
| lights | 263 | 0 | 124,032 | the same |
| shadow models | 132 | 0 | 882,304 | the same |
| other (tables, sound headers, paths, texts, font) | 786 | 69 | 13,892,736 | 13,756,192 |
| models of characters and things | 6 | 445 | 63,023,616 | 72,416,896 |
| pictures (textures) | 38 | 778 | 520,162,048 | 762,415,360 |
| empty | 7 | 0 | | |

- The 6 equal models are 384 to 1,280 bytes and hold no mesh. The 38 equal picture parts are 128 bytes and hold no picture.
- The 69 unequal "other" parts are the texts (65 parts in 59 `message_*` files) and the font (`fontdata.bin`, 4 parts, Xbox 503,492 bytes, PC 340,688). Nothing else.
- So every table, every room, every animation and every collision shape that is on both sides is byte-equal.

### Pictures

Scripts: `tools/xbox/textures.py` (counts, from the heads), `tools/xbox/texcmp.py` (pixels), `tools/xbox/texcmp32.py` (the pictures without a palette), `tools/xbox/texlib.py` (the readers). Tables: `work/xbox/textures.tsv`, `texcmp-dozen.tsv`, `texcmp-all.tsv`.

**How each side stores a picture** (both keep the PS2's heads; PC source `src/sglib/texture/EHtexture/sg_texarc.c`):
- **Xbox:** the picture as palette numbers, 8 bits a pixel, in the Xbox's Morton order ("swizzled"), one size only, no smaller copies. Nothing in the Xbox's source makes any, and nothing switches them on (no `D3DTSS_MIPFILTER` in `xbox/src`). Beside it its colour tables, 256 colours of 4 bytes each. This layout has no public source; it was read from the files. It is proven by the result: 154 pictures decode to exactly the PC's pixels.
- **PC:** for each picture and each of its colour tables one finished Direct3D texture: DXT1, DXT3 or plain 32-bit, most with 7 sizes (mip levels), which the game uses for rooms (`sg_emrender_vu1.c`, `UpdateGSEnv`).

**Counts, all 778 picture parts** (one file, `snap_opening.bin`, is left out: it has 3 pictures on the Xbox and 4 on the PC):
- 2,900 pictures. 2,885 have a palette, 15 do not. In the PS2 head: 2,601 are 8-bit, 284 are 4-bit, 15 are 32-bit.
- Xbox: all 2,885 palette pictures are 8-bit with one level (the 284 four-bit ones too). 3,805 colour tables. The 15 others are 32-bit.
- PC: 3,805 textures for picture-with-table: **2,266 DXT1, 1,384 DXT3, 155 plain 32-bit.** So 3,650 of 3,805, 95.9 %, are compressed with loss. 3,632 have 7 levels, 15 have 6, 3 have 5, the 155 plain ones have 1.
- **Width and height are the same on both sides in all 3,805.** Most common: 512 x 512 (2,485).
- The PC's 155 plain ones, by file: `henry01.bin` and `henhk.bin` (25), `wp_model.bin` (32), `phe_rl01.bin` (11), `gt01.bin` to `gt12.bin` (38), the `snap_*.bin` files (48), `rl00e.bin` (1).
- Pixel bytes: Xbox 512,859,136 plus 3,896,320 of colour tables. PC 755,295,696 with all levels, 593,056,768 for the full-size level alone.

**A dozen.** Chosen before any result, to cover kinds. Each line: the Xbox picture (palette numbers put back in row order, looked up in its first colour table) against the full-size level of the PC texture for the same picture and table, both decoded to red, green, blue. "Mean" is the mean difference per colour value, 0 to 255. "PSNR" is in dB, higher is closer. "Equal" is the share of pixels with all three colours equal. What stands in brackets after a file is a reading of its name; only `bd01` was looked at.

| File (what) | Size | PC format | Mean | PSNR | Largest | Equal |
|---|---|---|---|---|---|---|
| `and.bin` (a person) | 512x512 | DXT1 | 2.40 | 37.3 | 40 | 0.5 % |
| `eil.bin` (Eileen) | 512x512 | DXT1 | 4.75 | 31.5 | 52 | 0.2 % |
| `henry01.bin` (Henry) | 512x512 | plain 32-bit | 0 | exact | 0 | 100 % |
| `enemy_twins.bin` | 256x256 | DXT1 | 2.21 | 38.2 | 30 | 0.4 % |
| `bd01.bin` (building, a wall) | 512x512 | DXT1 | 4.29 | 32.8 | 46 | 0.1 % |
| `sb01.bin` (subway) | 512x512 | DXT1 | 2.28 | 35.5 | 64 | 23.6 % |
| `fr01.bin` (forest) | 512x512 | DXT1 | 4.45 | 32.3 | 48 | 0.1 % |
| `hs01.bin` (hospital) | 512x512 | DXT1 | 3.60 | 33.0 | 70 | 0.7 % |
| `rl00a.bin` (room 302) | 512x512 | DXT3 | 1.67 | 39.8 | 35 | 12.6 % |
| `rl00a.bin`, sixth picture | 512x512 | DXT3 | 1.50 | 41.7 | 14 | 4.5 % |
| `item_model.bin` | 128x64 | DXT1 | 3.48 | 32.5 | 51 | 0.3 % |
| `snap_title.bin` (full screen) | 512x512 | plain 32-bit | 0 | exact | 0 | 100 % |

- Check that the pixel order is understood: without undoing the Morton order the same twelve give 6.5 to 20.3 dB.
- `texcmp.py --dozen` writes side-by-side pictures (Xbox, PC, difference times 8) of these twelve into `work/xbox/textures/`. One was looked at (`bd01`): the same wall, the difference is fine noise.

**All 3,805, not a sample** (`texcmp.py --all`):

| PC format | Pictures | Colours exactly equal | PSNR lowest | 5 % are below | Median | Median of "mean" |
|---|---|---|---|---|---|---|
| DXT1 | 2,266 | 2 | 18.3 | 29.4 | 35.1 | 2.98 |
| DXT3 | 1,384 | 81 | 6.1 | 29.3 | 39.1 | 1.68 |
| plain 32-bit | 155 | 154 | 17.7 (the one) | | exact | 0 |

- **So** the PC's compressed textures are the Xbox's palette pictures put through DXT, at the same size. And where the PC did not compress, it has exactly the Xbox's pixels, which says the PC's pictures were made from these palette pictures and not from something richer.
- **The 15 pictures without a palette:** 13 are pixel-equal (colour and alpha); 2 are DXT1 on the PC (43.1 and 35.2 dB).
- **15 pairs are below 25 dB.** Four were looked at, and the brightness of four was measured. Most of these are not compression:
  - `system_load.bin`, part 5: another picture. The Xbox has Japanese placeholder writing, the PC a black block.
  - `snap_title.bin`, second picture: 96.9 % equal; one rectangle has another colour.
  - `event_rl01.bin`, `event_rl00.bin` (two), `event_rl00_cmn.bin`: the same picture, but 2.1 to 2.5 times brighter on the PC.
  - `lsgb.bin`, sixth picture (fire): the same picture; just hard for DXT.
  - The other pairs below 25 dB were not looked at.
- Alpha is stored on the same scale on both sides (2,260 of the 2,266 DXT1 pictures: no difference at all). DXT3 keeps only 16 steps of it.

### Models of characters and things

Script: `tools/xbox/models.py`. Table: `work/xbox/models.tsv`.
How read: the PC side by the structures of the PC source (`Model` in `include/sg_renderer.h`, `pcFileMesh` in `include/pc_preload.h`). The Xbox has its own, shorter mesh record: `XboxFileMesh` in `xbox/src/sglib/renderer/TErender/model3_vu1.c`, 0x30 bytes against the PC's 0x5c. The script does not read by it: it looks for each PC mesh's bytes inside the same Xbox part.

All 445 differing models (9,717 parts, 11,283 PC meshes, 1,003,211 points of 64 bytes, 1,248,270 indices):
- **The head** is equal in all 445 but for one offset. **Everything in front of the parts** (bones, matrices, texture positions, hit shapes) is byte-equal in all 445. **Each part's own head** is equal in all 9,717.
- **Indices:** every PC mesh's run of indices stands unchanged in the Xbox part (11,283 of 11,283).
- **Points:** of a point's 16 numbers, 12 are bit-equal in every point: place, normal, texture coordinates, weights. The 4 that name its bones differ in every point: the two sides number the bone matrices differently (Xbox mostly -60, PC mostly 34, for the same point). The rule: the Xbox begins at -60 and counts through the part's own list, the PC begins at 34 and counts through the mesh's; [file-formats.md](../file-formats.md), "Models of figures and things" and "What differs on the Xbox".
- **Pieces:** in 8,438 parts both have one mesh. In 1,279 parts the PC has 2 to 7 meshes where the Xbox has one, each with its own copy of the points. That, and the longer mesh record, is why the PC's models are 9.4 MB larger.

### Texts and font

- 84 `message_*` files are on both sides: 25 byte-equal, 59 not. In 36 of their 65 parts the first number, which seems to be the count of texts, differs (for example `message_common.bin`: 306 on the Xbox, 545 on the PC; `message_item_msg`: 413 against 405).
- Two small ones seen in bytes: `message_subway0_f.bin` differs in one byte, `message_last0_e.bin` in two (the PC has one character fewer).
- The two programs do not load the same English files. The Xbox's table names `message_*_e.bin` and `message_common.bin`; the PC's (`src/sh4/sys/storage/sf_filetable.c`) names `message_*_b.bin` and `message_common_eu.bin`, which only the PC has. Xbox `_e` against PC `_b`: 2 of 12 byte-equal.
- What the edits say: [xbox-against-pc.md](xbox-against-pc.md), "Menus and options". `fontdata.bin`: each of its four parts is one font, `sfMessageFontData` in `xbox/src/sh4/sys/apps/sf_message.c`, which `sfMessageLoadExec` reads. The layout, and the size of the glyphs in both versions: [file-formats.md](../file-formats.md), "Texts and the font", "What differs on the Xbox" and "What is not known".

## 3. Sound

### Songs, voices, cutscenes: `demo/*.sh4`

Script: `tools/xbox/streams.py`. Table: `work/xbox/streams.tsv`.
- **All 12 files are byte-equal on both sides** (section 1), so there is one set of data. The script still reads both and finds 1,141 of 1,141 entries equal.
- How read: a `.sh4` is `SH4`, a count, then offset and size of each entry. An entry counts as a stream when its 12-byte head reads as the PC source reads it (`readHead` in `src/pc/sound/sound_stream.cpp`: channels, rate, length, loop flag, loop start) and the length fits the entry.
- **696 streams: 625 with two channels at 48,000 Hz, 70 with one channel at 48,000 Hz, 1 with two channels at 44,100 Hz.** 181 loop. 278.6 minutes in all (13 bytes give 16 samples of a channel).
- The other 445 entries: 263 are empty, 182 (494 MB) are the cutscenes' animation tracks, which lie beside the cutscenes' streams. Each begins with `0xde30`, the mark of `sfSqtHeader` in `xbox/include/sf_geometry.h`, then its version (1 in 180 of them, 0 in two), and all 182 read as that head with its frames (`sfSqtFrame`); `sf_sqtanime.c` plays them. The script does not read them.
- The files carry no format name. Others call this packing "XMD".

| File | Entries | Streams | Minutes |
|---|---|---|---|
| `bgm.sh4` | 261 | 261 | 75.7 |
| `se.sh4` | 253 | 253 | 95.4 |
| `rl.sh4` | 182 | 77 | 43.4 |
| the other nine | 445 | 105 | 64.1 |

### Level music and sound effects: `.xwb` against `.pac`

Scripts: `tools/xbox/sound.py`, `tools/xbox/sound_lag.py`. Table: `work/xbox/sound.tsv` (every entry).
- **Xbox `.xwb`:** a wave bank, mark `WBND`, version 1. Each entry has a format word (codec, channels, rate), offset, size, loop start, loop length. No source for this; the reading is proven by the decoded sound landing on the PC's.
- **PC `.pac`:** mark `SDPA`, then whole WAV files (PC source `src/pc/sound/sound_pack.cpp`); read by each WAV's own head.

| Pair | Entries | Xbox | PC | Xbox seconds | PC seconds |
|---|---|---|---|---|---|
| `seq0` | 6 | ADPCM, 2 ch, 11,025 Hz | PCM 16-bit, 2 ch, 11,025 Hz | 58.4 | 58.4 |
| `seq1` | 4 | the same | the same | 54.1 | 51.9 |
| `seq2` | 5 | the same | the same | 53.1 | 51.5 |
| `seq4` | 3 | the same | the same | 13.7 | 13.2 |
| `seq5` | 4 | the same | the same | 60.3 | 56.9 |
| `seq6` | 6 | the same | the same | 44.4 | 41.9 |
| `sound` | 355 | 350 ADPCM + 5 PCM, 1 ch, 22,050 Hz | PCM 16-bit, 1 ch, 22,050 Hz | 537.6 | 508.3 |

- **Level music: 28 loops on each side, all at 11,025 Hz with two channels.** Xbox 3.5 MB compressed, PC 12.1 MB uncompressed.
- **Is it the same sound?** Every Xbox entry was decoded (standard ADPCM steps, 64 samples a block) and laid over the PC's samples. The measure is how far the PC's sound stands above the difference, in dB; unrelated sounds give about 0 or less.
  - Level music: 24 of 28 fit at once, 21.6 to 53.2 dB. The other 4 fit after a shift of 3 to 36 samples: 19.8 to 38.1 dB.
  - Effects: the 5 uncompressed ones are sample-for-sample equal. 343 of the other 350 fit at once, 11.2 to 46.9 dB. The last 7 fit after a shift of 7 to 48 samples: 16.5 to 33.9 dB.
  - **So all 383 entries are the same recordings.** The PC's copy is the uncompressed one; the Xbox's has been through a lossy coder.
- **The Xbox entries are sometimes longer.** 9 of the 28 loops and 17 of the 355 effects have a loop that starts after the entry's beginning. There the PC's entry holds only the looped piece: it fits the Xbox entry from the loop start on. The Xbox's level music is 10.2 s longer in all: 6.6 s stand in front of the loops, the rest behind their ends. The Xbox program plays those openings: once, then the loop (`SoundPack::start`, `startSeq`). The PC's program would do the same, but its files do not hold them.

## 4. Films

Script: `tools/xbox/films.py`. Table: `work/xbox/films.tsv`. Two readings side by side: the script's own reading of the heads, and the program `ffprobe` on the same local file. They agree.

| | Xbox `movie/m_NN.xmv` | PC `movie/m_NN.pac` |
|---|---|---|
| Count | 14 (`m_00` to `m_13`) | 14, the same numbers |
| All together | 533,135,360 bytes | 648,134,712 bytes |
| Container | XMV, version 4 | MPEG-1 program stream |
| Picture size | 640 x 480, all 14 | 640 x 480, all 14 |
| Picture coder | WMV2 (by ffprobe) | MPEG-1 video |
| Rate | no rate in the head; each picture has a time value: 33 or 34 ms, so 30 a second; a few are longer (up to 2.1 s in `m_00`). FFmpeg reads it as the gap before the picture ([sound.md](sound.md), section 4) | 29.97 a second in the video head |
| Sound | uncompressed 16-bit, 2 channels, 48,000 Hz (1,536 kbit/s) | MPEG layer I, 2 channels, 48,000 Hz, 192 kbit/s |
| Picture data rate | 887 to 2,537 kbit/s (counted from the packets) | about 2,560 to 4,750 kbit/s (file size over length, less the sound; an estimate) |

- **Lengths agree film by film** within 0.3 s (`m_00` 142.9 s on both; the largest gap is `m_03`: 236.27 against 235.99).
- Sizes, Xbox then PC, in MB: `m_00` 49.7 / 55.6, `m_01` 22.3 / 27.0, `m_02` 88.1 / 109.2, `m_03` 98.5 / 122.5, `m_04` 56.8 / 72.4, `m_05` 69.0 / 86.2, `m_06` 58.5 / 66.4, `m_07` 5.1 / 5.9, `m_08` 5.0 / 5.8, `m_09` 9.8 / 11.2, `m_10` 14.6 / 17.9, `m_11` 20.0 / 27.0, `m_12` 22.7 / 25.7, `m_13` 13.0 / 15.3.
- The Xbox walk is checked two ways: it ends exactly at each file's last byte, and the pictures' times add up to the length in the head (within 1 s).
- No picture was decoded. Which film looks better is not known from this. The two coders differ, so the data rates alone do not say.

## 5. `data/checksize.exe`

Read from its PE head and its strings. It was not run.
- A Windows program for 32-bit x86 (machine 0x14c), **console** kind, 1,523,712 bytes. Linker 7.10 (Visual Studio .NET 2003). Time stamp **March 4, 2004, 06:03:22 UTC**.
- **A debug build:** it has a `.textbss` section and names its debug file `d:\konami_works\sh4_xbox\tools\checksize\checksize\Debug\checksize.pdb`. Its source was `...\checksize\checksize.cpp`.
- Built on Microsoft's MFC library: it imports the usual long lists (KERNEL32 178 functions, USER32 240, GDI32 197, and others).
- **What it does, from its strings:** it holds the names of the game's data files, and the pieces of a C file: `#include "sf_types.h"`, `sfFileTable sf_file_table[] = {`, `// file_name(*.bin), file_size, sf_als.c index`, `"%s",`, `},//%d`, and the name `xbox_sf_files.c`. So it writes the game's table of files with each file's size.
- **Its output lies beside it:** `data/xbox_sf_files.c`, 28,291 bytes, a C source file with 730 entries. All 670 `.bin` files on the disc have exactly the size the table gives. The other 60 entries name `.sfd` and `.adx` files that are not in `data/`.
- The PC's table of the same name (`src/sh4/sys/storage/sf_filetable.c`) has 729 entries. The name sets differ only in the text files (section 2).

## Not known

- Whether the picture differences can be seen in the game. Only numbers and still pictures here.
- Why four event pictures of room 302 are 2.1 to 2.5 times brighter on the PC, and what the other pairs below 25 dB are.
- `snap_opening.bin` (3 pictures against 4) was not opened.
- Which side's films look better.
- The 182 animation tracks in `demo/*.sh4` (section 3) are equal on both sides; of their contents only the head and the marks of the frames were read here.
- `default.xbe` against the PC program is not part of this page.

## The scripts

| Script | Does | Writes |
|---|---|---|
| `files.py` | file by file, SHA-256 | `work/xbox/files.tsv` |
| `parts.py` | part by part inside the `.bin` files | `parts.tsv` |
| `textures.py` | counts the pictures and their formats from the heads | `textures.tsv` |
| `texcmp.py --dozen`, `--all` | decodes and compares pixels | `texcmp-dozen.tsv`, `texcmp-all.tsv`, PNGs in `work/xbox/textures/` |
| `texcmp32.py` | the 15 pictures without a palette | prints |
| `texlib.py` | the readers and decoders the three above use | |
| `models.py` | models: heads, indices, points | `models.tsv` |
| `sound.py`, `sound_lag.py` | wave banks against packs; decodes and compares | `sound.tsv` |
| `streams.py` | the streams in `demo/*.sh4` | `streams.tsv` |
| `films.py` | film heads, own reading and ffprobe | `films.tsv` |

`texcmp.py --all` takes about five minutes on eight processes; the others seconds to a minute.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
