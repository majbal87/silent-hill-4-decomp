/* pc/resource_cache.cpp: the PC's lists of Direct3D textures, index buffers and vertex buffers, kept so that everything can be released before
   the device is reset and so that a loaded file's resources follow the file when the file reader moves or drops it. Nothing of it is in the Xbox
   program, so this file has no function here.

   Taken out (the PC source has them, src/pc/resource_cache.cpp): pcTextureMoved (PC 0x416540), cacheEnd (0x416740),
   cacheCreateIndexBuffer (0x417410), cacheCreateTexture (0x417480), cacheCreateVertexBuffer (0x4174f0), cacheReleaseTexture (0x417560),
   cacheReleaseIndexBuffer (0x4175c0), cacheReleaseVertexBuffer (0x417620), cacheReleaseAll (0x417680), pcTextureDelete (0x4176c0),
   pcTextureFlush (0x417700), pcTextureMove (0x417730), the class ResourceList with its std::map, and the six lists.
   How it is known:
   - The four pcTexture... functions are called only by the file reader (sf_fileread.c: sfFileDelete, sfFileFlush, sfFileMove, ReallocateCache).
     The Xbox program's four functions (0x16f330, 0x16f340, 0x16f350, 0x16f410) match our source without those calls: each calls only its
     function for the file reader's own table.
   - Where the PC source calls cacheCreateTexture, the Xbox program calls Microsoft's Direct3D library directly: SpecularMappingMakeTexture
     (0x31820) makes its texture with one call to 0x183230, behind the game's code. Seven functions that call cacheCreateTexture in the PC
     source have a place in the Xbox program (work/xbox/call-differences.tsv), and none of them has a call to a game function in its stead.
   - tools/xbox/map.py finds no function of the Xbox program like any of the twelve (work/xbox/map.tsv: NO PLACE).
   The other callers (cacheRelease..., cacheReleaseAll, cacheEnd) were not looked at one by one. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
