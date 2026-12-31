/* pc/preload.c: in the PC version, makes the Direct3D textures and buffers of a stage or a scene as soon as its files have been read. Nothing of it
   is in the Xbox program, so this file has no function here.

   Taken out (the PC source has them, src/pc/preload.c): preloadKind (PC 0x417840), preloadTextures (0x417900), preloadDrawBlocks (0x417b20),
   preloadRoomModel (0x417b70), preloadPart (0x417be0), preloadModel (0x417cf0), preloadFile (0x417d40), and this file's copy of
   pcFileRoomPartGetBuffers (0x424410, from pc_room_part.h).
   How it is known:
   - Everything here is reached through preloadFile, and its only callers are pcGameFilePreloadStage and pcGameFilePreloadScene
     (game_fileread.c). The Xbox program has no room for those two: GameFileLoadStage (0xf6170, 92 bytes), GameFileLoadScene (0xf61d0) and
     ReadAheadNG (0xf6260) stand one behind the other.
   - preloadFile asks the file reader with GetBucketValue. The Xbox program has no such function to call: its file reader has it only in place
     inside sfFileArcGetAddress and sfFileArcCheck (sf_fileread.c).
   - tools/xbox/map.py finds no function of the Xbox program like any of them (work/xbox/map.tsv: NO PLACE). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
