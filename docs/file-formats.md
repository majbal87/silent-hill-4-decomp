# The formats of the game's data files

For whoever writes a loader: for a port, a new engine or a viewer. Worked out from the source, and checked by small readers that use only what stands
here. They went through all files in `data/`, `demo/` and `sound/` of the GOG version and in `data/` and `demo/` of the American Xbox disc; how many
parts they read stands in the table of kinds. One figure and one room were also drawn from the numbers, with their textures.

- **Numbers** are little-endian: `u8`, `u16`, `u32` without a sign, `s16`, `s32` with one, `f32` a float. Offsets into a structure are hexadecimal.
- **Offsets inside a part** count from the start of the structure they stand in, unless something else is said. 0 mostly means: there is none.
- **Nothing in the files is an address.** The words that take one in memory are 0 in the PC's files (`include/pc_preload.h`); in the Xbox's
  textures and models they repeat the offset of the contents.
- **Alignment:** parts begin at multiples of 128, but 16 in the files of texts and fonts. Inside a part do not rely on it: half of the buffers of
  points in rooms and models begin at no multiple of 4. Copy them out.
- **Space:** a unit is 5 mm, y points down. Matrices are 16 floats: three axes and the place, four numbers each, the place last (`sgMat4`).
- `name` (`file`:line) is where the source defines a structure, with every field.

## The container: `data/*.bin`

| Offset | Type | Meaning |
|---|---|---|
| 0 | u32 | n, the number of parts: 1 to 173 |
| 4 | u32[n] | where each part begins, from the start of the file, rising |

A part goes on to the next one, the last to the end of the file; behind its data zeros may follow. Readers: `sfFileArcGetAddress` (`sf_fileread.c`),
`preloadFile` (`src/pc/preload.c`).

**The game names a part by number,** `ARC(file, part)` (`include/sys_storage_files.h`): `0xf000f000 | part << 16 | file`. The file is a `FILE_x` of
that header: 0xf000f000 + its place in `sf_file_table` (`src/sh4/sys/storage/sf_filetable.c`). `ARC(FILE_SB01, 2)`, part 2 of `sb01.bin`, is 0xf002f075. Which parts belong together only the program knows:

| What | Table |
|---|---|
| a scene's room, textures and walls | `maps_...` in `game_mapset.c`, a row for each scene (`GAME_MAPDATA`, `include/gamemain.h`:890) |
| its paths, lights and fog | `game_dataset.c` |
| all files that a scene loads | `game/gamemain/scene_file/` |
| an enemy's model, textures, shadow, animations | `game/enemy/en_modeldata.c` |
| the figures of the cutscenes | `demo_chara_list` in `game_demo.c` |

In most files of scenes the order is: room, its own textures, walls, lights, fog, then things.

## The kinds

"Read" is: parts read without an error, of all there are. `preloadKind` (`src/pc/preload.c`) tells the first seven kinds by their first words; the
others have no mark, and the code knows them by their number.

| Kind | How to know it | Read, PC | Read, Xbox |
|---|---|---|---|
| textures | u16 at 0 not 0, u16 at 2 the same or 0, twelve zero bytes | 781 of 781 | 778 of 778 |
| room | u32 0xfc030001 | 378 of 380 | 378 of 380 |
| model of a figure or a thing | u32 0xffff0003 | 451 of 451 | 451 of 451 |
| shadow model | u32 0x0fc07000 | 131 of 132 | 131 of 132 |
| animation | u32 0xff010001 | 1,156 of 1,156 | 1,156 of 1,156 |
| walls and floors | u16 0xff11 | 247 of 249 | 247 of 249 |
| lights | "SLGT" | 263 of 263 | 263 of 263 |
| fog | `..._fog_tbl` in `game_dataset.c` | 238 of 238 | 238 of 238 |
| paths | `*_path.bin` | 434 of 434 | 434 of 434 |
| sound areas | `*_sdb.bin`, `demo/*.sdb` | 34 of 34 | 34 of 34 |
| texts | `message_*.bin` | 133 of 133 | 90 of 90 |
| fonts | `fontdata_kr.bin`; Xbox: `fontdata.bin` too | 4 of 4 | 8 of 8 |
| no pictures | all bytes 0; most stand where textures are asked for | 48 | 48 |
| streams, films of cutscenes | in `demo/*.sh4`; one more film in `demo.bin` | 696 and 183, all | the same |
| sound effects | in `sound/*.pac` | 383 of 383 | another format, see the end |

**A trap:** 38 of the paths have no points and begin 10 00 00 00, then zeros. `preloadKind` takes them for textures (so it counts 819 of these); it
does no harm there. Look at the file's name first.

## Textures

| Offset | Type | Meaning |
|---|---|---|
| 0 | u16 | number of pictures |
| 2 | u16 | number of color tables: the same number, or 0 |
| 4 | u32[3] | 0 |
| 10 | u32[] | offsets from the part's start: the pictures' heads, then the color tables' |

- **A picture's head** (0x10 bytes, `_TextureData`, `sg_texarc.c`:16): u16 width at 0, u16 height at 4, u8 the PS2's pixel format at 8 (0x13: 8 bits,
  0x14: 4 bits, 0: 32 bits), u32 at c the offset of a ready texture; 0 in all but 15, the pictures without a color table.
- **A color table's head** (0x10 bytes, `_ClutData`, `sg_texarc.c`:27): u32 number of palettes at 4, u32 at c the offset of the ready textures, one
  behind the other, one for each palette.
- **On the PC a color table is no table:** it brings the picture of the same number, already in these colors. Color table k goes with picture k in all
  files.
- **A ready texture** (`pcFileTexture`, `include/pc_preload.h`:19, 0x70 bytes): width, height, Direct3D's format and number of levels as u32 at 20,
  24, 28, 2c; sizes in bytes at 30 and offsets at 50, eight u32 each. Formats: "DXT1", "DXT3" and 21 (blue, green, red, alpha, a byte each). Up to 7
  levels. An alpha of 255 is solid.

Pictures and color tables are numbered from 1 in rooms and models; 0 or less: none.

## Rooms

`sgEMRenderModelTop` (`include/sg_emrender.h`:32), offsets from the part's start:

| Offset | Type | Meaning |
|---|---|---|
| 0, 4 | u32 | the mark; version: 3 or 2 |
| 8, c, 10 | u32 | three groups of blocks: the usual ones, those drawn over them, those that one sees through; 0: none |
| 14, 18 | u32 | offset and number of matrices; the first is always the unit matrix |
| 1c | u32 | bit 0: lights may shine on it. The other rooms have only the light in their points' colors |

A group is u32 number of blocks, then u32 offset of the first one, from the group. A block (0x20 bytes, `sgEMDrawBlock`, `sg_emrender.h`:47):

| Offset | Type | Meaning |
|---|---|---|
| 0 | s32 | offset of the next block; 0: the last |
| 4 | s32 | the PS2's register values for blending, repeating and smoothing, which the PC still obeys: `sgEMDrawBlockParams` |
| 8 | s32 | the points: `pcFileRoomPart` |
| c, e | s16 | picture; whose: 0 the scene's own textures, 1 those shared by the stage |
| 10, 12 | s16 | color table; palette, from 0. A number that is too high means the first |
| 14 | s32 | a box around it: 8 floats, the lower corner first |
| 18 | s16 | the matrix that places it |
| 1a | u8 | 1: surfaces seen from behind are left out |

**The points** (`pcFileRoomPart`, `include/pc_preload.h`:83): numbers of indices and points at 20 and 24; offsets at 74 (indices, from the start), 78
(points, from 28) and 7c (normals, from 48; 0: none). The indices are u16, one strip of triangles. A point has 24 bytes: 3 f32 place, 4 u8 color
(blue, green, red, alpha), 2 f32 place in the texture. A normal has 12.

## Models of figures and things

`Model` (`include/sg_renderer.h`:94), 32 words, offsets from the part's start. What one needs:

- **Bones:** their number at c; their matrices at rest at 8, each from the bone to the model; their parents at 10, a u8 each, ff: none. (Bit 0 of the
  flag at 64 is set in all files. Without it the parents would be doubled.)
- **Pairs** of bones, for points that hang on several: number at 14; at 18 two u8 each, parent and child; at 1c a matrix each.
- **Textures:** at 34 a list of picture numbers (u32; how many: 30); at 3c the texture positions (number: 38), two s32 each: place in that list, from
  0, and color table. The textures themselves are another part.
- **Parts:** two lists, solid (number at 20, offset at 24) and see-through (28, 2c). The parts lie one behind the other; the first word of each is its
  size.
- **Hit shapes** at 70: a u32 for each bone, 0 or the offset of a `Model3HitEntry` (`sg_renderer.h`:143).

A part (`Part`, `model3_vu1.c`:28) has its material, its bones (u16; number 1c, offset 20), its pairs (24, 28) and at 38 the offset of u16 numbers, of
which the first is its texture position. At 8 it leads to the meshes: `pcFileMeshTable` (`pc_preload.h`:62), then `pcFileMesh` (`pc_preload.h`:56),
0x5c bytes each. Triangle strips again, and points of 0x40 bytes:

| Offset | Type | Meaning |
|---|---|---|
| 0, c, 18 | f32[3], f32[3], f32[2] | place, normal, place in the texture |
| 20 | f32[4] | for each bone: 34 + 3 * its place in the mesh's list of 20 numbers (`bones_offset`) |
| 30 | f32[4] | the weights. Only the first `n_bones` of the mesh count; with one bone the weight is not looked at |

- **From a point to its place:** the mesh's list gives a number b in the part's: below the number of bones it is that bone, and the matrix is the
  bone's of the moment; else pair b - bones, and the matrix is the child's of the moment times the pair's own. The pair's own is the inverse of the
  child's rest matrix times the parent's rest matrix (true for all 5,096 pairs). So at rest the place is: rest matrix of the bone, or of the pair's
  parent, times the point.
- 3,294 points have a weight other than 0 beyond the mesh's `n_bones`. No index uses them.
- **Points that move by a weight** ("clusters", in 38 models): `model3_cluster.c`; their numbers are in sixteenths. `ClusterData` (`model3_vu1.c`:91)
  says which points of the part's only mesh they replace.

## Shadow models

`sgSVModelDataTop` (`include/sg_renderer.h`:38): number of meshes at c, offset of a list of their offsets at 10, both from the part's start; bones at
14, their matrices at 18. A mesh is `sgSVMesh` (`sg_svrender_vd_vu1.c`:19) with points, triangles and edges behind it (the three structures below it
there). At its `bones_offset` stand u16: how many, then the numbers of the bones; ffff: none.

## Animations

| Offset | Type | Meaning |
|---|---|---|
| 0 | u32 | the mark |
| 4, 6 | s16 | length in frames, 30 a second; 1: goes round |
| 10 | u32[] | offsets of the pieces, from the part's start, then 0 |

- **A piece 0xff010003** says how the bones hang together: `sgAnmBoneConnects` (`include/sg_animedata.h`:22).
- **A piece 0xff010002** has the movement: from 8 on u32 offsets of tracks, from the piece, then 0. What stands at 4 and 6 is not needed.
- **A track:** s16 kind at 0, s16 number of keys at 4, u8 what it moves at 6 (the number of the bone, cluster or texture), u32 offsets at 8 (times,
  u16 each, in frames, rising) and c (keys), from the track. Between two keys the value is calculated, behind the last it stands still. The first key
  is at 0 in all files.

| Kinds | Moves | A key, by kind |
|---|---|---|
| 1, 2, 3 | the bone's rotation, a quaternion x y z w | f32[4]: linear; Boehm with 4 more; Squad with 8 more |
| 13, 14, 15 | the same | s16 instead, /32768 |
| 4, 5, 6, 7 | its place, from its parent | f32[4]: linear; Hermite and Bezier with 8 more; Cardinal with 4 more |
| 16, 17, 18, 19 | the same | s16, /16 |
| 10, 11; 20, 21 | its size | f32[4]: linear; Cardinal with 4 more; s16, /4096 |
| 8, 9 | the weight of a cluster | f32, linear; f32[2], Cardinal |
| 12 | which piece of a texture is shown | f32[4]: left, top, width, height, as shares of the picture; it jumps |

The keys with their names: `include/sg_interp.h`; the table of kinds: `sg_anime.c`:64. In the files there are 1, 2, 4, 7, 8, 10, 12, 13, 14, 16, 19
and 20.

## Walls and floors

`sfMaphitData` (`include/sf_collision.h`:18): u16 mark, u16 flag (2: there is a tree of planes), s32 offset of the tree of boxes, s32 offset of the
tree of planes.

- **A box** (`sgABTCell`, `include/sg_intersect.h`:92): f32[3] the higher corner, s32 number of smaller boxes, f32[3] the lower corner, s32 the way
  back up; at 20 the number of its polygons and their offset **from 20**; from 28 on the offsets of the smaller boxes, from this box.
- **A polygon** is its corners, 16 bytes each: f32[3] and four bytes more. The first corner has there a u8, how many corners there are; the last one,
  at e, a u16: bits 0 to 3 the material (`sfMaphitMaterialType`), bits 4 to 7 are 1 if a shot goes through, bit 8 switches off the lighting of
  whoever stands on it (`SF_MAPHIT_NO_LIGHT`). Polygons follow each other without a list. The two flags at d of the first and last corner
  (`sg_intersect.h`:19) are 0 in all files.
- **A plane** (`sgBSPNode`, `sg_intersect.h`:103): f32[4], then the offsets from this node of the one in front of it (0: open space) and behind it (0:
  solid).

## Lights, fog, paths

- **Lights:** "SLGT", s32 version 1, s32 number, s32 0; then 0x40 bytes each, `LightData` (`game_dataset.c`:585). Only kinds 1 to 3 occur: ambient,
  directional, point (`sgLightType`).
- **Fog:** f32 near, f32 far, u8[4] color, red first, u8 how thick it is near, u8 far, 255 is all. Both 0: no fog. `GameDataSetFogData` in
  `game_dataset.c`.
- **Paths:** four u32: size of the data, number of points, their offset, offset of the links (0: none). A point: f32[3], s8[2] the scenes it belongs
  to (a door has two; -1: none), s8 a mark, s8 not used. The links are a u32 for each point: where its neighbors begin, from the part's start; they
  are s32 numbers of points, -1 ends them.
- **Whose place?** Rooms, walls, paths and sound areas count from the scene's own zero point; lights and cutscenes from the stage's. Take the scene's
  row off: `..._offset` in `game_anotherworld.c`.

## Texts and the font

**A pack:** u16 number of texts, then u16 for each: where it begins, counted in **u16 from the part's start**. The part of each language and stage:
`message_dataid` in `message_load.c`.

**A text** is a row of u16 codes up to ffff, then one more u16: bits 0 to 11 how long it stays, 12 to 14 what it waits for, bit 15: it was the last
page; else the next page follows. The commands from 0x8000 on: `include/sf_message.h`.
- After 8000 the codes are packed, up to ffff (or fff2, which the files do not have): below e0 a byte is a code; e0 announces a u16; above e0 it is
  the high byte of a code, and the low one follows. What comes after begins at an even address again.
- Codes below e0 are Latin letters: letter = 0x100 - code in Windows' code page 1252, 0 is a space (checked on the five European languages). Above
  that they are Japanese characters, in the order of Shift JIS without its gaps (`font_dic.c`), and from 4000 on Korean ones.

**A font** (`sfMessageFontData`, `sf_message.c`:48), four parts: large and small, then both for Korean. A glyph's number is 0xe0 less the code for
Latin letters (on the PC 7c stays 7c), else the code; Korean ones are counted anew (`sfMessageLoad`). The u16 at 1d0 + 2 * number says where the
glyph begins, in words of 4 bytes from the part's start; 0: there is none. Glyphs are 25 x 32 and 20 x 26 pixels, but the width of a Latin letter is
the u8 at 10 + number. The eight u16 at 0 (`bank`) are for a font of more than 256 KB: each of them that is not 0 and not above the
glyph's number moves its beginning 256 KB further. They are 0 in all fonts of both versions. A pixel has 3 bits, lowest first; how runs of clear pixels are packed: `sfMessageLoadExec`. All 5,004 glyphs unpack to just
their size.

## Streams and the films of cutscenes: `demo/*.sh4`

| Offset | Type | Meaning |
|---|---|---|
| 0 | u8[4] | "SH4", 0 |
| 4 | u32 | n |
| 8 | u32[2][n] | first byte and size of each; size 0: empty. All begin at multiples of 2048 |

Behind the last one, from the next multiple of 2048 on, stand their names, 16 bytes each. The game does not read this table; it has a copy
(`include/sys_sound_index.h`).

- **`.xmd`, sound:** 12 bytes: u8 channels, u16 samples a second, u32 length of the data, u8 1: repeats, u32 where in the data. These numbers are not
  aligned. Then frames of 13 bytes that give 16 samples each; with two channels their frames take turns. The formula stands above `decodeFrame` in
  `src/pc/sound/sound_stream.cpp`.
- **`.sdm`, how camera, lights and characters move:** `sfSqtHeader` (`include/sf_geometry.h`:257), the characters (`sfSqtCharacterHead`), their tracks
  (`sfSqtKeyInfo`), then the frames, one for each thirtieth of a second, all of the same size (`frame_data_size`). A frame is 16 bytes (u16 0xde31,
  s16 its number) and the values of all tracks. The offset of a character's values counts from the frame, that of a track from the character's values.
  Numbers of characters: below 200 the camera, below 300 lights, else people and things. The kinds of tracks: `keys_table` and `extend_keys_table` in
  `sf_sqtanime.c`, also for the two files of version 0. Places and rotations are not from the parent here, but in the stage.

## Sound areas, sound effects, films

- **`demo/*.sdb`**, and again in `data/*_sdb.bin`: boxes of 0x60 bytes that say which music is heard where (`SD_TRACK_DATA`,
  `include/sys_sound.h`:291). Flag 8000 ends the list. The first box counts where there is no other. What the kinds do: the head of `sd_track.c`.
- **`sound/*.pac`:** "SDPA", u32 n; then for each sound three u32: where its WAV file begins, from the pack's start; where it ends and where it
  repeats, from the WAV's start. All are plain 16 bit. Which sounds make up an effect: `effect_data` in `src/pc/sound/sound_tables.h`.
- **`movie/*.pac`** are plain MPEG-1 films with sound.

## What differs on the Xbox

Rooms, shadow models, animations, walls, lights, fog, paths, sound areas and everything in `demo/` are the same bytes. Different are:
- **Textures:** the same heads, but the offsets lead to records of 0x30 bytes (`xbFileTexture`, `xbox/src/sglib/texture/EHtexture/sg_texarc.c`:14):
  width, height, format at 20, 24, 28, offset of the contents at 2c. A picture has 8 bits a pixel (format b) or 32 (format 6), one level, in Morton
  order; a color table is a real one: 256 colors of 4 bytes, blue first, and a record for each palette. A reader and decoder for both versions:
  `tools/xbox/texlib.py`.
- **Models:** a part leads straight to its one mesh, `XboxFileMesh` (`xbox/src/sglib/renderer/TErender/model3_vu1.c`:95). Its points are the PC's, but
  the numbers of the bones begin at -60 and count through the part's own list: there is no list for the mesh.
- **Texts** are other versions of them. Korean characters come from `fontdata.bin`; the glyphs of its four parts have 20 x 30 and 16 x 24 pixels.
- **Effects** are wave banks (`.xwb`), films WMV2 (`.xmv`): [xbox/data-files.md](xbox/data-files.md), `tools/xbox/sound.py`, `tools/xbox/films.py`.

## What is not known

- **33 parts on the PC that nothing above explains.** 5 look like fog, but no table names them (`ed00`, `ed01`, `tw00`, `tw01`, `tx00`). The rest:
  `hit1.bin` 8, `mzXX.bin` 4, `param.bin` 3, `sample.bin` 3, `mc_icon_kari.bin` 3, `save_icon.bin` 1, the last part of `fontdata_ex.bin`, the first of
  `sb06.bin`, which stands where a room should and is not drawn, and the 4 of `fontdata.bin`, which the PC does not load: fonts with glyphs of another
  size.
- **35 parts in `se_*.bin`** are the PS2's sound banks. The PC reads none; they were not opened.
- **The two rooms not read** (`iwa_teststage.bin`, `padata.bin`) have version 1, an older form. **The two parts with walls** are in `hit1.bin`; there
  the corners of the boxes are the other way round. No code asks for these three files.
- **The shadow model not read** is Eileen's (`eil.bin`): a mesh of two triangles has wrong numbers, and the game mends them (`SendMeshVU1`).
- What the words called `unknown_...` in the structures mean, and `relative` in the animations. Nothing reads them.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
